"""Fast, windowless, parallel (3 jobs) VC8 SP1 x64 compile + link lane for cod4rad64.exe.

Never executes any target, downloaded, or output binary.
"""
import argparse
import concurrent.futures
import datetime
import hashlib
import json
import os
import struct
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from hidden import run, HIDDEN
import locations

TC = ROOT / "toolchain" / "vc8_sp1_x64"
VC_INC = locations.VC_DIR / "include"
PSDK = locations.PSDK_DIR
SRC = ROOT / "src"
PROFILE = ROOT / "notes" / "build_profile.json"
REF_EXE = locations.REF_EXE


def sha256(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def make_env(host: str, tmpdir: Path) -> dict:
    bin_dir = TC / "bin" / host
    sysroot = os.environ.get("SystemRoot", "C:\\Windows")
    return {
        "PATH": f"{bin_dir};{sysroot}\\System32",
        "INCLUDE": f"{VC_INC};{PSDK / 'Include'}",
        "LIB": f"{TC / 'lib' / 'amd64'};{PSDK / 'Lib' / 'AMD64'}",
        "SystemRoot": sysroot,
        "TEMP": str(tmpdir),
        "TMP": str(tmpdir),
    }


def compute_headers_hash() -> str:
    h = hashlib.sha256()
    for p in sorted(SRC.rglob("*")):
        if p.is_file() and p.suffix.lower() in (".h", ".hpp", ".inc"):
            h.update(p.relative_to(SRC).as_posix().encode())
            h.update(b"\0")
            h.update(p.read_bytes())
    return h.hexdigest()


def compile_one(item: dict, host: str, out_dir: Path, headers_hash: str, cl_sha: str, force: bool = False) -> dict:
    tu = item["tu"]
    src_path = SRC / tu
    obj_dir = out_dir / "obj" / Path(tu).with_suffix("")
    obj_dir.mkdir(parents=True, exist_ok=True)
    obj = obj_dir / (Path(tu).stem + ".obj")
    pdb = obj_dir / "vc80.pdb"
    meta_path = obj_dir / "meta.json"
    log_path = obj_dir / "compile.log"

    src_sha = sha256(src_path)
    key = hashlib.sha256(json.dumps({
        "tu": tu, "src": src_sha, "hdr": headers_hash, "flags": item["flags"], "cl": cl_sha,
    }, sort_keys=True).encode()).hexdigest()

    if not force and meta_path.exists() and obj.exists():
        prev = json.loads(meta_path.read_text(encoding="utf-8"))
        if prev.get("key") == key and prev.get("rc") == 0 and sha256(obj) == prev.get("obj_sha"):
            return prev

    if obj.exists():
        obj.unlink()

    cl = TC / "bin" / host / "cl.exe"
    cmd = [
        cl, *item["flags"],
        f"/I{SRC}",
        f"/I{SRC / 'src' / 'universal'}",
        f"/I{src_path.parent}",
        f"/Fo{obj}",
        f"/Fd{pdb}",
        src_path,
    ]
    r = run(cmd, cwd=obj_dir, env=make_env(host, obj_dir), timeout=180, text=True)
    log_path.write_text((r.stdout or "") + (r.stderr or ""), encoding="utf-8", errors="replace")
    rec = {
        "tu": tu,
        "rc": r.returncode,
        "key": key,
        "src_sha": src_sha,
        "obj": str(obj),
        "obj_sha": sha256(obj) if (r.returncode == 0 and obj.exists()) else None,
        "obj_size": obj.stat().st_size if (r.returncode == 0 and obj.exists()) else 0,
        "log": str(log_path),
    }
    meta_path.write_text(json.dumps(rec, indent=2) + "\n", encoding="utf-8")
    return rec


def parse_pe_sections(d: bytes) -> list:
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    sh = pe + 24 + struct.unpack_from("<H", d, pe + 20)[0]
    out = []
    for i in range(nsec):
        o = sh + 40 * i
        name = d[o:o + 8].rstrip(b"\0").decode("latin1")
        vsz, va, rsz, ro = struct.unpack_from("<IIII", d, o + 8)
        out.append({"name": name, "va": va, "vsz": vsz, "ro": ro, "rsz": rsz})
    return out


def stamp_normalized_diff(ref_bytes: bytes, cand_bytes: bytes) -> dict:
    a = bytearray(ref_bytes)
    b = bytearray(cand_bytes)
    for buf in (a, b):
        pe = struct.unpack_from("<I", buf, 0x3c)[0]
        buf[pe + 8:pe + 12] = b"\0" * 4
        buf[pe + 24 + 64:pe + 24 + 68] = b"\0" * 4
        rsds = buf.find(b"RSDS")
        if rsds != -1:
            buf[rsds + 4:rsds + 24] = b"\0" * 20
        dbg_rva, _ = struct.unpack_from("<II", buf, pe + 24 + 112 + 6 * 8)
        for s in parse_pe_sections(bytes(buf)):
            if s["va"] <= dbg_rva < s["va"] + max(s["vsz"], s["rsz"]):
                doff = s["ro"] + (dbg_rva - s["va"])
                buf[doff + 4:doff + 8] = b"\0" * 4
                break
    raw_diff = sum(x != y for x, y in zip(ref_bytes, cand_bytes)) + abs(len(ref_bytes) - len(cand_bytes))
    norm_diff = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))
    return {
        "ref_size": len(ref_bytes),
        "cand_size": len(cand_bytes),
        "raw_diff": raw_diff,
        "norm_diff": norm_diff,
        "identical": norm_diff == 0,
    }


def do_link(records: list, profile: dict, host: str, out_dir: Path) -> dict:
    link_dir = out_dir / "link"
    link_dir.mkdir(parents=True, exist_ok=True)
    rsp = link_dir / "objects.rsp"
    rsp.write_text("\n".join(f'"{r["obj"]}"' for r in records) + "\n", encoding="utf-8")
    out_exe = link_dir / "cod4rad64.exe"
    out_pdb = link_dir / "cod4rad64.pdb"
    out_map = link_dir / "cod4rad64.map"
    if out_exe.exists():
        out_exe.unlink()

    linker = TC / "bin" / host / "link.exe"
    cmd = [
        linker, *profile["link_flags"],
        f"/OUT:{out_exe}", f"/PDB:{out_pdb}", f"/MAP:{out_map}",
        f"@{rsp}", *profile["libraries"],
    ]
    r = run(cmd, cwd=link_dir, env=make_env(host, link_dir), timeout=240, text=True)
    log_path = link_dir / "link.log"
    log_path.write_text((r.stdout or "") + (r.stderr or ""), encoding="utf-8", errors="replace")
    rep = {"rc": r.returncode, "exe": str(out_exe), "map": str(out_map), "log": str(log_path)}
    if r.returncode == 0 and out_exe.exists():
        ref_b = REF_EXE.read_bytes()
        cand_b = out_exe.read_bytes()
        rep["diff"] = stamp_normalized_diff(ref_b, cand_b)
        ref_s = parse_pe_sections(ref_b)
        cand_s = parse_pe_sections(cand_b)
        rep["sections"] = []
        for rs, cs in zip(ref_s, cand_s):
            rep["sections"].append({
                "name": rs["name"],
                "ref_vsz": rs["vsz"], "cand_vsz": cs["vsz"], "dvsz": cs["vsz"] - rs["vsz"],
                "ref_va": hex(rs["va"]), "cand_va": hex(cs["va"]),
            })
    return rep


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("tus", nargs="*", help="Optional subset of TUs to compile")
    ap.add_argument("--out", default="current", help="Build output dir under build/")
    ap.add_argument("--host", choices=["amd64", "x86_amd64"], default=None)
    ap.add_argument("--jobs", type=int, default=3, help="Max 3 parallel compilers")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--no-link", action="store_true")
    args = ap.parse_args()

    jobs = max(1, min(3, args.jobs))
    profile = json.loads(PROFILE.read_text(encoding="utf-8"))
    host = args.host or profile.get("toolchain_host", "amd64")
    out_dir = ROOT / "build" / args.out
    out_dir.mkdir(parents=True, exist_ok=True)
    cl_sha = sha256(TC / "bin" / host / "cl.exe")
    hdr_hash = compute_headers_hash()

    sources = profile["sources"]
    if args.tus:
        want = set(args.tus)
        to_build = [s for s in sources if s["tu"] in want or Path(s["tu"]).name in want]
    else:
        to_build = sources

    t0 = time.time()
    results_map = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        futs = {ex.submit(compile_one, item, host, out_dir, hdr_hash, cl_sha, args.force): item["tu"] for item in to_build}
        for fut in concurrent.futures.as_completed(futs):
            rec = fut.result()
            results_map[rec["tu"]] = rec

    ordered = [results_map[s["tu"]] for s in to_build]
    ok = [r for r in ordered if r["rc"] == 0]
    fail = [r for r in ordered if r["rc"] != 0]
    dt = time.time() - t0
    print(f"COMPILE: {len(ok)}/{len(ordered)} OK, {len(fail)} FAIL ({dt:.2f}s, host={host}, jobs={jobs})")
    for r in fail:
        log_txt = Path(r["log"]).read_text(encoding="utf-8", errors="replace")
        err_lines = [l for l in log_txt.splitlines() if "error " in l.lower() or "fatal " in l.lower()]
        print(f"  FAIL {r['tu']}: {err_lines[0] if err_lines else log_txt.strip()[:120]}")

    if not args.no_link and not args.tus and len(fail) == 0:
        lrep = do_link(ordered, profile, host, out_dir)
        (out_dir / "BUILD_REPORT.json").write_text(json.dumps({
            "time": datetime.datetime.now().astimezone().isoformat(),
            "compile_ok": len(ok), "compile_fail": len(fail),
            "link": lrep,
        }, indent=2) + "\n", encoding="utf-8")
        if lrep["rc"] == 0:
            d = lrep["diff"]
            print(f"LINK OK: size={d['cand_size']}/{d['ref_size']} norm_diff={d['norm_diff']} raw_diff={d['raw_diff']} identical={d['identical']}")
            for s in lrep["sections"]:
                print(f"  {s['name']:8s} cand_vsz={s['cand_vsz']:10d} ref_vsz={s['ref_vsz']:10d} delta={s['dvsz']:+d} (va {s['cand_va']} vs {s['ref_va']})")
        else:
            print(f"LINK FAILED rc={lrep['rc']}:")
            print(Path(lrep["log"]).read_text(encoding="utf-8", errors="replace")[-2000:])
        return lrep["rc"]
    return 0 if not fail else 1


if __name__ == "__main__":
    sys.exit(main())
