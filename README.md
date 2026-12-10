# cod4rad64 - Call of Duty 4: Modern Warfare Light Compiler, 64-bit (byte-identical source)

Source reconstruction of `cod4rad64.exe` (the AMD64 build of the Call of Duty 4 PC Mod Tools light compiler, 2007). The
sources compile with Microsoft Visual C++ 2005 SP1 for AMD64 (`cl.exe 14.00.50727.762`, `link.exe 8.00.50727.762`) to the
exact bytes of the original executable, apart from the build stamps listed below.

No game assets, no original executable and no Microsoft toolchain binaries are distributed with this tree. The scripts treat
every PE image strictly as data and never execute a reference or produced binary.

This is the 64-bit sibling of the 32-bit `cod4rad` reconstruction. The two trees are reconstructed separately: besides the
AMD64 code paths they differ in statement spellings where only one form reproduces each executable (see "Differences from
the 32-bit tree").

## Status

- Whole program: size `1,024,512` bytes, SHA-256
  `a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9`.
- All 77 translation units compile with 0 compiler warnings; the plain link (`tools/build_lane.py`) writes no output at all.
- A plain `link.exe` run over the 77 objects gives an image of the same size with identical `.data`; 12,656 bytes
  differ from the original once the stamps are ignored (2 bytes in `.text`, 11,667 in `.rdata` where the unwind data
  lives, 1,005 in `.pdata`, plus an 8-byte alignment difference at the end of `.rdata`). All of them come from the order
  in which `/OPT:ICF` keeps equal entries, see "Exact relink". `tools/relink_exact.py` removes that difference; after it,
  only the stamps differ.
- `standards_lint.py` over `src/`: 0 findings for Q1..Q15 with the documented exceptions in `standards_exceptions.json`.

## Requirements

- Windows and Python 3 (standard library only).
- The VC8 SP1 AMD64 toolchain, unpacked into `toolchain/vc8_sp1_x64/` (`tools/setup_toolchain.py` extracts and authenticates
  it from the Visual Studio 2005 SP1 installer files). The files are pinned by SHA-256 in `notes/TOOLCHAIN_AUTH.json`; the
  ones that matter:
  - `bin/amd64/cl.exe` (`14.00.50727.762`): `ac358de7514db7e6400f03aac7a3f98ec011d3a16d55f06815c7bcf3c3e02128`
  - `bin/amd64/link.exe` (`8.00.50727.762`): `c58489778d77fd10a6cb06d978ad4d9a4f923dd8dda47614633284d4100f3ae9`
  - `lib/amd64/libcmt.lib`, `lib/amd64/oldnames.lib`, `lib/amd64/libcpmt.lib` (static CRT and C++ library).
- The Visual C++ 2005 `Vc7` folder (its `include` directory holds the CRT and STL headers) and the Platform SDK for Windows
  Server 2003 R2 (March 2006) (`Include`, `Lib/AMD64`: `winmm.lib`, `kernel32.lib`, `user32.lib`, `gdi32.lib`). These are
  external inputs and are not part of this tree.
- The original `cod4rad64.exe`, only for the final comparison. Not part of this tree.

Locations of the external inputs are defined in `tools/locations.py` and can be set with environment variables:

| Variable | Default | Content |
| --- | --- | --- |
| `COD4RAD64_VC_DIR` | `external/vc7` | Visual C++ 2005 `Vc7` folder |
| `COD4RAD64_PSDK_DIR` | `external/platformsdk` | Platform SDK folder |
| `COD4RAD64_REFERENCE` | `../reference/original/bin/cod4rad64.exe` | original executable (comparison) |
| `COD4RAD64_SP1_CAB` | `external/vs2005sp1/PCW_CAB_VS_10260` | SP1 compiler cabinet (`setup_toolchain.py` only) |
| `COD4RAD64_7Z` | `7z` on `PATH` | 7-Zip (`setup_toolchain.py` only) |

`toolchain/`, `external/` and `build/` are local, untracked folders (see `.gitignore`).
## Official build

From this folder:

```bat
python -I -B tools\relink_exact.py --build --cohort <name> --out <name>
```

This compiles all 77 translation units into `build/<name>/obj`, links them into `build/<name>/cod4rad64.exe` and writes the
stamped image `build/<name>/cod4rad64.stamped.exe`. It prints the section comparison and, on success,

```
SHA256 ours: a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9
SHA256 ref : a63b2c975aa32a1b8beb9f89a0362492a38d6879a52383adda4cc7f6b54e9ac9
IDENTICAL
```

`tools/build_lane.py --out <name>` runs only the compile and the plain link (`norm_diff` in its output is the number of
bytes that differ from the original after zeroing the stamps; it is 12,656 for a plain link, see above).

Compile flags (`notes/build_profile.json`, per translation unit): `/nologo /c /O2 /Ob2 /GF- /Gy- /MT /Zi /DWIN32 /DNDEBUG
/D_CONSOLE /GL-` plus `/TP /EHsc` (C++) or `/TC` (C) and `/GS-` where recorded. Link flags:

```
/NOLOGO /INCREMENTAL:NO /MACHINE:AMD64 /BASE:0x140000000 /DEBUG /OPT:REF /OPT:ICF /SUBSYSTEM:CONSOLE,5.02
/STACK:2097152,4096 /FILEALIGN:512 /MANIFEST:NO /LARGEADDRESSAWARE /FIXED
/PDBALTPATH:C:\trees\cod3\cod3src\cod2rad\x64\Release\cod2rad.pdb
@objects.rsp winmm.lib kernel32.lib user32.lib gdi32.lib
```

### Exact relink (what `tools/relink_exact.py` does, and why)

`/OPT:ICF` folds identical code and data and orders the folding candidates with the C runtime `qsort`, using a
comparison of six fields (rank flags, relocation count, size, content hash and checksum). The sort is not stable: when two
or more candidates compare equal in all six fields, which one ends up first depends on the order in which the candidates
arrive, and the survivor of the fold is the first one. In this program that concerns 22 groups of equal entries: 1 group
of two C runtime functions in `.text` (`_ld12tof`/`_ld12tod`) and 21 groups of unwind data in `.xdata` (user and C
runtime objects). The original executable contains one order for these groups; a link of the reconstructed objects
produces another one, which moves the folded entries and with them 12,656 bytes of `.xdata`, `.pdata` and `.rdata`.

The difference points at something in the original objects that is invisible in every byte of code and data (for
example the exact set of unreferenced COMDATs that take part in the sort). It has not been identified, so the original
order is reproduced explicitly. This is a known gap of the reconstruction, not a property of the original build.

`relink_exact.py` does not modify `link.exe` on disk. It starts the original linker under the Windows debugging API,
stops it just after the ICF sort returns, reads the sorted candidate table from the linker's memory, checks for each of the 22
recorded groups (`notes/X64_ICF_TIE_BREAK_TABLE.json`) that the six comparison fields really are equal, swaps the recorded
entry to the front of its equal run, and lets the link continue. Everything else is the linker's own output. The tool also
checks before linking that every object was produced from the current sources, headers and compiler (hash recorded per
object), and refuses stale objects.

So the identity claim is: the objects are produced by ordinary compilation; the linker is the original, unmodified
executable; the only intervention is choosing the order of 22 groups of entries that the linker itself considers equal.

### Build stamps

The stamped image restores only these fields from the original and checks the rest is identical:

- COFF header `TimeDateStamp`: `0x46AFCD11`
- Debug directory `TimeDateStamp`: `0x46AFCD11`
- CodeView `RSDS` GUID (raw bytes) `5f43f6c0361c1d44934cecf80e8695e5`, age `1` (20 bytes)
- PE `CheckSum`: `0`

The unstamped linker output differs from the original in exactly these 24 bytes.

## Source layout

```
src/
  cod2rad/       Light compiler core (radiosity, lighting, light grid, lightmap bleed, geometry and BSP tracing,
                 harmonics, model collision, map I/O, poly2d, polyfile, command line, threads, print, md4)
  cod2map/       Map-compiler AABB tree builder and raw material loader
  common/        BSP file I/O, mathlib, polylib, brush edges, target platform, shared headers
  libs/
    cmdlib/      Command-line, path and file helpers
    zlib/        Third-party zlib 1.1.4 with the minizip unzip layer
  src/           Engine subsystems linked into the tool:
    gfx_d3d/     Image decoding, wavelet decompression, light definitions, XSurface loading
    physics/     Physics preset loader and third-party ODE 0.50 (ode/)
    qcommon/     Collision box tracing, BSP format headers
    script/      Script string list and memory tree
    universal/   Math, packing, convex hull, linear mapping, files, memory, dvars, parser, shared utilities,
                 assertion handler
    win32/       Win32 file and directory helpers
    xanim/       DObj and XModel loading, collision and skeletal utilities
tools/           build_lane.py (compile + plain link), relink_exact.py (official build), setup_toolchain.py,
                 compare_funcs.py (per-function comparison against the original), disdiff.py, inventory_target.py
notes/           build_profile.json (flags and link order), X64_ICF_TIE_BREAK_TABLE.json, X64_REVISION_DELTAS.md,
                 TARGET_INVENTORY.json, TOOLCHAIN_AUTH.json
standards_exceptions.json   Documented lint exceptions with their reasons
```

## Third-party components

- zlib 1.1.4 and minizip (`src/libs/zlib`), upstream code; the only edit for the 64-bit build is that the 32-bit
  structure-size checks in `unzip_layout.h` are skipped under `_WIN64`.
- ODE 0.50 mass and matrix routines (`src/physics/ode`), upstream code.
- Code derived from the published Quake III Arena sources (parts of `cmdlib`, `polylib`, `bspfile`, `com_shared.cpp`,
  `BoxOnPlaneSide`) keeps the original headers.

External, not shipped: the VC8 SP1 AMD64 compiler, linker and static libraries, the VC++ 2005 headers, the Platform SDK
headers and import libraries (all pinned above).

## Differences from the 32-bit tree

- AMD64 has no inline `__asm`: the x87 rounding helpers (`common/q_round.h`), `ftol`, `CountLeadingZeros`, the sin/cos
  helpers, the stack-trace frame walk and `Com_Memcpy` have `_WIN64` code paths (see `notes/X64_REVISION_DELTAS.md`).
- Pointer-sized fields and `size_t` widen; the one-time pointer-vs-array guard in `ARRAY_COUNT` accounts for the 8-byte pointer.
- The remaining differences are statement-level spellings that the AMD64 code generator is sensitive to and the x87 one is
  not; they are listed per function in `notes/X64_REVISION_DELTAS.md`.

## Notes

- Dead-code reconstructions (unreferenced functions that the original executable still contains) are marked in the source with
  `/* Dead-code reconstruction ... */`.
- Original `__LINE__` values of assertions are kept with `#line` directives, not by padding.
- `standards_exceptions.json` documents each pragma, `volatile` field, `__asm` block and lint false positive (reviewed
  literals) with its reason.

## License

See `COPYING` and `THIRD_PARTY_NOTICES.md`.

## Credits

- Reconstruction by Jane.
- Published by Rose.
