"""Official build step of cod4rad64.exe: link the compiled objects with the unmodified VC8 SP1 link.exe.

/OPT:ICF orders its folding candidates with the CRT qsort using a comparison of six fields (discard flag, fCycle,
cReloc, cbRawData - cbPad, crc, dataChecksum) and returns 0 for equal candidates. qsort is not stable, so for a set
of candidates that are equal in all six fields, which one survives the fold depends on how the sort left them. A
plain link of the compiled objects orders 22 such sets differently from the original executable.

This tool leaves amd64/link.exe untouched on disk, launches it under DEBUG_ONLY_THIS_PROCESS | CREATE_NO_WINDOW,
stops once at the return of the qsort call in IMAGE::ICFAnalysis (RVA 0x6625c), reads the sorted candidate table from
the linker's memory, verifies for every entry of notes/X64_ICF_TIE_BREAK_TABLE.json (1 .text and 21 .xdata sets) that
the six comparison fields are equal, and moves that entry to the front of its equal run. Afterwards the build stamps
(COFF and debug directory timestamps, CodeView RSDS GUID and age, PE checksum 0) are written and the result is compared
with the original executable. No reference or output binary is ever executed.
"""
import argparse
import ctypes
from ctypes import wintypes as W
import datetime
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import build_lane as bl
from hidden import HIDDEN

ORIG_LINK_SHA256 = 'c58489778d77fd10a6cb06d978ad4d9a4f923dd8dda47614633284d4100f3ae9'
REF_EXE = bl.locations.REF_EXE
REF_SHA256 = 'a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9'

RVA_QSORT_RET = 0x6625c   # xor ebp, ebp (immediately after call MSVCR80!qsort in IMAGE::ICFAnalysis)
RVA_ICFGRP_BASE = 0xe15d0 # g_rgICFGrp.pBase()

CONTEXT_CONTROL = 0x00100001
CONTEXT_INTEGER = 0x00100002
CONTEXT_FULL = CONTEXT_CONTROL | CONTEXT_INTEGER


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [
        ('cb', W.DWORD), ('lpReserved', W.LPWSTR), ('lpDesktop', W.LPWSTR), ('lpTitle', W.LPWSTR),
        ('dwX', W.DWORD), ('dwY', W.DWORD), ('dwXSize', W.DWORD), ('dwYSize', W.DWORD),
        ('dwXCountChars', W.DWORD), ('dwYCountChars', W.DWORD), ('dwFillAttribute', W.DWORD),
        ('dwFlags', W.DWORD), ('wShowWindow', W.WORD), ('cbReserved2', W.WORD),
        ('lpReserved2', ctypes.c_void_p), ('hStdInput', W.HANDLE), ('hStdOutput', W.HANDLE),
        ('hStdError', W.HANDLE),
    ]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [
        ('hProcess', W.HANDLE), ('hThread', W.HANDLE),
        ('dwProcessId', W.DWORD), ('dwThreadId', W.DWORD),
    ]


class DEBUG_EVENT(ctypes.Structure):
    _fields_ = [
        ('dwDebugEventCode', W.DWORD),
        ('dwProcessId', W.DWORD),
        ('dwThreadId', W.DWORD),
        ('_pad', W.DWORD),
        ('u', ctypes.c_uint64 * 22),
    ]


def _setup_k32():
    k32 = ctypes.WinDLL('kernel32', use_last_error=True)
    k32.CloseHandle.argtypes = [W.HANDLE]
    k32.CloseHandle.restype = W.BOOL
    k32.ReadProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    k32.ReadProcessMemory.restype = W.BOOL
    k32.WriteProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    k32.WriteProcessMemory.restype = W.BOOL
    k32.FlushInstructionCache.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_size_t]
    k32.FlushInstructionCache.restype = W.BOOL
    k32.VirtualProtectEx.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_size_t, W.DWORD, ctypes.POINTER(W.DWORD)]
    k32.VirtualProtectEx.restype = W.BOOL
    k32.WaitForDebugEvent.argtypes = [ctypes.POINTER(DEBUG_EVENT), W.DWORD]
    k32.WaitForDebugEvent.restype = W.BOOL
    k32.ContinueDebugEvent.argtypes = [W.DWORD, W.DWORD, W.DWORD]
    k32.ContinueDebugEvent.restype = W.BOOL
    k32.OpenThread.argtypes = [W.DWORD, W.BOOL, W.DWORD]
    k32.OpenThread.restype = W.HANDLE
    k32.GetThreadContext.argtypes = [W.HANDLE, ctypes.c_void_p]
    k32.GetThreadContext.restype = W.BOOL
    k32.SetThreadContext.argtypes = [W.HANDLE, ctypes.c_void_p]
    k32.SetThreadContext.restype = W.BOOL
    return k32


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run_debugger_link(link_exe: Path, rsp_path: Path, cwd: Path, env: dict, want_by_sec: dict) -> tuple:
    """Run unmodified amd64/link.exe under DEBUG_ONLY_THIS_PROCESS applying checked pure-tie swaps."""
    k32 = _setup_k32()

    def rpm(hp, addr, sz):
        buf = ctypes.create_string_buffer(sz)
        got = ctypes.c_size_t(0)
        if not k32.ReadProcessMemory(hp, ctypes.c_void_p(addr), buf, sz, ctypes.byref(got)):
            raise OSError(ctypes.get_last_error(), f'ReadProcessMemory({addr:#x}, {sz})')
        return buf.raw[:got.value]

    def wpm(hp, addr, data):
        wrote = ctypes.c_size_t(0)
        if not k32.WriteProcessMemory(hp, ctypes.c_void_p(addr), data, len(data), ctypes.byref(wrote)):
            raise OSError(ctypes.get_last_error(), f'WriteProcessMemory({addr:#x}, {len(data)})')

    exe = str(link_exe)
    arg = '@' + str(rsp_path)
    cmd = f'"{exe}" "{arg}"' if ' ' in arg else f'"{exe}" {arg}'
    env_block = ''.join(f'{k}={v}\0' for k, v in env.items()) + '\0'
    env_buf = ctypes.create_unicode_buffer(env_block)
    si, pi = STARTUPINFOW(), PROCESS_INFORMATION()
    si.cb = ctypes.sizeof(STARTUPINFOW)

    DEBUG_ONLY_THIS_PROCESS = 0x2
    CREATE_UNICODE_ENVIRONMENT = 0x400
    flags = DEBUG_ONLY_THIS_PROCESS | HIDDEN | CREATE_UNICODE_ENVIRONMENT
    if not k32.CreateProcessW(exe, ctypes.create_unicode_buffer(cmd), None, None, False, flags,
                              env_buf, str(cwd), ctypes.byref(si), ctypes.byref(pi)):
        raise OSError(ctypes.get_last_error(), 'CreateProcessW failed')

    hp = pi.hProcess
    bp_armed = False
    orig_byte = None
    stepping = False
    swaps_applied = 0
    sec_hits = {}
    va_bp = 0
    va_icfgrp = 0

    ctx_raw = (ctypes.c_byte * 1264)()
    ctx_addr = (ctypes.addressof(ctx_raw) + 15) & ~15
    ctx_ptr = ctypes.c_void_p(ctx_addr)

    def ctx_read(off, fmt):
        return struct.unpack_from(fmt, ctypes.string_at(ctx_addr + off, struct.calcsize(fmt)))[0]

    def ctx_write(off, fmt, val):
        bs = struct.pack(fmt, val)
        ctypes.memmove(ctx_addr + off, bs, len(bs))

    def arm_bp():
        nonlocal orig_byte, bp_armed
        old_prot = W.DWORD(0)
        k32.VirtualProtectEx(hp, ctypes.c_void_p(va_bp), 1, 0x40, ctypes.byref(old_prot))
        if orig_byte is None:
            orig_byte = rpm(hp, va_bp, 1)
            assert orig_byte == b'\x33', f'Unexpected opcode at qsort return: {orig_byte.hex()}'
        wpm(hp, va_bp, b'\xcc')
        k32.FlushInstructionCache(hp, ctypes.c_void_p(va_bp), 1)
        bp_armed = True

    def disarm_bp():
        nonlocal bp_armed
        wpm(hp, va_bp, orig_byte)
        k32.FlushInstructionCache(hp, ctypes.c_void_p(va_bp), 1)
        bp_armed = False

    def handle_icf_qsort(rsi_val):
        nonlocal swaps_applied
        base_ptr = struct.unpack('<Q', rpm(hp, va_icfgrp, 8))[0]
        pgrp_icf = struct.unpack('<Q', rpm(hp, base_ptr + rsi_val, 8))[0]
        rgpcon_va, count = struct.unpack('<QI', rpm(hp, pgrp_icf + 8, 12))
        if count == 0:
            return
        ptrs = list(struct.unpack(f'<{count}Q', rpm(hp, rgpcon_va, count * 8)))
        pcon0 = ptrs[0]
        if pcon0 == 0:
            return
        pgrp0 = struct.unpack('<Q', rpm(hp, pcon0 + 0x18, 8))[0]
        sz_va = struct.unpack('<Q', rpm(hp, pgrp0, 8))[0]
        sec_name = rpm(hp, sz_va, 16).split(b'\x00', 1)[0].decode('latin1')
        want_pairs = want_by_sec.get(sec_name)
        if not want_pairs:
            return
        sec_hits[sec_name] = sec_hits.get(sec_name, 0) + 1

        mod_cache = {}
        def get_mod(pmod):
            if pmod not in mod_cache:
                mb = rpm(hp, pmod, 0x110)
                imod = struct.unpack_from('<I', mb, 0x50)[0]
                rgnode = struct.unpack_from('<Q', mb, 0xc0)[0]
                rgcon = struct.unpack_from('<Q', mb, 0xd0)[0]
                mflags = struct.unpack_from('<H', mb, 0xf0)[0]
                ccon = struct.unpack_from('<I', mb, 0x108)[0]
                mod_cache[pmod] = (imod, rgnode, rgcon, mflags, ccon)
            return mod_cache[pmod]

        info = []
        id_to_slot = {}
        for idx, pcon in enumerate(ptrs):
            cbuf = rpm(hp, pcon, 0x50)
            ch = struct.unpack_from('<I', cbuf, 0x04)[0]
            cbraw = struct.unpack_from('<I', cbuf, 0x08)[0]
            pmod = struct.unpack_from('<Q', cbuf, 0x10)[0]
            cbpad = struct.unpack_from('<I', cbuf, 0x28)[0]
            creloc = struct.unpack_from('<I', cbuf, 0x2c)[0]
            chk = struct.unpack_from('<I', cbuf, 0x34)[0]
            imod, rgnode, rgcon, mflags, ccon = get_mod(pmod)
            if rgcon <= pcon <= rgcon + ccon * 0x50:
                ci = (pcon - rgcon) // 0x50
                icon = ci + 1
                pnode = rgnode + ci * 0x20
            else:
                icon = -1
                pnode = pcon + 0x50
            nbuf = rpm(hp, pnode, 0x20)
            crc = struct.unpack_from('<I', nbuf, 0x0c)[0]
            fcyc = nbuf[0x19]
            is_disc = 0 if (ch & 0x2000) else 1
            nr = 0 if (mflags & 0x800) else creloc
            key6 = (is_disc, fcyc, nr, cbraw - cbpad, crc, chk)
            info.append((imod, icon, key6))
            id_to_slot[(imod, icon)] = idx

        changed = False
        for want_imod, want_icon in want_pairs:
            j = id_to_slot.get((want_imod, want_icon))
            assert j is not None, f'{sec_name}: target ({want_imod}, {want_icon}) not found in rgpcon'
            k_j = info[j][2]
            first = j
            while first > 0 and info[first - 1][2] == k_j:
                first -= 1
            if first != j:
                assert info[first][2] == info[j][2], f'{sec_name}: pure-tie invariant violated'
                ptrs[first], ptrs[j] = ptrs[j], ptrs[first]
                id_to_slot[(info[first][0], info[first][1])] = j
                id_to_slot[(info[j][0], info[j][1])] = first
                info[first], info[j] = info[j], info[first]
                swaps_applied += 1
                changed = True
        if changed:
            wpm(hp, rgpcon_va, struct.pack(f'<{count}Q', *ptrs))

    ev = DEBUG_EVENT()
    exit_code = -1
    DBG_CONTINUE = 0x00010002
    DBG_EXCEPTION_NOT_HANDLED = 0x80010001
    try:
        while k32.WaitForDebugEvent(ctypes.byref(ev), 60000):
            code = ev.dwDebugEventCode
            cont = DBG_CONTINUE
            if code == 3:  # CREATE_PROCESS_DEBUG_EVENT
                hFile, _, _, base_img = struct.unpack_from('<QQQQ', ev.u, 0)
                if hFile:
                    k32.CloseHandle(hFile)
                va_bp = base_img + RVA_QSORT_RET
                va_icfgrp = base_img + RVA_ICFGRP_BASE
                arm_bp()
            elif code == 6:  # LOAD_DLL_DEBUG_EVENT
                hFile = struct.unpack_from('<Q', ev.u, 0)[0]
                if hFile:
                    k32.CloseHandle(hFile)
            elif code == 5:  # EXIT_PROCESS_DEBUG_EVENT
                exit_code = struct.unpack_from('<I', ev.u, 0)[0]
                k32.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, cont)
                break
            elif code == 1:  # EXCEPTION_DEBUG_EVENT
                exc_code = struct.unpack_from('<I', ev.u, 0)[0]
                exc_addr = struct.unpack_from('<Q', ev.u, 16)[0]
                if exc_code == 0x80000003 and bp_armed and exc_addr == va_bp:
                    ht = k32.OpenThread(0x001A, False, ev.dwThreadId)
                    ctx_write(0x30, '<I', CONTEXT_FULL)
                    assert k32.GetThreadContext(ht, ctx_ptr)
                    rsi_val = ctx_read(0xa8, '<Q')
                    handle_icf_qsort(rsi_val)
                    disarm_bp()
                    ctx_write(0xf8, '<Q', va_bp)
                    efl = ctx_read(0x44, '<I')
                    ctx_write(0x44, '<I', efl | 0x100)
                    assert k32.SetThreadContext(ht, ctx_ptr)
                    k32.CloseHandle(ht)
                    stepping = True
                elif exc_code == 0x80000004 and stepping:
                    stepping = False
                    arm_bp()
                elif exc_code != 0x80000003:
                    cont = DBG_EXCEPTION_NOT_HANDLED
            k32.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, cont)
    finally:
        k32.CloseHandle(pi.hThread)
        k32.CloseHandle(pi.hProcess)
    return exit_code, sec_hits, swaps_applied


def _find_debug_dir_ts_offset(pe_bytes: bytes) -> int:
    pe = struct.unpack_from('<I', pe_bytes, 0x3c)[0]
    opt = pe + 24
    optsz = struct.unpack_from('<H', pe_bytes, pe + 20)[0]
    nsec = struct.unpack_from('<H', pe_bytes, pe + 6)[0]
    # PE32+ DataDirectory[6] = Debug Directory at opt + 112 + 6*8 = opt + 160
    dbg_rva, dbg_sz = struct.unpack_from('<II', pe_bytes, opt + 160)
    assert dbg_rva and dbg_sz >= 28, 'Missing PE Debug Directory'
    sh = opt + optsz
    for i in range(nsec):
        o = sh + 40 * i
        vs_, va_, rs_, ro_ = struct.unpack_from('<IIII', pe_bytes, o + 8)
        if va_ <= dbg_rva < va_ + max(vs_, rs_):
            return ro_ + (dbg_rva - va_) + 4  # TimeDateStamp is at +4 of IMAGE_DEBUG_DIRECTORY
    raise ValueError(f'Debug directory RVA {dbg_rva:#x} not mapped')


def apply_build_stamps(exe_path: Path, ref_bytes: bytes) -> tuple:
    """Apply documented build stamps (COFF & debug timestamps, RSDS GUID/age, PE checksum policy)."""
    d = bytearray(exe_path.read_bytes())
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    ref_pe = struct.unpack_from('<I', ref_bytes, 0x3c)[0]
    assert pe == ref_pe, 'PE header offset mismatch'

    # 1. COFF TimeDateStamp (pe + 8..pe + 12)
    d[pe + 8:pe + 12] = ref_bytes[pe + 8:pe + 12]

    # 2. Debug Directory TimeDateStamp
    dbg_ts = _find_debug_dir_ts_offset(ref_bytes)
    assert dbg_ts == _find_debug_dir_ts_offset(bytes(d)), 'Debug directory offset mismatch'
    d[dbg_ts:dbg_ts + 4] = ref_bytes[dbg_ts:dbg_ts + 4]

    # 3. CodeView RSDS GUID (16 B) + age (4 B)
    rsds = ref_bytes.find(b'RSDS')
    assert rsds >= 0 and d[rsds:rsds + 4] == b'RSDS', 'RSDS signature offset mismatch'
    d[rsds + 4:rsds + 24] = ref_bytes[rsds + 4:rsds + 24]

    # 4. PE CheckSum (only compute if reference has non-zero checksum; cod4rad64.exe REF has 0)
    ck = pe + 24 + 64
    ref_ck = struct.unpack_from('<I', ref_bytes, ck)[0]
    if ref_ck != 0:
        d[ck:ck + 4] = b'\0\0\0\0'
        s = 0
        for k in range(0, len(d) & ~1, 2):
            s += d[k] | (d[k + 1] << 8)
            s = (s & 0xffff) + (s >> 16)
        if len(d) & 1:
            s += d[-1]
            s = (s & 0xffff) + (s >> 16)
        s = (s & 0xffff) + (s >> 16)
        struct.pack_into('<I', d, ck, (s + len(d)) & 0xffffffff)
    else:
        d[ck:ck + 4] = b'\0\0\0\0'

    out_path = exe_path.with_name(exe_path.stem + '.stamped.exe')
    out_path.write_bytes(bytes(d))
    diffs = sum(1 for a, b in zip(d, ref_bytes) if a != b) + abs(len(d) - len(ref_bytes))
    return out_path, diffs, hashlib.sha256(d).hexdigest()


def section_diff_summary(exe_bytes: bytes, ref_bytes: bytes) -> dict:
    def parse_secs(b):
        pe = struct.unpack_from('<I', b, 0x3c)[0]
        nsec = struct.unpack_from('<H', b, pe + 6)[0]
        optsz = struct.unpack_from('<H', b, pe + 20)[0]
        sh = pe + 24 + optsz
        out = []
        for i in range(nsec):
            o = sh + 40 * i
            nm = b[o:o + 8].rstrip(b'\x00').decode('latin1')
            vs_, va_, rs_, ro_ = struct.unpack_from('<IIII', b, o + 8)
            out.append((nm, vs_, va_, rs_, ro_))
        return out

    res = {}
    for (rn, rv, _, rr, rro), (en, ev, _, er, ero) in zip(parse_secs(ref_bytes), parse_secs(exe_bytes)):
        n = min(rr, er)
        diff = sum(1 for a, b in zip(ref_bytes[rro:rro + n], exe_bytes[ero:ero + n]) if a != b) + abs(rr - er)
        res[rn] = {'vsize_delta': ev - rv, 'diff_bytes': diff}
    return res


def main() -> int:
    parser = argparse.ArgumentParser(description='Exact-order relink of CoD4 cod4rad64.exe (VC8 SP1 amd64/link.exe)')
    parser.add_argument('--cohort', default='port01', help='Compiled build cohort folder under build/')
    parser.add_argument('--build', action='store_true', help='Run fresh 77-TU tools/build_lane.py --force into --cohort first')
    parser.add_argument('--out', default='relink_exact', help='Output folder under build/')
    parser.add_argument('--table', type=Path, default=ROOT / 'notes/X64_ICF_TIE_BREAK_TABLE.json')
    args = parser.parse_args()

    if args.build:
        br = subprocess.run(
            [sys.executable, '-I', '-B', str(ROOT / 'tools/build_lane.py'), '--out', args.cohort, '--force'],
            cwd=ROOT, creationflags=HIDDEN,
        )
        if br.returncode != 0:
            return br.returncode

    profile = json.loads((ROOT / 'notes/build_profile.json').read_text(encoding='utf-8'))
    table = json.loads(args.table.read_text(encoding='utf-8'))

    link_exe = bl.TC / 'bin/amd64/link.exe'
    assert sha256(link_exe) == ORIG_LINK_SHA256, f'amd64/link.exe SHA256 mismatch: {sha256(link_exe)}'

    cohort_dir = ROOT / 'build' / args.cohort
    obj_rsp = cohort_dir / 'link/objects.rsp'
    assert obj_rsp.exists(), f'Missing {obj_rsp} (compile cohort first or pass --build)'
    objects = [ln.strip() for ln in obj_rsp.read_text(encoding='utf-8').splitlines() if ln.strip()]
    assert len(objects) == len(profile['sources']) == 77, f'Expected 77 objects, got {len(objects)}'

    # Verify header-closed cohort: every .obj matches current src/, headers_hash, flags, and cl.exe
    hdr_hash = bl.compute_headers_hash()
    cl_sha = sha256(bl.TC / 'bin/amd64/cl.exe')
    for item, obj_str in zip(profile['sources'], objects):
        tu = item['tu']
        obj_p = Path(obj_str.strip('"'))
        meta_p = obj_p.parent / 'meta.json'
        assert meta_p.exists() and obj_p.exists(), f'Missing meta/obj for {tu}'
        meta = json.loads(meta_p.read_text(encoding='utf-8'))
        cur_src_sha = sha256(bl.SRC / tu)
        expected_key = hashlib.sha256(json.dumps({
            'tu': tu, 'src': cur_src_sha, 'hdr': hdr_hash, 'flags': item['flags'], 'cl': cl_sha,
        }, sort_keys=True).encode()).hexdigest()
        assert meta.get('rc') == 0 and meta.get('key') == expected_key, f'Stale/non-header-closed object for {tu}; pass --build'
        assert sha256(obj_p) == meta.get('obj_sha'), f'Object hash mismatch for {tu}'

    out = ROOT / 'build' / args.out
    assert out.resolve().is_relative_to((ROOT / 'build').resolve())
    out.mkdir(parents=True, exist_ok=True)

    exe = out / 'cod4rad64.exe'
    pdb = out / 'cod4rad64.pdb'
    mp = out / 'cod4rad64.map'
    rsp_lines = (
        list(profile['link_flags'])
        + [f'/OUT:"{exe}"', f'/PDB:"{pdb}"', f'/MAP:"{mp}"']
        + objects
        + list(profile['libraries'])
    )
    rsp_path = out / 'link.rsp'
    rsp_path.write_text('\n'.join(rsp_lines) + '\n', encoding='utf-8')

    want_by_sec = {
        '.text': [(int(e['imod']), int(e['icon'])) for e in table.get('text', [])],
        '.xdata': [(int(e['imod']), int(e['icon'])) for e in table.get('xdata', [])],
    }
    env = bl.make_env('amd64', out)
    rc, sec_hits, swaps_applied = run_debugger_link(link_exe, rsp_path, out, env, want_by_sec)
    assert rc == 0, f'link.exe exited with rc={rc}'

    ref_bytes = REF_EXE.read_bytes()
    assert hashlib.sha256(ref_bytes).hexdigest() == REF_SHA256
    raw_bytes = exe.read_bytes()
    raw_diffs = sum(1 for a, b in zip(raw_bytes, ref_bytes) if a != b) + abs(len(raw_bytes) - len(ref_bytes))
    stamped_exe, diffs, got_sha = apply_build_stamps(exe, ref_bytes)
    secs = section_diff_summary(stamped_exe.read_bytes(), ref_bytes)

    receipt = {
        'time': datetime.datetime.now().astimezone().isoformat(),
        'cohort': args.cohort,
        'header_closed_cohort': True,
        'headers_sha256': hdr_hash,
        'cl_sha256': cl_sha,
        'original_linker': str(link_exe),
        'original_linker_sha256': ORIG_LINK_SHA256,
        'linker_modified_on_disk': False,
        'tie_break_table': str(args.table.relative_to(ROOT)),
        'tie_break_table_sha256': sha256(args.table),
        'section_hits': sec_hits,
        'pure_tie_swaps_applied': swaps_applied,
        'executable': str(exe),
        'stamped_executable': str(stamped_exe),
        'size': stamped_exe.stat().st_size,
        'reference_size': len(ref_bytes),
        'raw_differing_bytes': raw_diffs,
        'stamped_differing_bytes': diffs,
        'sections_stamped': secs,
        'sha256': got_sha,
        'reference_sha256': REF_SHA256,
        'identical': got_sha == REF_SHA256 and diffs == 0,
        'output_executed': False,
    }
    (out / 'RELINK_RECEIPT.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    print(f'SIZE: {receipt["size"]} / {receipt["reference_size"]}')
    print(f'RAW DIFF BYTES    : {raw_diffs}')
    print(f'STAMPED DIFF BYTES: {diffs}')
    for sn, si in secs.items():
        print(f'  {sn:8s}: vsize_delta={si["vsize_delta"]:+d} diff_bytes={si["diff_bytes"]}')
    print(f'PURE-TIE SWAPS    : {swaps_applied} (hits={sec_hits})')
    print(f'SHA256 ours: {got_sha}')
    print(f'SHA256 ref : {REF_SHA256}')
    print('IDENTICAL' if receipt['identical'] else f'DIFFERENT ({diffs} B)')
    return 0 if receipt['identical'] else 1


if __name__ == '__main__':
    sys.exit(main())
