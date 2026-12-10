"""Side-by-side disassembly and reloc-masked byte diff of one function (original vs built)."""
import argparse
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from hidden import run
import compare_funcs as cf

DUMPBIN = ROOT / "toolchain/vc8_sp1_x64/bin/amd64/dumpbin.exe"


def disasm_range(exe: Path, start: int, end: int) -> list:
    r = run([DUMPBIN, "/DISASM", f"/RANGE:0x{start:x},0x{end:x}", exe], text=True)
    lines = []
    rx = re.compile(r"^\s*([0-9A-Fa-f]{16}):\s+(.*)$")
    for l in r.stdout.splitlines():
        m = rx.match(l)
        if m:
            addr = int(m.group(1), 16)
            if start <= addr < end:
                lines.append((addr - start, m.group(2)))
    return lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("query", help="Function name substring or cand VA (0x...)")
    ap.add_argument("--out", default="port01")
    ap.add_argument("--ref-va", default=None, help="Explicit ref VA (0x...)")
    ap.add_argument("--ref-sz", type=int, default=None)
    ap.add_argument("--max-lines", type=int, default=140)
    args = ap.parse_args()

    build_dir = ROOT / "build" / args.out
    cand_exe = build_dir / "link" / "cod4rad64.exe"
    cand_map = build_dir / "link" / "cod4rad64.map"

    ref_bytes = cf.REF_EXE.read_bytes()
    ref_info = cf.parse_pe_info(ref_bytes)
    inv = json.loads(cf.INV_PATH.read_text(encoding="utf-8"))
    ref_regions = cf.build_ref_regions(ref_bytes, ref_info, inv)

    profile = json.loads((ROOT / "notes/build_profile.json").read_text(encoding="utf-8"))
    tu_objs = {}
    for s in profile["sources"]:
        tu = s["tu"]
        obj = build_dir / "obj" / Path(tu).with_suffix("") / (Path(tu).stem + ".obj")
        if obj.exists():
            tu_objs[Path(tu).stem + ".obj"] = (tu, obj)

    map_entries = cf.parse_map(cand_map)
    hit = None
    for va, sym, obj_name, _ in map_entries:
        if args.query.lower().startswith("0x"):
            if va == int(args.query, 16):
                hit = (va, sym, obj_name)
                break
        elif args.query.lower() in sym.lower():
            hit = (va, sym, obj_name)
            break
    if not hit:
        print("Symbol not found:", args.query)
        return 1
    va, sym, obj_name = hit
    tu, obj_path = tu_objs[obj_name]
    cs = cf.parse_coff_text_symbols(obj_path)
    code, mask, raw_code, raw_mask = cs[sym]
    sz = len(code)

    if args.ref_va:
        rva = int(args.ref_va, 16)
        rsz = args.ref_sz
        if rsz is None:
            for a, s_, _, _ in ref_regions:
                if a == rva:
                    rsz = s_
                    break
        rcode = ref_bytes[ref_info["secs"][".text"]["ro"] + (rva - 0x140001000):][:rsz]
    else:
        best = None
        for a, s_, rc, _ in ref_regions:
            if abs(a - va) > 0x15000:
                continue
            if abs(s_ - sz) > max(64, sz // 2):
                continue
            d = cf.masked_diff(code, mask, rc)
            if best is None or d < best[0]:
                best = (d, a, s_, rc)
        assert best is not None, "No near ref match found"
        _, rva, rsz, rcode = best

    diff = cf.masked_diff(code, mask, rcode)
    print(f"FUNC: {sym} ({tu})")
    print(f"CAND: 0x{va:x} ({sz} B) | REF: 0x{rva:x} ({rsz} B) | masked_diff={diff}")
    # Show first differing byte offsets
    diffs = [i for i in range(min(sz, rsz)) if mask[i] and code[i] != rcode[i]]
    print(f"First diff offsets ({len(diffs)} total): {diffs[:20]}")

    c_dis = disasm_range(cand_exe, va, va + sz)
    r_dis = disasm_range(cf.REF_EXE, rva, rva + rsz)

    print(f"\n{'OFF':>5s}  {'CAND':56s} | {'REF':56s}")
    print("-" * 124)
    n = min(args.max_lines, max(len(c_dis), len(r_dis)))
    for i in range(n):
        ca, ct = c_dis[i] if i < len(c_dis) else (-1, "")
        ra, rt = r_dis[i] if i < len(r_dis) else (-1, "")
        # strip hex bytes from display or keep concise
        mark = " "
        if ca != ra:
            mark = "!"
        else:
            # check if masked diff falls inside this instruction
            c_end = c_dis[i + 1][0] if i + 1 < len(c_dis) else sz
            if any(ca <= d < c_end for d in diffs):
                mark = "*"
        cs_ = f"+{ca:03x} {ct}" if ca >= 0 else ""
        rs_ = f"+{ra:03x} {rt}" if ra >= 0 else ""
        print(f"{mark} {cs_[:60]:60s} | {rs_[:60]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
