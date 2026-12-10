"""Extract and authenticate the VC8 SP1 (14.00.50727.762) AMD64 toolchain into toolchain/vc8_sp1_x64/."""
import hashlib
import json
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from hidden import run

import locations
SEVENZ = locations.SEVENZ
SP1_CAB = locations.SP1_CAB
VC8_X86_DIR = locations.VC_DIR
PSDK_DIR = locations.PSDK_DIR
TC_DIR = ROOT / "toolchain" / "vc8_sp1_x64"

GUID = "_____X86.3643236F_FC70_11D3_A536_0090278A1BB8"
GUID_ENU = "_ENU_X86.3643236F_FC70_11D3_A536_0090278A1BB8"

# Exact SP1 CAB entries -> target path relative to TC_DIR
SP1_MAP = {
    # Native AMD64 compiler & linker (14.00.50727.762 / 8.00.50727.762)
    f"FL_cl_exe_105163{GUID}": "bin/amd64/cl.exe",
    f"FL_c1_dll_105136{GUID}": "bin/amd64/c1.dll",
    f"FL_c1xx_dll_105137{GUID}": "bin/amd64/c1xx.dll",
    f"FL_c2_dll_105138{GUID}": "bin/amd64/c2.dll",
    f"FL_link_exe_105145{GUID}": "bin/amd64/link.exe",
    f"FL_lib_exe_105144{GUID}": "bin/amd64/lib.exe",
    f"FL_dumpbin_exe_105142{GUID}": "bin/amd64/dumpbin.exe",
    f"FL_undname_exe_105159{GUID}": "bin/amd64/undname.exe",
    f"FL_ml64_exe_105147{GUID}": "bin/amd64/ml64.exe",
    f"FL_mspdb80_dll_107301{GUID}": "bin/amd64/mspdb80.dll",
    f"FL_mspdbcore_dll_107302{GUID}": "bin/amd64/mspdbcore.dll",
    f"FL_mspdbsrv_exe_105148{GUID}": "bin/amd64/mspdbsrv.exe",
    f"FL_msobj80_dll_110565{GUID}": "bin/amd64/msobj80.dll",
    f"FL_msdis150_dll_119468{GUID}": "bin/amd64/msdis150.dll",
    f"FL_msvcr80_dll_136415{GUID}": "bin/amd64/msvcr80.dll",
    f"FL_msvcp80_dll_136414{GUID}": "bin/amd64/msvcp80.dll",
    f"FL_clui_dll_105164{GUID_ENU}": "bin/amd64/1033/clui.dll",
    f"FL_linkui_dll_105146{GUID_ENU}": "bin/amd64/1033/linkui.dll",

    # Cross x86_amd64 compiler & linker (14.00.50727.762 / 8.00.50727.762)
    f"FL_cl_exe_74614{GUID}": "bin/x86_amd64/cl.exe",
    f"FL_c1_dll_74610{GUID}": "bin/x86_amd64/c1.dll",
    f"FL_c1xx_dll_74613{GUID}": "bin/x86_amd64/c1xx.dll",
    f"FL_c2_dll_74612{GUID}": "bin/x86_amd64/c2.dll",
    f"FL_link_exe_74622{GUID}": "bin/x86_amd64/link.exe",
    f"FL_lib_exe_74621{GUID}": "bin/x86_amd64/lib.exe",
    f"FL_dumpbin_exe_74618{GUID}": "bin/x86_amd64/dumpbin.exe",
    f"FL_ml64_exe_93735{GUID}": "bin/x86_amd64/ml64.exe",
    f"FL_mspdb80_dll_135518{GUID}": "bin/x86_amd64/mspdb80.dll",
    f"FL_mspdbcore_dll_135519{GUID}": "bin/x86_amd64/mspdbcore.dll",
    f"FL_mspdbsrv_exe_135545{GUID}": "bin/x86_amd64/mspdbsrv.exe",
    f"FL_msobj80_dll_132026{GUID}": "bin/x86_amd64/msobj80.dll",
    f"FL_msdis150_dll_138347{GUID}": "bin/x86_amd64/msdis150.dll",
    f"FL_msvcr80_dll_136328{GUID}": "bin/x86_amd64/msvcr80.dll",
    f"FL_msvcp80_dll_136327{GUID}": "bin/x86_amd64/msvcp80.dll",
    f"FL_clui_dll_95599{GUID_ENU}": "bin/x86_amd64/1033/clui.dll",
    f"FL_linkui_dll_103515{GUID_ENU}": "bin/x86_amd64/1033/linkui.dll",

    # AMD64 SP1 static CRT / C++ libraries
    f"FL_libcmt_lib_74650{GUID}": "lib/amd64/libcmt.lib",
    f"FL_libcmt_pdb_74651{GUID}": "lib/amd64/libcmt.pdb",
    f"FL_libcpmt_lib_74658{GUID}": "lib/amd64/libcpmt.lib",
    f"FL_libcpmt_pdb_74659{GUID}": "lib/amd64/libcpmt.pdb",
    f"FL_oldnames_lib_74667{GUID}": "lib/amd64/oldnames.lib",
}

CRT_MANIFEST_AMD64 = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
    <noInheritable/>
    <assemblyIdentity type="win32" name="Microsoft.VC80.CRT" version="8.0.50727.762" processorArchitecture="amd64" publicKeyToken="1fc8b3b9a1e18e3b"/>
    <file name="msvcr80.dll"/>
    <file name="msvcp80.dll"/>
</assembly>
"""

CRT_MANIFEST_X86 = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
    <noInheritable/>
    <assemblyIdentity type="win32" name="Microsoft.VC80.CRT" version="8.0.50727.762" processorArchitecture="x86" publicKeyToken="1fc8b3b9a1e18e3b"/>
    <file name="msvcr80.dll"/>
    <file name="msvcp80.dll"/>
</assembly>
"""


def sha256(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def pe_meta(p: Path) -> dict:
    d = p.read_bytes()
    info = {"size": len(d), "sha256": hashlib.sha256(d).hexdigest()}
    if len(d) > 0x40 and d[:2] == b"MZ":
        pe = struct.unpack_from("<I", d, 0x3c)[0]
        if pe + 24 <= len(d) and d[pe:pe + 4] == b"PE\0\0":
            mach, _, ts = struct.unpack_from("<HHI", d, pe + 4)
            info["machine"] = f"0x{mach:x}"
            info["timestamp"] = f"0x{ts:x}"
            idx = d.find("FileVersion\0".encode("utf-16le"))
            if idx != -1:
                fv = d[idx + 24:idx + 100].decode("utf-16le", errors="ignore").lstrip("\0").split("\0")[0]
                info["file_version"] = fv
    return info


def main():
    tmp = ROOT / "scratch" / "tc_extract_tmp"
    if tmp.exists():
        shutil.rmtree(tmp)
    tmp.mkdir(parents=True)

    names = list(SP1_MAP.keys())
    print(f"Extracting {len(names)} SP1 files from {SP1_CAB} ...")
    r = run([SEVENZ, "e", "-y", f"-o{tmp}", SP1_CAB] + names, text=True)
    if r.returncode != 0:
        print(r.stdout)
        print(r.stderr)
        sys.exit(r.returncode)

    auth = {
        "source_cab": SP1_CAB.name,
        "vc_include": "Vc7/include of Visual C++ 2005",
        "psdk_include": "Include of Platform SDK for Windows Server 2003 R2 (March 2006)",
        "psdk_lib_amd64": "Lib/AMD64 of the same Platform SDK",
        "files": {},
    }

    for cab_name, rel_dst in SP1_MAP.items():
        src = tmp / cab_name
        assert src.exists(), f"Missing extracted {cab_name}"
        dst = TC_DIR / rel_dst
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)
        auth["files"][rel_dst] = pe_meta(dst)

    # Write private SxS manifests so cl.exe/link.exe find msvcr80.dll/msvcp80.dll locally
    (TC_DIR / "bin/amd64/Microsoft.VC80.CRT.manifest").write_text(CRT_MANIFEST_AMD64, encoding="utf-8")
    (TC_DIR / "bin/x86_amd64/Microsoft.VC80.CRT.manifest").write_text(CRT_MANIFEST_X86, encoding="utf-8")

    # Clean tmp
    shutil.rmtree(tmp)

    (ROOT / "notes" / "TOOLCHAIN_AUTH.json").write_text(json.dumps(auth, indent=2) + "\n", encoding="utf-8")
    print("Toolchain installed to", TC_DIR)
    for k in ["bin/amd64/cl.exe", "bin/amd64/c2.dll", "bin/amd64/link.exe",
              "bin/x86_amd64/cl.exe", "bin/x86_amd64/c2.dll", "bin/x86_amd64/link.exe",
              "lib/amd64/libcmt.lib"]:
        m = auth["files"][k]
        print(f"  {k:28s} {m.get('machine','lib'):8s} {m.get('file_version',''):32s} size={m['size']:,}")


if __name__ == "__main__":
    main()
