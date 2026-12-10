# Third-party notices

The reconstruction as a whole is distributed under `COPYING` (GPL-3.0-or-later with id Software's additional terms).
The components below are included under their own terms.

## id Software (Quake III Arena, Return to Castle Wolfenstein, Wolfenstein: Enemy Territory)

The shared engine and tool files that descend from code published by id Software (for example `src/common/bspfile`, `cmdlib`,
`polylib`, `mathlib`, `src/src/universal/com_files`, `com_math`, `com_memory`, `com_shared`, `q_parse`, `q_shared`,
`src/libs/cmdlib` and their headers) keep their original headers ("Copyright (C) 1999-2005 Id Software, Inc.", GNU GPL
version 2 or, at your option, any later version) and are used here under version 3. The id headers must not be removed. The
engine family includes the Return to Castle Wolfenstein / Enemy Territory versions; for that reason the additional terms that
id Software applied to those releases are part of `COPYING`. These reconstructed and adapted files are not an original id
Software or Infinity Ward source release.

## zlib 1.1.4 (`src/libs/zlib`)

Copyright (C) 1995-2002 Jean-loup Gailly and Mark Adler. The zlib licence (verbatim from `zlib.h`):

> This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held
> liable for any damages arising from the use of this software.
>
> Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter
> it and redistribute it freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software.
>    If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not
>    required.
> 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
> 3. This notice may not be removed or altered from any source distribution.

This copy is altered from zlib 1.1.4, as the original program's build was:

- `deflate.c` checks its hash table size with an assertion and slides the hash tables in a rewritten loop; the 16-bit
  special cases in `fill_window` are removed;
- `infblock.c` defines the full `inflate_codes_state` structure (as `infcodes.c` does) instead of the one-member placeholder;
- `inftrees.c` clears `r.base` before use;
- `infutil.c` (`inflate_flush`) copies output only when the output pointer is non-null;
- `zutil.c` routes allocation through the engine allocator (marked "CoD adaptation" in the file);
- `zlib.h` has no `reserved` field in `z_stream`;
- `crc32.c` is compiled without its CRC-32 code (marked in the file).

All other zlib files are unchanged 1.1.4 sources. Original per-file copyright and licence notices are retained.

## minizip / unzip 0.15 (`src/libs/zlib/unzip.c`, `unzip_layout.h`)

"unzip 0.15 Copyright 1998 Gilles Vollant". The code was published by id Software inside the Quake III Arena GPL release,
together with the notice string kept in the source. This version retains both the original minizip notice (which gives the
zlib conditions of use and distribution) and the Quake-family GPL header.

## Open Dynamics Engine 0.5 (`src/src/physics/ode`)

Copyright (C) 2001,2002 Russell L. Smith. The ODE files are offered under either the GNU LGPL 2.1 or later or the BSD-style
licence; they are used here under the BSD-style licence, whose text is in `src/src/physics/ode/LICENSE-BSD.TXT`. The file
headers are kept unchanged.

## Not included

No Microsoft software (compiler, linker, libraries, Platform SDK headers and import libraries) and no part of the original
`cod4rad64.exe` is distributed here. The Microsoft toolchain and SDK files must be supplied separately under their own
licences.
