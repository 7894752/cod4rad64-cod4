"""Complete .pdata + leaf + TU-anchor inventory of cod4rad64.exe (read-only static analysis)."""
import hashlib
import json
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "tools"))
import locations
REF_EXE = locations.REF_EXE
EXPECTED_SHA256 = "a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9"


def parse_pe(data: bytes) -> dict:
    pe = struct.unpack_from("<I", data, 0x3c)[0]
    mach, nsec, ts, _, _, optsz, chars = struct.unpack_from("<HHIIIHH", data, pe + 4)
    opt = pe + 24
    imgbase = struct.unpack_from("<Q", data, opt + 24)[0]
    entry_rva = struct.unpack_from("<I", data, opt + 16)[0]
    sh = opt + optsz
    secs = {}
    for i in range(nsec):
        o = sh + 40 * i
        name = data[o:o + 8].rstrip(b"\0").decode("latin1")
        vsz, va, rsz, ro, _, _, _, _, flg = struct.unpack_from("<IIIIIIHHI", data, o + 8)
        secs[name] = {"va": va, "vsz": vsz, "ro": ro, "rsz": rsz, "flags": flg}
    return {
        "machine": mach,
        "timestamp": ts,
        "image_base": imgbase,
        "entry_rva": entry_rva,
        "sections": secs,
    }


def rva_to_off(secs: dict, rva: int):
    for s in secs.values():
        if s["va"] <= rva < s["va"] + max(s["vsz"], s["rsz"]):
            return s["ro"] + (rva - s["va"])
    return None


def main():
    data = REF_EXE.read_bytes()
    sha = hashlib.sha256(data).hexdigest()
    assert sha == EXPECTED_SHA256, f"SHA mismatch: {sha}"
    pe = parse_pe(data)
    secs = pe["sections"]
    base = pe["image_base"]

    text = secs[".text"]
    rdata = secs[".rdata"]
    pdata = secs[".pdata"]
    text_bytes = data[text["ro"]:text["ro"] + text["vsz"]]

    # 1. Parse all .pdata RUNTIME_FUNCTION entries and their UNWIND_INFO
    entries = []
    chains = {}  # root_begin_rva -> list of chained entries
    n_pdata = pdata["vsz"] // 12
    for i in range(n_pdata):
        beg, end, uw = struct.unpack_from("<III", data, pdata["ro"] + i * 12)
        uw_off = rva_to_off(secs, uw)
        ver_flags = data[uw_off]
        ver = ver_flags & 7
        flags = ver_flags >> 3
        prolog_sz = data[uw_off + 1]
        cnt_codes = data[uw_off + 2]
        is_chained = bool(flags & 0x04)
        parent_beg = None
        if is_chained:
            # UNWIND_INFO header (4) + aligned unwind codes (2 * ((cnt_codes+1)&~1))
            aligned_codes = (cnt_codes + 1) & ~1
            chain_off = uw_off + 4 + aligned_codes * 2
            parent_beg, parent_end, parent_uw = struct.unpack_from("<III", data, chain_off)
        rec = {
            "index": i,
            "begin_rva": beg,
            "end_rva": end,
            "begin_va": f"0x{base + beg:x}",
            "end_va": f"0x{base + end:x}",
            "size": end - beg,
            "unwind_rva": uw,
            "unwind_flags": flags,
            "is_chained": is_chained,
            "parent_begin_rva": parent_beg,
        }
        entries.append(rec)
        if is_chained:
            chains.setdefault(parent_beg, []).append(rec)

    roots = [e for e in entries if not e["is_chained"]]
    chained_list = [e for e in entries if e["is_chained"]]

    # 2. Scan gaps between sorted .pdata intervals for leaf functions
    sorted_pd = sorted(entries, key=lambda e: e["begin_rva"])
    leaves = []
    cursor = text["va"]
    for e in sorted_pd:
        if e["begin_rva"] > cursor:
            gap_start = cursor
            gap_end = e["begin_rva"]
            # Trim leading 0xCC / 0x90 padding
            while gap_start < gap_end and text_bytes[gap_start - text["va"]] in (0xCC, 0x90):
                gap_start += 1
            # Trim trailing 0xCC / 0x90 padding
            while gap_end > gap_start and text_bytes[gap_end - 1 - text["va"]] in (0xCC, 0x90):
                gap_end -= 1
            if gap_end > gap_start:
                # Could contain multiple 16-byte-aligned leaf functions separated by 0xCC padding
                # Split on runs of 0xCC that end on a 16-byte boundary
                sub_start = gap_start
                p = gap_start
                while p < gap_end:
                    if text_bytes[p - text["va"]] == 0xCC:
                        q = p
                        while q < gap_end and text_bytes[q - text["va"]] == 0xCC:
                            q += 1
                        if q < gap_end and (q & 0xF) == 0:
                            leaves.append({
                                "begin_rva": sub_start,
                                "end_rva": p,
                                "begin_va": f"0x{base + sub_start:x}",
                                "end_va": f"0x{base + p:x}",
                                "size": p - sub_start,
                                "kind": "leaf_gap",
                            })
                            sub_start = q
                            p = q
                            continue
                    p += 1
                if sub_start < gap_end:
                    leaves.append({
                        "begin_rva": sub_start,
                        "end_rva": gap_end,
                        "begin_va": f"0x{base + sub_start:x}",
                        "end_va": f"0x{base + gap_end:x}",
                        "size": gap_end - sub_start,
                        "kind": "leaf_gap",
                    })
        if e["end_rva"] > cursor:
            cursor = e["end_rva"]

    # Check tail after last .pdata entry
    text_end_rva = text["va"] + text["vsz"]
    if cursor < text_end_rva:
        gap_start, gap_end = cursor, text_end_rva
        while gap_start < gap_end and text_bytes[gap_start - text["va"]] in (0xCC, 0x90):
            gap_start += 1
        while gap_end > gap_start and text_bytes[gap_end - 1 - text["va"]] in (0xCC, 0x90):
            gap_end -= 1
        if gap_end > gap_start:
            leaves.append({
                "begin_rva": gap_start,
                "end_rva": gap_end,
                "begin_va": f"0x{base + gap_start:x}",
                "end_va": f"0x{base + gap_end:x}",
                "size": gap_end - gap_start,
                "kind": "leaf_tail",
            })

    # 3. Find source filename strings in .rdata and scan RIP-relative LEA refs in .text
    rdata_bytes = data[rdata["ro"]:rdata["ro"] + rdata["vsz"]]
    src_strings = {}
    for m in re.finditer(rb"[\x20-\x7e]{4,200}\.(?:cpp|c|h)\x00", rdata_bytes):
        s = m.group(0)[:-1].decode("latin1")
        # keep plausible source paths
        if ("\\" in s or "/" in s) and not s.startswith("http"):
            rva = rdata["va"] + m.start()
            src_strings[rva] = s

    # Scan for 48 8d / 4c 8d (LEA r64, [rip+disp32]) referencing any src_strings RVA
    # ModRM byte has mod=00, rm=101 -> (modrm & 0xC7) == 0x05
    tu_refs = {}  # filename -> list of referencing func begin_va
    # Build quick lookup from text RVA -> owning pdata/leaf
    all_regions = [(e["begin_rva"], e["end_rva"], e["begin_rva"]) for e in entries] + \
                  [(l["begin_rva"], l["end_rva"], l["begin_rva"]) for l in leaves]
    all_regions.sort()

    def owner_of(rva):
        lo, hi = 0, len(all_regions) - 1
        while lo <= hi:
            mid = (lo + hi) // 2
            b, e, own = all_regions[mid]
            if b <= rva < e:
                return own
            elif rva < b:
                hi = mid - 1
            else:
                lo = mid + 1
        return None

    tva = text["va"]
    for i in range(len(text_bytes) - 7):
        b0 = text_bytes[i]
        if (b0 == 0x48 or b0 == 0x4C) and text_bytes[i + 1] == 0x8D and (text_bytes[i + 2] & 0xC7) == 0x05:
            disp = struct.unpack_from("<i", text_bytes, i + 3)[0]
            target_rva = tva + i + 7 + disp
            if target_rva in src_strings:
                fn = src_strings[target_rva]
                own = owner_of(tva + i)
                tu_refs.setdefault(fn, set()).add(own if own is not None else (tva + i))

    tu_order = []
    for fn, addrs in tu_refs.items():
        sorted_addrs = sorted(addrs)
        tu_order.append({
            "source_string": fn,
            "first_rva": sorted_addrs[0],
            "last_rva": sorted_addrs[-1],
            "first_va": f"0x{base + sorted_addrs[0]:x}",
            "last_va": f"0x{base + sorted_addrs[-1]:x}",
            "ref_count": len(sorted_addrs),
        })
    tu_order.sort(key=lambda x: x["first_rva"])

    inv = {
        "target": REF_EXE.name,
        "sha256": sha,
        "image_base": f"0x{base:x}",
        "entry_va": f"0x{base + pe['entry_rva']:x}",
        "text_size": text["vsz"],
        "pdata_total": len(entries),
        "pdata_roots": len(roots),
        "pdata_chained": len(chained_list),
        "leaf_gaps": len(leaves),
        "total_pdata_code_bytes": sum(e["size"] for e in entries),
        "total_leaf_code_bytes": sum(l["size"] for l in leaves),
        "tu_anchors": tu_order,
        "pdata_entries": entries,
        "leaves": leaves,
    }
    out_path = ROOT / "notes" / "TARGET_INVENTORY.json"
    out_path.write_text(json.dumps(inv, indent=2) + "\n", encoding="utf-8")

    print(f"Target: {REF_EXE.name} ({len(data):,} B, .text={text['vsz']:,} B)")
    print(f".pdata entries: {len(entries)} ({len(roots)} roots + {len(chained_list)} chained) = {inv['total_pdata_code_bytes']:,} B")
    print(f"Leaf gaps     : {len(leaves)} = {inv['total_leaf_code_bytes']:,} B")
    print(f"Entry point   : 0x{base + pe['entry_rva']:x}")
    print(f"TU source string anchors ({len(tu_order)}):")
    for t in tu_order:
        print(f"  {t['first_va']}..{t['last_va']} ({t['ref_count']:2d} refs)  {t['source_string']}")


if __name__ == "__main__":
    main()
