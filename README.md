# cod4rad64 — Call of Duty 4: Modern Warfare Light Compiler, 64-bit (Byte-Identical Source)

Compiles with Visual C++ 2005 SP1 (8.0) for AMD64 to the exact bytes of the original `cod4rad64.exe`, with the metadata stamp
described below.

A source reconstruction of `cod4rad64.exe`, the AMD64 build of the light compiler (radiosity, lighting, light grid, lightmap bleed,
geometry and BSP tracing, harmonics and model collision) that shipped with the Call of Duty 4: Modern Warfare mod tools (linked
2007-08-01). The source is written so that Microsoft Visual C++ 2005 SP1 for AMD64 reproduces the original machine code and layout.
The 32-bit `cod4rad.exe` is a separate reconstruction in its own repository; besides the AMD64 code paths the two trees differ in
statement spellings where only one form reproduces each executable.

This project is not affiliated with or endorsed by Activision, Infinity Ward, id Software, ZeniMax or Microsoft.
"Call of Duty" and "Quake" are trademarks of their respective owners and are used here only to describe what the code is.
No game data, no original binary and no Microsoft software is part of this repository.

## Status

- **77 of 77** translation units compile with 0 compiler warnings and link into the image.
- The official build writes a copy with the recorded link timestamp, debug timestamp, CodeView GUID and age and PE checksum restored.
  That copy is **byte-identical** to the original: 1,024,512 bytes, SHA-256
  `a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9`. The unstamped output differs from the original in exactly
  those 24 bytes.
- One known gap: `/OPT:ICF` orders its folding candidates with an unstable sort, and in 22 groups of entries that the linker
  considers equal (one pair of C runtime functions in `.text`, 21 groups of unwind data in `.xdata`) a link of these objects keeps a
  different member than the original link did. A plain link therefore differs in 12,656 bytes of `.rdata`, `.pdata` and `.text`.
  The official build reproduces the original choice, as described under Build.
- Byte identity proves the compiled image, not the source text: where several spellings compile to the same bytes, the choice among
  them is not evidence about the original.

Details: `notes/X64_REVISION_DELTAS.md` lists, per function, where this tree differs from the 32-bit one: AMD64 has no inline
`__asm`, so the x87 rounding helpers, `ftol`, `CountLeadingZeros`, the sin/cos helpers, the stack-trace frame walk and `Com_Memcpy`
have `_WIN64` code paths; pointer-sized fields and `size_t` widen; and some statements are spelled differently because the AMD64 code
generator is sensitive to them. Dead-code reconstructions (unreferenced functions that the original executable still contains) are
marked in the source. Original assertion line numbers are kept with `#line` directives, not by padding. `standards_exceptions.json`
gives the reason for each pragma, `volatile` field and `__asm` block.

## Requirements

- Windows and Python 3 (standard library only).
- The VC8 SP1 AMD64 toolchain, unpacked into `toolchain/vc8_sp1_x64/`; `tools/setup_toolchain.py` extracts and authenticates it from
  the Visual Studio 2005 SP1 installer files (`COD4RAD64_SP1_CAB`, default `external/vs2005sp1/PCW_CAB_VS_10260`, and 7-Zip,
  `COD4RAD64_7Z`). The files are pinned by SHA-256 in `notes/TOOLCHAIN_AUTH.json`, among them `bin/amd64/cl.exe` (14.00.50727.762)
  `ac358de7514db7e6400f03aac7a3f98ec011d3a16d55f06815c7bcf3c3e02128`, `bin/amd64/link.exe` (8.00.50727.762)
  `c58489778d77fd10a6cb06d978ad4d9a4f923dd8dda47614633284d4100f3ae9` and the static libraries `libcmt.lib`, `oldnames.lib` and
  `libcpmt.lib`.
- The Visual C++ 2005 `Vc7` folder for the CRT and STL headers (`COD4RAD64_VC_DIR`, default `external/vc7`) and the Platform SDK for
  Windows Server 2003 R2 (March 2006) with `Include` and `Lib/AMD64` (`COD4RAD64_PSDK_DIR`, default `external/platformsdk`).
- Your own copy of the original `cod4rad64.exe` for the final comparison (`COD4RAD64_REFERENCE`, default
  `../reference/original/bin/cod4rad64.exe`).

`toolchain/`, `external/` and `build/` are local, untracked folders (see `.gitignore`); `tools/locations.py` reads the variables.

## Build

```bat
python -I -B tools\relink_exact.py --build --cohort <name> --out <name>
```

This compiles the 77 translation units into `build/<name>/obj` with the flags recorded per unit in `notes/build_profile.json`
(`/nologo /c /O2 /Ob2 /GF- /Gy- /MT /Zi /DWIN32 /DNDEBUG /D_CONSOLE /GL-`, plus `/TP /EHsc` or `/TC`, and `/GS-` where recorded), links
`build/<name>/cod4rad64.exe` with

```
/NOLOGO /INCREMENTAL:NO /MACHINE:AMD64 /BASE:0x140000000 /DEBUG /OPT:REF /OPT:ICF /SUBSYSTEM:CONSOLE,5.02 /STACK:2097152,4096
/FILEALIGN:512 /MANIFEST:NO /LARGEADDRESSAWARE /FIXED /PDBALTPATH:C:\trees\cod3\cod3src\cod2rad\x64\Release\cod2rad.pdb
@objects.rsp winmm.lib kernel32.lib user32.lib gdi32.lib
```

and writes `build/<name>/cod4rad64.stamped.exe`, restoring only the COFF and debug directory `TimeDateStamp` (`0x46AFCD11`), the
CodeView `RSDS` GUID and age (`5f43f6c0361c1d44934cecf80e8695e5`, age `1`) and the PE `CheckSum` (`0`). On success it prints both
SHA-256 values and `IDENTICAL`. `tools/build_lane.py --out <name>` runs only the compile and a plain link.

`relink_exact.py` does not modify `link.exe`. It starts the original linker under the Windows debugging API, stops it just after the
ICF sort returns, checks for each of the 22 recorded groups (`notes/X64_ICF_TIE_BREAK_TABLE.json`) that the six comparison fields
(rank flags, relocation count, size, content hash, checksum) really are equal, moves the recorded entry to the front of its equal
run and lets the link continue. Before linking it checks that every object was produced from the current sources, headers and
compiler, and refuses stale objects. The difference points at something in the original objects that is invisible in every byte of
code and data (for example the exact set of unreferenced COMDATs that take part in the sort); it has not been identified, so the
original order is reproduced explicitly. The objects come from ordinary compilation, the linker is the unmodified original, and the
only intervention is the order of entries that the linker itself considers equal. The scripts never run the resulting program.

## Binaries

This repository contains no executables. The program it rebuilds is the original `cod4rad64.exe` from the Call of Duty 4 mod tools;
if you just need the tool, use the official mod tools.

## How the match is established

Each function is compiled with the original compiler and measured flags. Its instruction bytes, relocation targets and unwind data
must agree with the original. The complete linked image is then compared byte for byte, including headers, data, imports and
padding. `tools/compare_funcs.py`, `tools/disdiff.py` and `tools/inventory_target.py` (with `notes/TARGET_INVENTORY.json`) are the
per-function comparison tools used for that. Where several spellings give identical bytes, the choice among them is not evidence
about the original source.

## Repository layout

```
src/        the reconstruction (cod2rad/ the light compiler, cod2map/ AABB tree and raw material loader, common/ BSP file I/O,
            mathlib, polylib, libs/ cmdlib and zlib 1.1.4 with minizip, src/ engine code: gfx_d3d, physics with the ODE subset,
            qcommon, script, universal, win32, xanim)
tools/      relink_exact.py (official build), build_lane.py (compile and plain link), setup_toolchain.py, locations.py,
            compare_funcs.py, disdiff.py, inventory_target.py
notes/      build_profile.json (flags and link order), X64_ICF_TIE_BREAK_TABLE.json, X64_REVISION_DELTAS.md, TARGET_INVENTORY.json,
            TOOLCHAIN_AUTH.json
COPYING     GPLv3 with id Software's additional terms
THIRD_PARTY_NOTICES.md
standards_exceptions.json   source-style exceptions with their reasons
```

## License

GPL-3.0-or-later with the additional terms id Software applied to its Wolfenstein source releases: see [COPYING](COPYING). Files that
carry id Software's original Quake III Arena header keep it (GPL version 2 or, at your option, any later version), which is used
here under version 3. Third-party code (zlib and minizip, whose only change for the 64-bit build skips the 32-bit structure-size
checks in `unzip_layout.h` under `_WIN64`, and the Open Dynamics Engine mass and matrix routines) is under its own terms: see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Credits

- Reconstruction by Jane.
- Published by Rose.

Evidence and sources:

- id Software: Quake III Arena and the Return to Castle Wolfenstein and Wolfenstein: Enemy Territory source releases, the base of
  the engine family.
- Jean-loup Gailly and Mark Adler (zlib 1.1.4), Gilles Vollant (minizip), Russell L. Smith (Open Dynamics Engine).
- Function and variable names come from strings in the binary, the published sources above and the symbol tables, link maps and
  debug information of other builds of the same game family, wherever the compiled image agrees; the rest are descriptive.

## Ports

This repository is the byte-identical reference build and stays that way. Ports to modern compilers or to other platforms
are welcome as forks; the hope is that someone takes this on.
