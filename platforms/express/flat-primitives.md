# Express: do points, spans, bitmaps and pixel writes meet the update tests?

Question: for a flat primitive (a point, a rectangle or span fill, a bitmap or glyph, a DrawPixels row) does the board skip the depth test, the stencil test and blending, or do the four update tests of the raster engine apply to every pixel? What the shipped GE7 microcode and the host drivers settle, what they leave to the raster engine, and the experiment that would close it. Companion pages: [arithmetic.md](arithmetic.md) (mode words), [pipeline.md](pipeline.md) (token catalogue), [x-server-tokens.md](x-server-tokens.md), [devices/re3](../../devices/re3/README.md).

Grades as in [AGENTS.md](../../AGENTS.md). Sources, all [binary] and software expectations, not hardware measurements: `usr/gfx/ucode/ge7.bin` of the IRIX 6.5 base media (SHA-256 `085d9e92...4729`); the o32 GL core `usr/gfx/arch/IP12GR2/libGLcore.so` (`db8d0331...3487`, addresses below are its virtual addresses; the n32 build `8dd07de0...` has the same functions and was not compared line by line); the X driver `gr2.so` (`eb5aa0c9...`). The routine reach lists come from a reach search over the GE7 program (its built-in check covers the lists quoted here), the jump tables from the ELF data words.

## Answer

| Claim | Grade |
|---|---|
| No microcode routine for a flat primitive writes RE3 `0x65` (depth mode) or `0x66` (stencil mode): not the X point, rectangle, span, line, stipple, glyph and mono-image tokens, not the GL bitmap routine, not the DrawPixels rows. The routines that do are the state tokens, the clears, the X start-up reset, the per-context save and restore tokens and one token (slot 215, GE7 26370) whose sender is not in the catalogue. So nothing in the microcode turns the depth or stencil test off for a flat draw. | established under the sequencer model (cond 5 a jump, cond 1 a delay slot, a stall ends a routine), which [microcode.md](microcode.md) grades inferred |
| The flat-primitive routines that write `0x63` are the X pixel-mode, draw-state, stipple tokens (slots 310, 313, 331, 332), the GL bitmap routine (it rewrites the word around the draw and restores it from the saved copy) and FastCopyPixels. Each X token changes one bit field (below); none is a blend or logic-op bypass that can be read from the words. | software expectation (list); the bitmap routine clears bits 14 and 17 of `0x63` for the draw (inferred, not run) |
| The GL core sends bitmaps to the board with the depth test, the stencil test, blending, fog, dithering and the logic op enabled. A bitmap with the depth or stencil test on takes the slow path only when the matching buffer exists and the hardware-depth or hardware-stencil flag is clear; with no buffer it takes the hardware path. | software expectation ([bitmaps](#gl-bitmaps)) |
| The GL core sends DrawPixels and CopyPixels rows to the board with stencil and dithering enabled, and never with the depth test, fog, the alpha test or texturing on: those fall to the generic software path. The rows also go to the board with plain blending and the logic op on unless a feature word in the [pixel picker](#gl-drawpixels-and-copypixels) is non-zero. | software expectation for the rejects ([pixels](#gl-drawpixels-and-copypixels)); plain blending and the logic op on the hardware path inferred (the feature words are unsettled) |
| After the X server's start-up reset the depth test, stencil test and blend enable are off, the factors are ONE and ZERO and the logic op is COPY, and no X drawing token turns any of them on. | software expectation for the reset values, inferred that this is the state X draws in ([X](#x-server-and-console-primitives)) |
| Therefore the four tests apply to a flat primitive exactly as enabled in the mode words: a model should evaluate them uniformly for every command, with no per-primitive skip. The driver would produce wrong GL output for bitmaps with depth or stencil on if the board skipped the tests; the DrawPixels exclusion of the depth test is the one place a driver avoids relying on the board. | inferred |
| Whether the raster engine itself ignores a test for some command words (`0x5f` = 0, 2, `0x200000`) or for the pixel-transfer address mode (`0x67`) | unknown, an RE3-internal property: [experiment](#what-would-settle-it) |

## What each routine can write

The set of RE3 addresses a GE7 routine can write on any branch (6.5 `ge7.bin`; the word after the closing stall counts). Routine start is the GE7 microstore address the HQ2 slot reaches ([hq2-slot-table.md](hq2-slot-table.md)). The over-approximation takes every conditional branch both ways.

| Primitive | Slot (GE7) | RE3 addresses written |
|---|---|---|
| X point list | 303 (32514) | `08 00 21 22 5f 20` |
| X rectangle list | 304 (33026) | `00 08 21 23 24 25 5f 20` |
| X span list | 305 (33282) | `08 21 22 00 5f 20` |
| X line, point and arc forms | 301, 307, 335 (31746, 31835, 35074); 353 to 357 (32770, 32002, 32258) | `20 21 08 00 5f 22`; 354 writes `20 6d 21 08 00 22 5f` ([pipeline.md](pipeline.md#thirteen-tokens-per-command)) |
| X stipple and glyph fills, mono images | 323 to 326, 346 to 348, 349 to 352 (33310 to 35881) | `00 08 67 20 23 24 25 5f 21 5e (4b)`; no mode word |
| X stipple state | 308, 310, 311, 312, 313 (33596, 33582, 33656, 33640, 33589) | `60`; `63`; `6e`; `6f`; `63` |
| X image write, read and rectangle copy | 338, 340, 342, 344 (35330 to 35514) | `08 20 21 25 23 24 67 5f 00 (22)`; no mode word |
| X pixel mode | 331 (33545) | `63` |
| X draw state | 332 (33552) | `60 6b 63 40 41 42` (colour in `40 41 42`) |
| X write mask | 309 (33603) | `62` |
| X clip-ID value | 336 (33617) | `69` |
| X reset (the `[S300 <- 0]` of `expInitHW`) | 296 to 300 (32811) | every mode word, see [below](#x-server-and-console-primitives) |
| GL point list | 285 (13711), 360 (13570) | `64`; `08 00 21 20 22 40 41 42 5f 43 45 44 64 25 24 23` |
| GL bitmap, size classes | 396, 397, 398 (24072) | `00 08 24 23 25 20 21 67 6f 5f 63 5e 68 4b 43 4a 57 56 45 44` (slots 105 to 114 start the same code at 23854, 23974, 24164) |
| GL DrawPixels unpack rows | 179, 181 to 185 (26667 to 27138) | `56 57 67 21 20 08 00 23 24 5f 25 5e 4b 71 22` and variants with `6e 6b 64 22`; no `63 65 66` |
| GL FastCopyPixels | 186 (26537) | `63 67 20 00 08 21 25 23 24 5f 6b 56 57 5e 4b 71 22 6e` |
| Slot 215 (no sender found) | 215 (26370) | `69 65 63 20 21 00 08 25 23 5f 24 6b 6e 56 57 67 5e 4b 71 22` |
| Clears | 160, 161, 260 (25145, 25322, 25115) | `63 64 65 60 61 66 7b 7c 00 08 40 41 42 69 20 21 23 24 5f 25` (they set the test modes for the fill) |

The GL point path (slots 285 and 360) writes no mode word except `0x64`, so it draws under the context's depth state like lines and triangles. A model that treats points differently from triangles for the depth test has no support in the microcode.

### The bitmap routine and `0x63`

Inside the bitmap routine (GE7 24072) the word at 24015 writes `0x63`. By the tap rule ([microcode.md](microcode.md#the-re3-output-path): an RE3 write takes the result from two words earlier), that value is the ANDNOTA (`0x25`) at 24013 with ALUA = 5 reading `K[0x85]` = `0x24000`, so the routine clears bits 14 and 17 of the shadowed `0x63` for the draw. The word at 24056 writes it back from the saved copy (state word 5, the same shadow the blend, logic-op, dither and shade tokens keep) after the draw command `0x5f`. This is inferred and was not run: the stepping model does not model the shadow read. The shared bitmap draw also writes `0x67` and `0x6f` before `0x5f`. The other bits of the bitmap's `0x63` are not shown, so the uniform blend, logic-op and dither treatment for bitmaps is not shown either.

### X tokens and `0x63`

GE7 33545 to 33551 loads `K[0xab]` = `0x100f`, shifts it left 10 (a mask of `0x403c00`), clears those bits of the shadow and ORs in the operand shifted left 10, then writes `0x63`. Software expectation [binary] for the mask and the clear; inferred for the operand's role: the operand is the window code (4, 8, 9, `0xb` to `0xe`, with `0x1000` set) from [x-server-tokens.md](x-server-tokens.md#the-preamble-every-drawing-function-sends), so bits 13:10 of `0x63` hold the pixel-mode code and bit 22 the `0x1000` flag. That fits the reset value `0x402413` (bits 13, 10 and 22 set: code 9 with the flag). The bits 3:0 (logic op), 6:4 and 9:7 (blend factors), 15 (shade), 19 (dither) and 21 (the alpha-over case bit, [arithmetic.md](arithmetic.md#mode-word-fields)) survive a pixel-mode token. Slot 313 (GE7 33589) likewise clears bit 14 and sets it from operand bit 0 (one-word runs of the stepping model on a zero and on the reset shadow); the senders are the stippled and opaque-stippled fills and `expDrawOpaqueMonoImage`, so bit 14 is inferred to be a pattern or stipple enable. Slot 310 (33582) replaces a low field of the word from RAM0 word 4; its role is unknown.

## GL bitmaps

`__glExpRenderBitmap` (`0x0da45c00`) sends a bitmap to HQ2 slot 396, 397 or 398 (`+0x42630` to `+0x42638`; the slot depends on the packed word count, up to 9, 17 or 32 words) with the width and height word, four floats from the bitmap record, a 1, and then the packed row bytes to the data port `+0x4277c`. A bitmap of more than four bytes per row or more than 32 packed words goes to `__glExpSlowRenderBitmap` (`0x0da45ebc`). Software expectation [binary].

`__glExpPickBitmapProcs` (`0x0da50c3c`) chooses between the two. The enable word of the context (`+1696`, bits fixed by [`__glim_Enable`](#enable-word-bits)) sends a bitmap to the slow path when any of these hold: lighting (`0x40`), the alpha test (`0x1`), any texture enable (`0xc03f0000`), the word at `+1788` is `0x408` (GL_FRONT_AND_BACK, presumably the draw-buffer selector), the word at `+3092` is not `0x1c00` (meaning not traced), or bit 19 of the word at `+30440` is set while the word at `+1736` is not `0xbf1` (inferred: bit 19 means the blend cannot be done on the board). The depth test (`0x10`) sends it there only if a depth buffer exists (`+3109`) and the hardware-depth flag (`+31565`, the one `__glExpEnableDepthTest` reads) is clear; the stencil test (`0x8000`) likewise with `+3110` and `+31566`. Blending (`0x2`), the logic op (`0x4`, `0x800`), dithering (`0x8`) and fog (`0x20`) are not in the exclusion list. So with a hardware Z buffer the driver relies on the board to depth-test and stencil-test a bitmap's pixels. Software expectation [binary] for the conditions, inferred for "relies on".

## GL DrawPixels and CopyPixels

`__glExpPickPixelProcs` (`0x0da509a0`) selects `__glExpPickDrawPixels`/`__glExpPickCopyPixels` (hardware) or the generic `__glSlowPickDrawPixels`/`__glSlowPickCopyPixels`. It rejects the hardware path for: any texture enable (`0xc03f0000`), fog (`0x20`), the alpha test (`0x1`) and **the depth test (`0x10`)**, then applies the same stencil, buffer and `+30440` rules as the bitmap picker, range checks on the two floats at `+720` and `+724` (likely the pixel zoom factors; not decoded), and four checks that reject when an enable bit (`0x2` blend, `0x4` index logic op, bit 0 of the second enable word at `+1700`, bit 31 of the enable word at `+1696`) is set and a per-feature word (`+5064`, `+5224`, `+4904`, `+5384`) is non-zero. The picker also rejects on the words at `+740`, `+1160` and `+1276` (conditions not decoded here), on `+30640` unless it equals `0x8421`, and on `+30649` when it equals 1. The per-feature words were not traced: their meaning is unsettled (`__glGenericPickPixelProcs` `0x0dab9150` to `0x0dab91a4`), so whether plain blending and the logic op stay on the hardware path is not known. Dithering and the stencil test (with a hardware stencil buffer) do not reject it. Software expectation [binary] for the conditions on the named words; the meaning of the feature words is unknown.

The hardware pixel rows therefore run with stencil and dither as in the context, with blend and the logic op only where the picker's feature-word checks allow it, and never with the depth test. Inferred: the pixel-transfer command takes no per-pixel Z (the driver would otherwise let the Z test through, as for bitmaps), so a DrawPixels row under an enabled depth test goes to the software path, which writes through the spans of the generic core. The microcode agrees that these routines carry no Z-mode write.

## X server and console primitives

`expInitHW` stores `[S300 <- 0]` first ([x-server-tokens.md](x-server-tokens.md#rectangles-spans-points)). Slots 296 to 300 all start GE7 32811. Run on the image (constants only, no operands; the stepping model gives the same values with the unknown flag line low or high) it writes in order: `0x6d` = `0xffff01`, `0x60` = `0xffffffff`, `0x61`, `0x62` = 0, `0x63` = `0xa413`, `0x65` = 0, `0x69` = 0, `0x64` = 1, `0x67` = `0x8000`, `0x66` = `0x100070`, `0x72` = 5, `0x73` = `0x27f800`, `0x74` = `0xffc00`, `0x6a` = `0x44`, `0x6c` = `0x3ff`, and zeros to `0x6e`, `0x6f`, `0x70`, `0x71`, `0x7b` to `0x7e`. Read: logic op COPY (3), blend factors ONE and ZERO (1, 0), the alpha-over case bit (21) clear, dither (bit 19) clear, the flat-shade flag (bit 15) set, depth test enable (`0x65` bits 11:10) clear, stencil enable (`0x66` bit 23) clear. The PROM console image's INIT writes the same except `0x63` = `0x402413` and `0x65` = 3 ([devices/re3](../../devices/re3/README.md#addresses-the-microcode-writes)). Software expectation [binary] for the values written (constants block reads); the bit meanings come from [arithmetic.md](arithmetic.md#mode-word-fields).

No X drawing token writes `0x65` or `0x66` (table above). The X server never sends the GL core's depth and stencil tokens (slots 20, 36, 15, 16; none appears in [x-server-tokens.md](x-server-tokens.md)). So an X draw meets tests that are off. Whether the kernel's context switch ([host-contract.md](host-contract.md)) restores a GL window's depth state on top of that when X draws into a GL window is not traced: unknown.

## Enable word bits

Read from the jump table of `__glim_Enable` (`0x0da89c9c`; table base from the GOT slot `gp - 32688` plus `-21860` for the 3008 to 3058 range and `-21656` for 2881 to 2929): `0x1` alpha test, `0x2` blend, `0x4` index logic op, `0x8` dither, `0x10` depth test, `0x20` fog, `0x40` lighting, `0x800` colour logic op. `__glExpEnableDepthTest`, `__glExpEnableBlendFunc`, `__glExpEnableDither`, `__glExpEnableFog` and `__glExpEnableStencilTest` test `0x10`, `0x2`, `0x8`, `0x20` and `0x8000` directly. Software expectation [binary].

## What would settle it

The shipped software cannot say whether RE3 gates its own tests by command word. Experiment on an Express board (none is assumed available and nothing here was run): in a window with a Z buffer and stencil planes, draw each primitive under a test that must reject it, then read the pixels back.

1. A GL bitmap and a GL point at a depth nearer than the stored Z, with the depth function set to NEVER. A pixel that appears shows the command skips the depth test.
2. The same two with the stencil test on, function NEVER. A pixel that appears shows the command skips the stencil test.
3. The same two with blending on (source alpha 0.5 over a known colour). Pixels equal to the source colour show the command skips blending.

DrawPixels cannot be tried under the depth test (the core refuses the hardware path), so only stencil and blend can be tried there. The reads must follow the finish sequence in [host-contract.md](host-contract.md#finish-flags-and-the-finish--sync-mechanism).
