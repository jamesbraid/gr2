# RE3: the raster engine

The third-generation raster engine that turns the geometry engines' line and triangle parameters into pixel writes. This page records
what is published about it, what the host window offers, and the finding that matters most for a model: **no shipped program writes a
raster-engine register**, so the only host-visible way to change what it draws is the FIFO token stream. The register file is
[registers.toml](registers.toml) (three banks, contents unknown); the token streams are in
[platforms/express/pipeline.md](../../platforms/express/pipeline.md); the engines that feed it are [devices/ge7](../ge7/README.md) and the
command front end is [devices/hq2](../hq2/README.md).

Also searched as: RE3, RE3.1, RE, render engine, raster engine, rendering engine, raster subsystem, Express pixel engine, "RE3 ASIC", `GBL_RE3Count`, 5-way interleaved framebuffer, pixel pipeline, DDA, update tests, clipping ID, CID planes, Z buffer, ZB4, ZRB1, RB1, VM2 framebuffer, RE3 revision byte `+0x1ffe0`.

Provenance tags: `[public]` published or public driver; `[binary]` shipped binary (software expectation, with object, routine and
address); `[vendor-derived]` upstream headers: none used here (`RE3.h` was not consulted). Grades as in [AGENTS.md](../../AGENTS.md).

## What it is

[public] Elan Graphics Technical Report 4.3 and the hardware table in its introduction (the printed text has a few scan errors):

- 100,000 custom gates, 50 MHz.
- A pipeline of **25 to 40 stages** depending on the mode.
- Front end: **digital differential analysers** that iterate the slopes and start values the geometry subsystem loads, walking a line
  or triangle in whole-pixel steps and producing one pixel value per step.
- **Pixel operations**: if blending or raster operations are enabled, read the destination pixel at the incoming address and merge
  arithmetically or logically; colour compare for colour-index anti-aliased lines; fog and haze attenuation; dithering before the next block.
- **Pixel-update tests**, four at once: two screen masks (each gives window clipping for any arrangement of two overlapping rectangular
  windows), the 4-bit clipping ID plane, Z compare, stencil. All four must pass for the framebuffer and Z write to happen.
- It writes a **5-way interleaved framebuffer**, 56 bits per pixel at 1280 x 1024 including Z.

Fill modes and update rate: the Technical Report states that the raster engine uses the full video RAM bandwidth for every fill mode
and a Z buffer at twice the framebuffer bandwidth; no per-mode fill rate is given.

### Framebuffer layout

[public] Elan TR 4.3.1 to 4.3.5. The 56 planes per pixel are:

| Planes | Use |
|---|---|
| 24 image planes | single-buffered RGB: one 24-bit image. Double-buffered RGB: 12 bits per buffer, 24-bit input dithered to 4-4-4. Colour index: two 12-bit buffers (front, back). |
| 24 depth planes (optional) | signed 24-bit Z; with no Z buffer in use they serve as a second 24-bit colour set. |
| 1 to 4 stencil planes | taken from the low-order bits of the Z planes (so stencil planes cost Z resolution); the engine can conditionally clear, write, increment and decrement them independent of Z. |
| 4 overlay or underlay planes | window manager and menu use. |
| 4 window-clipping (CID) planes | each window gets a 4-bit ID; a pixel writes only where the stored ID matches. |

How those planes are packed into the five interleaved memory banks and the address bits that select a bank are **unknown**: the
Technical Report gives the counts only. The framebuffer and Z RAM boards are the VM2, ZRB1 and RB1 parts; the GR4 board
schematic (a scan of unstated origin) (Indy Elan, fab 034-8234-002) lists three ZRB1 sheets, an RB1 sheet and two Z-buffer sheets for banks A to J. [vendor-derived]
GR4 schematic sheet index.

## How many per board

Most boards carry one RE3. [public] Elan TR 4.3 speaks of one raster engine; [vendor-derived] the GR4 schematic has a single sheet named "RE3 ASIC". The
diagnostic program from Diagnostics 5.2 keeps a count `GBL_RE3Count` and sets it: for board revision 4 or later, **2 when the
engine count is 8, else 1**; for board revisions below 4, from bit 5 of the byte it reads at `+0x6c000`. [binary] `ide.IP20`,
`gr2_boardvers` (`0x8852f118`) and `print_hinv` (`0x8852f470` to `0x8852f4bc`). The value stored for revision 4 and later is
established; that the global at `0x890` is the engine count is inferred (its store was not traced); the diagnostic
takes bit 5 of that byte as two RE3s when set and one when clear, and what the board drives on the bit is unknown ([clock page](../clock/README.md#port-bit-roles)). So an Elan board (four engines) has one RE3, a hypothetical eight-engine board two. Established for the
branch, inferred for the reading.

## The host window

[public] NetBSD's memory map of the board lists three RE3 register banks:

| Offset | NetBSD's description |
|---|---|
| `+0x6c200` | "27-bit registers" |
| `+0x6c280` | "24-bit registers" |
| `+0x6c600` | "32-bit registers" |

[public] NetBSD `grtworeg.h` header comment. No extents, register names or reset values are given, and the driver never reads or writes
any of them. The bit widths suggest parameter registers of the kinds the geometry engines send (coordinates and slopes with fractions, colour
components, 32-bit control and mask words); that is inferred from the widths alone.

**No shipped program touches them.** Searching for accesses to `+0x6c200` to `+0x6c7ff` with the two ways a compiler forms such
an address (an upper-half load of `0x7` and a negative offset, or an upper-half load of `0x6` and an OR-immediate) found none in:
the 4.0.5D PROM (all 512 KiB disassembled), the six IP20 kernel driver objects, the n32 and o32 GL cores, the X server driver and the
diagnostic program. The nearest accesses are to `+0x6c1a0` to `+0x6c1b4` (XMAP5) and, in the diagnostic program only, to `+0x6c1c0`
to `+0x6c1fc` (the two chips NetBSD labels "Kaleidoscope"). Inferred [binary] (negative search; base-pointer forms are not excluded).

What that means: the host reaches the raster engine only through the HQ2 and the geometry engines. Every piece of fixed-function state
the GL core sets (depth test, function and mask, stencil, logic op, blend factors, fog, shade model, dither, line and polygon stipple, line
width, point size, smoothing, cull, polygon mode and offset, scissor, pixel write mask, buffer read and write selection, clear colour,
depth and stencil) is a token to a geometry-engine routine, which holds it and sends it on. The token list is in
[pipeline.md](../../platforms/express/pipeline.md). Inferred from the function names and the absence of a direct path.

## Addresses the microcode writes

[binary] The geometry engines write the raster engine through an 8-bit address and an enable in each microword; the addresses are in
the range 0 to 0x7e (the eighth bit is never set) and, by count, fit the host window above, but how an address maps to a bank at `+0x6c200`, `+0x6c280` or `+0x6c600`
is **unknown**. The console microcode in the 4.0.5D PROM writes: `0x00` and `0x08` at the start of every drawing primitive, `0x20` to
`0x25`, `0x5e`, `0x5f` (written just before each routine's final stall), `0x67`, `0x6f`, and (INIT only) `0x46` to `0x49`, `0x4c` to
`0x4f`, `0x52` to `0x55`, `0x60` to `0x6e`, `0x70` to `0x74`, `0x7b` to `0x7e`. The diagnostic program's GeFifoTest adds `0x40` to `0x42`
for a ten-pixel span. Per-routine order is in [microcode.md](../../platforms/express/microcode.md#the-re3-output-path).

**The values are decoded.** Each write sends the ALU result of the word two before it, and ALUA = 5 on those words reads the image's constants block (not an immediate; the
[data path](../../platforms/express/microcode.md#the-data-path) gives the evidence). Stepping the routines on that model (reproduced by its built-in check) gives the values below. INIT's constants are indices into each build's own constants block, not build-relative pointers, and the PROM and diagnostic builds write the same value at eleven addresses (seven of them non-zero).
Grades: the values are established [binary] (read from the images; the model run reproduces them), and the delay and constants-block reading are **inferred** (three independent known answers each); the roles are **inferred** where the diagnostic program's span test or RECTI2D's per-coordinate dependency fixes them and **unknown** elsewhere.

| Address | Value written | Role |
|---|---|---|
| `0x00` | `0x8000` first, in PNT2I and GeFifoTest | unknown: written first by every primitive (a mode or command word) |
| `0x08` | `0` second | unknown: its pair |
| `0x20` | (x + `0x800`) << 11 | x of the first pixel, biased by 0x800 and shifted left 11 (GeFifoTest: x = 100; PNT2I: the point's x). Inferred: the span test |
| `0x21` | (y + `0x800`) << 11 | y, same form (GeFifoTest, PNT2I). Inferred |
| `0x22` | GeFifoTest: (x + 10 + `0x800`) << 11; PNT2I: y << 11 with no bias | the x of the end of the span in GeFifoTest, where the constant 10 is the host's ten pixels. PNT2I writes y here instead: for a point the word is not an end x, so a model that treats `0x22` as the end must take care. Inferred for the span case only |
| `0x40`, `0x41`, `0x42` | the three colour words, each << 11 (GeFifoTest: slots 5, 6, 7 = red, green, blue of the host) | colour of the span. PNT2I writes the stored colour word, shifted left 11, to `0x40` only. Inferred: the host's red, green, blue order |
| `0x5f` | `2` in PNT2I and GeFifoTest, written after the coordinates and before the last colour word | the draw command, written just before the routine's stall (the cond 11 word of other routines sits on it). Inferred from two routines |
| `0x23`, `0x24`, `0x25` | RECTI2D: `0x25` = float 2 ymax; `0x23` and `0x24` both get the same word, float 2 (ymin - 1) ([values](../../platforms/express/microcode.md#recti2d-the-values-it-writes); the 0.0 the pixel-DMA row mentions for `0x23` belongs to the refuted zero reading of select 4, so the float form is the current reading) | inferred from the dependency of each write on one coordinate, which holds only if select 4 is the previous ALU result (an open point in [microcode.md](../../platforms/express/microcode.md#the-data-path)). `0x20` and `0x21` are the low and high x edge, `0x25` the high y edge, `0x24` the low y edge less one line, in a float form twice the pixel coordinate under that reading; the factor of two would go away if select 4 were the zero constant, which gives the roles of the pixel-DMA row above; the pixel-DMA routines refute that reading (eighth pass, [microcode.md](../../platforms/express/microcode.md#the-data-path)), so the factor is not settled. RECTI2D writes `0x08` = xmin as an integer, `0x00` = 0 and `0x5f` = 0 (PNT2I and the span write `2`) |
| `0x20`, `0x21`, `0x24`, `0x25`, `0x23`, `0x5f`, `0x67` | the pixel-DMA routines (GE7 1208, 1250, 1294 of the diagnostic image, 245 of the console image): `0x20` = (x0 + `0x800`) << 11, `0x21` = ((x1 + `0x800`) << 11) \| 1, `0x24` = (y0 - 1 + `0x800`) << 11, `0x25` = (y1 + `0x800`) << 11, `0x23` = `0x200000`, `0x5f` = `0x200000`, `0x67` = `0x180000` for a write into the bitplanes and `0x100000` for a readback, then `0x67` = 0 | the edges of the rectangle the host moves pixels in (x0, y0, x1, y1 as the host sends them): the host's pixel compare in `gr2_shramre3dma`, `gr2_stridedma` and `gr2_re3dma` fixes the rectangle, and each write depends on one coordinate; the register roles are **inferred**. RECTI2D writes the same registers (`0x20` xmin, `0x21` xmax with bit 0 set, `0x24` ymin - 1, `0x25` ymax) in float form, and `0x23` = 0.0 only under the zero reading of select 4, which the pixel-DMA routines refute; `0x23`'s role is unknown: RECTI2D stores it the same word as `0x24`, while the pixel-DMA routines store a constant there. The DMA's `0x67` is a direction word: **inferred** from the flag the host sends |
| `0x60`, `0x61`, `0x65`, `0x66`, `0x6a`, `0x6b` | the Z-plane mode tokens (HQ2 slots 52 and 53, GE7 1161 and 1199) and the Z-plane DMA (GE7 1250) | the host's `gr2_chkzplanes` sends 1 to slot 52 and 2 to slot 53 around its Z rows, and each token writes registers from that word: slot 52 with 1 gives `0x66` = 0, `0x65` = `0x40`, `0x61` = `0xffffffff`, `0x60` = 0 (with 0: `0x65` = 0, and `0x60` and `0x61` swapped), slot 53 gives `0x6b` = the word, both give `0x6a` = `0x44`; 1250 writes `0x6b` = 2 before the rectangle and 0 after (a stale right-edge word on the readback path). Roles **unknown**: `0x6b` fits a plane select for the Z transfer. Values inferred from the model, the host's sends [binary] |
| `0x25` (RECTCOPY) | `(1023 - y + 0x800) << 11` from the source y, then from the destination y | the top row of each rectangle, counted from the bottom as in RECTI2D: **inferred** from a stepping run ([pipeline.md](../../platforms/express/pipeline.md#the-console-tokens)) |
| `0x5e`, `0x6f` | DRAWCHAR writes both (a loop over the row words, branch lines `0x61` and `0x62` only); LINE2I writes `0x20`, `0x40`, `0x21`, `0x22` twice, `0x00`, `0x5f`, `0x08` | unknown. The operand slots HQ2 fills for DRAWCHAR and RECTCOPY are in [the slot table](../../platforms/express/microcode.md#the-console-tokens); which operand reaches `0x5e` and `0x6f` is not traced; LINE2I's `0x08` is not modelled (see microcode.md) |

The state tokens of the full image write these mode words by read-modify-write; the bit fields of `0x61` to `0x66` that the logic-op, blend, dither, depth and stencil tokens set, and the colour and coordinate formats, are in [arithmetic.md](../../platforms/express/arithmetic.md#mode-word-fields).

INIT (PROM image 4.0.5D, GE7 10 to 50; the diagnostic image's own INIT in brackets where it differs), in order of writing:

| Address | Value | Note |
|---|---|---|
| `0x6c` | `0xffffffff` (diag `0x3ff`) | |
| `0x60` | `0xffffffff` | agrees |
| `0x69` | `0` | PROM only |
| `0x61`, `0x62` | `0` | agree |
| `0x63` | `0x402413` (diag `0x401013`) | a mode word: the builds differ in bits 10, 12 and 13 |
| `0x65` | `3` (diag `0x201`) | |
| `0x64` | `1` | agrees |
| `0x6d` | `0xffff01` | agrees |
| `0x67` | `0x8000` (diag `0`) | |
| `0x68`, `0x6b` | `0` | agree |
| `0x66` | `0x100070` | agrees |
| `0x72` | `5` | agrees |
| `0x73` | `0x27f800` = 1279 << 11 | agrees; 1279 is the last pixel of a 1280-wide screen, so the x clip limit in the same fixed point as `0x20` (inferred) |
| `0x74` | `0xffc00` = 1023 << 10 | agrees; 1023 is the last line of a 1024-line screen, so the y limit (inferred; note the shift 10, not 11) |
| `0x6a` | `0x44` | the diagnostic build writes a different value (the project's microcode stepping model, `tools/ge7-step.py`, computes `0x807d` from the diagnostic image; no host read or emulator confirms it, so the value is **inferred** and the role of `0x6a` is unknown) |
| `0x6e`, `0x70`, `0x71`, `0x7b`, `0x7c`, `0x7d`, `0x7e` | `0` | |
| `0x46` to `0x49`, `0x4c` to `0x4f`, `0x52` to `0x55` | `0` | three groups of four |

Eleven addresses (`0x60`, `0x61`, `0x62`, `0x64`, `0x66`, `0x68`, `0x6b`, `0x6d`, `0x72`, `0x73`, `0x74`) are written the same by the PROM build and the diagnostic build; four of them (`0x61`, `0x62`, `0x68`, `0x6b`) are zero, so seven non-zero values agree. The values are reset or configuration data for the raster engine, so a model that
reads them back should return them after INIT; the bit fields of `0x63`, `0x65` and `0x66` that GL state tokens set (blend, logic op, dither, shade model, depth function and test, stencil) are in [arithmetic.md](../../platforms/express/arithmetic.md#mode-word-fields), read from the GL core's token operands; `0x67` is the pixel-DMA direction word (rows above) and `0x6d` the line-stipple word ([line draw](../../platforms/express/pipeline.md)), both **inferred**; the remaining bits of each, including the bits the two builds differ in, are **unknown**, and a reset value must not be taken from them (a register read after firmware initialisation is not a reset value).
The `0x5f` write is paired with the condition-11 sequencer word in 13 of the 14 places the full `ge7.bin` uses that condition, so it is the flush
that waits for the output FIFO ([microcode.md](../../platforms/express/microcode.md)); inferred.

## What each stage does to a pixel, from the GL core's tokens

This is the behaviour a model has to reproduce, in the order of the Technical Report's pipeline. Each statement is **inferred** from
the token names in the GL core and the report's text; the operand formats are in the token list.

1. **Iteration.** Lines and triangles arrive as start values and slopes; a pixel is produced for every integer step. Colour is 8-bit
   RGBA or a 12-bit index; depth is 24 bits. Shading mode (flat or Gouraud) is the shade-model token.
2. **Pixel operations.** Blend factors (two tokens), logic op (one), fog (an enable and a six-word parameter token), dither (one),
   texture-environment and a texture span token (the GR2 GL core has texture fallback span code that writes through its own tokens).
3. **Update tests.** (Flat primitives meet them like any other; [flat-primitives.md](../../platforms/express/flat-primitives.md).) Scissor, the window tests (screen masks and clipping ID, set up by the window system through other tokens), depth
   test (enable, function, mask) and stencil (enable, function, mask, operation).
4. **Write.** The pixel write mask token masks the framebuffer planes; the draw and read buffer tokens select front or back and
   the colour or Z or overlay set.
5. **Clears.** Colour, depth and stencil clears are single tokens that fill the window area; the GL core brackets them with the dither token.
6. **Pixel transfers.** DrawPixels, ReadPixels and CopyPixels use the pixel tokens (unpack, pack, copy), with an optional kernel DMA path
   through the MC.

## Grades

**Established**: nothing in this page is read from a raster-engine register. The facts established are the published chip description,
the NetBSD bank base addresses as a driver comment (the registers inside those banks are unknown, see [registers.md](registers.md)), the RE3-count branch in the diagnostic program, the revision byte's path from the microcode's shared-RAM word to the board record, and the values the console microcode writes. **Inferred**: the absence of host accesses (negative search, base-pointer forms not excluded), the engine count reading, the register widths, how state reaches the engine. **Unknown**:
the register layout, reset state, the meaning of most of the addresses the microcode writes (the values are in the table above), the framebuffer bank packing.
The open questions and the routes tried are in [questions/re3.md](../../questions/re3.md).

## Reset values

Unknown: the register contents after power-on or after the graphics reset are not stated by any program; would be settled by reading the register banks straight after power-on (hardware only, not planned), and no shipped program reads them at all. What the microcode writes at start-up is a configuration, not a reset value: the console `INIT` routine and the GE7 reset routine write the mode words and the clip limits listed in [the INIT table](#addresses-the-microcode-writes) (for example `0x63` = `0x402413`, `0x66` = `0x100070`, `0x73` = `1279 << 11`, `0x74` = `1023 << 10`), and the two builds disagree on some of them. A register read after firmware initialisation is not a reset value. The framebuffer contents after power-on are likewise unspecified; the PROM clears the screen with a full-screen box token.

## Plane packing and bank interleave

What the IRIX diagnostic's chip-location code says about where a pixel's planes live (moved here from the open-question list). The routines compute a failing chip from the pixel position; they are software expectations of the board's wiring, not reads of a register, so every statement is **inferred** unless it is a plain consequence of the code.

- **Column interleave.** Pixel column `x` goes to bank `x mod 5` (five banks, for colour, auxiliary and clip-ID planes alike); `x / 5` is the position within the bank. [source] `report_pix_loc`, `report_aux_loc`, `report_cid_loc` in the diagnostic's bit-plane test.
- **Colour planes on the Indigo board** (board revisions below 4): per bank, three memory boards ("slots" 0 to 2, the three fields of board port 3) each hold 8 colour bits as two 4-bit chips: slot 0 bits 7:0 (low nibble chip, high nibble chip), slot 1 bits 15:8, slot 2 bits 23:16. An 8-bit board has slot 0 only, which fits the port-3 values for the XS ([host contract section 4](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant)). Total 5 banks x 3 slots x 2 chips = 30 chips for 24 planes.
- **Auxiliary and clip-ID planes:** 4 bits per bank each, in one chip per bank per plane set (separate parts on the Indigo board).
- **Z buffer:** bank = `x mod 5` plus 5 times the low bit of `x / 5`, so ten banks A to J interleave over pairs of five columns. Each bank has four chips in two pairs; bit 8 of `y` picks the pair, and within a pair one chip holds Z bits 15:0 and the other bits 23:16. The diagnostic's within-chip address is row = `((y & 0x1f8) << 2)` OR the low two bits of `(x/5) >> 6`; column = `((y & 1) << 7) | ((y & 6) << 4) | (((x/5) & 0x3e) >> 1)`. The row and column are printed in debug output only, so they are the diagnostic's own model of the DRAM address, not a hardware read.
- **Later boards** (board revisions 4 and above, Indy and Indigo2) use different parts and numbering: three 8-bit chips per bank for colour (bits 7:0, 15:8, 23:16 at bank, bank + 5, bank + 10), and the Z chips by `bank * 2`. Another board generation (revisions 5 to 8) splits even and odd lines between two raster boards; not the Indigo's topology. The IP22 build also computes a VRAM row `((y >> 1) & ~3) | (((x/5) >> 6) & 3)` and column `((y & 1) << 8) | ((y & 6) << 5) | ((x/5) & 0x3f)` for colour planes, not printed.

Still **unknown**: how the single-buffer, double-buffer and colour-index modes assign the 24 image planes within the 5-way interleave (12-bit halves per buffer, the dithered 4-4-4 form), which planes are the stencil bits, and the real bank-select address bits. Would be settled by the board-level RAM address wiring (the Indigo's own board set is not held; the GR4 and VB-3 schematics are another topology) or by a read-back of one pixel's planes through the diagnostic's per-plane read source. The Technical Report gives only the plane counts.

## Interrupts and finish flags

No shipped program uses an RE3 interrupt or reads an RE3 register, and none is known to exist; whether the chip has an interrupt output is unknown. The RE3 is driven by the geometry engines. Completion is seen by the host through the HQ2 finish flags, which microcode sets after it has issued its RE3 writes; that a flag may rise only after the RE3 pipe has taken the preceding commands is inferred from a wait on the output FIFO (condition 11) before the `0x5f` write ([arithmetic.md](../../platforms/express/arithmetic.md#finish-flags-and-the-read-port)). See [HQ2 interrupts](../hq2/README.md#interrupts).

## DMA

No shipped access shows the RE3 mastering a bus (inferred). Pixel and Z-buffer transfers between the host and the framebuffer run as: the host queues a board command, the MC moves words through the HQ2 `GEDMA` port ([HQ2 DMA](../hq2/README.md#dma)), and a geometry-engine routine moves them between shared RAM or the data port and the RE3, writing the rectangle edges and a direction word to the RE3 first (`0x20`, `0x21`, `0x24`, `0x25`, `0x23`, `0x5f`, and `0x67` = `0x180000` for a write into the bitplanes, `0x100000` for a readback; [the table above](#addresses-the-microcode-writes)). The diagnostic's host-to-RE3, shared-RAM-to-RE3 and RE3-to-shared-RAM DMA tests exercise those three routines; each waits for finish flag 1. The word layout the host sends, the packing codes and the descriptor are in [host contract section 3](../../platforms/express/host-contract.md#3-pixel-dma-gr2_dmao) and [x-server-tokens.md](../../platforms/express/x-server-tokens.md#image-write).

## Byte order

The RE3 sees 32-bit values from the geometry engines; its register words have no byte structure. Host pixel words carry byte 0 in the most significant byte (inferred, [host contract section 12](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus)), so a little-endian memory image of packed pixels needs a per-word swap or the MC's descriptor bit, whose existence is unknown. The framebuffer's own byte order is not visible.

## Error behaviour

No shipped program reads an error from the RE3, and none is known. What it does on an iterator overflow, a coordinate outside the screen or a command it does not know is unknown: the geometry engines saturate colours and clamp device coordinates to plus or minus 2047 before the hand-off ([arithmetic.md](../../platforms/express/arithmetic.md#re3-iterator-and-register-formats)), and no shipped program sends a deliberately bad value. Would be settled by a register capture with a deliberately overflowing slope (unknown final; no hardware measurement is planned). Pixel-update tests are all-or-nothing: clipping masks, clip ID, Z and stencil must all pass for the framebuffer and Z write ([What it is](#what-it-is)). Whether the update tests apply to every command word is open ([questions/re3.md](../../questions/re3.md), item 6).

## Timing and ordering

- **Clock and depth:** 50 MHz, a pipeline of 25 to 40 stages by mode [public].
- **Register write order** from the geometry engines (the polygon set-up writes edges, then command-independent words, then four colour banks, then `0x5f` last) is in [arithmetic.md](../../platforms/express/arithmetic.md#set-up-and-the-hand-off). The `0x5f` write is the flush: paired with a wait on the output FIFO in 13 of 14 uses (inferred).
- **Fill rate:** the Technical Report says the engine uses the full video RAM bandwidth for every fill mode, with Z at twice the framebuffer bandwidth; no per-mode rate is given. Unknown; would be settled by timing a clear against a frame counter on a board.
- **Host ordering:** read-back results are valid only after the finish flag, and a host never writes the RE3 directly ([host contract](../../platforms/express/host-contract.md#finish-flags-and-the-finish--sync-mechanism)).

## Revision differences

- **RE3 revision byte.** The microcode writes the low byte of shared word `+0x1ffe0`; (the word is in the GE7 shared RAM; registers.toml `revision_word`) the kernel copies that byte into the board record (record offset 32) in two places, `Gr2Start` (just before it stores 2 to the ready word `+0x1fffc`, `gr2.o`) and `gr2_earlyinit` (when the ready word already reads 1, the PROM having loaded the microcode), **established** [binary] from the decompiled listings; `gfxinfo` decodes the low nibble 1 to 4 as RE3 revisions A to D, 5 as RE3.1 rev A, anything else unknown. Captured: XS24 and one IP12 Elan print D and C; some XZ postings print unknown ([host contract](../../platforms/express/host-contract.md#the-other-revision-read-backs-gfxinfo-prints)).
- **Count per board:** one on every board known; the diagnostic reports two for an eight-engine revision 4 or later board, and for older boards reads bit 5 of board port 0 for a count of one or two (the [clock page](../clock/README.md#port-bit-roles) lists that bit; the meaning of it, and whether such a board shipped, is unknown). Would be settled by the board revision byte description or a capture from an older board: the code that prints the count (`print_hinv`) shows only the branch.
- **Behavioural differences between revisions A to D and 3.1:** unknown; no source or capture compares them. Would be settled by the vendor chip data sheet (not held).

## Software expectations

- **GL core:** states the fixed-function pipeline by FIFO tokens only; the stage-by-stage behaviour a model must reproduce is [above](#what-each-stage-does-to-a-pixel-from-the-gl-cores-tokens), with the mode-word fields in [arithmetic.md](../../platforms/express/arithmetic.md#mode-word-fields) and the blend factor codes ([table](../../platforms/express/arithmetic.md#blend-factor-codes)).
- **X server:** draws rectangles, spans, points, clip-ID writes and image transfers through tokens ([x-server-tokens.md](../../platforms/express/x-server-tokens.md)).
- **Diagnostic program:** tests the raster path by tokens, shared RAM and DMA: bit-plane writes and reads of host patterns (all zero, all one, `0x5a5a5a5a`, `0xa5a5a5a5`, an incrementing pattern) over the full 1280 by 1024 screen, auxiliary and clip-ID plane tests, Z-buffer tests, a ten-pixel span from the geometry engines, and the three DMA tests. A read-source selector token chooses bit-planes, auxiliary, Z or clip-ID planes for a read. [source] test names and expected values; a board that returns the written value on every plane passes.
- **Kernel and PROMs:** never touch the RE3; the PROM console routines draw through console tokens only.

## Pixel formats and arithmetic

Framebuffer planes are in [Framebuffer layout](#framebuffer-layout) and [Plane packing](#plane-packing-and-bank-interleave); coordinate (12-bit biased, 11 fraction bits), colour (8.11, 12.11 in index mode), Z (signed 24-bit) and mode-word formats are in [arithmetic.md](../../platforms/express/arithmetic.md#re3-iterator-and-register-formats) and [mode-word fields](../../platforms/express/arithmetic.md#mode-word-fields). Blend, dither rounding, edge ownership and Z compare precision are unknown with routes in [the arithmetic page](../../platforms/express/arithmetic.md#still-unknown-and-what-would-settle-it).

## Algorithms

Blend (two 3-bit factor codes plus a source-alpha test bit), logic op (4-bit code), the 24-to-4-4-4 dither (matrix unknown), stencil (compare, three operations, plane count) and the update-test order are in [arithmetic.md](../../platforms/express/arithmetic.md#summary-by-topic) and [What each stage does to a pixel](#what-each-stage-does-to-a-pixel-from-the-gl-cores-tokens). Line and triangle iteration is a DDA from start values and slopes loaded by the geometry engines; the edge-ownership rule and slope formats are **unknown**. No slope write has been decoded: LINE2I's slope register `0x08` stays unknown because its multiplier words need operand selects no known answer fixes ([microcode.md](../../platforms/express/microcode.md#recti2d-the-values-it-writes)). Would settle it: decoding the multiplier words of the line and triangle routines once the multiplier selects 4, 6 and 7 are fixed, or the RE3 data sheet (not held).

Related part, not evidence for the RE3: the Newport REX3 (Indy) specification, revision 1.0, 13 August 1993 (Library, `graphics/indy`, `erikarn-sgi_indy_rex3.pdf` and `honk-sgi_indy_rex3.pdf`), dithers with a 4 by 4 Bayer matrix chosen by the low two bits of the window x and y ([vendor-derived], section 3.8.2, page 72). That is the same kind of matrix as the software candidate in [arithmetic.md](../../platforms/express/arithmetic.md#the-software-dither-matrix) but it is another chip, so the RE3 matrix and anchor stay unknown. The REX3 specification does not describe any RE3 register, bank interleave, reset value, byte order or timing, so no other unknown on this page changes.

## Errata and driver workarounds

No RE3 erratum or driver workaround is recorded in the IRIX kernel, the PROMs, the diagnostic program, the PROM library source or the public driver. Unknown whether any exist; would be settled by the vendor's chip errata list (not held). One observation that reads like a workaround but is microcode behaviour: the Z-plane DMA routine writes register `0x6b` = 2 before the rectangle and 0 after, and on the readback path a stale right-edge word is left ([table above](#addresses-the-microcode-writes)).

## Board wiring

- **GR2 board position:** the RE3 is `U64` on the Indigo's GR2 board (rev A) in the diagnostic's failure reports; the framebuffer chips are the VM2 boards' (`U` numbers per bank and nibble in the diagnostic's location table), the Z buffer's the ZB4 board's, the auxiliary and clip-ID planes the GR2 board's [source]. Later generations: `U23` on the GR3 board, `U20` and `U16` (even and odd lines) on the RU1 raster board; neither is the Indigo's.
- **GR4 board schematic** (Indy Elan, a different topology): a single sheet named "RE3 ASIC", three ZRB1 sheets, one RB1 sheet and two Z-buffer sheets for banks A to J [vendor-derived]. The Indy sheets name the Z banks A to J, the same ten as the diagnostic's interleave above.
- **Host window:** three register banks at `+0x6c200`, `+0x6c280` and `+0x6c600` per NetBSD's map ([The host window](#the-host-window)); no RE3 interrupt pin is used by software ([Interrupts](#interrupts-and-finish-flags)).

## Open items

- **Plane packing**: partly answered in [Plane packing](#plane-packing-and-bank-interleave); the rest is unknown with the route given there.
- **RE3 count on older boards**: the diagnostic reads bit 5 of the board's first revision byte as two render engines when set (revisions below 4); whether the board does what that code expects is unknown, route in [Revision differences](#revision-differences).
- **The window at `+0x6c1c0` to `+0x6c1fc`**: not an RE3 register. NetBSD labels two chips there; the flat-panel I2C controller sits at `+0x6c1c0` on the later hosts ([ip22-startup.md](../../platforms/express/ip22-startup.md)). The Indigo diagnostic's heavy use of the range is recorded on the [XMAP5 page](../xmap5/README.md#adjacent-window-0x6c1c0-to-0x6c1fc).

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [The host window](#the-host-window) |
| reset values | Unknown: the register contents after power-on or the graphics reset; would be settled by reading the register banks straight after power-on (hardware only, not planned) ([section](#reset-values)) |
| bring-up sequence | [Host contract: boot sequence](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order) |
| interrupts | [Interrupts and finish flags](#interrupts-and-finish-flags) |
| DMA and descriptor formats | [DMA](#dma) |
| byte order | [Byte order](#byte-order) |
| error behaviour | Unknown: what the chip does on an iterator overflow, an off-screen coordinate or an unknown command; would be settled by a register capture with a deliberately overflowing slope ([section](#error-behaviour)) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| algorithms | [Algorithms](#algorithms) |
| errata and driver workarounds | Unknown: whether any RE3 errata exist; would be settled by the vendor's chip errata list, not held ([section](#errata-and-driver-workarounds)) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Cold read

Last read at 8f49b1f2b349 on 2026-12-24: 2 gaps fixed, 4 hardware-only, 8 model approximations listed below.

- The microcode is stored and read back, not run (QEMU `gr2.rst`, Model limits), so the writes in the tables above do not drive the model's RE3. Its register layout is the engine's own, not the hardware's (iris `crates/sgi-gr2/docs/provenance.md` at the pinned `9cfac1c725a9`).
- The model draws by interpreting command words, not through the microcode's register writes. Slot 354 stippled lines are taken and not drawn, and commands outside the console, X 2D and shipped GL sets are not modelled.
- The revision word at `0x1ffe0` is not written, so `gfxinfo` would print an unknown RE3 revision (`gr2.rst`, The probe). The captures on this page print D or C.
- The model decodes `0x6c200` to `0x6c2ff` and `0x6c600` as RE3 registers and data port; this page gives only the bank base addresses and leaves their extents unknown.
- A register read in the model returns the last CPU or HQ2 write cut to the model's per-register mask (indices 0 to 3 and 63 read 0; packed colour, packed XY and HQ2 mode-word writes also set their component registers), after the engines go idle; `0x6c280` and `0x6c600` are the data port, which during a host-read stream returns the latched pixel instead, and the read advances the stream (iris `iris-gr2/src/board.rs` `re3_read` and `re3.rs` `write_reg`, `REGMASK`, at `9cfac1c725a9`). Hardware read-back is unknown.
- Every reset value in the model is an approximation.
- The eight-engine board (two RE3s) is not modelled, so the two-RE3 branch has no model.
- An engine fault, or a host wait over 30 s, stops the machine. Hardware has no such stop, and its error behaviour is unknown.
