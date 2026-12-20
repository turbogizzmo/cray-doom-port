# Cray Doom Port

Does Doom run on a Cray? **Yes.** id Software's Doom runs on a simulated Cray SV1 under UNICOS 10.
It was compiled on the simulated Cray itself by Cray Standard C.

![Demo 1 on the simulated SV1](frames/demo1-cray-sv1.gif)

- **The program:** id's 1997 Linux source release (linuxdoom-1.10), playing demo 1 of the
  shareware episode.
- **Correct:** over all 5,026 game tics of the demo, the Cray's per-tic trace is identical to that
  of an ordinary PC build. The frames drawn on the Cray are identical too (below).
- **Also here:**
  - work towards an X-MP under COS 1.17 and a bare CRAY-1, with a C cross-compiler;
  - an experimental route to the CRAY-2, a machine for which no compiler, operating system or
    program survives.

This is a hobby project. It is not affiliated with or endorsed by Hewlett Packard Enterprise (which
owns the Cray name), id Software or ZeniMax. No Cray software, documentation or binaries are included.

## Why

"But can it run Doom?" is one of the internet's longest-running jokes. Since id released the
source in 1997, people have got Doom running on whatever seems least likely to run it:
calculators, printers, ATMs, oscilloscopes, even a pregnancy test's display. Nobody does it
because it is a good way to play Doom. The fun is the challenge of getting a 1993 PC game to
work on hardware that was never meant for it.

A Cray supercomputer is a good challenge for the opposite reason to most of them. It is not too
small; it is too strange:
- **No graphics.** A Cray had no screen or keyboard of its own. People used it through a
  front-end computer and got their results back as files and printouts. Here Doom draws into
  memory and writes its frames out as image files, or as text for the console.
- **No 8-bit bytes in hardware.** Memory is addressed in 64-bit words. A C `char *` is a word
  address with the byte number in its top 3 bits, so byte-handling code has to be read carefully.
- **Everything is 64 bits.** `short`, `int` and `long` are all 64 bits, and the machine is
  big-endian. Doom reads 16- and 32-bit little-endian structures straight from its WAD file and
  relies on 32-bit numbers wrapping around.
- **Right shifts fill with zeros,** even for negative numbers, and Doom's fixed-point maths
  shifts negative numbers everywhere. About 250 shifts had to change.
- **Slow, by today's standards.** A machine that cost millions of dollars now runs in a
  simulator on a laptop, at about 2 frames a second.

Almost no Cray hardware still runs, so this port runs on simulators, under the operating
systems and compilers Cray shipped. The aim was not just to get it running but to prove it
right: the game must play out exactly as it does on a PC, tic for tic.

## Contents

| Path | What it is |
|---|---|
| `src/` | The ported source: `linuxdoom-1.10` with the changes described below, plus `crayport.h`. Every change has a `CRAY` comment. GPL v2. |
| `patches/cray-port.diff` | Every change, as `diff -ruN` against id's `linuxdoom-1.10` |
| `patches/ack/` | Two patches to Kevin Jordan's ACK (github.com/kej715/ack) that the X-MP build needs: exact 64-bit integer divide and remainder, and COS terminal I/O |
| `cray/` | Scripts that run on the simulated SV1 under UNICOS. `build.sh` compiles and links; `run-demo.sh` plays the whole demo; `probe.c` measures the C types. |
| `cos/` | The X-MP/COS build. `rtc.s` reads the clock and `coslib.c` holds two stubs. `make-disk.sh` makes the front-end disk; `run-cos.sh` deadstarts COS, logs in and runs Doom. |
| `cray1/` | A bare-metal start for ACK-compiled C on a CRAY-1, with no operating system, and `c1test.c`, which tests the arithmetic Doom depends on |
| `cray2/` | Experimental: runs ACK-compiled C on a CRAY-2 emulator by translating X-MP code (see *The CRAY-2*) |
| `tools/` | Host tools: the source rewriters `sra.py` and `angwrap.py` (run once), `host.sh` and `crayemu.h` for test builds on a PC or Mac, `ack-build.sh` for the COS cross-build, frame converters |
| `frames/` | Frames drawn on the simulated SV1, and an animation of them |

## What you need

None of these are included:
- **id's original source,** for the diff: `git clone https://github.com/id-Software/DOOM vendor/id-DOOM`
  (this port started from commit `a77dfb96`).
- **The shareware WAD:** `doom1.wad` from id's freely distributed Doom 1.9 shareware package
  (`idstuff/doom/doom19s.zip` in the idgames archive). It is 4,196,020 bytes, SHA-1
  `5b2e249b9c5133ec987b3ea77596381dc0d6bc1d`. The scripts expect it at `vendor/shareware/doom1.wad`.
- **For the Cray runs:** Andras Tantos's Cray simulator (https://github.com/andrastantos/cray-sim).
  - The SV1 run also needs a UNICOS system with Cray Standard C for that simulator. Neither is
    provided here.
  - The X-MP run uses the COS 1.17 system that comes with the simulator, and ACK built for its
    `cos` target, with `patches/ack` applied.

## How Doom was made to work on a Cray

### Why it does not just compile

Doom was written for 32-bit little-endian PCs. A Cray is a word machine:

| | PC (what Doom assumes) | Cray C on UNICOS (measured with `cray/probe.c`) |
|---|---|---|
| `char` | 8 bits, signed | 8 bits, **unsigned** |
| `short` | 16 bits | **64 bits** |
| `int`, `long`, pointers | 32 bits | **64 bits** (`int` arithmetic is 46 bits unless the code is compiled with `-h nofastmd`) |
| byte order | little-endian | big-endian |
| `x >> n` with `x < 0` | fills with the sign bit | **fills with zeros**; the Cray C reference manual (SR-2179) says "vacated bits are filled with 0s on UNICOS systems". A shift of 64 or more gives 0. |
| `struct { byte a, b; }` | 2 bytes | 8 bytes (one word) |
| `char *` | an address | a word address with the byte number in the top 3 bits; casting it to a pointer to a struct drops the byte number |

This breaks Doom in four ways:

1. Every structure Doom reads straight out of the WAD file (headers, map lumps, pictures and
   textures) has the wrong size and byte order.
2. Every right shift of a negative number gives the wrong answer, and Doom's fixed-point
   arithmetic shifts negative numbers everywhere.
3. Doom relies on 32-bit overflow in places. Angles, for example, are 32-bit unsigned numbers
   that wrap round.
4. Code that walks through bytes with `short *` pointers breaks.

### What was changed

All the changes are in `src/` and have a `CRAY:` comment. `patches/cray-port.diff` has them
line by line.

1. **`crayport.h`** is new and is included from `doomtype.h`. It defines:
   - `SRA(x,n)`: an arithmetic right shift that works on both kinds of shifter. On a Cray it is
     `x < 0 ? ~(~x >> n) : x >> n`; elsewhere it is a plain `>>`.
   - `RD16S`, `RD16U`, `RD32S` and `RD32U`: read little-endian numbers one byte at a time.
   - `WRAP32(x)`: the value a 32-bit int would have held.
   - Accessors for pictures and columns: `PATCH_WIDTH`, `PATCH_COLOFS`, `COL_TOPDELTA` and others.
2. **Every `>>`** (about 250 of them) now goes through `SRA()`, or through `FINEANGLE()` for
   angles. `tools/sra.py` did the rewriting, following C precedence, and the results were then
   read by hand.
3. **Angles:** `angle_t` is `unsigned int`. `ANGMASK()` keeps an angle to 32 bits, and
   `FINEANGLE()` masks it before shifting. Every place that makes an angle by adding or
   subtracting now wraps it. `tools/angwrap.py` made most of these changes. The rest were made
   by hand in `p_enemy.c`, `p_pspr.c`, `p_user.c`, `r_main.c`, `r_bsp.c`, `r_segs.c`,
   `r_things.c` and `r_plane.c`. Bare `unsigned` became `unsigned int`, so that the host test
   (below) checks it.
4. **WAD reading** (`w_wad.c`, `p_setup.c` and `r_data.c`): the WAD header and directory, every
   map lump and every texture definition are read one byte at a time, at their offsets in the
   file, not through structs. The map lumps are vertexes, segs, subsectors, sectors, nodes,
   things, linedefs, sidedefs and the blockmap.
   Pictures (`patch_t`) and columns are byte arrays read through the accessors. This applies in
   `am_map`, `f_finale`, `hu_lib`, `hu_stuff`, `m_menu`, `m_misc`, `r_data`, `r_things`,
   `st_lib`, `v_video` and `wi_stuff`.
5. **Fixed point** (`m_fixed.c`): `FixedMul` is a 64-bit multiply followed by `SRA`, wrapped to
   32 bits. `FixedDiv` divides 64-bit integers instead of going through `double`.
6. **32-bit overflow that Doom depended on:**
   - `P_RadiusAttack` (`p_map.c`) shifts a number that is already fixed point, which overflows
     32 bits. On a PC the explosion's box came out right by accident. With 64-bit ints the box
     was 32,768 blockmap blocks square, so the first barrel that explodes in the demo took a
     billion passes of the loop. On the Cray it looked like a hang.
   - `r_segs.c`: the `rw_offset` sign test.
   - `tables.c`: `SlopeDiv`.
7. **Sizes:**
   - Hard-coded `*4` and `*2` became `sizeof` (`r_data.c`, `r_segs.c` and `p_setup.c`).
   - The screen melt (`f_wipe.c`) moves pairs of bytes instead of `short`s.
   - The zone allocator rounds blocks up to 8 bytes (`z_zone.c`).
   - `ticcmd_t` moves are `signed char`, because `char` is unsigned (`d_ticcmd.h`).
   - `default_t` values are `long` (`m_misc.c`), and the defaults file is read with `strtol`
     instead of `sscanf("%i")`.
8. **Limits** (`doomtype.h`): `MAXINT`, `MAXSHORT` and the rest have their 32-bit values.
   UNICOS's `<values.h>` is included first and its 64-bit definitions are replaced.
9. **id bugs found by the 64-bit build.** They crash with 64-bit pointers, or read out of
   bounds:
   - The WAD-name buffers in `d_main.c` were too short for `doomu.wad`.
   - `sprnames` had no terminating NULL (`info.c`).
   - Two pointer-alignment tricks went through `int` (`r_data.c` and `r_draw.c`).
   - `alloca` calls became `malloc`.
10. **Demo version:** linuxdoom is version 110 and refused the shareware demos, which are
    version 109. Version 109 is now accepted (`g_game.c`).
11. **No X11, sound or network.** `i_video.c`, `i_sound.c` and `i_net.c` were replaced.
    - The new `i_video.c` draws into memory and can write frames:
      - `-ppm DIR` writes each frame as `DIR/fNNNNN.ppm` (320x200, colour).
      - `-every N` and `-from N` choose which frames are written.
      - `-ascii` prints each frame as 80x24 text. With `-ansi` it uses 8 colours; with `-noesc`
        it sends no cursor control, for a terminal that has none.
      - `-frames N` stops after N frames and prints the time taken.
    - `d_main.c` adds two options:
      - `-nowipe`: no screen melt, so that frame N is tic N on any machine.
      - `-norender`: draw the 3-D view only on the frames that are written.
    - `i_system.c` takes `-mb N` for the size of the zone (the default is 24 MB).
12. **COS only** (`#ifdef __cos`, the ACK compiler):
    - There is no `<sys/stat.h>`.
    - The WAD is the dataset `DOOMWAD`, read whole into memory (`WADMEMORY` in `w_wad.c`),
      because COS datasets cannot be read backwards.
    - The clock is the CPU's real-time clock (`cos/rtc.s`).

**Tracing.** Compile `g_game.c` with `-DDOOMTRACE` and Doom prints one line per game tic: the
player's position and angle, the index of the random-number generator, and a sum over every
thing in the level. With `DOOMTRACEFROM=N` in the environment, `p_tick.c`, `p_map.c`,
`p_maputl.c` and `p_inter.c` also name each thing they run from tic N onwards. This is how the
`P_RadiusAttack` loop was found.

### Testing on the Mac first

Every full compile on the simulated Cray takes about half an hour, so the port was tested on
the Mac first, with clang and `tools/host.sh`, in two kinds of build:

- `plain`: an ordinary 64-bit build with 32-bit `int`. This is the reference.
- `crayemu`: `int` and `short` are forced to 64 bits (`#define int long`, in
  `tools/crayemu.h`), and `char` is unsigned, as on the Cray. With `-D_CRAY` the build takes
  the Cray code paths: `SRA` for zero-filling shifts, and the integer `FixedDiv`. With
  `-D__cray` it takes the ACK paths.

Each build's trace and frames were compared with the plain build's over the whole of demo 1
(5,026 tics):
- `crayemu` on the Cray paths, `crayemu` on the ACK paths, and `WADMEM` (the whole WAD in
  memory, as on COS) all give the same trace for all 5,026 tics.
- Their frames are identical to the plain build's, except for 2 pixels in one frame (frame
  2900, `crayemu` only). Those pixels are in a spectre's shimmer (`R_DrawFuzzColumn`): the
  shimmer copies pixels that were drawn before it. Both builds call it with the same
  arguments and the same fuzz position, so a pixel it copied must differ; that pixel was not
  found.
- An AddressSanitizer build found the id bugs in item 9.

## Results on the simulated SV1

`cray/build.sh` compiled every file with Cray Standard C under UNICOS 10, with `-h nofastmd`, and
`cray/run-demo.sh` played the whole of demo 1 as a timedemo, with no screen melt and every 25th
frame written out.

- **Speed:** Doom's own timer reported `timed 5026 gametics in 91226 realtics`. That is 43 minutes
  26 seconds, about 1.9 frames a second, on a simulator running on an x86 Mac.
- **Game state:** the per-tic trace (`-DDOOMTRACE`) is identical to the plain PC build's for all
  5,026 tics.
- **Frames:** all 202 written frames are byte-for-byte identical to the host `crayemu` build's.
  Against the plain PC build, 201 are identical. The other is frame 2900, with the same 2 shimmer
  pixels described above.

## Older machines (in progress)

- **X-MP under COS 1.17.** Kevin Jordan's ACK C compiler cross-compiles the same source
  (`tools/ack-build.sh`; `#ifdef __cos` covers the differences listed above).
  - The host builds that imitate ACK's code paths give the same trace as the reference.
  - Runs on the simulated X-MP are in progress.
- **A bare CRAY-1.** `cray1/start.s` and `cray1/mkimage.py` run ACK-compiled C on a CRAY-1 with no
  operating system. `cray1/c1test.c` checks FixedMul, FixedDiv, bytes and floating point.

## The CRAY-2

**No CRAY-2 software survives:** no compiler, no UNICOS and no programs. `cray2/` shows a route
anyway.

**How it works:**
1. ACK compiles the C for the X-MP.
2. `cray2/tools/xmp2c2.py` rewrites the X-MP assembly, and ACK's run-time library, as CRAY-2
   instructions:
   - The CRAY-2 has no B or T registers, so they live in its 16K-word Local Memory.
   - It has no A-register memory access, A copy, add-immediate or mask instructions, so those use
     scratch registers.
   - Its branches name their register instead of using A0 and S0 implicitly.
3. The result runs bare-metal on cray2sim (https://github.com/inversemarcus/cray2sim, MIT), an
   instruction-level CRAY-2 emulator. cray2sim was written in 2026 from Cray's 1985 *CRAY-2
   Computer System Functional Description* (HR-2000) and has not been checked against a real
   machine.

**Status:**
- `c1test.c`: all 12 checks correct.
- `cray2/tests/c2test.c`: 17 of 19 correct. The 2 misses are one result: 7.0/2.0 comes out one
  unit low in the last place, because the CRAY-2's reciprocal lookup table was loaded at deadstart
  and is lost, so the emulator models it.
- All of Doom and ACK's run-time library translate and assemble: 307,504 CRAY-2 instructions.
- **Doom does not run on the CRAY-2 yet.** It still needs ACK's C library translated, and a host
  interface in place of COS's system calls.

```sh
export ACK=/path/to/ack CRAY2SIM=/path/to/cray2sim ACKIMAGE=your-ack-cos-image
sh cray2/tools/build-test.sh cray1/c1test.c cray2/tests/c1test.expect
```

## How to repeat it

**On a PC or Mac**, with the WAD at `vendor/shareware/doom1.wad`:

```sh
sh tools/host.sh plain work/host-plain        # the reference build
sh tools/host.sh crayemu work/host-cemu       # 64-bit int and short, unsigned char
mkdir -p work/ppm && cd vendor/shareware && ../../work/host-cemu/doom -timedemo demo1 -nowipe -ppm ../../work/ppm -every 25
```

Add `EXTRA="-D_CRAY"` for the Cray code paths, or `EXTRA="-D__cray"` for the ACK paths.

**On the simulated SV1:**
1. Copy `src/`, `cray/build.sh`, `cray/run-demo.sh` and the WAD to `/tmp/doom` on the Cray.
2. Run `sh /tmp/doom/build.sh` (about half an hour), then `sh /tmp/doom/run-demo.sh` (about 45
   minutes).
3. Frames are written to `/tmp/doom/ppm-f`; `tools/ppm2png.py` converts them.

**On the simulated X-MP:**
1. Build with `tools/ack-build.sh`.
2. Make the disk with `cos/make-disk.sh`.
3. Run with `cos/run-cos.sh`.

The scripts' headers list the folders they expect.

## Licences and credits

- **Doom source and this port** (`src/`, `patches/cray-port.diff`): GNU GPL v2 (`LICENSE`). id
  Software released the Doom source under it in 1999.
- **The other code here** (scripts, tools, `cray1/`, `cray2/`) is also offered under the GPL v2.
- **`patches/ack/`** are changes to ACK and fall under ACK's own licence.
- **The shareware WAD** is not included and is not under the GPL. id distributed it freely as
  shareware.

Thanks to:
- id Software, for Doom and its source;
- Kevin Jordan, for ACK's Cray COS target and COS-Tools;
- the Amsterdam Compiler Kit authors;
- Andras Tantos, for the Cray simulator;
- the authors of cray2sim, for the CRAY-2 emulator;
- the people who preserved and scanned Cray's manuals.
