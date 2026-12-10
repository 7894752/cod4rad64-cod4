"""Per-function and per-TU comparison (relocations masked) of build/<out> with the original cod4rad64.exe.

Parses:
  - Reference cod4rad64.exe (.text + .pdata + TARGET_INVENTORY.json)
  - Candidate linked cod4rad64.exe + cod4rad64.map (gives every linked symbol's VA & owner .obj)
  - Each TU's COFF .obj (gives exact function bytes + relocation offsets for reloc-masked comparison)

Never executes any binary.
"""
import argparse
import json
import re
import struct
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "tools"))
import locations
REF_EXE = locations.REF_EXE
INV_PATH = ROOT / "notes" / "TARGET_INVENTORY.json"


def parse_pe_info(d: bytes) -> dict:
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = pe + 24
    base = struct.unpack_from("<Q", d, opt + 24)[0]
    sh = opt + struct.unpack_from("<H", d, pe + 20)[0]
    secs = {}
    for i in range(nsec):
        o = sh + 40 * i
        name = d[o:o + 8].rstrip(b"\0").decode("latin1")
        vsz, va, rsz, ro = struct.unpack_from("<IIII", d, o + 8)
        secs[name] = {"va": va, "vsz": vsz, "ro": ro, "rsz": rsz}
    # Rich header
    rp = d.find(b"Rich", 0x80, pe)
    rich = []
    if rp != -1:
        xk = struct.unpack_from("<I", d, rp + 4)[0]
        dp = d.find(struct.pack("<I", 0x536e6144 ^ xk), 0x80, rp)
        if dp != -1:
            for off in range(dp + 16, rp, 8):
                v1, v2 = struct.unpack_from("<II", d, off)
                v1 ^= xk
                v2 ^= xk
                rich.append((v1 >> 16, v1 & 0xffff, v2))
    return {"base": base, "secs": secs, "rich": rich}


def parse_map(map_path: Path) -> list:
    """Return sorted list of (va, sym, obj_name, is_static) for .text (section 0001)."""
    out = []
    in_statics = False
    rx = re.compile(r"^\s*0001:([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{16})\s+(?:f\s+(?:i\s+)?)?(\S.*)$")
    for line in map_path.read_text(encoding="utf-8", errors="replace").splitlines():
        if "Static symbols" in line:
            in_statics = True
            continue
        m = rx.match(line)
        if not m:
            continue
        va = int(m.group(3), 16)
        sym = m.group(2)
        obj = m.group(4).strip()
        out.append((va, sym, obj, in_statics))
    out.sort(key=lambda x: x[0])
    # Deduplicate same VA (keep first non-static or first)
    dedup = []
    seen = set()
    for item in out:
        if item[0] not in seen:
            seen.add(item[0])
            dedup.append(item)
    return dedup


def parse_coff_text_symbols(obj_path: Path) -> dict:
    """Parse AMD64 COFF .obj -> {symbol_name: (code_bytes, mask_bytes)} for all defined .text functions."""
    d = obj_path.read_bytes()
    if len(d) < 20:
        return {}
    mach, nsec, _, sym_off, nsym, opt_sz = struct.unpack_from("<HHIIIH", d, 0)
    if mach != 0x8664:
        return {}
    str_off = sym_off + nsym * 18

    def read_name(raw8: bytes) -> str:
        z, off = struct.unpack_from("<II", raw8, 0)
        if z == 0:
            end = d.find(b"\0", str_off + off)
            return d[str_off + off:end].decode("latin1", errors="replace")
        return raw8.rstrip(b"\0").decode("latin1", errors="replace")

    secs = []
    sh = 20 + opt_sz
    for i in range(nsec):
        o = sh + 40 * i
        sname = d[o:o + 8].rstrip(b"\0").decode("latin1", errors="replace")
        raw_sz, raw_off, rel_off, _, nrel, _, flags = struct.unpack_from("<IIIIHHI", d, o + 16)
        # Handle extended relocs (> 65535)
        if flags & 0x01000000 and nrel == 0xffff:
            nrel = struct.unpack_from("<I", d, rel_off)[0]
            rel_start = rel_off + 10
            nrel -= 1
        else:
            rel_start = rel_off
        secs.append((sname, raw_sz, raw_off, rel_start, nrel, flags))

    # Collect defined symbols per .text section
    sec_syms = defaultdict(list)
    i = 0
    while i < nsym:
        so = sym_off + i * 18
        name = read_name(d[so:so + 8])
        val, secnum, stype, sclass, naux = struct.unpack_from("<IhHBB", d, so + 8)
        if secnum > 0 and sclass in (2, 3):  # EXTERNAL or STATIC
            sname = secs[secnum - 1][0]
            if sname.startswith(".text") and (stype == 0x20 or (sclass in (2, 3) and not name.startswith(".") and not name.startswith("$"))):
                sec_syms[secnum - 1].append((val, name, stype))
        i += 1 + naux

    result = {}
    for sec_idx, syms in sec_syms.items():
        sname, raw_sz, raw_off, rel_start, nrel, flags = secs[sec_idx]
        if raw_sz == 0:
            continue
        sec_bytes = d[raw_off:raw_off + raw_sz]
        # Build reloc mask for entire section
        sec_mask = bytearray([0xff] * raw_sz)
        for r in range(nrel):
            rva, symi, rtype = struct.unpack_from("<IIH", d, rel_start + 10 * r)
            # AMD64 relocs: 1=ADDR64 (8B), 3=ADDR32NB/4=REL32..9=REL32_5 (4B)
            rlen = 8 if rtype == 1 else 4
            for k in range(rva, min(raw_sz, rva + rlen)):
                sec_mask[k] = 0

        # Sort symbols by offset in section
        # Keep only function symbols (stype == 0x20) if any exist in this section
        func_syms = [x for x in syms if x[2] == 0x20]
        if not func_syms:
            continue
        func_syms.sort(key=lambda x: x[0])
        # Deduplicate same offset
        uniq = []
        seen_off = set()
        for off, name, st in func_syms:
            if off not in seen_off:
                seen_off.add(off)
                uniq.append((off, name))

        for idx_s, (off, name) in enumerate(uniq):
            end = uniq[idx_s + 1][0] if idx_s + 1 < len(uniq) else raw_sz
            raw_code = bytes(sec_bytes[off:end])
            raw_mask = bytes(sec_mask[off:end])
            # Trim trailing 0xCC padding (for leaf fallback)
            trim_end = end
            while trim_end > off and sec_bytes[trim_end - 1] == 0xCC:
                trim_end -= 1
            code = bytes(sec_bytes[off:trim_end])
            mask = bytes(sec_mask[off:trim_end])
            result[name] = (code, mask, raw_code, raw_mask)
    return result


def build_ref_regions(ref_bytes: bytes, ref_info: dict, inv: dict) -> list:
    """Return sorted list of (begin_va, size, bytes, kind) for all root functions + leaves in ref."""
    base = ref_info["base"]
    text = ref_info["secs"][".text"]
    tva = text["va"]
    tro = text["ro"]
    tbytes = ref_bytes[tro:tro + text["vsz"]]

    # Group chained entries into their root's full span? Wait: in x64 COFF /Gy-, a function's
    # .pdata root entry covers its primary body (and chained entries cover cold/split regions
    # or shrink-wrapped sections). Let's record BOTH root-only span AND full contiguous span
    # (up to next root or leaf) so we match accurately!
    roots = sorted([e for e in inv["pdata_entries"] if not e["is_chained"]], key=lambda x: x["begin_rva"])
    leaves = sorted(inv["leaves"], key=lambda x: x["begin_rva"])
    # Resolve transitive chained entries to their ultimate root
    parent_map = {}
    for e in inv["pdata_entries"]:
        if e["is_chained"] and e["parent_begin_rva"] is not None:
            parent_map[e["begin_rva"]] = e["parent_begin_rva"]

    def find_root(rva: int) -> int:
        seen = set()
        while rva in parent_map and rva not in seen:
            seen.add(rva)
            rva = parent_map[rva]
        return rva

    by_parent = defaultdict(list)
    for e in inv["pdata_entries"]:
        if e["is_chained"]:
            by_parent[find_root(e["begin_rva"])].append(e)

    # Re-scan leaf gaps cleanly: every leaf runs until a 0xCC padding run (or next root)
    root_spans = sorted((r["begin_rva"], r["end_rva"]) for r in roots)
    # Build exact sorted list of all .pdata spans (roots + chained)
    pdata_spans = sorted((e["begin_rva"], e["end_rva"]) for e in inv["pdata_entries"])
    merged_leaves = []
    for l in leaves:
        beg = l["begin_rva"]
        # Skip if already covered by previous merged leaf
        if merged_leaves and beg < merged_leaves[-1]["end_rva"]:
            continue
        # Find next pdata entry start after beg
        limit = tva + text["vsz"]
        for pb, pe in pdata_spans:
            if pb > beg:
                limit = pb
                break
        # Scan from l["end_rva"] forward until 0xCC alignment padding before next 16-byte boundary (or limit)
        end = l["end_rva"]
        while end < limit:
            if tbytes[end - tva] == 0xCC and tbytes[end - 1 - tva] != 0xEB:
                # True padding: every byte from here to next 16-byte boundary (or limit) is 0xCC
                pad_end = min(limit, ((end + 15) // 16) * 16)
                if pad_end == end:
                    pad_end = min(limit, end + 16)
                if all(b == 0xCC for b in tbytes[end - tva:pad_end - tva]):
                    break
            end += 1
        merged_leaves.append({"begin_rva": beg, "end_rva": end})

    regions = []
    # Merge roots and leaves sorted by begin_rva
    all_items = [("root", r) for r in roots] + [("leaf", l) for l in merged_leaves]
    all_items.sort(key=lambda x: x[1]["begin_rva"])

    for idx, (kind, item) in enumerate(all_items):
        beg = item["begin_rva"]
        end = item["end_rva"]
        # If there are chained entries contiguous with this root (before the next root/leaf), extend end!
        if kind == "root" and beg in by_parent:
            next_beg = all_items[idx + 1][1]["begin_rva"] if idx + 1 < len(all_items) else (tva + text["vsz"])
            for ch in by_parent[beg]:
                if beg <= ch["begin_rva"] < next_beg and ch["end_rva"] > end:
                    end = ch["end_rva"]
        code = tbytes[beg - tva:end - tva]
        regions.append((base + beg, end - beg, code, kind))
    return regions


def masked_diff(code_a: bytes, mask_a: bytes, code_b: bytes) -> int:
    n = min(len(code_a), len(code_b))
    d = abs(len(code_a) - len(code_b))
    for i in range(n):
        if mask_a[i] and code_a[i] != code_b[i]:
            d += 1
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="port01")
    ap.add_argument("--tu", default=None, help="Show detailed per-function breakdown for one TU")
    ap.add_argument("--top", type=int, default=35, help="Show top N TUs by mismatch")
    args = ap.parse_args()

    build_dir = ROOT / "build" / args.out
    cand_exe = build_dir / "link" / "cod4rad64.exe"
    cand_map = build_dir / "link" / "cod4rad64.map"

    ref_bytes = REF_EXE.read_bytes()
    cand_bytes = cand_exe.read_bytes()
    ref_info = parse_pe_info(ref_bytes)
    cand_info = parse_pe_info(cand_bytes)
    inv = json.loads(INV_PATH.read_text(encoding="utf-8"))

    print("=== Rich Header Comparison ===")
    print("  REF :", ref_info["rich"])
    print("  CAND:", cand_info["rich"])

    ref_regions = build_ref_regions(ref_bytes, ref_info, inv)
    # Index ref regions by size AND by first 8 masked bytes (actually exact index by size + fallback search)
    ref_by_size = defaultdict(list)
    for idx, (rva, rsz, rcode, rkind) in enumerate(ref_regions):
        ref_by_size[rsz].append((idx, rva, rcode, rkind))

    # Build map of cand symbols -> COFF (code, mask)
    profile = json.loads((ROOT / "notes" / "build_profile.json").read_text(encoding="utf-8"))
    tu_objs = {}
    for s in profile["sources"]:
        tu = s["tu"]
        obj = build_dir / "obj" / Path(tu).with_suffix("") / (Path(tu).stem + ".obj")
        if obj.exists():
            tu_objs[Path(tu).stem + ".obj"] = (tu, obj)

    map_entries = parse_map(cand_map)
    print(f"\nLinked .text symbols: {len(map_entries)} | Ref regions (roots+leaves): {len(ref_regions)}")

    # Parse COFF symbols for all project TUs
    coff_cache = {}
    for obj_name, (tu, obj_path) in tu_objs.items():
        coff_cache[obj_name] = parse_coff_text_symbols(obj_path)

    # Match each linked project function to reference
    # Group map_entries by TU (user vs CRT)
    tu_stats = defaultdict(lambda: {"total": 0, "exact": 0, "exact_bytes": 0, "total_bytes": 0, "mismatches": []})
    matched_ref = set()
    crt_total = 0
    crt_exact = 0
    crt_bytes = 0

    cand_text = cand_info["secs"][".text"]
    ct_ro, ct_va, ct_base = cand_text["ro"], cand_text["va"], cand_info["base"]

    # Build exact pdata span map for candidate executable (matching build_ref_regions logic)
    cand_pdata_span = {}
    if ".pdata" in cand_info["secs"]:
        pd = cand_info["secs"][".pdata"]
        pdata_bytes = cand_bytes[pd["ro"]:pd["ro"] + pd["vsz"]]
        entries = []
        for off in range(0, len(pdata_bytes) - 11, 12):
            b, e, u = struct.unpack_from("<III", pdata_bytes, off)
            if b == 0 and e == 0:
                continue
            entries.append((b, e, u))
        # Determine chained entries via UNWIND_INFO flags in .rdata
        rdata = cand_info["secs"][".rdata"]
        rd_va, rd_ro = rdata["va"], rdata["ro"]
        roots = []
        cand_parent_map = {}
        cand_chained = []
        for b, e, u in entries:
            uo = rd_ro + (u - rd_va)
            flags = cand_bytes[uo] >> 3
            if flags & 0x4:  # UNW_FLAG_CHAININFO
                cnt = cand_bytes[uo + 2]
                chain_off = uo + 4 + ((cnt + 1) & ~1) * 2
                pb = struct.unpack_from("<I", cand_bytes, chain_off)[0]
                cand_parent_map[b] = pb
                cand_chained.append((b, e))
            else:
                roots.append((b, e))
        by_parent = defaultdict(list)
        for b, e in cand_chained:
            r = b
            seen = set()
            while r in cand_parent_map and r not in seen:
                seen.add(r)
                r = cand_parent_map[r]
            by_parent[r].append((b, e))
        roots.sort()
        for idx_r, (b, e) in enumerate(roots):
            next_b = roots[idx_r + 1][0] if idx_r + 1 < len(roots) else (ct_va + cand_text["vsz"])
            for cb, ce in by_parent.get(b, ()):
                if b <= cb < next_b and ce > e:
                    e = ce
            cand_pdata_span[ct_base + b] = e - b

    for idx_m, (va, sym, obj_name, is_static) in enumerate(map_entries):
        next_va = map_entries[idx_m + 1][0] if idx_m + 1 < len(map_entries) else (ct_base + ct_va + cand_text["vsz"])
        is_crt = ":" in obj_name  # e.g. libcmt:foo.obj
        if is_crt:
            # Check linked bytes in cand vs ref (approx via .pdata size in cand)
            crt_total += 1
            continue

        tu = tu_objs[obj_name][0] if obj_name in tu_objs else obj_name
        coff_syms = coff_cache.get(obj_name, {})
        if sym not in coff_syms:
            # Could be an inline/COMDAT from another obj or CRT thunk
            continue
        code, mask, raw_code, raw_mask = coff_syms[sym]
        if va in cand_pdata_span:
            psz = cand_pdata_span[va]
            if psz <= len(raw_code):
                code = raw_code[:psz]
                mask = raw_mask[:psz]
        sz = len(code)
        if sz == 0:
            continue

        st = tu_stats[tu]
        st["total"] += 1
        st["total_bytes"] += sz

        # 1. Exact size + reloc-masked match in ref (prefer unused region near same VA)
        best_exact = None
        for ridx, rva, rcode, rkind in ref_by_size.get(sz, ()):
            if ridx in matched_ref:
                continue
            if masked_diff(code, mask, rcode) == 0:
                dist = abs(rva - va)
                if best_exact is None or dist < best_exact[0]:
                    best_exact = (dist, ridx, rva)
        if best_exact is not None:
            matched_ref.add(best_exact[1])
            st["exact"] += 1
            st["exact_bytes"] += sz
            continue

        # Also check if already matched (ICF / tiny identical function)
        exact_any = False
        for ridx, rva, rcode, rkind in ref_by_size.get(sz, ()):
            if masked_diff(code, mask, rcode) == 0:
                exact_any = True
                break
        if exact_any:
            st["exact"] += 1
            st["exact_bytes"] += sz
            continue

        # Not exact: find closest candidate in ref within +/- 0x12000 of VA for diagnostics
        best_near = None
        for ridx, (rva, rsz, rcode, rkind) in enumerate(ref_regions):
            if abs(rva - va) > 0x12000:
                continue
            if abs(rsz - sz) > max(64, sz // 2):
                continue
            d = masked_diff(code, mask, rcode)
            if best_near is None or d < best_near[0]:
                best_near = (d, rva, rsz)
        st["mismatches"].append((sz, sym, hex(va), best_near))

    tot_f = sum(v["total"] for v in tu_stats.values())
    ex_f = sum(v["exact"] for v in tu_stats.values())
    tot_b = sum(v["total_bytes"] for v in tu_stats.values())
    ex_b = sum(v["exact_bytes"] for v in tu_stats.values())
    print(f"\n=== USER CODE SCORE (reloc-masked exact vs cod4rad64.exe) ===")
    print(f"  EXACT FUNCTIONS: {ex_f} / {tot_f} ({100.0 * ex_f / max(1, tot_f):.1f}%)")
    print(f"  EXACT BYTES    : {ex_b:,} / {tot_b:,} ({100.0 * ex_b / max(1, tot_b):.1f}%)")
    print(f"  OPEN FUNCTIONS : {tot_f - ex_f} ({tot_b - ex_b:,} B)")
    print(f"  CRT SYMBOLS    : {crt_total}")

    if args.tu:
        for tu, st in sorted(tu_stats.items()):
            if args.tu.lower() in tu.lower():
                print(f"\n--- TU: {tu} ({st['exact']}/{st['total']} exact, {st['exact_bytes']:,}/{st['total_bytes']:,} B) ---")
                for sz, sym, va, bn in sorted(st["mismatches"], reverse=True):
                    bn_s = f"near={hex(bn[1])} ref_sz={bn[2]} diff={bn[0]}" if bn else "no_near"
                    print(f"  {sz:5d} B  {va}  {bn_s:38s}  {sym}")
    else:
        rows = []
        for tu, st in tu_stats.items():
            open_b = st["total_bytes"] - st["exact_bytes"]
            open_f = st["total"] - st["exact"]
            rows.append((open_b, open_f, tu, st))
        rows.sort(reverse=True)
        print(f"\n=== TOP {args.top} OPEN TUs (by open bytes) ===")
        for open_b, open_f, tu, st in rows[:args.top]:
            if open_f == 0:
                continue
            print(f"  {tu:44s}  exact={st['exact']:3d}/{st['total']:3d}  open={open_f:3d} ({open_b:6,d} B)")
        closed = [tu for open_b, open_f, tu, st in rows if open_f == 0]
        print(f"\n100% EXACT TUs ALREADY ({len(closed)}): {', '.join(sorted(closed))}")


if __name__ == "__main__":
    main()
