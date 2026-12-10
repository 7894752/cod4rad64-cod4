# cod4rad64 (AMD64): differences from the 32-bit source tree

`cod4rad64.exe` and `cod4rad.exe` come from the same tool sources. The tree in `src/` is derived from the 32-bit tree and
differs from it in the places listed here. Every difference is either an AMD64 platform difference (section 1) or a
statement-level spelling that the AMD64 code generator needs and the 32-bit one does not (section 2, still open for
review: for each of them a single spelling shared by both builds has not been found).

## 1. Platform differences

1. No inline `__asm` on AMD64. Under `_WIN64`:
   - `common/q_round.h`: `FloorToInt`, `FastRound`, `CeilToInt` use `floor`/`ceil` instead of the biased x87 `fld/fadd/fistp`.
   - `src/universal/com_math.h`: `ftol` uses a C conversion; `CountLeadingZeros` is a shift-and-test sequence instead of `bsr`.
   - `src/universal/com_math.cpp`, `com_math_trig.h`: `FastSinCos`/`FastSinCosDouble` call `sinf`/`cosf` and `sin`/`cos`; the
     naked x86 `BoxOnPlaneSide` is compiled only for 32-bit.
   - `src/universal/assertive.cpp`: the stack trace walk (`__asm mov frame, ebp`, symbol-map lookup) is compiled only for 32-bit.
   - `src/universal/com_shared.cpp`: `Com_Memcpy`/`Com_Memset` call `memcpy`/`memset`; the x86 copy loops are 32-bit only.
2. `ARRAY_COUNT` (`src/universal/assertive.h`) guards against pointer arguments by comparing with the pointer size (8 here, 4 for
   32-bit).
3. Pointer-sized and `size_t` quantities widen: structure layouts with pointers (`XSurface`, `XModel`, `DObj_s`, `dvar_s`,
   `searchpath_t`, ...) carry 8-byte pointers; `strlen` results and file I/O counts are `size_t` where the original stores
   them; the 32-bit structure-size checks of `libs/zlib/unzip_layout.h` are 32-bit only.
4. Thread count: `MAX_QUANTUM_THREADS` is 8 on AMD64 and 4 on 32-bit (`cod2rad/threads.h`).
5. Floating-point: the AMD64 build computes in SSE; float constants such as `1.0/32.0` and some `float`/`double` expression
   types differ from the 32-bit spelling where the x87 build could not tell them apart.
6. CRT: static `amd64/libcmt.lib`, `oldnames.lib`, `libcpmt.lib` of the VC8 SP1 toolchain; `.pdata`/`.xdata` unwind tables exist
   only on AMD64.

## 2. Statement-level differences from the 32-bit sources (open)

About 60 source files still differ from the 32-bit tree after every difference that could be taken over without changing
the compiled objects had been taken over (those were taken over). The remaining differences are in expression and statement
spelling: hoisted or inlined temporaries, argument order of static helpers (for example `BlockAlloc_Free`, `SmallHunk_Alloc`,
`AddLightInfluence`), operand order of commutative expressions, `for ( ;; )` versus `while` loops, one-use locals. They are
listed here because they are not platform differences; each one is a candidate for a single natural spelling that compiles to
the same code in both builds. Known cases:

- `cod2rad/poly2d.cpp`, `AreaX2AndCentroidFor2dPoly`: the first operand of every product is cast to `double` (this is needed:
  it is what makes the arithmetic double precision on SSE, and it is a plausible original spelling). In addition the function
  uses two prologue temporaries, two loop temporaries and redundant parentheses in the `moment[0]` product. With only the casts
  the function differs from the original in 25 bytes of code (one multiply operand order); only the full set of the four extra
  spellings gives identical code, individually none of them does. This combination looks like a compiler-internal ordering
  effect (the optimizer's tie-breaking between equal-weight expression trees depends on temporary numbering), not like source
  text. A natural form has not been found.
- Unreferenced `int marker_<file>` globals (17 files): Infinity Ward's per-file marker variables. The 2007 Xbox 360
  linker maps list them under these names (for example `marker_dvar`, `marker_com_files`); the cod4rad.exe tree has the
  same set. Nothing references them, but they occupy their slots in `.data`.

## 3. Linker (VC8 SP1 `amd64/link.exe` 8.00.50727.762)

`/OPT:ICF` sorts its folding candidates with the CRT `qsort` using a comparison of six fields and returns 0 for equal
candidates; `qsort` is unstable, so the surviving member of a set of equal candidates depends on how the sort left them.
In this program 22 sets are affected (1 in `.text`: `_ld12tof`/`_ld12tod` of `intrncvt.obj`, 21 in `.xdata`). A plain link
orders them differently from the original executable, which moves 12,656 bytes of `.xdata`, `.pdata` and `.rdata`.
`tools/relink_exact.py` runs the unmodified linker under the debugging API, stops it after the sort, verifies that the six
comparison fields of each recorded entry are equal and swaps the entries into the recorded order
(`X64_ICF_TIE_BREAK_TABLE.json`), then restores the build stamps. The cause of the difference in the original link (something
about the original inputs that this reconstruction does not reproduce) is not known.
