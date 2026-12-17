# GE7: the geometry engines

The floating-point geometry engines behind the HQ2. This page covers what a host program sees of them (the window, the probe, the
microcode load registers), the microcode image format as the IRIX loader reads it, how many engines each board has, and what the
shipped microcode image does at the level of entry points. The register list is [registers.toml](registers.toml); the pipeline view
(which FIFO token reaches which microcode entry) is [platforms/express/pipeline.md](../../platforms/express/pipeline.md); the host
side of the load registers that live in the HQ2 is [devices/hq2](../hq2/README.md); the raster engine that the GE7 feeds is
[devices/re3](../re3/README.md).

Also searched as: GE7, GE, GEs, geometry engine, geometry subsystem, geometry processor, Elan geometry engines, "2GE7 ASIC", `ge7.bin`, `Gr2DownloadGE7`, `_Gr2ProbeGEs`, `Gr2ProbeGEs`, `ge[]` and `ram0` in `sys/gr2hw.h`, `GE7_REVISION`, `ge7loaducode`, `numge`, microcode, ucode, shared RAM, `shram`, `GE7STALL`, 128 MFLOPS.

## Conventions

Every fact carries one provenance tag. Grades are the repository's: **established** (read in full), **inferred** (reasoned, reasoning
given), **unknown**.

- `[public]`: published document or public driver (Elan Graphics Technical Report, NetBSD `grtwo`).
- `[binary]`: shipped binary, cited by object, routine and address. A software expectation, not a hardware measurement.
- `[vendor-derived]`: rests on the upstream headers or on the GR4 schematic scan (origin unstated). `GE7.h` was not consulted for this page.

Binaries read (SHA-256 in [references/binaries.md](../../references/binaries.md) except where given): kernel objects `gr2_init.o`
(`_Gr2ProbeGEs` `0x50`, `_Gr2ProbeChipRev` `0x108`, `Gr2DownloadGE7` `0xbc0`) and `gr2_tpucode.o`; PROM 070-8116-004 (4.0.5D, SHA-256
`e6e1f1ed...f82f`) and 070-8116-005 (4.0.5G, SHA-256 `ae35c097...39bd`); the diagnostic program `ide.IP20` from Diagnostics 5.2
(SHA-256 `744fdebc...df14`; ECOFF, symbols present); `ge7.bin` and `hq2.bin`. No microcode bytes and no disassembly are committed.

## What it is

- A custom 32-bit floating-point datapath with one multiplier and one adder, 32 MFLOPS each, four of them on an Elan board for a
  128 MFLOPS peak. The four execute as a SIMD machine under one sequencer inside the HQ2, which addresses a wide microinstruction
  memory whose contents go to every GE7 at once. Each engine works on its own primitive, four primitives at a time. [public] Elan TR 4.2.
- What it computes: model-view and normal transforms, up to eight lights with material terms, clipping against six planes plus
  user planes (Cohen-Sutherland when needed), perspective divide, polygon decomposition into triangles, and the per-triangle or
  per-line parameters the raster engine iterates (lowest pixel centre, edge slopes, parameter slopes in X and Y). [public] Elan TR 4.2.
- On the Indy Elan board (GR4, fab 034-8234-002) the published schematic has sheets named "GE7 Ucode & Shared RAM", "2GE7 ASIC (cavity
  up)" and "2GE7 ASIC (cavity down)": two packages of two engines each, which fits four on the board. [vendor-derived] GR4 schematic, sheet index (an OCR'd scan of unstated origin, so not tagged public)
  (the scan text is poor; the page names are legible). The package count is inferred from the names.

## Engines per variant

| Variant | GE7 count | Grade and source |
|---|---|---|
| Indigo Elan | 4 | established [public] Elan TR 1, 4.2; consistent with the GR4 sheet names above |
| Indigo XZ | 2 | established as a report: `gfxinfo` and `hinv` captures print "2 GEs", and the inventory decode of the kernel's engine count agrees ([host contract section 4](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant)); the parts list names a two-engine board too |
| Indigo XS, XS24 | 1 | XS24: established as a report, `gfxinfo` captures print "1 GE". XS: established from the kernel's one-engine flag and the inventory code, which print plain "-XS" only for one engine without the 24-plane flag, and from `hinv` captures; no `gfxinfo` capture of an XS is held ([survey](../../platforms/express/README.md#the-family)) |
| any board | 1, 2, 4 or 8 | established [binary]: the kernel counts engines by probe (below) and branches on 1, 2, 4 and 8 in `gr2_init` (`gr2.o` `0x778`); the diagnostic program reports a count of 8 for a revision 4 or later board by comparing the stored count with 8 (`print_hinv`, `ide.IP20` `0x8852f470` onward). That an eight-engine Indigo board shipped is unknown. |

The engine count reaches the HQ2 through the `NUMGE` register (`+0x6a044`): the driver writes the count, or the count with bit 4
set when it is 8. [binary] `_Gr2HQ2RegInit` `0xb70`. Registers in the HQ2 are documented in [devices/hq2](../hq2/README.md).

**How work is shared between engines.** The TR says the command engine delegates primitives to the geometry engines and fills in
parameters not supplied by the program, one primitive per engine, four at once. [public] Elan TR 4.1, 4.2. Whether the choice is
round-robin, first-free or by a vertex counter, and where a strip or fan stays on one engine, is decided by HQ2 microcode and
is **unknown**: it is not visible from the host (no engine select register is written by any shipped software read). A model that
runs the geometry work on one engine and returns the same pixels loses nothing a program can observe, unless it reads back
per-engine RAM.

## The host window

Offsets from the board base (`0x1f000000` on the Indigo). Slot `n` (0 to 7) is `+0x68000 + 0x400 * n`, 1 KiB each.

### Probe

`_Gr2ProbeGEs` (`gr2_init.o` `0x50`) takes slot 0 as present and tests slots 1 to 7 in turn: it stores `0x1f1f1f1f`, `0x2e2e2e2e`,
`0x3d3d3d3d`, `0x4c4c4c4c` and `0x5b5b5b5b` at slot offsets `+0x0`, `+0x7c`, `+0xfc`, `+0x17c` and `+0x1fc`, reads the five back in
that order. A failing slot does not end the loop: slots 1 to 7 are all tried, and each slot that returns all five rewrites the count
byte to its index plus one, so the count is the highest responding slot plus one (equal to one plus the run of responding slots
only when the responding slots are contiguous). Established [binary], whole routine read. The diagnostic program's `Gr2ProbeGEs` (`ide.IP20` `0x8852ef84`) uses the same five addresses. Each slot
therefore has at least 0x200 bytes of ordinary read/write storage. An absent slot must not fault the kernel's probe, and must not echo what was written: a slot that echoed would be counted present (software expectation, [host-contract.md](../../platforms/express/host-contract.md)). What an absent slot returns on a load, and which byte lane a narrow probe read takes: unknown
(plain loads, no fault catcher). qtest discriminator: slot `n` returns what was written at the five offsets when it is present and not when it is absent, and
the reported count is the highest present slot plus one.

### Microcode load registers

The microcode image is written one microstore word at a time through registers that exist once and reach every populated engine.
Established [binary] `Gr2DownloadGE7` (`gr2_init.o` `0xbc0`), `ide.IP20` `gr2_ucload`, and the 4.0.5D PROM's embedded loader
(`0xbfc0f308`).

| Offset | Role | Access seen |
|---|---|---|
| `+0x6a070` | microstore address (HQ2 register, `GEPC` in NetBSD) | write; the loader counts it 0 to `0xffff` to clear, then writes each record's address |
| `+0x683e0` | microword bits, lowest column | write, read back unmasked |
| `+0x683e4` | microword bits | write, read back unmasked |
| `+0x683e8` | microword bits | write, read back unmasked |
| `+0x683ec` | microword bits, highest column | write; read back masked with `0x7f` (only 7 bits kept) |
| `+0x6a064` | microword bits, fifth column (HQ2 register) | write; read back masked with `0x03dfffff` |

Order within a word: set the address, write `+0x683e0`, `+0x683e4`, `+0x683e8`, `+0x683ec`, then `+0x6a064` last. The `+0x6a064`
write being last is **inferred** as the commit: the clear loop and both loaders use that order and no source states which write
latches the word. The five columns hold 32 + 32 + 32 + 7 + 25 = 128 stored bits, a 128-bit microword; the unstored bits read as zero on the
masked registers. The microstore is 65536 words deep (the clear loop runs to `0x10000`). The positions of the microword's
fields are mapped in [microcode.md](../../platforms/express/microcode.md#the-field-map): the register-file selects, RAM addresses, ALU and multiplier
functions and operand selects, the branch condition and the sequencer word at bits 127:103. The ALU and multiplier function fields and the RAM0
address are **inferred** with strong support from the diagnostic program's known answers; the names and widths of the rest rest on the GR4 board
schematic (a different board with the same chip, [vendor-derived]) and stay inferred; the sample strobes, the result-bus and register-destination selects and
the exact effect of the shared-word select are **unknown**. Would settle the rest: a datasheet or gate-level description of the GE7, or known-answer tests that
use those selects.

### Revision

The GE7 revision is the register at **`+0x683f4`**: write zero, read it back, keep bits 7:5 of the low byte. Established [binary]: the
kernel does this in `_Gr2ProbeChipRev` (`gr2_init.o` `0x108`, store at `0x130`, load at `0x134`) and the PROM does the same in the
4.0.5D probe (`0xbfc0ecec`, store `0xbfc0ed0c`, load `0xbfc0ed14`); both keep the three bits as a record byte. That the three bits
are a revision number rather than a feature code is inferred from the record layout.

NetBSD reads `+0x680fc` and keeps bits 7:4. [public] NetBSD `grtworeg.h` (`GE7_REVISION 0x680fc`, mask `0xf0`). No shipped
binary read here touches `+0x680fc` (slot 0 offset `0xfc`; the probe skips slot 0, so it never writes there either). The kernel
and the PROM agree with each other and the NetBSD source stands alone, so the revision register is `+0x683f4` and NetBSD's address is
an unconfirmed second reading of slot 0 offset `0xfc`, which is one of the five probe-word offsets in the other slots and is not shown to
be plain storage in slot 0. This settles the question previously filed as "where is the
GE7 revision": use `+0x683f4`. qtest discriminator: after writing 0 to `+0x683f4`, reading returns the configured revision in
bits 7:5.

### Shared data RAM

`+0x0` to `+0x1ffff` (128 KiB) is RAM shared between the CPU and the engines. [binary] the loader's error text names it. Its first 512
words are loaded from the microcode image's constants block (below) and verified; its last word `+0x1fffc` holds a flag the driver
sets to 1 when the built-in text-port microcode has loaded and to 0 when a load fails (`Gr2TpSetup`, `gr2_tpucode.o` `0x9c`;
`Gr2Download`, `gr2.o` `0x1ab4`); the flag's consumer is unread. The rest of the RAM is used for context save and DMA descriptors:
that is the HQ2 page's.

## Microcode image format

Read from the loader (`Gr2DownloadGE7`, established [binary]) and checked against `ge7.bin` (611432 bytes) and the 4.0.5D PROM's
embedded text-port image (10104 bytes). All fields big-endian. The HQ2 image shares the header and record layout with a four-byte
data field instead of twenty.

| Offset | Size | Content | Grade |
|---|---|---|---|
| `0x00` | u16 | magic `0x966e` (the HQ2 image uses `0x965e`); the kernel's download ioctl tells the images apart by it | established [binary] `Gr2Download` |
| `0x02` | u16 | version, 1 | established value; role inferred |
| `0x04` | u32 | `0x1c`: offset of the version text (`"v1.0"` here, `"V1.0"` in the HQ2 image) | inferred |
| `0x08` | u32 | `0xe0`: end of the text area; zero fill to `0xfc` | inferred |
| `0x0c` | u32 | offset of the record table (`0x8cc` in both images); the loader reads it | established [binary] |
| `0x10` | u32 | `0x14`: record data bytes (twenty), the same value the loader reads from the half-word at `0xf8` | established [binary] for the half-word at `0xf8` |
| `0x14` | u32 | `0xfc`: offset of the constants block; the loader hard-codes `0xfc` | established as used; header role inferred |
| `0x18` | u32 | `0xfd` in `ge7.bin`, `0xeb` in the PROM image: matches the index of the last non-zero constant (252 in `ge7.bin`) plus one, so a count of constants in use | inferred |
| `0x1c` onward | text | version text, a build date in 1996, and build host and directory strings; not reproduced | established that they are text |
| `0xf8` | u16 | `0x0014`, record data bytes (see `0x10`) | established [binary] |
| `0xfc` | 2000 bytes | constants block, 500 words; the loader copies 512 words from here to shared RAM `+0x0`, which reaches 12 words into the record table (those 12 words are harmless extra data) | established [binary] for the copy and verify |
| record table | records of 26 bytes | see below; ends at an address word of `0xffff` | established [binary] |

**Record layout** (length is `((u16 at 0xf8) + 6) rounded down to even`, 26 bytes here): a u16 microstore address; a u16 the loader
never reads (value 1 in every record of both images); five 32-bit words at record offsets 4, 8, 12, 16 and 20; a u16 the loader never
reads: a checksum, the sum modulo 65536 of the record's address, its second half-word and every byte of its five data words (holds for every record of both PROM images, `hq2.bin` and `ge7.bin`; established [binary], checked over every record; see [microcode.md](../../platforms/express/microcode.md)). The two files hold one image each: 5,642 HQ2 records and 23,429 GE7 records, 29,071 in all (established [binary], the same check). Each 32-bit word is two half-words, high first. The
words go to `+0x6a064` (offset 4), `+0x683ec` (8), `+0x683e8` (12), `+0x683e4` (16) and `+0x683e0` (20). Established [binary].
The loader then walks the table a second time, sets the address, and compares all five registers with the table under the masks
above, counting mismatches.

In `ge7.bin` the table has 23429 records in strictly ascending address order, address 0 to 36194, with 101 contiguous runs. The gaps are
page-shaped: runs after the first start at addresses of the form `n * 0x100 + 2` (0x102, 0x302, 0x502, 0x602, 0x802, 0xa02, 0xc02,
...), which suggests 256-word code pages whose first two words are not used by the image, with only the first run starting at 0.
Inferred from the address list.

The 4.0.5D PROM carries a second, much smaller image of the same format (HQ2 3752 bytes at `0xbfc49840`, GE7 10104 bytes at
`0xbfc4a6f4`) that implements only the console tokens; see [pipeline.md](../../platforms/express/pipeline.md). Established [binary]
for location and size (the PROM routine at `0xbfc0f1b0` returns the GE7 pointer).

### The constants block

The block is read-only data the microcode uses from shared RAM, described here in words. It opens with a 63-entry table of
single-precision values falling geometrically from 1.0 to about 0.0047, each step a factor of about 0.917 (close to the eighth root
of one half), so every eighth entry is nearly half the one before: a lookup for an exponential, spot-light or fog attenuation
curve. After that sit floating-point scalars the geometry code needs (one half, two, three, sixteen, sixty-four, powers of two up to
`2^23`, the integers 255, 1023, 1279, 1280, 2047, 2048 as floats, the screen width 1280, small epsilons around `1e-6`), then
integer constants: small enumerations, bit masks (`0xffff`, `0x3ffff`, `0x7fffff`), a count `10000`, loop counts, and the initial
values the console microcode writes to the raster engine (mode words, the clip limits `1279 << 11` and `1023 << 10`; the table is
in [devices/re3](../re3/README.md#addresses-the-microcode-writes)). They are data, not jump targets: the microcode reads them with
the ALU operand select that names the shared word at the microword's 16-bit field on control `0x3f` words, and that field is a branch
target only on branch words ([microcode.md](../../platforms/express/microcode.md#the-data-path)). The state words that store and read-back words name (the drawing colour at `0x1d`, the position at `0x3c` and `0x3d`) are numerically inside this block but are not these constants: `ge7.bin` reads 44 constants that stores also name, so state accesses use a separate namespace (**inferred**, strong for the negative: a single namespace would let the 55 routine tails that store a computed value overwrite the constant 5 that 66 words read). No numeric state address is shown to share the constants block's index space; the mechanism, a second memory or a base offset, is **unknown** and no known-answer test separates them. A gate-level description of the GE7 or a board read of shared RAM during a run would settle it. The diagnostic image's block carries
a table of small numbers (`C[27 + n] = n`) that its function test loads as ALU function numbers. Each image has its own block: the
console INIT in the PROM image and in the diagnostic image load the same values from indices that differ by `0x2d`. The split between
float and integer data and the screen-size constants is established [binary] by inspection of the block; that the microcode reads the
block as data is **inferred** (known answers of the diagnostic program); what each value means to the hardware is **inferred** or
unknown.

## What the shipped microcode does

This is the functional level that the tools support without decoding the instruction set.

1. **A token reaches a handler.** A write to the HQ2 FIFO selects an HQ2 microcode entry by nine address bits; for most tokens that
   entry ends by starting a GE7 routine at a 16-bit microstore address. In `hq2.bin`, of the 426 occupied words among the first 512 microstore addresses, 363 lead (following the HQ2 jump words) to a
   GE7 start and reach 233 distinct addresses; 63 do not and are handled inside the HQ2. In the PROM text-port image all eight tokens
   that have a handler start a routine in the same way, and those start addresses are the first word of consecutive routines in the
   GE7 table. The start instruction is the HQ2 word whose opcode byte is `0xd8`; its low sixteen bits are the address. Inferred from
   the structure of both images; the HQ2 instruction set is the HQ2 page's. The complete token-to-entry map is in
   [pipeline.md](../../platforms/express/pipeline.md).
2. **State tokens set engine state.** The GL core sends one token per piece of fixed-function state: depth test, depth function and mask,
   stencil test, function and mask, logic op, blend factors, fog, shade model, line and polygon stipple, line width, point size,
   cull, polygon mode and offset, clip planes, scissor, viewport, matrices, light sources and materials. Each of these tokens
   starts its own short GE7 routine. Since the GE7 is the only unit between the FIFO and the raster engine, and the host never writes raster
   registers (see [devices/re3](../re3/README.md)), these routines both keep state for later geometry and push it to the raster
   engine. Inferred.
3. **Vertex tokens run per-primitive code.** The Begin and End tokens for points, lines, line strips and loops, triangles, triangle
   strips and fans, quads, quad strips and polygons start the routines that gather vertices and run the pipeline. The vertex, colour,
   normal and index tokens carry no first-level GE7 start of their own (their dispatch slot is empty or goes through the attribute
   jump table at `+0x6a000`); they feed the engine that the current primitive was assigned to. Inferred.
4. **Address-space layout.** Entry addresses grouped by role: 30 (role unknown; the HQ2 words that start it store nothing, and [arithmetic.md](../../platforms/express/arithmetic.md#set-up-and-the-hand-off) reads it as the RE3 mode-word reset only under one flag-line assumption, so that label is weak and inferred), 206 to 1012 (matrix, viewport, clip and
   state), 1284 to 2797 (state setters and queries), 3074 (polygons), 4610 to 7940 (triangle and quad ends, generic end), 13406 to 13711
   (point and swap), 14338 to 15620 (lines), 15694 to 16460 (lighting), 24248 to 25322 (pixel copy and clears), 26475 to 27323 (pixel
   reads and writes), 28674 and 30210 (strips and fans), 31242 (texture span), 31835 to 35514 (X server entries), and the console
   text-port routines at the top, 35931 to 36194 (init, colour, point, rectangle, line, cursor move, character draw). Established
   [binary] for the addresses (HQ2 dispatch); the roles come from the GL function names that use each token and are inferred.
5. **The console routines are the smallest self-contained set.** The PROM-embedded GE7 image contains 301 words in two runs (0 to 1 and
   10 to 308) and serves the eight console tokens; see [pipeline.md](../../platforms/express/pipeline.md).

The instruction set is partly decoded (operand selects, the register file, result delays, flags: [microcode.md](../../platforms/express/microcode.md#the-data-path),
inferred from the diagnostic program's known answers). The way the four engines are kept in step and the meaning of most RE3 addresses
the microcode writes are **unknown**; see [questions/ge7.md](../../questions/ge7.md) and [questions/microcode.md](../../questions/microcode.md).

## Summary of grades

**Established**: probe, load registers and masks, record format, image sizes, revision register location, engine counts of the shipped Indigo boards. **Inferred**: engine
work distribution, constants block roles, dispatch-to-entry rule, page structure, microword commit order.
**Unknown**: whether an eight-engine Indigo board shipped, microword field layout, per-engine RAM size, absent-slot behaviour, what `+0x683f8` to `+0x683ff` do.

## Review (2026-11-23)

Independent re-read of `gr2_init.o` (disassembly), PROMs 4.0.5D, `ge7.bin`, `hq2.bin` and `ide.IP20` (hashes match [references/binaries.md](../../references/binaries.md)).

- CONFIRMED: probe loop (five words, slots 1 to 7 all tried, count is highest responding slot plus one, `_Gr2ProbeGEs` `0x50` to `0x104`).
- CONFIRMED: revision at `+0x683f4`: `sw zero` at `0x130`, `lw` at `0x134`, `andi 0xff`, `srl 5`; same sequence in PROM 4.0.5D at `0xbfc0ed0c` and `0xbfc0ed14`. NetBSD `GE7_REVISION 0x680fc`, mask `0xf0` read from the public header.
- CONFIRMED: load registers and order (`+0x683e0`, `e4`, `e8`, `ec`, then `+0x6a064`), mask `0x03dfffff` (25 bits) on `+0x6a064`, `0x7f` on `+0x683ec`, so the stored microword is 32 + 32 + 32 + 7 + 25 = 128 bits. Clear loop runs `0` to `0xffff` through `+0x6a070`.
- CONFIRMED: `ge7.bin` header words, 23429 records, addresses 0 to 36194 ascending, 101 runs starting `0, 0x102, 0x302, 0x502, ...`, second half-word always 1, constants block 500 words, header `0x18` = 253 = last non-zero constant index plus one. The build date text is 1996 in `ge7.bin` and 1992 in the PROM images.
- CONFIRMED: both PROM console images are plain (uncompressed): HQ2 at `0xbfc49840` (magic `0x965e`, 149 records), GE7 at `0xbfc4a6f4` (magic `0x966e`, 301 records, two runs 0 to 1 and 10 to 308). The stated sizes 3752 and 10104 are the record table plus terminator (3744, 10080 bytes) plus an 8 and a 24 byte trailer, the same trailer length `hq2.bin` and `ge7.bin` carry. The routines at `0xbfc0f180` and `0xbfc0f1b0` return the image start after calling a helper with the version text, so they also check the version string.
- CONFIRMED: HQ2 slot is bits 10:2 of the FIFO offset (`+0x40644` is slot 401 and so on); PROM image records sit at 401, 402, 404 to 409 (403 has no handler; 417 to 419 are the three unexplained ones); `hq2.bin` has 426 occupied words below 512, 363 reach a word whose byte at bits 23:16 is `0xd8`, 233 distinct addresses (recomputed with a separate script, same rule). Console GE starts 35931, 35979, 35986, 35997, 36017, 36035 read directly from the `0xd8` words.
- CONFIRMED: "no shipped program accesses `+0x6c200` to `+0x6c7ff`" for the six kernel objects and PROM 4.0.5D (displacement scan, zero hits); `ide.IP20` has no access in that range (its nearby accesses are `+0x6c1c0` to `+0x6c1fc`). Same caveat as the page: base-pointer forms are not excluded. PROM 4.0.5G was not scanned.
- CONFIRMED: data ports: PROM RECTI2D stores data to `+0x40000` and the token to `+0x40654`; `gr2_tpucode.o` stores INIT at `+0x40644` and data at `+0x4077c`. GL core stores through `0x42000 + 0x77c` (n32 build). The X server's `+0x4077c` was not checked (the object is not held).
- Token to routine table: all 131 addresses in pipeline.md reproduce their slot and GE routine (or `HQ2`/`-`) from `hq2.bin`. Twelve entries were also checked against `libGLcore.so` (n32; inferred, source build not located): PassBlendFunc, PassFog, PassMatrix, UpdateMatrixState, PassLineWidth, EnableDepthTest, PassPointSize, EndLLoop, GetOrigin, UpdateViewport, PassLogicOp, EnableStencilTest, BeginPolygon all contain the named offset. Two defects: see [pipeline.md](../../platforms/express/pipeline.md#review-2026-11-23).
- WRONG (small): the page's role label "30 (buffer swap)" rests on the `+0x42000` table row, which is a base address, not a stored token; the label is inferred from a name and is weaker than the page says. Slot 0 is also the PROM's data port, so what routine 30 does is unknown.
- GRADE: `slot_ram` in registers.toml is graded established for 1792 words, but only five words per slot are read back; established is true for the first `0x200` bytes of each slot and inferred beyond. `ucode_ready` is established as the store only (the page already says so).
- UNVERIFIED: no copy in the media inventory matches the n32 `libGLcore.so` hash recorded in binaries.md, so those twelve checks rest on a build not located; the o32 build, the X server driver and PROM 4.0.5G were not read.
- No fact graded established rests on [vendor-derived] alone in this page or its registers.toml.

## Reset values

Unknown: no shipped program or source states what a slot, the shared RAM, the microstore or the revision register holds after power-on or after the graphics reset; would be settled by reading slot RAM, shared RAM and `+0x683f4` straight after power-on, before the PROM touches the board (hardware only, not planned). Software does not depend on any of it: the loaders write the 512 constants words and then zero all 65536 microstore addresses before loading ([Errata](#errata-and-driver-workarounds)); the probe writes before it reads; the revision is read after a store of 0. Whether the GE7 microstore survives a graphics reset is unknown ([host contract section 11](../../platforms/express/host-contract.md#11-across-a-little-endian-restart)).

## Interrupts

No shipped program uses a GE7 interrupt: the kernel, the PROMs, the diagnostic and the GL core never read or enable one, and the two board lines software handles are the HQ2 FIFO line (GIO 0) and the VC1 retrace line (GIO 2) ([HQ2 interrupts](../hq2/README.md#interrupts)). Engines report completion through words in shared RAM and, via HQ2 microcode, the three finish flags ([finish flags](../../platforms/express/host-contract.md#finish-flags-and-the-finish--sync-mechanism)). Whether the GE7 package has an interrupt output: the pin list on the GR4 schematic's GE7 ASIC sheet (sheet 10, read as an image) names no interrupt pin. Its outputs are a FIFO-full line, flag outputs, a ready line, the data outputs and a bus-grant output (read at low resolution). **Inferred** that the GE7 has none ([vendor-derived], and the Indigo GE7 is the same chip on a different board); the chip's data sheet would settle it.

## Byte order

Every window the host uses is a 32-bit word port, so a value is the same for either CPU byte order (inferred, [host contract section 12](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus)). The microcode image is the only byte-order-sensitive structure: all image fields are big-endian half-words, and the loaders compose each 32-bit window word as `(first half-word << 16) | second`. A little-endian loader must read each half-word big-endian and store the composed value ([image layout](#microcode-image-format)). The constants block holds binary32 floats and integers as the engine sees them; a host that writes shared RAM words writes values, not bytes. Narrow accesses to a slot are not made by any shipped program.

## Error behaviour

- **Loader read-back.** `Gr2DownloadGE7` counts differences in the 512 constants words and in every microword it wrote (compared under the masks above) and makes the load fail when any differ; the kernel then stores 0 to the ready word at shared RAM `+0x1fffc` and the download request fails. The PROM library source (its GR2 initialisation code) counts the same differences but returns success regardless, printing the count only in a debug build. Established [binary] for the kernel, [source] for the PROM library; the two disagree and a model that returns correct read-back sees no difference.
- **Absent slot.** The probe is unguarded: an absent slot must neither fault nor echo the written words (a slot that echoed would count as present). What an absent slot returns on a load is unknown ([questions/ge7.md](../../questions/ge7.md), item 4).
- **Engine not responding.** The diagnostic program's `diag_finish` sends a command, waits a caller-chosen delay and prints "GE7 not responding" if finish flag 2 is still clear. That is software, not a status bit.
- **Arithmetic exceptions:** denormals, infinities, NaN and division by zero have no stated behaviour and no shipped test exercises them; see [arithmetic.md](../../platforms/express/arithmetic.md#ge7-number-format) for the experiment that would settle them. No shipped program shows an exception or trap path to the host.

## Timing and ordering

- **Loader order.** Constants to shared RAM and read-back; zero fill of the whole microstore (address register counts 0 to `0xffff`, window words and `+0x6a064` written zero at each); then per record the address, the four window words, and last `+0x6a064`; then a second walk that verifies every record. Established [binary] ([load registers](#microcode-load-registers)). The `+0x6a064` write as the commit is inferred.
- **Start.** `GEPC` = 0, then `UNSTALL` = 0 releases the engines, then the first token. The console image loader does both after its download; `Gr2Start` repeats them for the full image. Established that the stores are made in that order; that `UNSTALL` is the release is inferred from its name and use ([HQ2 registers](../hq2/README.md#hq2-registers-0x6a000)).
- **Engine pacing.** All engines run one instruction stream under the HQ2's sequencer; each primitive goes to one engine and four are in flight ([What it is](#what-it-is)). Result delays of the floating-point units, the delay after a jump and the store-address timing are decoded as far as known answers allow in [microcode.md](../../platforms/express/microcode.md#the-data-path); the open points (a possible one-word delay slot after a jump, the store-address timing) are in [questions/microcode.md](../../questions/microcode.md) item 2.
- **Microcode DRAM refresh.** The board schematic ties the GE7 `REFRESH` pin to a `GE7STALL` net driven by the HQ2, so the HQ2 stalls the engines while it refreshes the microstore; the HQ2 `REFRESH` register is probably the interval (inferred; [HQ2](../hq2/README.md#hq2-registers-0x6a000)).
- **Rates.** Each engine is rated 32 MFLOPS (one multiplier, one adder), four on an Elan for 128 MFLOPS [public].

## Revision differences

- **GE7 revision:** `+0x683f4` after a store of 0, bits 7:5 of the low byte; `gfxinfo` prints 1 as rev A, 2 as rev B, anything else unknown; every captured XS24, XZ and Elan prints rev B (field value 2, low byte `0x40`) ([host contract](../../platforms/express/host-contract.md#the-other-revision-read-backs-gfxinfo-prints)). The IRIX PROM library source reads the same register: it writes 0 to engine 0's word at index `0xfd` (offset `0x3f4`) and keeps `(value & 0xff) >> 5` [source], which confirms the address a second way; NetBSD's `+0x680fc` stays unconfirmed. That the three bits are a revision rather than a feature code is inferred.
- **Engine count per board:** 1 (XS, XS24), 2 (XZ), 4 (Elan), see [Engines per variant](#engines-per-variant). Eight is a probe-and-branch case in the software (the count byte 8 sets bit 4 of `NUMGE`) with no shipped board known.
- **Microcode per IRIX release:** the 5.3 `ge7.bin` has 23312 records against the 6.5 image's 23429; hashes per release are in [host contract section 8](../../platforms/express/host-contract.md#8-microcode-image-checksums). The 6.2 comparison is open ([questions/hq2.md](../../questions/hq2.md)).
- Whether early and late GE7 revisions differ in behaviour is unknown; would be settled by a capture from a rev A engine.

## Software expectations

- **Kernel and PROMs:** probe the engine count, load the microstore, read the revision, write the engine count to `NUMGE`; never write a GE7 register other than the probe words, the load window and the two program-counter ports.
- **Diagnostic program (`ide`):** the engines are exercised by microcode tests whose results come back through shared RAM: a shared-RAM test (each engine writes its index into its result slot), an internal-RAM test (two half-tone patterns `0xA5A5A5A5` and `0x5A5A5A5A` over the two engine RAMs and the register file, three results per pattern per engine), a seed ROM and a square-root ROM test, a neighbour-engine bus test, a GE-to-RE3 output test (a ten-pixel span at a known position), sequencer, floating-point condition and special-function tests, and a float operation test that accepts an add, subtract or multiply result within one unit in the last place of the host's. [source] test names and purposes; [binary] for the data. The HQ2 register test shows each engine can read its own index and the engine count from its first RAM words.
- **GL core and X server:** reach the engines only through the HQ2 FIFO tokens; they never touch a slot. The GE7 results they read back come from shared RAM at `+0x12088` and `+0x1b000` ([host contract](../../platforms/express/host-contract.md#finish-flags-and-the-finish--sync-mechanism)).

## Pixel formats and arithmetic

The engines are binary32 floating-point units with a 128-entry seed ROM and a square-root ROM, a clamp to 255/256 for colour and a hand-off of fixed-point coordinate and colour words to the RE3; the formats, the rounding tolerance and the open points are in [arithmetic.md](../../platforms/express/arithmetic.md#ge7-number-format) and [Quantisation and colour scale](../../platforms/express/arithmetic.md#quantisation-and-colour-scale). Colour fog and light tables: [fog.md](../../platforms/express/fog.md).

## Algorithms

- **Image record checksum:** the sum modulo 65536 of the record's address half-word, its second half-word and every byte of its five data words equals the record's trailing half-word (established [binary], checked over all 29,071 records of both images; [microcode.md](../../platforms/express/microcode.md)).
- **Reciprocal and inverse square root:** seed ROM entries `seed[i] = min(127, round(128 * (2 / (1 + i/128) - 1)))` and a square-root ROM given in [arithmetic.md](../../platforms/express/arithmetic.md#ge7-number-format), followed by correction steps (inferred Newton iteration).
- **Exponential table:** constants 0 to 62 of the constants block are `exp(-a i)` with a = 0.08658224285 (established values, inferred closed form), used with linear interpolation for fog and attenuation.
- **Record walk and address page structure:** see [Microcode image format](#microcode-image-format).

## Errata and driver workarounds

- **Microstore zero fill.** `Gr2DownloadGE7` and the PROM library write zero to all 65536 microstore addresses before loading; the PROM library comment calls it a workaround for a microcode and RAM initialisation problem. Established [binary][source] for the loop; the cause is inferred from the schematic (dynamic RAM, every row touched).
- **Revision register address.** NetBSD uses `+0x680fc` with mask `0xf0`; the kernel, both PROMs and the IRIX PROM library source use `+0x683f4` with bits 7:5. Resolved in favour of `+0x683f4` ([Revision](#revision)).
- **No guard on the probe.** The unguarded probe of slots 1 to 7 relies on an absent slot not faulting.
- **Constants copy overrun.** The loader copies 512 words from a block of 500, so the last 12 words come from the record table; harmless, established ([image format](#microcode-image-format)).
- No other GE7 errata, silicon bugs or driver workarounds are recorded in the IRIX source library, the shipped objects or the PROMs. Unknown whether any exist; would be settled by the vendor's chip errata list, which is not held.

## Board wiring

- **Slots:** engine `n` is at `+0x68000 + 0x400 * n`; the load window and revision register are at slot 0 offsets `0x3e0` to `0x3f4` (`+0x683e0` ... `+0x683f4`). Whether each populated slot has its own window and revision register is unknown ([questions/ge7.md](../../questions/ge7.md), item 4): the kernel objects and both PROM images (4.0.5D and 4.0.5G) never address `+0x683e0 + 0x400 * n` through `+0x683f4 + 0x400 * n` for n from 1 to 7 (a scan of every load and store whose base is formed from `+0x70000`: no hit outside slot 0; the diagnostic program and base-pointer forms were not scanned), so no software expectation exists. A board read of one of those offsets would settle it.
- **GR4 board schematic** (Indy Elan, GIO64, a different topology; same chips) [vendor-derived]: sheets "GE7 Ucode & Shared RAM", "2GE7 ASIC (cavity up)" and "2GE7 ASIC (cavity down)", so two packages of two engines; reset input `RESET` on net `GFX_RST_A_N`; the `REFRESH` pin on net `GE7STALL`; microstore eight 64K by 16 dynamic RAMs, shared RAM four 32K by 8 static RAMs ([host contract section 11](../../platforms/express/host-contract.md#11-across-a-little-endian-restart)).
- **GR2 board positions** (rev A, December 1991), from the diagnostic's failure reports [source]: engines 0 to 3 at `U43`, `U35`, `U34`, `U42` (four more slots are unused on this board), microcode RAM in eight sixteen-bit slices `U51`, `U56`, `U61`, `U66`, `U67`, `U76`, `U79`, `U84` (microword bits 0 to 127 in that order), shared RAM in four byte lanes `U57` to `U60`. The numbers are the diagnostic's labels.
- **Interrupt pins:** none is used by software ([Interrupts](#interrupts)); GIO lines 0 and 2 belong to the HQ2 FIFO and the VC1.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [The host window](#the-host-window) |
| reset values | Unknown: what a slot, the shared RAM, the microstore or the revision register holds after power-on or the graphics reset; would be settled by reading them straight after power-on before the PROM touches the board (hardware only, not planned) ([section](#reset-values)) |
| bring-up sequence | [Host contract: boot sequence](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [HQ2 DMA](../hq2/README.md#dma): the GE7 has no bus master of its own; the MC moves words through the HQ2 `GEDMA` port and the microcode reads them from shared RAM |
| byte order | [Byte order](#byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| algorithms | [Algorithms](#algorithms) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete
