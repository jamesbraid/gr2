# Express: how fog reaches the board and where it is applied

Question: is fog applied per pixel after blending, what is the fog factor's format, which tokens carry the fog colour and density, and what do the EXP and EXP2 tables do? What the host side of the shipped OpenGL core and the 6.5 GE7 microcode settle, and what stays unknown. Companion pages: [arithmetic.md](arithmetic.md) (the exponential table, mode words), [pipeline.md](pipeline.md) (slots 39 and 40), [flat-primitives.md](flat-primitives.md), [devices/re3](../../devices/re3/README.md).

Grades as in [AGENTS.md](../../AGENTS.md). Sources, all [binary] and software expectations: `usr/gfx/ucode/ge7.bin` of the IRIX 6.5 base media (SHA-256 `085d9e92...4729`); the o32 GL core `usr/gfx/arch/IP12GR2/libGLcore.so` (`db8d0331...3487`; addresses below are its virtual addresses; the n32 build `8dd07de0...` carries the same two functions with the same stores and constants, compared by their store sequence and `ldc1` constants only). Microstore addresses are "GE7 n".

## Answer

| Question | Answer | Grade |
|---|---|---|
| Which token carries fog? | HQ2 slot 39 (`+0x4209c`) takes one word, 1 when fog is on and usable, else 0. Slot 40 (`+0x420a0`) takes six floats: a mode, two numbers, and the fog colour red, green, blue. | established |
| Does the host program an RE3 register for fog? | No. The GE7 routines behind both slots (GE7 2743 and 2753) write no RE3 address; they store the six words in GE7 state. | established |
| Where is fog applied? | In the GE7, once per vertex, to the vertex red, green and blue (alpha untouched), before the colours reach RE3's set-up: `c' = f * c + (1 - f) * fogcolour`. RE3 then interpolates the fogged colours like any Gouraud colour. | inferred (static reading of GE7 4135 to 4155 and the data flow into the set-up routine) |
| Per pixel after blend? | No on this path. Fog is per vertex and happens before RE3's blend stage, so blending sees the fogged source colour. The Technical Report's "fog and haze attenuation" stage of the pixel-operations block is not programmed by the GL core. Whether that RE3 stage can be driven by anything else: unknown. | inferred / unknown |
| Format of the factor | A binary32 value `f` in 0 to 1, 1 meaning unfogged. EXP and EXP2 read the 63-entry table of [arithmetic.md](arithmetic.md#ge7-number-format) by a clamped index with linear interpolation; LINEAR clamps a product of two floats to 0 and 1. | inferred |
| Iterator | None for fog itself: the factor is folded into the three vertex colours and rides the colour iterators. | inferred |
| Which primitives are fogged | Triangles, quads, polygons, strips, lines, the raster position (so a fogged bitmap colour) and points read the saved words. For points, the GL point routine (GE7 13570 to 14086) branches with cond 8 at GE7 13606, 13633 and 13673 to 14082, which flows into 14087 (it loads state `0x26` and `0x27`) and runs the same fog dispatch, fog-colour blend and write-back as the triangle block; it writes RE3 `0x41` and `0x42` inline (14100 to 14104). | established (readers and branches), inferred (consequence) |

## The host side

`__glExpEnableFog` (`0x0da4c430`) stores to slot 39: 0 if the byte at `+3105` of the context is non-zero (meaning not traced, inferred: fog is unusable in that drawable), else 1 when bit `0x20` of the enable word is set. Established.

`__glExpPassFog` (`0x0da4c464`) reads the fog mode (`+1492`) and stores six words to slot 40, in this order (fog colour red, green, blue are at `+1496`, `+1500`, `+1504`; `+1512` is the density, `+1516` and `+1520` the start and end distances):

| Mode of the GL state | Word 0 | Word 1 | Word 2 | Words 3 to 5 |
|---|---|---|---|---|
| GL_LINEAR (`0x2601`) | 0 | end | 1.002 / (end - start), as a double divided then narrowed | red, green, blue |
| GL_EXP (`0x800`) | 1 | density x 0.18046425546276915 | 0.0 | red, green, blue |
| GL_EXP2 (`0x801`) | 2 | density x 0.42481084668681557 | 0.0 | red, green, blue |

The three double constants sit in the context's read-only data at the GOT slot `gp - 32688` plus `-25152`, `-25144` and `-25136` (read with [tools/elf-words.py](../../tools/elf-words.py)). Any other mode value stores nothing. Established [binary].

The constants have a meaning against the microcode's table. With `a` = 0.08658224285, the step of the table `exp(-a i)` ([arithmetic.md](arithmetic.md#ge7-number-format)), `1 / (64 a)` is 0.180464 and `sqrt(1 / a) / 8` is 0.424811. So the GL core sends the density already divided by 64 and by `a` (EXP) or by the square root of `a` over 8 (EXP2). Established for the arithmetic identities, inferred for the reading that the board squares word 1 and multiplies by 64 for EXP2 (the constant 64.0 is `K[0x4e]`, read by the fog token's routine at GE7 2760).

The 1.002 in the linear slope makes the product slightly exceed 1 at the start distance, which the clamp then brings back to 1.0. Inferred.

## What the board stores

GE7 2753 to 2767 (slot 40) reads the six operands and stores five state words and a sixth: state word `0x26` gets the mode minus one (so -1, 0 and 1), `0x27` word 1 (multiplied by 64.0 on the exponential paths; the squaring for EXP2 is inferred as above), `0x28` word 2, and `0x29`, `0x2a`, `0x2b` the fog colour. Established [binary] for which words are stored in which order (the five stores at 2763 to 2767 follow the bus words), inferred for the multiplication, because the multiplier selects 4 and 7 are open points ([microcode.md](microcode.md#the-data-path)). Slot 39's routine (GE7 2743 to 2751, one word) has no store and selects no fogged path: its branches are the generic operand-read scaffolding.

## Where the words are read

Words that load state address `0x26` (and `0x27`) before reading: GE7 2753, 4139, 4157, 4175, 6809, 6830, 6851, 6872, 6893, 14087, 15110, 24472, 26291, 29491, 29509, 29527, 29545, 30763, 30781, 30799 and 31354 (found by scanning every control `0x11`, `0x12`, `0x13`, `0x31`, `0x32`, `0x33` word whose field is `0x26` to `0x2b`). The first block, GE7 4135 to 4190, is one vertex of a triangle three times over (shared RAM windows 0, 1 and 2):

1. 4135 to 4140 sum four products of the vertex's eye-space coordinates (RAM word `0x39` to `0x3c`) with state words `0xb9` to `0xbc`, giving the distance `d`. What fills `0xb9` to `0xbc` (a row of a matrix token) was not traced: inferred.
2. 4141 to 4145 dispatch on the stored mode (three branches). The linear path (GE7 4206 to 4209) computes (state word `0x27` plus d) times state word `0x28`, then clamps with `FMAX` against `K[0x40]` = 0.0 and `FMIN` against `K[0x49]` = 1.0. The exponential paths (4192 to 4205) square `d` (EXP2 only), multiply by state word `0x27`, clamp to `K[0x40]` = 0.0 and `K[0x4d]` = 63.0, convert with `FIXA` to an index `n` and `FLOATA` back, take the fraction, open and close a shared-RAM window with the cond 14 and cond 15 words, and linearly interpolate two consecutive table entries (4199 to 4203). Which branch is which mode was not separated: inferred from the shape.
3. 4147 to 4155 form `f * c + (1 - f) * fogcolour` for red, green and blue with the fog colour read from state `0x29` to `0x2b`, and write the three results back to the vertex's colour words (RAM word `0x23` to `0x25` for the first vertex, `3` to `5` of windows 1 and 2). The triangle set-up routine (GE7 3157) reads those colour words when it writes the colour banks to RE3 (`0x4c`, `0x4d`, ...). Inferred for the data flow.

The clamp of the index to 63.0 makes the last interpolation read words 63 and 64 of the constants block, which are both 0.0 (word 62 is exp(-62 a), `0x3b98cbf8`). So the factor falls linearly from 0.00466 at index 62 to exactly 0.0 at 63 and stays 0.0 beyond: a fully fogged pixel is the fog colour, not 0.47 per cent of the vertex colour. Established [binary] for the table words, inferred for the interpolation reading.

## What stays unknown

- Whether RE3's own fog and haze stage can be enabled: no shipped program writes a fog register, and the host window for the register banks is untouched ([questions/re3.md](../../questions/re3.md)).
- The sign and origin of `d` in the linear path (eye-space distance versus its negative), which decides whether `end + d` or `end - d` is the right reading; the arithmetic is stated as the routine does it.
- Point fog: the path is in the table above. Which flag line (BRCOND `0x95`) selects it at the cond 8 branches is unknown.
- EXP2's exact scaling, pending the multiplier select question.

Board test that would settle the per-vertex claim: draw a large triangle with fog on, GL_LINEAR, red at one vertex and blue at the others, with the fog start inside the triangle's depth range, then read back a scanline. A per-vertex model gives a straight blend between the fogged vertex colours; a per-pixel model gives a visible curve where the fog factor leaves 1.0 inside the triangle.
