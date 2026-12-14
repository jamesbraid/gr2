# Express drawing pipeline after the HQ2

How a drawing command travels from the host to pixels on an Express (GR2) board: the FIFO token encoding, which tokens the PROM
console, the IRIX GL core and the X server push, which geometry-engine routine each token starts, and what the raster engine receives.
The chips are described in [devices/hq2](../../devices/hq2/README.md) (command engine, the host side), [devices/ge7](../../devices/ge7/README.md)
and [devices/re3](../../devices/re3/README.md); the survey of boards is [README.md](README.md).

Provenance tags: `[public]` published or public driver; `[binary]` shipped binary, a software expectation (object or image and address
given); `[vendor-derived]` upstream headers (none used on this page). Grades as in [AGENTS.md](../../AGENTS.md).

Binaries read: PROMs 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G); `libGLcore.so` for `IP12GR232` (n32, SHA-256 `b6731da1...`
from the IRIX 6.5 base set) and `IP12GR2` (o32, SHA-256 `8e77dae2...`); the committed disassembly of the GL core under
`libglcore/asm` (it names the same offsets in all but four cases, below); `gr2.so` (the X server's driver, committed disassembly under
`gr2_ddx/asm`); `hq2.bin`, `ge7.bin`; kernel objects of `gr2.a`; the diagnostic program `ide.IP20` (Diagnostics 5.2).

## The path

host stores to the GIO window -> FIFO inside the HQ2 -> HQ2 microcode picks the command and its operand count -> one geometry engine
(or all, for state) runs a microcode routine -> the engine passes parameters to the raster engine (RE3) -> framebuffer and Z (VM2,
ZRB1, RB1) -> XMAP5 (window and colour mode) and the VC1 (display timing and cursor) -> Bt457 DACs. [public] Elan TR 4.

The host writes drawing state and geometry only through the FIFO and never writes a raster-engine register in any shipped program read
(PROM, kernel driver, GL core, X driver, diagnostic program; see [devices/re3](../../devices/re3/README.md)). Inferred [binary]: a
pattern search for stores and loads at `+0x6c200` to `+0x6c7ff` (upper-half load plus offset, and OR-immediate forms) found none in
those programs; base-pointer forms the search cannot see are not excluded.

## FIFO token encoding

The FIFO window is `+0x40000` to `+0x5ffff`. Software never writes it as a plain queue: the address of each store is the command.

- **Slot, bits 10:2 of the offset.** The nine bits index the first 512 words of the HQ2 microstore; the word there is a jump into the
  HQ2 code that handles the command (opcode `0x6000` ORed with a 13-bit target), or the first word of the code itself. Established
  [binary] for the PROM image: its records sit exactly at the slot numbers of the console tokens (401 to 409) and `hq2.bin` has
  the same layout. Read from both images.
- **Operand.** The 32-bit stored value is the first operand; further operands are written to the data port. The PROM's data port is
  **`+0x40000`** (slot 0); the kernel's built-in console image and the X server use **`+0x4077c`** (slot 479); the GL core uses
  `+0x4277c`, `+0x4e77c` and `+0x5277c`, which are the same slot with attribute bits. Software expectation [binary] for each user. Which of
  slot 0 and slot 479 the full HQ2 microcode accepts as a data port is the HQ2 page's question.
- **Attribute bits above bit 10.** The same slot appears with different upper bits for different operand shapes, and the sixteen-word
  attribute jump table at `+0x6a000` has the right size to be indexed by bits 15:12. For slot 99 (vertex): float, four
  components `+0x4298c`, three `+0x4498c`, two `+0x4698c` (bits 15:12 = 2, 4, 6); the same with bit 16 set for short and integer
  components (`+0x5298c`, `+0x5498c`, `+0x5698c`). Colour slot 386: float three `+0x48608`, four `+0x4a608`; bytes `+0x58608`
  and `+0x5a608`. Index slot 254: float `+0x4e3f8`, integer `+0x5e3f8`. Vertex slots have no word in the HQ2 first level
  (slot 99 is empty in `hq2.bin`) and are resolved through the attribute table: in `hq2.bin` its entries for attribute 2, 4 and 6 are
  three different code addresses. Software expectation [binary] for the address forms; the attribute reading is **inferred**.
- **Count and format.** The command engine accepts 16-bit integer, 24-bit integer, 32-bit IEEE and 64-bit IEEE coordinates, packed
  bytes for colour, and converts all to one internal floating-point form. [public] Elan TR 4.1. In the GL core: `Vertex4f`, `Vertex3f`,
  `Vertex2f` store 4, 3 or 2 floats to one address; the double forms convert and store floats (4, 3 and 2 words); the short/integer forms store
  integers (4, 3, 2 words); `Color3ub` stores three words and `Color4ub` four, one per component, as integers 0 to 255. Established
  [binary] `libGLcore.so` `__glexpim_Vertex3f`, `Vertex2i`, `Color3f`, `Color3ub`, `Color4f`, `Indexf`.

## The console tokens

Nine tokens at slots 401 to 409, named by the public NetBSD driver. [public] NetBSD `grtworeg.h`, `grtwo.c`; names are NetBSD's.

| Offset | NetBSD name | Operands (after PROM routine) | Handler in PROM image | GE routine start (PROM image) | In `hq2.bin` |
|---|---|---|---|---|---|
| `+0x40644` | INIT | one word: 0 in 4.0.5D; 4.0.5G writes 0 below board revision 4, 1 at 4, 2 above; the kernel does the same from a table indexed by the board revision, then writes COLOR 0 and a RECTI2D box from (0, 0) to a corner its caller supplies, to blank the screen | yes (slot 401) | 10 | slot 401, GE routine 35931 |
| `+0x40648` | COLOR | one word: the pixel value to draw with (inferred) | yes (402) | 51 | 35979 |
| `+0x4064c` | FINISH | not used by the PROM | none | - | none |
| `+0x40650` | PNT2I | x (token), y (data) | yes (404) | 58 | 35986 |
| `+0x40654` | RECTI2D | x1 (token), then y1, x2, y2 (data) | yes (405) | 69 | 35997 |
| `+0x40658` | CMOV2I | x (token), y (data): set the current position for DRAWCHAR | yes (406) | 107 | 36035 |
| `+0x4065c` | LINE2I | not used by the PROM; NetBSD names it | yes (407) | 89 | 36017 |
| `+0x40660` | DRAWCHAR | see below | yes (408) | 115 | 36043 |
| `+0x40664` | RECTCOPY | see below | yes (409) | 201 | none |

PROM routines are `0xbfc2ccac` (COLOR), `0xbfc2cd68` (RECTI2D), `0xbfc2cdcc` (PNT2I), `0xbfc2ce14` (CMOV2I), `0xbfc2ce5c` (DRAWCHAR) and
`0xbfc2d1fc` (RECTCOPY) in 4.0.5D; 4.0.5G has the same routines at other addresses (token stores at `0xbfc32a94`, `0xbfc32b4c`,
`0xbfc32bb0`, `0xbfc32ca8`, `0xbfc33074`). All six are slots of one function table at `0xbfc54010` (the PROM's text-port interface, the
other four slots being the Bt457 read-mask on and off, the XMAP5 colour table write and the VC1 cursor position and screen-size
helpers). Software expectation [binary], routines read in full. The full `hq2.bin` has no word at slots 403 (FINISH) and 409
(RECTCOPY): the IRIX microcode does not appear to implement RECTCOPY at that token (the GL core copies pixels through other tokens; inferred). The PROM image
has handlers at three further slots, `+0x40684`, `+0x40688`, `+0x4068c`, starting GE routines 245, 287 and 302 (201, 243 and 258 in the
R3000 Indigo PROM's image). Only the first is written by any program read: the R3000 Indigo PROM's pixel-transfer test sends
[slot 417](#slot-417-the-console-images-pixel-transfer); no IP20 PROM does, and nothing writes the other two: unknown.

### The console slots and the routines they start

One row per console slot that `hq2.bin` populates, then one per routine in `ge7.bin`. "Walk words" is the operand count of the slot's HQ2 walk and
"PROM image start" is the same routine's start in the console image the PROMs and the kernel carry ([the slot table](hq2-slot-table.md)). Roles come from the PROM callers above, the
stores the routines make into shared words and the RE3 addresses the stepping model shows them writing ([microcode.md](microcode.md)).

| Slot | Token | Walk words | Starts in ge7.bin | What the slot does | Evidence | Grade |
|---|---|---|---|---|---|---|
| 1 | `+0x40004` | 1 | 30 | The HQ2 word in `hq2.bin` reads one operand and starts GE7 routine 30, which stores nothing and stalls. A finish command: no GL core, IrisGL library or PROM image stores to it by constant, the kernel's `Gr2PcxSwap` stores 0, 1 or 2 to it in the IP20 and IP22 objects (a jump table, set out in the constant-words table below) and a value that was not tracked in the IP12 object; the diagnostic image uses it to set finish flag 2. | `hq2.bin` slot 1, `ge7.bin` routine 30 | software expectation for the walk and start, inferred for the finish role |
| 216 | `+0x40360` | 64 | 24602 | The HQ2 word in `hq2.bin` reads 64 operands and starts GE7 routine 24602, the same routine slot 218 starts with one operand; the routine lies in the pixel copy and clear range 24248 to 25322. No store to this address appears in the 139 GL-core addresses above, the kernel objects, the X driver's token list or the two IP20 PROMs' console routines, so the sender and the meaning of the 64 words are open. Routes tried: the FIFO-store scan of the two `libGLcore.so` builds and of `gr2.o` (`Gr2PcxSwap`, `Gr2ValidateClip`, `Gr2DestroyDDRN`, `Gr2Start`), the X driver's token list and the PROM console routines; not tried: the diagnostic program's own sends. | `hq2.bin` slot 216, `ge7.bin` routine 24602 | software expectation for the walk and start, unknown for the role |
| 401 | `+0x40644` | 1 | 35931 | INIT. One operand, the board class word (0, 1 or 2 by board revision) that the PROMs and the kernel send, then routine 35931 (10 in the PROM image). `Gr2TpSetup` stores the class at 0x150, 0x1c4 or 0x1cc of `gr2_tpucode.o`. | `hq2.bin` slot 401, `gr2_tpucode.o` | software expectation for the walk and start, inferred for the class meaning |
| 402 | `+0x40648` | 1 | 35979 | COLOR. One operand, the pixel value; the routine keeps it as the current drawing colour (51 in the PROM image); the PROM's COLOR routine is at 0xbfc2ccac. | `hq2.bin` slot 402 | software expectation for the walk and start, inferred for the role |
| 404 | `+0x40650` | 2 | 35986 | PNT2I. The token word is x and one data word is y; the routine draws one pixel in the current colour (58 in the PROM image); the PROM's PNT2I routine is at 0xbfc2cdcc. | `hq2.bin` slot 404 | software expectation for the walk and start, inferred for the role |
| 405 | `+0x40654` | 4 | 35997 | RECTI2D. The token word is x1, then y1, x2 and y2 as data; the routine fills a rectangle in the current colour (69 in the PROM image); the PROM's RECTI2D routine is at 0xbfc2cd68. | `hq2.bin` slot 405 | software expectation for the walk and start, inferred for the role |
| 406 | `+0x40658` | 2 | 36035 | CMOV2I. The token word is x and one data word is y; the routine saves the position that DRAWCHAR reads back (107 in the PROM image); the PROM's CMOV2I routine is at 0xbfc2ce14. | `hq2.bin` slot 406 | software expectation for the walk and start, inferred for the role |
| 407 | `+0x4065c` | 4 | 36017 | LINE2I. Four operands, two end points; the PROM never sends it and only NetBSD's `grtworeg.h` names it (89 in the PROM image). | `hq2.bin` slot 407 | software expectation for the walk and start, inferred for the role |
| 408 | `+0x40660` | 25 | 36043 | DRAWCHAR. The token word is the strip width, then six header words and 18 row words on the data port; the routine draws the strip at the saved position in the current colour (115 in the PROM image; the row word bit order and padding are in gr2 commit `60e7086`); the PROM's DRAWCHAR routine is at 0xbfc2ce5c. | `hq2.bin` slot 408 | software expectation for the walk and start, inferred for the role |

| Routine | Token | Slot | What the routine does | Evidence | Grade |
|---|---|---|---|---|---|
| 35931 | INIT | 401 | The console routine entry: it writes RE3 addresses from 0x6c on in the order the PROM image's routine 10 does, zeroing the three groups of four at 0x46, 0x4c and 0x52 and setting the mode and control words at 0x60 to 0x6f and 0x70 to 0x74; the full image's version also reads one operand into slot 0. | `ge7.bin` routine 35931, [microcode.md](microcode.md) READDR table | inferred (register roles come from the known answers) |
| 35979 | COLOR | 402 | The routine entry that takes the host's data word and stores it to the shared word at 0x1d (word 57 of the PROM image's routine 51), the current drawing colour; it writes no RE3 address. | `ge7.bin` routine 35979, checked with a stepping-model run | software expectation for the store, inferred for the colour role |
| 35986 | PNT2I | 404 | The routine entry that reads the colour back from the shared word at 0x1d and writes RE3 addresses at 0x00, 0x08, 0x20, 0x22, 0x21 and 0x5f (with 2), then 0x40 with the colour after a stall. | `ge7.bin` routine 35986, [microcode.md](microcode.md) READDR table | inferred (RE3 address roles) |
| 35997 | RECTI2D | 405 | The routine entry that writes RE3 addresses at 0x00, 0x08, 0x20, 0x21, 0x25, 0x24, 0x23 and 0x5f (with 0), then 0x40 with the colour; 0x20 and 0x21 are the low and high x edge, 0x25 the high y edge and 0x23, 0x24 the low y edge less one line, in a form that is twice the pixel coordinate. | `ge7.bin` routine 35997, varying each operand by 7 | inferred |
| 36017 | LINE2I | 407 | The routine entry that writes RE3 addresses at 0x20 (x0), 0x40 (the colour), 0x21, 0x22 twice (x1, then y1), 0x00 (0x8000), 0x5f (2) and 0x08; the value written at 0x08 depends on the slope path. | `ge7.bin` routine 36017, a stepping-model run on the PROM image from 89 | inferred for the writes |
| 36035 | CMOV2I | 406 | The routine entry that stores x and y to the shared words at 0x3c and 0x3d (words 113 and 114 of the PROM image's routine 107); it writes no RE3 address. | `ge7.bin` routine 36035, checked with a stepping-model run | software expectation for the stores, inferred for the position role |
| 36043 | DRAWCHAR | 408 | The routine entry that reads the position at 0x3c and 0x3d and the colour at 0x1d, writes RE3 addresses at 0x00, 0x08, 0x67, 0x20, 0x6f, 0x21, 0x24, 0x23, 0x5f, 0x25 and 0x5e, then loops over the 18 row words writing each to 0x00. | `ge7.bin` routine 36043, [microcode.md](microcode.md) READDR table | inferred for the RE3 roles |

**FIFO flow control.** Before each token store, every PROM routine polls the byte at `0xbfb801c3` (the INT2 local-0 status register)
and waits until bit 0 is clear; the data words that follow are not checked. Software expectation [binary] (`0xbfc2ccac` onward). The same
bit's mask is bit 0 of `0xbfb801c7`, which the kernel's FIFO handler clears and restores. A model must drive that status bit from the
FIFO fill level (threshold register `+0x6a05c`, written 40 by the PROM and kernel) and leave room for the longest operand run
that follows a clear status: 25 words for a full character strip. The interrupt-controller side is in the chips repository's INT2 page.

**DRAWCHAR operands.** `+0x40660` <- width in pixels, at most 32 (a wider glyph is drawn in 32-pixel columns, `x` offset reduced by
32 for each column); then, on the data port: rows in this strip (18 for a full strip; a final strip has fewer); 16-bit pieces per row (1
when at most one halfword column of the glyph is left, else 2); x offset of the bitmap relative to the current position; y offset; a fifth word
that is 0 in full strips and the glyph's advance in the last strip (NetBSD sends 0); 0; then 18 row words. The bitmap is drawn
in the colour set by COLOR at the position set by CMOV2I, and the strip loop lowers the y offset by 18 per strip. Established
[binary] for the sequence (`0xbfc2ce5c`); NetBSD's call (`+0x40660` <- font width; data: font height, 2, 0, 0, 0, 0, then rows)
confirms the order [public]. The roles of the fifth and sixth words as advance values are inferred from the glyph structure fields
the PROM loads for them.

**DRAWCHAR row words: bit order, padding and rows per token.** Read in the Indigo2 PROM 5.3 Rev E (SHA-256 `7b3eb338...cd8a`)
text-port routine `0xbfc3dc58` to its return at `0xbfc3dff8`, and in the kernel's `Gr2TpDrawBitmap` (IRIX 6.5 base set, IP22 `gr2_tport.o`
`0x43c` to `0x7fc`, SHA-256 `e6b9d568...20b6`, from the base set's `IP22boot/gr2.a` `19ef07c2...f228`; the 6.5.22 update's member is a different build with `Gr2TpDrawBitmap` at `0x404`). Neither packs bits: each takes a glyph record (bitmap pointer, width, rows, x and y offset,
advance, and the row stride in halfwords) and sends the bitmap's own big-endian halfwords.
- **Row word.** One halfword per row (`lhu`) is sent zero-extended: bits 15..0 of the data word, bits 31..16 zero (PROM `0xbfc3de08`,
  `0xbfc3df54`; kernel `0x4ac`). Two halfwords are sent as `(first << 16) | second` (PROM `0xbfc3ddcc` to `0xbfc3dddc`, `0xbfc3df1c` to `0xbfc3df28`), the
  first being the lower-addressed, left-hand 16 pixels. So **bit 15 of a one-halfword row, or bit 31 of a two-halfword row, is the leftmost
  pixel, and the last pixel of the strip is bit 0**; a glyph narrower than its halfwords is left-aligned and the unused low bits are
  zero in the PROM's own glyphs. Software expectation [binary] for what is sent. That the board takes the most significant bit as leftmost is a
  software expectation: the same routine draws the PROM's "Silicon Graphics Computer Systems" banner (glyph table at `0x9fc7bad4`,
  bitmaps at `0x9fc7b840`, string at `0x9fc7bb6c`, drawn by `0xbfc511f0`), and with the most significant bit leftmost the 33 glyphs
  read as that text, with the stems and bowls of `G`, `p` and `a` the right way round (the other order mirrors them: `p` reads as `q`). The
  Express routine hands the banner's bitmap on without reversing it, so this is a strong software expectation, not a measurement of the chip: **inferred**.
- **Rows.** The first row word is the glyph's **bottom** row: the banner reads upright only when row 0 is the lowest (inferred, same
  reading), which fits the y offset falling by 18 per strip (the PROM passes the font record's y offset negated; inferred meaning: how far
  the strip's lowest row lies below the current position).
- **Rows per token and padding.** At most 18 (the first data word is the row count, 18 or the remainder) and always 18 row words follow the
  six header words. A last strip with one halfword per row is padded with zero words to 18 (PROM `0xbfc3df78` to `0xbfc3df8c`; kernel `0x4d0`
  to `0x4e8`). A last strip with two halfwords per row is **not** padded: the PROM reads and sends 18 row words from the bitmap even
  when fewer rows remain (`0xbfc3df1c` to `0xbfc3df3c`), so the words past the row count are whatever follows the glyph in memory; the count word
  says how many are used. Software expectation [binary] for the loops; "the board ignores the words past the count" is inferred from that PROM behaviour.
- **Kernel difference.** The kernel's text port sends only one halfword per row: its width token is at most 16, the third word is always 1, and a wider
  glyph is split into 16-pixel columns with the x offset reduced by 16 each (`0x4fc` to `0x51c`, `0x60c` to `0x61c`). The kernel's font itself was not read.

**RECTCOPY operands.** `+0x40664` <- `(width + 3) >> 2`; data: `4864 / that` (the number of lines one pass may carry, 4864 being a
budget in words), source x, source y, width, height, destination x, destination y. NetBSD sends the same eight words in the same order.
The PROM subtracts the height from 1024 and flips y (`1024 - y - height`) for the two y operands, so the hardware's y is measured from the bottom; for
other tokens the PROM passes y as given. Software expectation [binary] (`0xbfc2d1fc`). A copy taller than one pass is split by the PROM
into several tokens, whose chunking is not described here.

**What a console also needs outside the FIFO** (each in its own page): the DAC read mask written 0xff or 0 for unblank and blank (the
first table slot, `+0x6c0a8`, `+0x6c0c8`, `+0x6c0e8` after setting each DAC's address byte to 4); XMAP5 colour table writes through the
"all" window (`+0x6c1b0` low and `+0x6c1b4` high byte of the entry index plus 4096, then three data bytes to `+0x6c1a8`), where the PROM loads entries
3073 and 3074 with two colours for the console; and the VC1 cursor (`+0x6c040` and neighbours). [binary] The 4.0.5D routine
at `0xbfc0f590` writes the two colour entries: entry 3073 = bytes `ff 00 00`, entry 3074 = `ff ff ff`, in the order the colour table
write takes its three arguments. The mapping of those bytes to the red, green and blue channels of the DACs is unknown.

## How the PROM brings the console up

All established [binary], 4.0.5D, routines at `0xbfc0e6f0` to `0xbfc0f6a8`; 4.0.5G has the same token stores and the same two image magics at shifted addresses (not read in full).

1. Probe: read `+0x6a07c` (must be `0xdeadbeef`), board revision at `+0x6c000`, backend revision, GE count, GE revision (`+0x683f4`), VC1
   revision. See [devices/ge7](../../devices/ge7/README.md), [devices/hq2](../../devices/hq2/README.md).
2. Pulse the MC graphics reset, initialise the three DACs, the clock, the XMAP5s and the VC1 (other pages).
3. Download the two **built-in console microcode images**, in this order: HQ2 (3752 bytes at `0xbfc49840`, magic `0x965e`), then GE7
   (10104 bytes at `0xbfc4a6f4`, magic `0x966e`). The HQ2 loader copies 16 words from image offset `0xfc` to `+0x6a000`, then writes
   one 32-bit word per record to `+0x60000 + 4 * address`. The GE7 loader copies 512 constants words to shared RAM, verifies them,
   then loads and verifies records as in [devices/ge7](../../devices/ge7/README.md) (no clear of the 64K store first, unlike the kernel).
4. Write 0 to `+0x6a070` (microstore address) and `+0x6a078` (the `UNSTALL` register), then write 0 to `+0x40644` (INIT; board-revision value in 4.0.5G).
5. Load the two console colours into the colour table, then draw: COLOR, CMOV2I, DRAWCHAR for text; RECTI2D for clears and cursor;
   RECTCOPY for scrolling; PNT2I for a point.

The kernel's built-in console image (`gr2_tpucode.o`) has the same job and follows the same steps; its data port is `+0x4077c`
(INIT, then COLOR, box and data writes, then the screen blank). The two images differ in layout and port (PROM: slot 0; kernel: slot 479).

## What the GL core pushes

Every FIFO offset formed in `libGLcore.so` (the n32 and o32 builds name the same offsets, except that the n32 build also uses
`+0x420a4`, `+0x42394`, `+0x42404` and `+0x42438`, listed last, and the o32 build forms some addresses as a base pointer plus an
immediate). The "operand words" column is the number of stores through the token address in the function's first straight
run, so it is a lower bound for loop-driven tokens (matrices count 15 or 16 for a 4x4 matrix) and is **inferred**; `n/a` means
the run was not counted. "Slot" is bits 10:2 of the offset. "GE routine" is the GE7 microstore address the HQ2 starts for that slot
in `hq2.bin` (inferred as described in [devices/ge7](../../devices/ge7/README.md)); `HQ2` means the slot has an HQ2 word that does not start
a GE routine; `-` means the slot has no first-level HQ2 word (vertex, texture-environment). Function names are the shipped symbol
names with their `__glExp` prefix dropped; `im:` and `le:` are the immediate-mode and display-list-compile forms.

| Offset | Slot | GL functions | Operand words | GE routine |
|---|---|---|---|---|
| `+0x42000` | 0 | none stored; the window base, not a token (see Review). GE7 30 is the RE3 reset set, not a buffer swap ([arithmetic](arithmetic.md#set-up-and-the-hand-off)) | 0 | 30 |
| `+0x4200c` | 3 | SetPixWritemask | 0 | 1607 |
| `+0x42010` | 4 | MakeCurrent | 1 | 1628 |
| `+0x42018` | 6 | Flush, MakeCurrent | 1 | 2797 |
| `+0x42028` | 10 | PassDepthMask | 0/1 | 1752 |
| `+0x42038` | 14 | MakeCurrent | 1 | 2115 |
| `+0x4203c` | 15 | EnableStencilTest, PassStencilMode, Store | 1 | 2137 |
| `+0x42040` | 16 | PassStencilMask, Store | 0/1 | 2169 |
| `+0x42044` | 17 | Clear, CZClear, EnableDither | 0/1 | 1662 |
| `+0x4204c` | 19 | PassShadeModel | 1 | 1587 |
| `+0x42050` | 20 | EnableDepthTest | 1 | 1713 |
| `+0x42058` | 22 | PassLineStipple | 0 | 2580 |
| `+0x4205c` | 23 | PassLineWidth | 1 | 2620 |
| `+0x42060` | 24 | PassLineStipple | 0 | 2599 |
| `+0x42068` | 26 | PassLogicOp | 1 | 1655 |
| `+0x4206c` | 27 | PassCullFace | 1 | 2216 |
| `+0x42070` | 28 | PassCullFace, EnableCullFace | 1 | 2201 |
| `+0x42078` | 30 | EnablePolygonStipple | 1 | 2242 |
| `+0x4207c` | 31 | PassPolygonStipple | 1 | 2249 |
| `+0x42080` | 32 | MakeCurrent | 1 | 1669 |
| `+0x42084` | 33 | EnablePointSmooth | 1 | 2665 |
| `+0x42088` | 34 | EnableLineSmooth | 1 | 2632 |
| `+0x42090` | 36 | PassDepthFunc | 1 | 1736 |
| `+0x42094` | 37 | PassBlendFunc | 3 | 2720 |
| `+0x42098` | 38 | PassBlendFunc | 1 | 2736 |
| `+0x4209c` | 39 | EnableFog | 1 | 2743 |
| `+0x420a0` | 40 | PassFog | 6 | 2753 |
| `+0x420a8` | 42 | TextureSpan, TextureStippledSpan | 0 | 31242 |
| `+0x420b4` | 45 | TextureStippledSpan | 0 | 31242 |
| `+0x420b8` | 46 | EnableClipPlanes | 0 | 993 |
| `+0x420bc` | 47 | PassClipPlanes | 0 | 1012 |
| `+0x420dc` | 55 | UpdateMatrixState, PassMatrix | 16 | 355 |
| `+0x420e0` | 56 | UpdateMatrixState, PassMatrix | 16 | 298 |
| `+0x420e4` | 57 | PassMatrix | 9 | 480 |
| `+0x420e8` | 58 | UpdateMatrixState, PassMatrix | 16 | 492 |
| `+0x420ec` | 59 | UpdateViewport | 1 | 501 |
| `+0x420f0` | 60 | ApplyScissor | 0 | 879 |
| `+0x42118` | 70 | BeginTStrip, BeginTFan | 1 | 30210 |
| `+0x42128` | 74 | EndTStrip, EndTFan | 1 | 30210 |
| `+0x42130` | 76 | BeginQStrip | 1 | 28674 |
| `+0x42144` | 81 | EndQStrip | 1 | 30210 |
| `+0x4215c` | 87 | EndLStrip, EndLines | 1 | 15362 |
| `+0x42160` | 88 | BeginLLoop | 1 | 14338 |
| `+0x42168` | 90 | EndLLoop | 1 | 15620 |
| `+0x421c4` | 113 | CopyToPipe4, CopyToPipe1, SwapToPipe1 | 0/1 | 24248 |
| `+0x421d0` | 116 | LoadSpecLUT | 0 | 16268 |
| `+0x421d4` | 117 | LoadAmbientSum | 3 | 16212 |
| `+0x421d8` | 118 | ValidateMaterial, InitLighting | 3 | 16218 |
| `+0x421dc` | 119 | ValidateMaterial | 3 | 16224 |
| `+0x421e0` | 120 | ValidateMaterial, InitLighting | 3 | 16230 |
| `+0x421e4` | 121 | ValidateMaterial | 3 | 16236 |
| `+0x421e8` | 122 | ValidateMaterial | 4 | 16242 |
| `+0x421ec` | 123 | ValidateMaterial | 4 | 16249 |
| `+0x421f0` | 124 | ValidateMaterial | 3 | 16256 |
| `+0x421f4` | 125 | ValidateMaterial, InitLighting | 3 | 16262 |
| `+0x421fc` | 127 | LoadLightSource | 4 | 16312 |
| `+0x42200` | 128 | LoadSpecLUT, LoadSpotLUT, LoadLightSource ... | 0/2/3/6/8 | 15694 |
| `+0x42204` | 129 | ValidateColorMaterial | 3 | 15948 |
| `+0x42208` | 130 | EnableNormalize | 0 | 2187 |
| `+0x4220c` | 131 | LoadLightPath, ValidateMaterial | 1 | 16460 |
| `+0x42210` | 132 | LoadLightSource | 3 | 16418 |
| `+0x42214` | 133 | LoadLightPath, InitLighting | 2 | 16145 |
| `+0x42280` | 160 | CZClear | 1 | 25145 |
| `+0x42284` | 161 | Clear | 1 | 25322 |
| `+0x4228c` | 163 | SwapBuffers, Finish, GetOrigin ... | 1 | 2770 |
| `+0x4229c` | 167 | ReadColor, Fetch, InitPackAndUnpack ... | 1 | 27253 |
| `+0x422a0` | 168 | ReadColor, Fetch, InitPackAndUnpack ... | 0/1 | 27267 |
| `+0x422b4` | 173 | ReadColor, Fetch, ReadPixelsPack1 ... | 0/1 | 26475 |
| `+0x422c4` | 177 | DrawPixelsUnpack4, DrawPixelsUnpack1 | 1 | 26667 |
| `+0x422c8` | 178 | DrawPixelsUnpack4, DrawPixelsUnpack1 | 0 | 26667 |
| `+0x422cc` | 179 | DrawPixelsUnpack4, DrawPixelsUnpack1 | 0 | 26667 |
| `+0x422e8` | 186 | FastCopyPixels | 1 | 26537 |
| `+0x422ec` | 187 | DrawPixelsUnpack4, DrawPixelsUnpack1, DrawPixelsKDMA ... | 3 | 27281 |
| `+0x422f0` | 188 | ReadColor, Fetch, DrawPixelsKDMA ... | 1 | 27323 |
| `+0x422f4` | 189 | Fetch, ReadPixelsPack1, GetOrigin ... | 1 | 27302 |
| `+0x42334` | 205 | GetOrigin | 1 | 1284 |
| `+0x42350` | 212 | LoadLightPath | 0 | 16145 |
| `+0x42388` | 226 | PassPolygonMode | 1 | 2699 |
| `+0x4238c` | 227 | EnableNormalize | 1 | 2194 |
| `+0x42390` | 228 | PassPolygonOffset | 0 | 2713 |
| `+0x42398` | 230 | MakeCurrent | 1 | 206 |
| `+0x423a4` | 233 | GetColor, GetIndex | 1 | 1336 |
| `+0x423a8` | 234 | GetNormal | 1 | 1345 |
| `+0x423c0` | 240 | BeginTriangles | 1 | HQ2 |
| `+0x423c4` | 241 | EndTriangles | 1 | 4610 |
| `+0x423cc` | 243 | BeginQuads | 1 | HQ2 |
| `+0x423d0` | 244 | EndQuads | 1 | 5122 |
| `+0x423d8` | 246 | PassEdgeFlag, im:EdgeFlag, im:EdgeFlagv | 1 | 1336 |
| `+0x423dc` | 247 | BeginPolygon | 1 | 3074 |
| `+0x423f0` | 252 | EndPolygon | 1 | 3074 |
| `+0x423f4` | 253 | EndPolygon | 1 | 3074 |
| `+0x42408` | 258 | LoadLightSource | 0 | 16408 |
| `+0x42410` | 260 | Clear | 1 | 25115 |
| `+0x42414` | 261 | im:RasterPos2dv, im:RasterPos2fv, im:RasterPos2d ... (all 24 `RasterPos` forms) | 1, then 3 on the data port in 6.5; 1 in 6.2 ([slot 261](#slot-261-the-raster-position-token)) | 24366 (6.5), 1374 (6.2) |
| `+0x42418` | 262 | PassRasterPosData | 1 | 1361 |
| `+0x4241c` | 263 | GetRasterPosData | 1 | 1374 |
| `+0x42420` | 264 | PassFrontFace | 1 | 2209 |
| `+0x42424` | 265 | LoadLightSource | 3 | 15847 |
| `+0x42428` | 266 | SetReadSource, SetReadBuffer, Fetch ... | 0/2 | 2062 |
| `+0x4242c` | 267 | SetPixWritemask | 0 | 1614 |
| `+0x42434` | 269 | EvalPassCurrentState, EvalRestoreCurrentState, le:Normal3fv ... | 3 | HQ2 |
| `+0x42474` | 285 | BeginPoints | 1 | 13711 |
| `+0x425a0` | 360 | EndPoints | 1 | 13570 |
| `+0x425f0` | 380 | BeginLStrip, BeginLines | 1 | HQ2 |
| `+0x4263c` | 399 | PassPointSize | 1 | 2684 |
| `+0x4277c` | 479 | RenderBitmap, Store, Store_ND ... | 0/1/2/3/4/11 | HQ2 |
| `+0x4279c` | 487 | SwapBuffers, MakeCurrent | 1 | 13406 |
| `+0x4298c` | 99 | im:Vertex4dv, im:Vertex4fv, im:Vertex4d ... | 4 | - |
| `+0x4311c` | 71 | BeginTStrip | 1 | 30210 |
| `+0x43134` | 77 | BeginQStrip | 1 | 28674 |
| `+0x43158` | 86 | BeginLStrip | 1 | 14338 |
| `+0x43164` | 89 | BeginLLoop | 1 | 14338 |
| `+0x43194` | 101 | EndLLoop, EndLStrip, EndLines ... | 1 | 7940 |
| `+0x433ac` | 235 | BeginLines | 1 | 14338 |
| `+0x433b4` | 237 | BeginTFan | 1 | 30210 |
| `+0x433c8` | 242 | BeginTriangles | 1 | HQ2 |
| `+0x433d4` | 245 | BeginQuads | 1 | HQ2 |
| `+0x433e0` | 248 | BeginPolygon | 1 | 3074 |
| `+0x4348c` | 291 | BeginPoints | 1 | 13570 |
| `+0x4498c` | 99 | le:Vertex3fv, im:Vertex3dv, im:Vertex3fv ... | 3 | - |
| `+0x4698c` | 99 | im:Vertex2dv, im:Vertex2fv, im:Vertex2d ... | 2 | - |
| `+0x48608` | 386 | le:Color3fv, im:Color3d, im:Color3dv ... | 3 | HQ2 |
| `+0x4a608` | 386 | EvalPassCurrentState, PassColor, im:Color4d ... | 0/4 | HQ2 |
| `+0x4e3f8` | 254 | PassIndex, im:Indexd, im:Indexf ... | 1 | 1351 |
| `+0x4e410` | 260 | Clear | 1 | 25115 |
| `+0x4e77c` | 479 | Store, Store_ND, ValidateMaterial ... | 0/1/3 | HQ2 |
| `+0x4ec00` | 256 | __glim_TexEnvfv, __glim_TexEnviv | 0 | - |
| `+0x520ac` | 43 | Store, Store_ND, Store_B | 1 | 31268 |
| `+0x5277c` | 479 | Store, Store_ND, Store_B | 1/2 | HQ2 |
| `+0x5298c` | 99 | im:Vertex4i, im:Vertex4iv, im:Vertex4s ... | 4 | - |
| `+0x5498c` | 99 | im:Vertex3i, im:Vertex3iv, im:Vertex3s ... | 3 | - |
| `+0x5698c` | 99 | im:Vertex2i, im:Vertex2iv, im:Vertex2s ... | 2 | - |
| `+0x58608` | 386 | im:Color3ub, im:Color3ubv, im:Color3b ... | 3 | HQ2 |
| `+0x5a608` | 386 | im:Color4ub, im:Color4ubv, im:Color4b ... | 4 | HQ2 |
| `+0x5c280` | 160 | Clear | 0 | 25145 |
| `+0x5e280` | 160 | CZClear | 1 | 25145 |
| `+0x5e3f8` | 254 | im:Indexi, im:Indexs, im:Indexub ... | 1 | 1351 |
| `+0x420a4` | 41 | TextureSpan, TextureStippledSpan | n/a | 31234 |
| `+0x42394` | 229 | FreeLightLUT | n/a | 15859 |
| `+0x42404` | 257 | FreeLightLUT | n/a | 16398 |
| `+0x42438` | 270 | FreeLightLUT | n/a | 16145 |

Notes on groups, all [binary] unless marked: **Begin and End** tokens send one zero-valued operand each. A Begin sends two
tokens, the primitive-specific Begin (slot 71 and 77 for strips, 235 for lines and so on) and a second token (for example `+0x433c8`
for triangles); End sends the primitive's End token and the generic End `+0x43194` (slot 101). **Colour clear** sends the red value to
`+0x42410` and green, blue, alpha to the data port; **depth clear** sends 0 to `+0x5c280` and the clear depth, scaled by the depth
range, then 0 to the data port; both bracket the operation with `+0x42044` (the dither token, written 0 before and 1 after). Inferred
from the function names for the reading of `+0x42044` as dither. **Pixels:** reads send the origin and size to `+0x422b4`,
`+0x422f0` and `+0x422f4`, then poll a status bit at `+0x6c040` before reading the result from shared RAM at `+0x12088`; the GL core never
reads the framebuffer through a host window. [binary] `ReadColor` (colour index build). The poll reads `+0x6c040`, which NetBSD names the VC1
command port: unresolved, see [questions/re3.md](../../questions/re3.md).

### What each address carries in the GL core

One row per FIFO address the GL core forms (the n32 `libGLcore.so` of the IRIX 6.5 base set's `IP12GR232`, addresses in the `0x0da5....` range are its
function entry points). "HQ2 walk words" is the operand count the slot's walk reads in `hq2.bin`; the stores a sender makes are counted in the "Operand words" column of the table above and described in
[icd-sequences.md](icd-sequences.md). The attribute bits of the offset are not repeated: the vertex, colour and index rows say which form they are.

| Offset | Slot | HQ2 walk words | What the stores carry | Source | Grade |
|---|---|---|---|---|---|
| `+0x4200c` | 3 | 1 | The colour write mask. With auxiliary buffers the packed mask goes here and +0x4242c gets zeros; without them 0 is stored here and the front and back masks go to +0x4242c. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58b58` | inferred |
| `+0x42010` | 4 | 1 | The pixel-mode code from the context's visual: 4, 2 or 1 for an RGB visual whose component bits sum to 24, 12 or 8, 0xa, 9, 8 or 0xb for a colour-index width of 12, 8, 4 or 2, else 0. It selects the GE7 colour scale. | `libGLcore.so` `MakeCurrent` at `0x0da59a38`, `GetPixModeValue` at `0x0da588a4` | software expectation for the value, inferred for the role |
| `+0x42018` | 6 | 1 | A zero word, the whole of `Flush`; `SwapBuffers` and every `MakeCurrent` send it before the displayed-buffer index. Inferred role: a flush of queued state. | `libGLcore.so` `Flush` at `0x0da593e8`, `SwapBuffers` at `0x0da5920c` | inferred |
| `+0x42028` | 10 | 1 | The depth write mask: the context's depth mask, or 0 when depth writes are off, resent after the depth test enable. | `libGLcore.so` `__glExpPassDepthMask` | inferred |
| `+0x42038` | 14 | 1 | The stencil bit count of the board's visual, 0 when the context has no board stencil; sent once per make-current. | `libGLcore.so` `MakeCurrent` at `0x0da59a38` | inferred |
| `+0x4203c` | 15 | 7 | The stencil state: `PassStencilMode` sends eight words and `EnableStencilTest` seven in one call each; the order of the words within a call has not been read. | `libGLcore.so` `__glExpPassStencilMode`, `__glExpEnableStencilTest` | inferred |
| `+0x42040` | 16 | 1 | The stencil write mask, two words per update. | `libGLcore.so` `__glExpPassStencilMask` | inferred |
| `+0x42044` | 17 | 1 | The dither switch: 0 before and 1 after a clear when dithering is on and the clear colour is exactly representable, and the enable state itself from `EnableDither`. | `libGLcore.so` `Clear` at `0x0da67a8c`, `CZClear` at `0x0da67b34` | inferred |
| `+0x4204c` | 19 | 1 | The shade model: 1 for smooth, 0 for flat. | `libGLcore.so` `__glExpPassShadeModel` at `0x0da671c4` | software expectation for the value, inferred for the effect |
| `+0x42050` | 20 | 1 | The depth test enable: 1 only when the board has a Z buffer and the test is enabled, else 0. | `libGLcore.so` `__glExpEnableDepthTest` | inferred |
| `+0x42058` | 22 | 2 | The line stipple: the 16-bit pattern, then a 1 or 0 flag that shares its condition with the line width flag of slot 23; with stipple off the core sends pattern 0xffff and 0. | `libGLcore.so` `__glExpPassLineStipple` | software expectation for the senders and word count, inferred for the role |
| `+0x4205c` | 23 | 2 | The line width truncated to an integer, then a 1 or 0 flag that selects the wide-line path (widths over 100 always, widths over 9 when the core's other tests pass). | `libGLcore.so` `__glExpPassLineWidth` | software expectation for the senders and word count, inferred for the role |
| `+0x42060` | 24 | 1 | The line stipple repeat factor; the core sends 1 when stipple is off. | `libGLcore.so` `__glExpPassLineStipple` | software expectation for the senders and word count, inferred for the role |
| `+0x42068` | 26 | 1 | The logic operation code, 3 (copy) when logic ops are off. | `libGLcore.so` `__glExpPassLogicOp` | inferred |
| `+0x4206c` | 27 | 1 | The front-face cull setting, sent with the back-face word at +0x42070. | `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace` | inferred |
| `+0x42070` | 28 | 1 | The back-face cull setting, sent together with the front-face word at +0x4206c whenever culling changes. | `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace` | inferred |
| `+0x42078` | 30 | 1 | The polygon stipple enable: 0 when stippling is off. | `libGLcore.so` `__glExpEnablePolygonStipple` | inferred |
| `+0x4207c` | 31 | 32 | The 32-by-32 polygon stipple pattern, one word per row. | `libGLcore.so` `__glExpPassPolygonStipple` | inferred |
| `+0x42080` | 32 | 1 | The subpixel positioning flag, stored as 0 by `MakeCurrent` when it loads a context. | `libGLcore.so` `MakeCurrent` at `0x0da59a38` | software expectation for the store, inferred for the role |
| `+0x42084` | 33 | 1 | Point antialiasing on (1) or off (0); the core sends 1 only when smoothing is enabled, the point size is 1.0 and a context mode word is not 0x1102. | `libGLcore.so` `__glExpEnablePointSmooth` | software expectation for the senders, inferred for the role |
| `+0x42088` | 34 | 1 | Line antialiasing on (1) or off (0), sent under the same kind of condition as the point word at +0x42084. | `libGLcore.so` `__glExpEnableLineSmooth` | software expectation for the senders, inferred for the role |
| `+0x42090` | 36 | 1 | The depth comparison function, the GL function code masked with 7. | `libGLcore.so` `__glExpPassDepthFunc` | inferred |
| `+0x42094` | 37 | 3 | The blend factors, three words sent when the blend function changes; the factor codes are listed with the mode word in arithmetic.md. | `libGLcore.so` `__glExpPassBlendFunc` | inferred |
| `+0x42098` | 38 | 1 | The blend mode word, sent with the factors at +0x42094. | `libGLcore.so` `__glExpPassBlendFunc` | inferred |
| `+0x420a0` | 40 | 6 | The fog parameters, six words: a mode, two numbers and the fog colour red, green and blue. | `libGLcore.so` `__glExpPassFog` | software expectation for the layout |
| `+0x420a4` | 41 | 6 | The texture span set-up, six words per span, sent in the n32 build only. | `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan` | inferred |
| `+0x420a8` | 42 | 4 | The texture span coordinates, four words per span. | `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan` | inferred |
| `+0x420b4` | 45 | 1 | A one-word stipple companion sent with a stippled texture span. | `libGLcore.so` `__glExpTextureStippledSpan` | inferred |
| `+0x420b8` | 46 | 2 | The clip plane enable bits, two words. | `libGLcore.so` `__glExpEnableClipPlanes` | inferred |
| `+0x420bc` | 47 | 5 | One clip plane's equation, five words per plane. | `libGLcore.so` `__glExpPassClipPlanes` | inferred |
| `+0x420dc` | 55 | 16 | The modelview matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState` | software expectation |
| `+0x420e0` | 56 | 16 | The projection matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState` | software expectation |
| `+0x420e4` | 57 | 9 | The normal matrix (the inverse transpose of the modelview matrix), nine floats, sent only when the modelview matrix changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064` | software expectation |
| `+0x420e8` | 58 | 16 | The texture matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState` | software expectation |
| `+0x420ec` | 59 | 7 | The viewport: 1.0f, then x, x+w-1, y, y+h-1, the depth scale and the depth centre as floats. | `libGLcore.so` `__glExpUpdateViewport` at `0x0da589f0` | inferred |
| `+0x420f0` | 60 | 4 | The scissor box: x0, y0, x1, y1, or 0 to 0x7ff when scissoring is off. | `libGLcore.so` `ApplyScissor` at `0x0da58af0` | software expectation |
| `+0x42118` | 70 | 4 | The begin token of a triangle strip or fan, one zero word. | `libGLcore.so` `__glExpBeginTStrip`, `__glExpBeginTFan` | inferred |
| `+0x42128` | 74 | 3 | The end token of a triangle strip or fan, one zero word. | `libGLcore.so` `__glExpEndTStrip`, `__glExpEndTFan` | inferred |
| `+0x42130` | 76 | 2 | The begin token of a quad strip, one zero word. | `libGLcore.so` `__glExpBeginQStrip` | inferred |
| `+0x42144` | 81 | 2 | The end token of a quad strip, one zero word. | `libGLcore.so` `__glExpEndQStrip` | inferred |
| `+0x4215c` | 87 | 5 | The end token of a line strip or of separate lines, one zero word. | `libGLcore.so` `__glExpEndLStrip`, `__glExpEndLines` | inferred |
| `+0x42160` | 88 | 2 | The begin token of a line loop, one zero word. | `libGLcore.so` `__glExpBeginLLoop` | inferred |
| `+0x42168` | 90 | 1 | The end token of a line loop, one zero word. | `libGLcore.so` `__glExpEndLLoop` | inferred |
| `+0x421c4` | 113 | 16 | Pixel words for a draw: word 0 here and words 1 to 15 on the data port, repeated in 16-word groups. | `libGLcore.so` `__glExpCopyToPipe4` at `0x0da61878`, `__glExpSwapToPipe4` at `0x0db24268` | software expectation |
| `+0x421d0` | 116 | 16 | The specular exponent lookup table, 16 words per block. | `libGLcore.so` `__glExpLoadSpecLUT` | inferred |
| `+0x421d4` | 117 | 3 | The ambient sum, three floats in the order red, green, blue (names inferred). `__glExpLoadAmbientSum` (a local function with no dynamic symbol, `0x0da5e2f4` to `0x0da5e460`; stores at `0x0da5e31c`, `0x0da5e324`, `0x0da5e334`) starts from the light-model ambient colour (context `0x51c` to `0x524`). It adds the ambient colour (offset 0 of each 0x74-byte light record, array pointer at `0x5d0`) of each light enabled in the mask at `0x6a8` (count at `0xd00`) only when the bytes at `0x52c` and `0x52d` (inferred local viewer and two-sided) and the word at `0x7c6c` are all zero. It sends three zeros instead when the byte at `0xc21` is set. | `libGLcore.so` `__glExpLoadAmbientSum` | software expectation for the stores and conditions, inferred for the field roles |
| `+0x421d8` | 118 | 3 | The front-face material emission, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421dc` | 119 | 3 | The back-face material emission, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421e0` | 120 | 3 | The front-face material ambient colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421e4` | 121 | 3 | The back-face material ambient colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421e8` | 122 | 4 | The front-face material diffuse colour, red, green, blue and alpha. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421ec` | 123 | 4 | The back-face material diffuse colour, red, green, blue and alpha. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421f0` | 124 | 3 | The front-face material specular colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421f4` | 125 | 3 | The back-face material specular colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990` | software expectation |
| `+0x421fc` | 127 | 4 | A light's eye-space position x, y, z, w (a directional light sends its transformed direction and w = 0). | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42200` | 128 | 2 | The lighting control stream: (code, argument) float pairs such as 4.0 with the first enabled light and 10.0 with the light count, plus the material blocks and the light-source codes 5.0 and 31.0. | `libGLcore.so` `__glExpLoadLightSource`, `__glExpLoadSpotLUT`, `__glExpValidateLighting` at `0x0da5ee94` | software expectation for the pairs, inferred for the stream role |
| `+0x42204` | 129 | 2 | The colour material setting: parameter code (1 emission, 2 ambient, 3 diffuse, 4 specular, 5 ambient and diffuse), face (0 front, 1 back, 2 both) and an enable flag, or 0, 0, 0 when it is off. | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ed44` | software expectation |
| `+0x42208` | 130 | 1 | The normalise-normals switch, 0 or 1, sent with the word at +0x4238c. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6be7c` | software expectation |
| `+0x4220c` | 131 | 1 | A 0.0f word that closes a material block or a light-path sequence. | `libGLcore.so` `__glExpValidateMaterial`, `__glExpLoadLightPath` at `0x0da5e460` | software expectation for the store |
| `+0x42210` | 132 | 3 | A spot light's direction vector, three floats, sent once its cut-off and exponent table exists. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42214` | 133 | 2 | The light-path step stream: (step code, argument) float pairs, such as 6.0 with the local-viewer flag and the fixed 3.0, 4.0 and 5.0 sequences chosen by the light configuration; `InitLighting` sends 7.0, 1.0 and 2.0, 0.0. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460`, `__glExpInitLighting` at `0x0da5f37c` | software expectation for the pairs, inferred for the stream role |
| `+0x42218` | 134 | 16 | A spot light's cut-off and exponent lookup table, 16 words per block. | `libGLcore.so` `__glExpLoadSpotLUT` | inferred |
| `+0x42280` | 160 | 5 | The combined colour and depth clear: red here, then green, blue, 0, the scaled clear depth and 0xffffffff on the data port. | `libGLcore.so` `CZClear` at `0x0da67b34` | software expectation |
| `+0x42284` | 161 | 2 | The stencil clear: the clear value, then a second word on the data port. | `libGLcore.so` `Clear` at `0x0da6adbc` | software expectation |
| `+0x4228c` | 163 | 1 | The finish and read-back token, one zero word: the core sends it and then polls bit 0 of +0x6c040 and acknowledges through +0x6d000. | `libGLcore.so` `SwapBuffers` at `0x0da5920c`, `Finish` at `0x0da59370` | software expectation for the store, inferred for the role |
| `+0x4229c` | 167 | 1 | A one-word pixel read parameter sent before a read-back or copy. | `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels` | inferred |
| `+0x422a0` | 168 | 1 | A second one-word pixel read parameter sent in the same sequences as +0x4229c. | `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels` | inferred |
| `+0x422b4` | 173 | 7 | The read-back request: origin x here, then seven words on the data port (origin y, source width, row count, words per row, two zeros). | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62e44` | software expectation for the stores, inferred for the word roles |
| `+0x422c4` | 177 | 1 | The start of a draw-pixel strip, one zero word. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620`, `__glExpDrawPixelsUnpack1` at `0x0da628a0` | software expectation |
| `+0x422c8` | 178 | 5 | The per-row descriptor of a draw-pixel strip. Only the first word, x, goes here (`0x0da627e4` in `__glExpDrawPixelsUnpack4`, `0x0da62ac8` in `__glExpDrawPixelsUnpack1`); the other four, y, width, width and a direction flag, go to the data port at +0x4277c (`0x0da627e8` to `0x0da627f8`), and a zero to +0x422cc ends the row. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620`, `__glExpDrawPixelsUnpack1` | software expectation for the stores, inferred for the word roles |
| `+0x422cc` | 179 | 1 | The end of a draw-pixel row, one zero word. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620` | software expectation |
| `+0x422e8` | 186 | 6 | The fast copy-pixels request, six words. | `libGLcore.so` `__glExpFastCopyPixels` | inferred |
| `+0x422ec` | 187 | 2 | The pixel transfer zoom: 0.0f, the x zoom magnitude, then the y zoom magnitude (1.0f on the FIFO draw path and on read-back). | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62b88`, `__glExpReadPixelsPack1` at `0x0da62e44` | software expectation |
| `+0x422f0` | 188 | 1 | The transfer direction word: 1 before a DMA draw, 0 before a read-back. | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62b88`, `__glExpReadPixelsPack1` at `0x0da62e44` | software expectation for the values, inferred for the role |
| `+0x422f4` | 189 | 1 | The read-back end marker, one zero word sent after the rows are read from shared RAM. | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62e44` | software expectation for the store, inferred for the role |
| `+0x42334` | 205 | 1 | The origin query sent by `GetOrigin`, one word. | `libGLcore.so` `__glExpGetOrigin` | inferred |
| `+0x42350` | 212 | 2 | The two-sided lighting word of a light path: 1.0f, then the two-sided flag on the data port. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460` | software expectation |
| `+0x42388` | 226 | 1 | The polygon mode: 1 fill, 2 point, 3 line. | `libGLcore.so` `__glExpPassPolygonMode` | software expectation for the codes |
| `+0x4238c` | 227 | 1 | The second normalise word, 0 or 1, sent with +0x42208. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6be7c` | software expectation |
| `+0x42390` | 228 | 2 | The polygon offset, two floats. When bit 24 of the context word at `0x6a0` is set (inferred enable): the context float at `0x1dc` (factor), then the float at `0x1e0` (units) times the integer at `0x7a4c` converted to float (inferred depth scale). Otherwise 0.0f twice. | `libGLcore.so` `__glExpPassPolygonOffset` at `0x0da64ac0` (stores at `0x0da64b08` and `0x0da64b0c`, off case `0x0da64b1c` and `0x0da64b24`) | software expectation for the stores and values, inferred for the field roles |
| `+0x42394` | 229 | 3 | A light's ambient colour red, green and blue, sent by the n32 build. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42398` | 230 | 1 | A context-load step: `MakeCurrent` stores 0 here in every release, and what the board does with it is not visible. | `libGLcore.so` `MakeCurrent` at `0x0da59a38` | software expectation for the store |
| `+0x423a4` | 233 | 1 | The current colour or index query, one word. | `libGLcore.so` `__glExpGetColor`, `__glExpGetIndex` | inferred |
| `+0x423a8` | 234 | 1 | The current normal query, one word. | `libGLcore.so` `__glExpGetNormal` | inferred |
| `+0x423c0` | 240 | 1 | The begin token of a triangle list, one zero word, followed by +0x433c8. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e58` | software expectation |
| `+0x423c4` | 241 | 1 | The end token of a triangle list, one zero word, followed by +0x43194. | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e28` | software expectation |
| `+0x423cc` | 243 | 1 | The begin token of a quad list, one zero word. | `libGLcore.so` `__glExpBeginQuads` | inferred |
| `+0x423d0` | 244 | 1 | The end token of a quad list, one zero word. | `libGLcore.so` `__glExpEndQuads` | inferred |
| `+0x423d8` | 246 | 1 | The polygon edge flag, 0 or 1, for the vertices that follow; it matters in polygon modes that draw edges. | `libGLcore.so` `__glExpPassEdgeFlag` | software expectation for the senders, inferred for the role |
| `+0x423dc` | 247 | 4 | The begin token of a polygon, one zero word. | `libGLcore.so` `__glExpBeginPolygon` | inferred |
| `+0x423f0` | 252 | 1 | The end token of a polygon, one zero word. | `libGLcore.so` `__glExpEndPolygon` | inferred |
| `+0x423f4` | 253 | 2 | The second end token of a polygon, one zero word. | `libGLcore.so` `__glExpEndPolygon` | inferred |
| `+0x42404` | 257 | 3 | A light's diffuse colour red, green and blue, sent by the n32 build. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42408` | 258 | 3 | A light's specular colour red, green and blue. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42410` | 260 | 3 | The colour clear: red here, then green, blue and alpha on the data port. | `libGLcore.so` `Clear` at `0x0da67a8c` | software expectation |
| `+0x42414` | 261 | 4 | The raster position: a valid flag here, then window x, y, z, eye z, clip w and four colour floats scaled by 0.99609375 on the data port. | `libGLcore.so` `__glexpim_RasterPos2f` and the 23 other `RasterPos` forms | software expectation for the stores, inferred for the word roles |
| `+0x42418` | 262 | 10 | The saved raster position data, ten words. | `libGLcore.so` `__glExpPassRasterPosData` | inferred |
| `+0x4241c` | 263 | 1 | The raster position query, one word. | `libGLcore.so` `__glExpGetRasterPosData` | inferred |
| `+0x42420` | 264 | 1 | The front face winding: 1 for counter-clockwise, 0 for clockwise. | `libGLcore.so` `__glExpPassFrontFace` | software expectation for the values |
| `+0x42424` | 265 | 3 | A light's attenuation: linear, quadratic and constant factors. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4` | software expectation |
| `+0x42428` | 266 | 2 | The read-buffer source selection, up to four words. | `libGLcore.so` `__glExpSetReadSource`, `__glExpSetReadBuffer`, `Fetch` | inferred |
| `+0x4242c` | 267 | 2 | The draw-buffer write masks: the front and back masks, or two zeros when auxiliary buffers are in use. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58b58` | software expectation for the values, inferred for the role |
| `+0x42434` | 269 | 1 | The current normal: nx, ny, nz. | `libGLcore.so` `__glExpPassNormal`, `__glexpim_Normal3f` at `0x0da6bb78` | software expectation |
| `+0x42438` | 270 | 4 | The light path enable: 0.0f, then 1 (lighting on) or 0 (off) on the data port. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460` | software expectation |
| `+0x42474` | 285 | 1 | The begin token of a point list, one zero word. | `libGLcore.so` `__glExpBeginPoints` | inferred |
| `+0x425a0` | 360 | 1 | The end token of a point list, one zero word. | `libGLcore.so` `__glExpEndPoints` | inferred |
| `+0x425f0` | 380 | 2 | The begin token of a line strip or of separate lines, one zero word. | `libGLcore.so` `__glExpBeginLStrip`, `__glExpBeginLines` | inferred |
| `+0x4263c` | 399 | 1 | The point size, one word, resent whenever the application changes the point size. | `libGLcore.so` `__glExpPassPointSize` | inferred |
| `+0x4277c` | 479 | 34 | The data port: every operand word after the first of a multi-word token goes here, for example the four words of the draw-pixel row descriptor that follow x (+0x422c8); 630 stores in 58 routines. | `libGLcore.so` `ApplyScissor`, `CZClear`, `Clear`, `ReadColor`, `Fetch`, `__glExpDrawPixelsUnpack4` | software expectation for the port, inferred for the role |
| `+0x4279c` | 487 | 1 | The displayed-buffer index (0 or 1), sent after a swap or at make-current. | `libGLcore.so` `SwapBuffers` at `0x0da5920c`, `MakeCurrent` at `0x0da59a38` | software expectation for the store |
| `+0x4298c` | 99 | none | One four-component vertex, four stores: x, y, z, w (names from the public `glVertex4f` signature). The float forms store the floats unchanged; the double forms convert each to single precision first. | `libGLcore.so` `__glexpim_Vertex4f` at `0x0da6ba78`, `Vertex4fv` at `0x0da6ba20`, `Vertex4d` at `0x0da6ba4c`, `Vertex4dv` at `0x0da6b9e4` | software expectation for the stores, inferred for the names |
| `+0x4311c` | 71 | 1 | The second begin token of a triangle strip, one zero word. | `libGLcore.so` `__glExpBeginTStrip` | inferred |
| `+0x43134` | 77 | 1 | The second begin token of a quad strip, one zero word. | `libGLcore.so` `__glExpBeginQStrip` | inferred |
| `+0x43158` | 86 | 3 | The second begin token of a line strip, one zero word. | `libGLcore.so` `__glExpBeginLStrip` | inferred |
| `+0x43164` | 89 | 3 | The second begin token of a line loop, one zero word. | `libGLcore.so` `__glExpBeginLLoop` | inferred |
| `+0x43194` | 101 | 4 | The generic end token every primitive sends after its own end token, one zero word. | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e28`, `__glExpEndLines` | software expectation |
| `+0x433ac` | 235 | 3 | The second begin token of separate lines, one zero word. | `libGLcore.so` `__glExpBeginLines` | inferred |
| `+0x433b4` | 237 | 1 | The second begin token of a triangle fan, one zero word. | `libGLcore.so` `__glExpBeginTFan` | inferred |
| `+0x433c8` | 242 | 2 | The second begin token of a triangle list, one zero word, after +0x423c0. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e58` | software expectation |
| `+0x433d4` | 245 | 2 | The second begin token of a quad list, one zero word. | `libGLcore.so` `__glExpBeginQuads` | inferred |
| `+0x433e0` | 248 | 2 | The second begin token of a polygon, one zero word. | `libGLcore.so` `__glExpBeginPolygon` | inferred |
| `+0x4348c` | 291 | 1 | The second begin token of a point list, one zero word. | `libGLcore.so` `__glExpBeginPoints` | inferred |
| `+0x4498c` | 99 | none | One three-component vertex of floats: x, y, z. | `libGLcore.so` `__glexpim_Vertex3f` at `0x0da6b954` and the other Vertex3 forms | software expectation |
| `+0x4698c` | 99 | none | One two-component vertex, two stores: x, y (names from the public signature). Float forms store unchanged; double forms convert to single precision. | `libGLcore.so` `__glexpim_Vertex2f` at `0x0da6b868`, `Vertex2fv` at `0x0da6b830`, `Vertex2d` at `0x0da6b84c`, `Vertex2dv` at `0x0da6b80c` | software expectation for the stores, inferred for the names |
| `+0x48608` | 386 | 1 | One three-float colour: the three arguments or array elements in order, red, green, blue by the public `glColor3f` signature. The double forms convert to single precision. | `libGLcore.so` `__glexpim_Color3f` at `0x0da6b2c4` (stores `0x0da6b2cc` to `0x0da6b2d8`), `Color3fv` at `0x0da6b2dc`, `Color3d` at `0x0da6b270`, `Color3dv` at `0x0da6b294` | software expectation for the stores, inferred for the component names |
| `+0x4a608` | 386 | 1 | One four-float colour, four stores: red, green, blue, alpha (names from the public signature). Besides the `Color4` forms, the current colour (context `0x198` to `0x1a4`) is resent here when the context byte at `0xc20` is set, by `__glExpPassColor`, which sends nothing when the byte is clear, and by the evaluator's save and restore routines, which then send the index word to +0x4e3f8 instead. `__glExpEvalPassCurrentState` sends the colour at context `0xa8` instead when bit 7 of the word at `0x6a0` is clear. | `libGLcore.so` `__glexpim_Color4f` at `0x0da6b568`, `Color4fv` at `0x0da6b584`, `Color4d` at `0x0da6b500`, `Color4dv` at `0x0da6b52c`, `__glExpPassColor` at `0x0da6aeb4`, `__glExpEvalPassCurrentState` at `0x0da5a6e0`, `__glExpEvalRestoreCurrentState` at `0x0da5a778` | software expectation for the stores, inferred for the names |
| `+0x4e3f8` | 254 | 2 | One colour index, as a float, for a colour-index visual instead of an RGB colour. | `libGLcore.so` `__glExpPassIndex`, `__glexpim_Indexf` | inferred |
| `+0x4e410` | 260 | 3 | The colour-index form of the colour clear, three words. | `libGLcore.so` `Clear` at `0x0da67a8c` | software expectation for the store |
| `+0x4e77c` | 479 | 34 | The data port with the colour-index attribute bit set; 24 stores, mostly in the material and raster position routines. | `libGLcore.so` `Store`, `__glExpValidateMaterial`, `__glExpPassRasterPosData` | software expectation for the port, inferred for the role |
| `+0x520ac` | 43 | 7 | A one-word texture environment value stored by the span store routines. | `libGLcore.so` `Store`, `Store_B`, `Store_ND` | inferred |
| `+0x5277c` | 479 | 34 | The data port with attribute bit 16 set; 18 stores, one or two words each, from the span store routines. | `libGLcore.so` `Store`, `Store_B`, `Store_ND` | software expectation for the port, inferred for the role |
| `+0x5298c` | 99 | none | One four-component vertex of integers, four stores of the raw words: x, y, z, w (names from the public signature). The short forms through a pointer sign-extend each element. | `libGLcore.so` `__glexpim_Vertex4i` at `0x0da6ba94`, `Vertex4iv` at `0x0da6bab0`, `Vertex4s` at `0x0da6badc`, `Vertex4sv` at `0x0da6baf8` | software expectation for the stores, inferred for the names |
| `+0x5498c` | 99 | none | One three-component vertex of integers, three stores of the raw words: x, y, z. The short forms through a pointer sign-extend each element. | `libGLcore.so` `__glexpim_Vertex3i` at `0x0da6b96c`, `Vertex3iv` at `0x0da6b984`, `Vertex3s` at `0x0da6b9a8`, `Vertex3sv` at `0x0da6b9c0` | software expectation for the stores, inferred for the names |
| `+0x5698c` | 99 | none | One two-component vertex of integers, two stores of the raw words: x, y. The short forms through a pointer sign-extend each element. | `libGLcore.so` `__glexpim_Vertex2i` at `0x0da6b87c`, `Vertex2iv` at `0x0da6b890`, `Vertex2s` at `0x0da6b8ac`, `Vertex2sv` at `0x0da6b8c0` | software expectation for the stores, inferred for the names |
| `+0x58608` | 386 | 1 | One RGB colour of three integer words, scaled to 0 to 255 for non-negative input: unsigned byte as is, signed byte doubled, short shifted right 7, unsigned short right 8, int right 23, unsigned int right 24. | `libGLcore.so` `__glexpim_Color3ub` at `0x0da6b1e0`, `Color3b` at `0x0da6b21c`, `Color3s` at `0x0da6b3a8`, `Color3us` at `0x0da6b3fc`, `Color3i` at `0x0da6b300`, `Color3ui` at `0x0da6b354` and their pointer forms | software expectation for the stores and shifts, inferred for the component names |
| `+0x5a608` | 386 | 1 | One RGBA colour of four integer words, with the same scaling as +0x58608 applied to alpha too. | `libGLcore.so` `__glexpim_Color4ub` at `0x0da6b450`, `Color4b` at `0x0da6b498`, `Color4i` at `0x0da6b5b0`, `Color4ui` at `0x0da6b618`, `Color4s` at `0x0da6b680`, `Color4us` at `0x0da6b6e8` and their pointer forms | software expectation for the stores and shifts, inferred for the component names |
| `+0x5c280` | 160 | 5 | The depth-only clear: 0 here, then the clear depth scaled by the depth range and 0 on the data port. | `libGLcore.so` `Clear` at `0x0da5a578` | software expectation |
| `+0x5e280` | 160 | 5 | The colour-index form of the combined colour and depth clear. | `libGLcore.so` `CZClear` at `0x0da67b34` | software expectation for the store |
| `+0x5e3f8` | 254 | 2 | One colour index, one raw integer word: the argument or, through a pointer, the element sign-extended for a short and zero-extended for a byte. | `libGLcore.so` `__glexpim_Indexi` at `0x0da6b774`, `Indexs` at `0x0da6b784`, `Indexub` at `0x0da6b794`, `Indexiv` at `0x0da6b7d0`, `Indexsv` at `0x0da6b7e4`, `Indexubv` at `0x0da6b7f8` | software expectation |

### Constant words the host stores to each address

The two tables above give each address's role. This one lists the constant words that the shipped host code stores to them, one row per address and value, found by following each store back to its constant in `libGLcore.so` (the n32 build of the IRIX 6.5 base set's `IP12GR232`, addresses in the `0x0da5....` range; the o32 `IP12GR2` build stores the same words from the functions of the same name) and in the `gr2.o`, `gr2_dma.o` and `gr2_tpucode.o` members of `IP20boot/gr2.a` (`.text` offsets inside the object, not link addresses; the `IP22boot/gr2.a` build is named where its offset differs). The kernel listing in `gr2_kernel/disasm` is a different build of the same objects, so its addresses differ from both; where a store has a counterpart in it, the row gives the listing address too. A value that a routine computes from the context is not a row. GL codes in the text are the public OpenGL enumerant values the routines compare against.

| Address | Value | Stored by | What the value says | Evidence | Grade |
|---|---|---|---|---|---|
| `+0x40000` | `0x0` | `_Gr2DMAtrigger`, `_Gr2MCDMAtrigger` | Data-port word of a pixel-DMA board command: the flag word when bit 3 of the request's flag halfword is clear, and again the zero word that closes the command after the transfer is queued. | `gr2_dma.o` `_Gr2DMAtrigger` at `0xa34` and `0xaa8`, `_Gr2MCDMAtrigger` at `0xb60` and `0xbb4` (listing `0x1324`, `0x1398`, `0x1450`, `0x14a4`) | software expectation for the stores, inferred for the word roles |
| `+0x40000` | `0x1` | `_Gr2DMAtrigger`, `_Gr2MCDMAtrigger` | The same flag word with bit 3 of the request's flag halfword set; it follows the transfer's x, y, width, row count and words-per-line words on the data port. | `gr2_dma.o` `_Gr2DMAtrigger` at `0xa28`, `_Gr2MCDMAtrigger` at `0xb58` (listing `0x1318`, `0x1448`) | software expectation for the stores, inferred for the word roles |
| `+0x40004` | `0x2` | `Gr2PcxSwap` | The operand the context switch gives slot 1 for context-type bytes 5 to 8 and for any byte of 12 or more, chosen through a 12-entry jump table (bytes 0 to 3 send 0, byte 4 and bytes 9 to 11 send 1); it is the arm that falls through to the common tail. | `gr2.o` `Gr2PcxSwap` at `0x1730` in the IP20boot build (`0x1af4` in IP22boot; listing `0x30b8`), table at `.rodata` `0x228` | software expectation for the store, inferred for the byte's meaning |
| `+0x40018` | `0x0` | `Gr2ValidateClip` | The zero word `Gr2ValidateClip` sends first, before the window's x and the clip box words, on the slot that the GL core's `+0x42018` also uses. | `gr2.o` `Gr2ValidateClip` at `0x22e0` (IP22boot `0x2800`; listing `0x3dc4`) | software expectation for the store, inferred for the role |
| `+0x4028c` | `0x0` | `Gr2SetMonitor` | The finish token `Gr2SetMonitor` sends, one zero word, before it loads a new timing file so the microcode reaches a quiet point first. | `gr2.o` `Gr2SetMonitor` at `0x29c4` (IP22boot `0x2f70`; listing `0x4534`) | software expectation for the store, inferred for the role |
| `+0x40644` | `0x2` | `Gr2TpSetup` | The board class word of the console INIT token in its default case, used when the inverted revision nibble selects neither of the two special classes. | `gr2_tpucode.o` `Gr2TpSetup` at `0x150` (listing `0x724`) | software expectation for the store, inferred for the class meaning |
| `+0x4077c` | `0x0` | `Gr2ValidateClip` | A padding zero on the data port: after the window's clip rectangles (two words each) `Gr2ValidateClip` loops until eight clip words have been sent. | `gr2.o` `Gr2ValidateClip` at `0x23bc` (IP22boot `0x28dc`; listing `0x3ea0`) | software expectation for the store, inferred for the role |
| `+0x4077c` | `0x2` | `Gr2Start` | The board class sent to the data port when the kernel starts the board, again in its default case; the two other classes, 0 and 1, are stored on other paths of the routine. | `gr2.o` `Gr2Start` at `0x18e8` (IP22boot `0x1d04`; listing `0x32c8`) | software expectation for the store, inferred for the class meaning |
| `+0x4077c` | `0x3` | `Gr2PcxSwap`, `Gr2DestroyDDRN` | The first data-port word after the render-node tag at `+0x407c0`, sent before the context size word that is loaded from the context record. | `gr2.o` `Gr2PcxSwap` at `0x1198`, `Gr2DestroyDDRN` at `0x211c` (listing `0x2af0` and `0x3c00`) | software expectation for the stores, inferred for the word role |
| `+0x40780` | `0x0` | `Gr2DestroyDDRN` | The per-window flag token with its clear value, sent on one of the routine's two paths. | `gr2.o` `Gr2DestroyDDRN` at `0x22b0` (IP22boot `0x27d0`; listing `0x3d94`) | software expectation for the store, inferred for the role |
| `+0x40780` | `0x1` | `Gr2DestroyDDRN` | The same per-window flag token with its set value, sent on the other path just before the routine calls out to the resource manager. | `gr2.o` `Gr2DestroyDDRN` at `0x2240` (IP22boot `0x2760`; listing `0x3d24`) | software expectation for the store, inferred for the role |
| `+0x40798` | `0x0` | `Gr2DestroyDDRN` | The second per-window flag token, clear value, stored just before the routine rejoins its common code. | `gr2.o` `Gr2DestroyDDRN` at `0x22cc` (IP22boot `0x27ec`; listing `0x3db0`) | software expectation for the store, inferred for the role |
| `+0x40798` | `0x1` | `Gr2DestroyDDRN` | The second per-window flag token, set value, stored on the path where the node already matches. | `gr2.o` `Gr2DestroyDDRN` at `0x22c0` (IP22boot `0x27e0`; listing `0x3da4`) | software expectation for the store, inferred for the role |
| `+0x4200c` | `0x0` | `__glExpSetPixWritemask` | The colour write mask word when the context has no auxiliary buffers; the front and back masks then go to `+0x4242c` instead of the packed mask going here. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58d2c` | software expectation for the store, inferred for the mask role |
| `+0x42018` | `0x0` | `Flush`, `SwapBuffers`, `MakeCurrent` | The whole of `Flush`: one zero word that asks the board to push out queued state; `SwapBuffers` and `MakeCurrent` send the same word before they send the displayed-buffer index. | `libGLcore.so` `Flush` at `0x0da593f4` | software expectation for the stores, inferred for the flush role |
| `+0x42028` | `0x0` | `__glExpPassDepthMask` | The depth write mask as zero: stored when the board has no Z buffer, the context's depth mask is off, or the depth test is not enabled; with all three on, the context's Z mask word goes here. | `libGLcore.so` `__glExpPassDepthMask` at `0x0da5a438` | software expectation for the store, inferred for the mask role |
| `+0x42038` | `0x0` | `MakeCurrent` | The stencil plane count sent at make-current when the board context has no stencil planes; with stencil the context's own count goes here. | `libGLcore.so` `MakeCurrent` at `0x0da59eb8` | software expectation for the store, inferred for the count meaning |
| `+0x4203c` | `0x0` | `__glExpEnableStencilTest`, `__glExpPassStencilMode` | The stencil state word with stencil off: one zero here, followed by six zero words on the data port when stencil is disabled by `EnableStencilTest`. | `libGLcore.so` `__glExpEnableStencilTest` at `0x0da6a944` | software expectation for the stores, inferred for the state role |
| `+0x4203c` | `0x1` | `__glExpPassStencilMode`, an unnamed routine | The stencil state word with stencil on, followed by six words on the data port; the unnamed routine at `0x0da6ad00` sends it with the fixed words 0, 0xf, 3, 3 and 3 after its caller's first word. | `libGLcore.so` `__glExpPassStencilMode` at `0x0da6aac8` | software expectation for the stores, inferred for the word roles |
| `+0x42040` | `0x0` | `__glExpPassStencilMask` | The stencil write mask sent as zero when the context has no board stencil or stencil testing is off; otherwise the context's halfword mask goes here. | `libGLcore.so` `__glExpPassStencilMask` at `0x0da6a9bc` | software expectation for the store, inferred for the role |
| `+0x42044` | `0x0` | `Clear`, `CZClear`, depth-only clear | The dither switch turned off before a clear writes its colour, so the clear value reaches the buffer unchanged. | `libGLcore.so` `Clear` at `0x0da57c74`, `CZClear` at `0x0da57d14` | software expectation for the stores, inferred for the dither role |
| `+0x42044` | `0x1` | `Clear`, `CZClear`, depth-only clear | The dither switch turned back on after the clear, restoring the state the clear began with. | `libGLcore.so` `Clear` at `0x0da57cac`, `CZClear` at `0x0da57d50` | software expectation for the stores, inferred for the dither role |
| `+0x4204c` | `0x0` | `__glExpPassShadeModel` | Flat shading: the shade-model word for the GL flat shade model (code 0x1d00). | `libGLcore.so` `__glExpPassShadeModel` at `0x0da67200` | software expectation for the value, inferred for the effect |
| `+0x4204c` | `0x1` | `__glExpPassShadeModel` | Smooth shading: the shade-model word for the GL smooth shade model (code 0x1d01). | `libGLcore.so` `__glExpPassShadeModel` at `0x0da671f0` | software expectation for the value, inferred for the effect |
| `+0x42050` | `0x0` | `__glExpEnableDepthTest` | The depth test off: stored when the context has no Z buffer or the test is not enabled. | `libGLcore.so` `__glExpEnableDepthTest` at `0x0da5a3d4` | software expectation for the store, inferred for the role |
| `+0x42050` | `0x1` | `__glExpEnableDepthTest` | The depth test on: stored only when the board has a Z buffer and the test is enabled, and followed by a call to resend the depth mask. | `libGLcore.so` `__glExpEnableDepthTest` at `0x0da5a3a4` | software expectation for the store, inferred for the role |
| `+0x42058` | `0x0` | `__glExpPassLineStipple` | The flag after the stipple pattern, off: stored when the width is at most 9.0 or the pattern is 0xffff, and always after the pattern 0xffff that the core sends when stipple is disabled. | `libGLcore.so` `__glExpPassLineStipple` at `0x0da5f5c0` | software expectation for the stores, inferred for the flag role |
| `+0x42058` | `0x1` | `__glExpPassLineStipple` | The flag after the stipple pattern, on: stored when the line width exceeds 100.0, or exceeds 9.0 with a pattern other than 0xffff. | `libGLcore.so` `__glExpPassLineStipple` at `0x0da5f5b0` | software expectation for the store, inferred for the flag role |
| `+0x4205c` | `0x0` | `__glExpPassLineWidth` | The wide-line flag, off: stored after the integer width when the width is at most 9.0, or when stipple is off or the stipple pattern is zero. | `libGLcore.so` `__glExpPassLineWidth` at `0x0da5f538` | software expectation for the store, inferred for the role |
| `+0x4205c` | `0x1` | `__glExpPassLineWidth` | The wide-line flag, on: stored when the width exceeds 100.0, and when it exceeds 9.0 while line stipple is enabled with a non-zero pattern. | `libGLcore.so` `__glExpPassLineWidth` at `0x0da5f534` | software expectation for the store, inferred for the role |
| `+0x42060` | `0x1` | `__glExpPassLineStipple` | The stipple repeat factor of 1, sent when the context's stipple is disabled so that the pattern 0xffff is not stretched. | `libGLcore.so` `__glExpPassLineStipple` at `0x0da5f5c8` | software expectation for the store, inferred for the role |
| `+0x4206c` | `0x0` | `__glExpPassCullFace`, `__glExpEnableCullFace` | The front-face cull setting off: stored when the back face alone is culled (GL back, code 0x405) and by `EnableCullFace` when culling is disabled. | `libGLcore.so` `__glExpPassCullFace` at `0x0da64830` | software expectation for the stores, inferred for the setting |
| `+0x4206c` | `0x1` | `__glExpPassCullFace` | The front-face cull setting on: stored when the front face (GL front, code 0x404) or both faces (code 0x408) are culled. | `libGLcore.so` `__glExpPassCullFace` at `0x0da64800` | software expectation for the stores, inferred for the setting |
| `+0x42070` | `0x0` | `__glExpPassCullFace`, `__glExpEnableCullFace` | The back-face cull setting off: stored when only the front face is culled and by `EnableCullFace` when culling is disabled. | `libGLcore.so` `__glExpPassCullFace` at `0x0da64820` | software expectation for the stores, inferred for the setting |
| `+0x42070` | `0x1` | `__glExpPassCullFace` | The back-face cull setting on: stored when the back face or both faces are culled, together with the front-face word at `+0x4206c`. | `libGLcore.so` `__glExpPassCullFace` at `0x0da64808` | software expectation for the stores, inferred for the setting |
| `+0x42078` | `0x0` | `__glExpEnablePolygonStipple` | The polygon stipple enable word, off, stored when stippling is switched off. | `libGLcore.so` `__glExpEnablePolygonStipple` at `0x0da64a50` | software expectation for the store, inferred for the role |
| `+0x4207c` | `0x1` | `__glExpPassPolygonStipple` | The token word of the polygon stipple load, sent when polygon stippling is enabled and followed by the 32 pattern words from the context on the data port. | `libGLcore.so` `__glExpPassPolygonStipple` at `0x0da649d4` | software expectation for the store, inferred for the word role |
| `+0x42080` | `0x0` | `MakeCurrent` | The subpixel positioning flag, cleared whenever a context is loaded. | `libGLcore.so` `MakeCurrent` at `0x0da59e10` | software expectation for the store, inferred for the role |
| `+0x42084` | `0x0` | `__glExpEnablePointSmooth` | Point antialiasing off: stored when smoothing is disabled, the point size is not 1.0 or the context mode word is 0x1102. | `libGLcore.so` `__glExpEnablePointSmooth` at `0x0da671b8` | software expectation for the senders, inferred for the role |
| `+0x42084` | `0x1` | `__glExpEnablePointSmooth` | Point antialiasing on: stored only when smoothing is enabled, the point size is 1.0 and the mode word is not 0x1102. | `libGLcore.so` `__glExpEnablePointSmooth` at `0x0da671ac` | software expectation for the senders, inferred for the role |
| `+0x42088` | `0x0` | `__glExpEnableLineSmooth` | Line antialiasing off, sent under the same kind of test as the point word at `+0x42084`. | `libGLcore.so` `__glExpEnableLineSmooth` at `0x0da67158` | software expectation for the senders, inferred for the role |
| `+0x42088` | `0x1` | `__glExpEnableLineSmooth` | Line antialiasing on, sent when smoothing is enabled and the line conditions hold. | `libGLcore.so` `__glExpEnableLineSmooth` at `0x0da6714c` | software expectation for the senders, inferred for the role |
| `+0x4209c` | `0x0` | `__glExpEnableFog` | The fog enable word, off: stored whenever the context byte at offset 3105 is non-zero, before the routine tests the fog bit of the mode word; otherwise the mode-word bit is sent. | `libGLcore.so` `__glExpEnableFog` at `0x0da5d60c` | software expectation for the store, inferred for the role |
| `+0x420a0` | `0x0` | `__glExpPassFog` | Fog mode word 0, the linear form: stored when the GL fog mode is 0x2601, then followed by two numbers (the end distance and the reciprocal of the end-start span) and the fog colour. | `libGLcore.so` `__glExpPassFog` at `0x0da5d6dc` | software expectation for the value, inferred for the effect |
| `+0x420a0` | `0x1` | `__glExpPassFog` | Fog mode word 1, the exponential form: stored when the GL fog mode is 0x800 (GL exp), followed by two numbers (the density scaled by a constant, then a constant) and the fog colour. | `libGLcore.so` `__glExpPassFog` at `0x0da5d720` | software expectation for the value, inferred for the effect |
| `+0x420a0` | `0x2` | `__glExpPassFog` | Fog mode word 2, the squared-exponential form: stored when the GL fog mode is 0x801 (GL exp2), followed by two numbers (the density scaled by a constant, then a constant) and the fog colour. | `libGLcore.so` `__glExpPassFog` at `0x0da5d678` | software expectation for the value, inferred for the effect |
| `+0x420b4` | `0x0` | `__glExpTextureStippledSpan` | The one-word stipple companion sent with a stippled texture span, stored as zero. | `libGLcore.so` `__glExpTextureStippledSpan` at `0x0da684f4` | software expectation for the store, inferred for the role |
| `+0x42118` | `0x0` | `__glExpBeginTStrip`, `__glExpBeginTFan` | The first begin token of a triangle strip or a triangle fan, one zero word; the second begin token follows at `+0x4311c` for a strip and at `+0x433b4` for a fan. | `libGLcore.so` `__glExpBeginTStrip` at `0x0da64dbc` | software expectation for the stores, inferred for the token role |
| `+0x42128` | `0x0` | `__glExpEndTStrip`, `__glExpEndTFan` | The end token of a triangle strip or fan, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndTStrip` at `0x0da64d8c` | software expectation for the stores, inferred for the token role |
| `+0x42130` | `0x0` | `__glExpBeginQStrip` | The first begin token of a quad strip, one zero word, followed at once by the second at `+0x43134`. | `libGLcore.so` `__glExpBeginQStrip` at `0x0da64edc` | software expectation for the store, inferred for the token role |
| `+0x42144` | `0x0` | `__glExpEndQStrip` | The end token of a quad strip, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndQStrip` at `0x0da64eac` | software expectation for the store, inferred for the token role |
| `+0x4215c` | `0x0` | `__glExpEndLStrip`, `__glExpEndLines` | The end token shared by line strips and separate lines, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndLStrip` at `0x0da64bf4` | software expectation for the stores, inferred for the token role |
| `+0x42160` | `0x0` | `__glExpBeginLLoop` | The first begin token of a line loop, one zero word, followed by the second at `+0x43164`. | `libGLcore.so` `__glExpBeginLLoop` at `0x0da64bc4` | software expectation for the store, inferred for the token role |
| `+0x42168` | `0x0` | `__glExpEndLLoop` | The end token of a line loop, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndLLoop` at `0x0da64b94` | software expectation for the store, inferred for the token role |
| `+0x421c4` | `0x0` | `__glExpSwapToPipe1` | Word 0 of a pixel group, stored as zero by the one-pixel swap-to-pipe routine; five zero words follow on the data port. | `libGLcore.so` `__glExpSwapToPipe1` at `0x0da6230c` | software expectation for the store, inferred for the word role |
| `+0x42204` | `0x0` | `__glExpValidateColorMaterial` | All three words of the colour material setting when colour material is off: parameter code, face and enable flag are each 0. | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5edfc` | software expectation for the stores |
| `+0x42204` | `0x1` | `__glExpValidateColorMaterial` | The enable flag of the colour material setting, which closes every enabled triple, and the parameter code for emission (GL code 0x1600). | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5edf0` | software expectation for the stores |
| `+0x42204` | `0x2` | `__glExpValidateColorMaterial` | The parameter code for the ambient colour (GL code 0x1200). | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ee4c` | software expectation for the store |
| `+0x42204` | `0x3` | `__glExpValidateColorMaterial` | The parameter code for the diffuse colour (GL code 0x1201). | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ee6c` | software expectation for the store |
| `+0x42204` | `0x4` | `__glExpValidateColorMaterial` | The parameter code for the specular colour (GL code 0x1202). | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ee30` | software expectation for the store |
| `+0x42204` | `0x5` | `__glExpValidateColorMaterial` | The parameter code for ambient and diffuse together (GL code 0x1602). | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ede4` | software expectation for the store |
| `+0x42208` | `0x0` | `__glExpEnableNormalize` | The normalise-normals switch off, sent with the matching word at `+0x4238c`. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6beb8` | software expectation for the store, inferred for the role |
| `+0x42208` | `0x1` | `__glExpEnableNormalize` | The normalise-normals switch on, sent with the matching word at `+0x4238c`. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6bea4` | software expectation for the store, inferred for the role |
| `+0x4228c` | `0x0` | `SwapBuffers`, `Finish`, `__glExpGetOrigin`, `__glExpGetColor` | The finish and read-back token: one zero word that the core follows by polling bit 0 of `+0x6c040` and acknowledging through `+0x6d000`; the query functions (`GetOrigin`, `GetColor`, `GetIndex`, `GetNormal`, `GetRasterPosData`) use the same word to wait for their reply. | `libGLcore.so` `Finish` at `0x0da59388` | software expectation for the stores, inferred for the role |
| `+0x4229c` | `0x0` | `ReadColor`, `Fetch`, `__glExpInitPackAndUnpack`, `__glExpFastReadPixels` | The pixel size class 0, the case when the element size comes to four bytes in `InitPackAndUnpack`; the read-back and copy routines send the same zero as a fixed word, always with zero in `+0x422a0`. | `libGLcore.so` `__glExpInitPackAndUnpack` at `0x0da63c6c` | software expectation for the stores, inferred for the class meaning |
| `+0x4229c` | `0x1` | `__glExpInitPackAndUnpack` | The pixel size class 1, chosen when the element size, the byte count times the component count, comes to two. | `libGLcore.so` `__glExpInitPackAndUnpack` at `0x0da63c4c` | software expectation for the store, inferred for the class meaning |
| `+0x4229c` | `0x2` | `__glExpInitPackAndUnpack` | The pixel size class 2, chosen when the element size, the byte count times the component count, comes to one. | `libGLcore.so` `__glExpInitPackAndUnpack` at `0x0da63c40` | software expectation for the store, inferred for the class meaning |
| `+0x4229c` | `0x3` | `__glExpInitPackAndUnpack` | The pixel size class 3: one bit per pixel, chosen when the pixel format is GL bitmap (code 0x1a00). | `libGLcore.so` `__glExpInitPackAndUnpack` at `0x0da639cc` | software expectation for the store, inferred for the class meaning |
| `+0x422a0` | `0x0` | `ReadColor`, `Fetch`, `__glExpInitPackAndUnpack` | The second pixel parameter word, always zero in the stores found, sent straight after `+0x4229c` in every read-back, copy and unpack set-up. | `libGLcore.so` `__glExpInitPackAndUnpack` at `0x0da639d0` | software expectation for the stores, inferred for the role |
| `+0x422c4` | `0x0` | `__glExpDrawPixelsUnpack4`, `__glExpDrawPixelsUnpack1` | The start of a draw-pixel strip: one zero word that opens the strip before its first row descriptor. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da6276c` | software expectation for the stores |
| `+0x422cc` | `0x0` | `__glExpDrawPixelsUnpack4`, `__glExpDrawPixelsUnpack1` | The end of a draw-pixel row: one zero word sent after the row's data. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62800` | software expectation for the stores |
| `+0x422e8` | `0x0` | `__glExpFastCopyPixels` | The fast copy-pixels request word, stored as zero ahead of the request's other words. | `libGLcore.so` `__glExpFastCopyPixels` at `0x0da641f4` | software expectation for the store, inferred for the role |
| `+0x422ec` | `0x0` | `__glExpDrawPixelsKDMA`, `__glExpReadPixelsPack1`, `__glExpFastCopyPixels` | The leading 0.0f word of the pixel-transfer zoom, sent before the x and y zoom magnitudes on every draw, read and copy path. | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62c30` | software expectation for the stores |
| `+0x422f0` | `0x0` | `ReadColor`, `Fetch`, `__glExpReadPixelsPack1`, `ReadSpan` | The transfer direction word for read-back: zero before a pixel read. | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62ec8` | software expectation for the stores, inferred for the role |
| `+0x422f0` | `0x1` | `__glExpDrawPixelsKDMA`, `__glExpReadPixelsKDMA` | The transfer direction word for a kernel DMA transfer: one before the kernel is called to run the DMA. | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62bdc` | software expectation for the stores, inferred for the role |
| `+0x422f4` | `0x0` | `ReadColor`, `Fetch`, `__glExpReadPixelsPack1`, `__glExpGetColor` | The read-back end marker: one zero word sent after the reply rows have been taken from shared RAM, closing every query and read. | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62f58` | software expectation for the stores, inferred for the role |
| `+0x42334` | `0x0` | `__glExpGetOrigin` | The origin query: one zero word, followed by the finish token and then the read-back end marker. | `libGLcore.so` `__glExpGetOrigin` at `0x0da634c8` | software expectation for the store, inferred for the role |
| `+0x42388` | `0x1` | `__glExpPassPolygonMode` | Polygon mode fill: stored when the GL polygon mode is fill (code 0x1b02). | `libGLcore.so` `__glExpPassPolygonMode` at `0x0da64aa8` | software expectation for the codes |
| `+0x42388` | `0x2` | `__glExpPassPolygonMode` | Polygon mode point: stored when the GL polygon mode is point (code 0x1b00). | `libGLcore.so` `__glExpPassPolygonMode` at `0x0da64abc` | software expectation for the codes |
| `+0x42388` | `0x3` | `__glExpPassPolygonMode` | Polygon mode line: stored when the GL polygon mode is line (code 0x1b01). | `libGLcore.so` `__glExpPassPolygonMode` at `0x0da64a94` | software expectation for the codes |
| `+0x4238c` | `0x0` | `__glExpEnableNormalize` | The second normalise word, off, sent just before the matching word at `+0x42208`. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6beb0` | software expectation for the store, inferred for the role |
| `+0x4238c` | `0x1` | `__glExpEnableNormalize` | The second normalise word, on, sent just before the matching word at `+0x42208`. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6bea0` | software expectation for the store, inferred for the role |
| `+0x42398` | `0x0` | `MakeCurrent` | A context-load step: `MakeCurrent` stores zero here ahead of the pixel mode and subpixel words when it loads a context. | `libGLcore.so` `MakeCurrent` at `0x0da59df8` | software expectation for the store |
| `+0x423a4` | `0x0` | `__glExpGetColor`, `__glExpGetIndex` | The current colour or colour index query, one zero word, followed by the finish token and the read-back end marker. | `libGLcore.so` `__glExpGetColor` at `0x0da6af78` | software expectation for the stores, inferred for the role |
| `+0x423a8` | `0x0` | `__glExpGetNormal` | The current normal query, one zero word, followed by the finish token and the read-back end marker. | `libGLcore.so` `__glExpGetNormal` at `0x0da6b100` | software expectation for the store, inferred for the role |
| `+0x423c0` | `0x0` | `__glExpBeginTriangles` | The first begin token of a triangle list, one zero word, followed by the second at `+0x433c8`. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e7c` | software expectation for the store, inferred for the token role |
| `+0x423c4` | `0x0` | `__glExpEndTriangles` | The end token of a triangle list, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e4c` | software expectation for the store, inferred for the token role |
| `+0x423cc` | `0x0` | `__glExpBeginQuads` | The first begin token of a quad list, one zero word, followed by the second at `+0x433d4`. | `libGLcore.so` `__glExpBeginQuads` at `0x0da64f3c` | software expectation for the store, inferred for the token role |
| `+0x423d0` | `0x0` | `__glExpEndQuads` | The end token of a quad list, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndQuads` at `0x0da64f0c` | software expectation for the store, inferred for the token role |
| `+0x423dc` | `0x0` | `__glExpBeginPolygon` | The first begin token of a polygon, one zero word, followed by the second at `+0x433e0`. | `libGLcore.so` `__glExpBeginPolygon` at `0x0da64d5c` | software expectation for the store, inferred for the token role |
| `+0x423f0` | `0x0` | `__glExpEndPolygon` | The first of the two end tokens of a polygon, one zero word, followed by `+0x423f4` and the generic end token. | `libGLcore.so` `__glExpEndPolygon` at `0x0da64d18` | software expectation for the store, inferred for the token role |
| `+0x423f4` | `0x0` | `__glExpEndPolygon` | The second end token of a polygon, one zero word, sent between `+0x423f0` and the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndPolygon` at `0x0da64d2c` | software expectation for the store, inferred for the token role |
| `+0x4241c` | `0x0` | `__glExpGetRasterPosData` | The raster position query, one zero word, followed by the finish token and the read-back end marker. | `libGLcore.so` `__glExpGetRasterPosData` at `0x0da6513c` | software expectation for the store, inferred for the role |
| `+0x42420` | `0x0` | `__glExpPassFrontFace` | The front face winding word, clockwise: stored when the GL front face is clockwise (code 0x900). | `libGLcore.so` `__glExpPassFrontFace` at `0x0da649b0` | software expectation for the value |
| `+0x42420` | `0x1` | `__glExpPassFrontFace` | The front face winding word, counter-clockwise: stored when the GL front face is counter-clockwise (code 0x901). | `libGLcore.so` `__glExpPassFrontFace` at `0x0da649a0` | software expectation for the value |
| `+0x42428` | `0x0` | `__glExpSetReadSource`, `__glExpSetReadBuffer`, `Fetch` | The first word of the two-word buffer selection when the context's buffer counter at offset 3184 is zero or less, and the closing zero of the selection that `Fetch` and `FastReadPixels` send after the pair 2, 0. | `libGLcore.so` `__glExpSetReadBuffer` at `0x0da58efc` | software expectation for the stores, inferred for the role |
| `+0x42428` | `0x1` | `__glExpSetReadSource`, `__glExpSetReadBuffer` | The first word of the two-word buffer selection when the context's buffer counter at offset 3184 is positive; the second word is zero or one by a further test. | `libGLcore.so` `__glExpSetReadBuffer` at `0x0da58ea0` | software expectation for the stores, inferred for the role |
| `+0x42428` | `0x2` | `Fetch`, `__glExpFastReadPixels` | The first word of the fixed pair 2, 0 that the pixel read and fast read-back paths send ahead of their read request. | `libGLcore.so` `__glExpFastReadPixels` at `0x0da63ef0` | software expectation for the stores, inferred for the role |
| `+0x4242c` | `0x0` | `__glExpSetPixWritemask` | The front and back write masks as two zero words, sent when the context has auxiliary buffers and the packed mask goes to `+0x4200c`. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58c48` | software expectation for the stores, inferred for the role |
| `+0x42474` | `0x0` | `__glExpBeginPoints` | The first begin token of a point list, one zero word, followed by the second at `+0x4348c`. | `libGLcore.so` `__glExpBeginPoints` at `0x0da64ce4` | software expectation for the store, inferred for the token role |
| `+0x425a0` | `0x0` | `__glExpEndPoints` | The end token of a point list, one zero word, followed by the generic end token at `+0x43194`. | `libGLcore.so` `__glExpEndPoints` at `0x0da64cb4` | software expectation for the store, inferred for the token role |
| `+0x425f0` | `0x0` | `__glExpBeginLStrip`, `__glExpBeginLines` | The first begin token of a line strip or of separate lines, one zero word, followed by the second at `+0x43158` for a strip and at `+0x433ac` for separate lines. | `libGLcore.so` `__glExpBeginLStrip` at `0x0da64c24` | software expectation for the stores, inferred for the token role |
| `+0x4263c` | `0x1` | `__glExpPassPointSize` | The point size word, stored as one when the rounded point size comes to zero; any other size is sent as its rounded value. | `libGLcore.so` `__glExpPassPointSize` at `0x0da64b6c` | software expectation for the store, inferred for the role |
| `+0x4277c` | `0x0` | `__glExpRenderBitmap`, `Store`, `Clear`, `CZClear`, `ReadColor` | The zero operand word that bitmap, store, clear, copy and read-back sequences send on the data port; its role depends on the token it follows, and 58 routines send it. | `libGLcore.so` `__glExpRenderBitmap` at `0x0da57870` | software expectation for the stores, inferred for the word roles |
| `+0x4277c` | `0x1` | `ReadColor`, `Fetch`, `__glExpLoadLightPath`, `ReadSpan` | The data-port word one: the three ones that follow the read-back request's origin, and the light path enable flag that follows 0.0f at `+0x42438`. | `libGLcore.so` `ReadColor` at `0x0da57e00` | software expectation for the stores, inferred for the word roles |
| `+0x4277c` | `0x3` | an unnamed stencil routine | The last three of the six data words after the stencil state word in the unnamed routine at 0x0da6ad00, which sends 3 three times after a zero and 0xf. | `libGLcore.so` unnamed routine at `0x0da6ad00`, stores at `0x0da6ad58` to `0x0da6ad60` | software expectation for the stores, inferred for the word roles |
| `+0x4277c` | `0xf` | an unnamed stencil routine | The third of the six data words after the stencil state word in the unnamed routine at 0x0da6ad00, a four-bit all-ones value sent after a zero word and before three 3s. | `libGLcore.so` unnamed routine at `0x0da6ad00`, store at `0x0da6ad54` | software expectation for the store, inferred for the word role |
| `+0x4277c` | `0xffffffff` | `CZClear`, depth clear | The all-ones word that ends the combined colour and depth clear, sent after the scaled clear depth. | `libGLcore.so` `CZClear` at `0x0da57d34` | software expectation for the stores, inferred for the word role |
| `+0x4311c` | `0x0` | `__glExpBeginTStrip` | The second begin token of a triangle strip, one zero word, sent straight after `+0x42118`. | `libGLcore.so` `__glExpBeginTStrip` at `0x0da64dc4` | software expectation for the store, inferred for the token role |
| `+0x43134` | `0x0` | `__glExpBeginQStrip` | The second begin token of a quad strip, one zero word, sent straight after `+0x42130`. | `libGLcore.so` `__glExpBeginQStrip` at `0x0da64ee4` | software expectation for the store, inferred for the token role |
| `+0x43158` | `0x0` | `__glExpBeginLStrip` | The second begin token of a line strip, one zero word, sent straight after `+0x425f0`. | `libGLcore.so` `__glExpBeginLStrip` at `0x0da64c2c` | software expectation for the store, inferred for the token role |
| `+0x43164` | `0x0` | `__glExpBeginLLoop` | The second begin token of a line loop, one zero word, sent straight after `+0x42160`. | `libGLcore.so` `__glExpBeginLLoop` at `0x0da64bcc` | software expectation for the store, inferred for the token role |
| `+0x43194` | `0x0` | `__glExpEndLLoop`, `__glExpEndLStrip`, `__glExpEndPolygon`, `__glExpEndTStrip` | The generic end token, one zero word, which each of the ten primitive-end functions sends after its own end token (line loop, line strip, lines, points, polygon, triangle strip, triangle fan, triangles, quad strip, quads). | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e54` | software expectation for the stores, inferred for the token role |
| `+0x433ac` | `0x0` | `__glExpBeginLines` | The second begin token of separate lines, one zero word, sent straight after `+0x425f0`. | `libGLcore.so` `__glExpBeginLines` at `0x0da64c8c` | software expectation for the store, inferred for the token role |
| `+0x433b4` | `0x0` | `__glExpBeginTFan` | The second begin token of a triangle fan, one zero word, sent straight after `+0x42118`. | `libGLcore.so` `__glExpBeginTFan` at `0x0da64e24` | software expectation for the store, inferred for the token role |
| `+0x433c8` | `0x0` | `__glExpBeginTriangles` | The second begin token of a triangle list, one zero word, sent straight after `+0x423c0`. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e84` | software expectation for the store, inferred for the token role |
| `+0x433d4` | `0x0` | `__glExpBeginQuads` | The second begin token of a quad list, one zero word, sent straight after `+0x423cc`. | `libGLcore.so` `__glExpBeginQuads` at `0x0da64f44` | software expectation for the store, inferred for the token role |
| `+0x433e0` | `0x0` | `__glExpBeginPolygon` | The second begin token of a polygon, one zero word, sent straight after `+0x423dc`. | `libGLcore.so` `__glExpBeginPolygon` at `0x0da64d64` | software expectation for the store, inferred for the token role |
| `+0x4348c` | `0x0` | `__glExpBeginPoints` | The second begin token of a point list, one zero word, sent straight after `+0x42474`. | `libGLcore.so` `__glExpBeginPoints` at `0x0da64cec` | software expectation for the store, inferred for the token role |
| `+0x5c280` | `0x0` | the depth-only clear | The depth-only clear's first word at 0x0da5a5d0, zero here before the scaled clear depth and a second zero go to the data port, bracketed by the dither off and on words. | `libGLcore.so` unnamed routine at `0x0da5a578`, store at `0x0da5a5d0` | software expectation for the store, inferred for the word role |

### What the kernel stores to the FIFO window

Read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2.o` and `gr2_tpucode.o`, `.text` offsets, whole routines); the
per-window and context rows are described further in [host-contract.md](host-contract.md#2-context-save-and-swap-_gr2cxsaverestore-gr2pcxswap). "HQ2 walk words" is the operand count the slot's walk reads in `hq2.bin`
([the slot table](hq2-slot-table.md)); it can exceed what the sender stores, because the data port supplies the rest.

| Offset | Slot | HQ2 walk words | What the stores carry | Source | Grade |
|---|---|---|---|---|---|
| `+0x40008` | 2 | 2 | The screen's top row for the geometry engines. `Gr2SetMonitor` stores 0x6c, then the timing file's height minus 1 (`0x2970`, `0x297c`) before it loads a new mode. | `gr2.o` `Gr2SetMonitor` | software expectation for the stores, inferred for the role |
| `+0x40018` | 6 | 1 | A zero word sent first by `Gr2ValidateClip` (`0x22e0`) before the per-window box; the same slot as the GL core's `+0x42018`. | `gr2.o` `Gr2ValidateClip` | software expectation for the store, inferred for the role |
| `+0x4028c` | 163 | 1 | The finish token: `Gr2SetMonitor` stores a zero (`0x29c4`) so the microcode reaches a known point before the timing change; the same slot as the GL core's `+0x4228c`. | `gr2.o` `Gr2SetMonitor` | software expectation for the store, inferred for the role |
| `+0x40644` | 401 | 1 | The console INIT token with the board class: 2 by default (`0x150`), 0 (`0x1c4`) or 1 (`0x1cc`) chosen from a table on the inverted board revision `~(+0x6c000) & 0xf` (`0x11c` to `0x130`). | `gr2_tpucode.o` `Gr2TpSetup` | software expectation |
| `+0x4077c` | 479 | 34 | The data port: second and later operand words of a kernel-issued token. `Gr2Start` stores the board class there, 2, 0 or 1 by the same revision table (`0x18e8`, `0x193c`, `0x1948`); `Gr2PcxSwap`, `Gr2ValidateClip`, `Gr2DestroyDDRN` and `_Gr2CXSaveRestore` store the window box and context words (42 stores in all). | `gr2.o` `Gr2Start`, `Gr2PcxSwap`, `Gr2ValidateClip` | software expectation for the stores, inferred for the roles |
| `+0x40780` | 480 | 4 | The per-window flag token: `Gr2DestroyDDRN` stores 1 at `0x2240` and 0 at `0x22b0`. | `gr2.o` `Gr2DestroyDDRN` | software expectation for the stores, inferred for the role |
| `+0x40794` | 485 | 15 | The per-window set-up token: `Gr2ValidateClip` stores the window's x here (`0x22e8`) and follows it on the data port with the box, the clip rectangle count and the clip words. | `gr2.o` `Gr2ValidateClip` | software expectation for the store, inferred for the word roles |
| `+0x40798` | 486 | 1 | The second per-window flag token, sent by `Gr2DestroyDDRN` with 1 (`0x22c0`) and 0 (`0x22cc`). | `gr2.o` `Gr2DestroyDDRN` | software expectation for the stores, inferred for the role |
| `+0x407c0` | 496 | 1 | The render-node tag: the node's byte distance from the start of the resource manager's node array, stored by `Gr2PcxSwap` (`0xec4`, `0x1194`) and `Gr2DestroyDDRN` (`0x2118`, `0x21b4`) before the context type and size class on the data port. | `gr2.o` `Gr2PcxSwap`, `Gr2DestroyDDRN` | software expectation for the stores, inferred for the tag meaning |

### The same addresses by slot number

The table above is keyed by address. The HQ2 picks its slot code from the slot number alone (bits 10 to 2 of the address), so an address in the kernel's window and the same low bits in the GL core's window reach one slot code. This table gives one row per slot: the addresses that name it, the operand reads of its walk in `hq2.bin` and the GE7 routine it starts in `ge7.bin`, or none when the walk ends without starting one (6.5 images; the walk rule is in [microcode.md](microcode.md#operand-counts-from-the-slot-code)), then what the stores to it carry. The role text is the one of the address table, shortened to its first sentence; the rows for slots 2, 480, 485, 486 and 496 come from the kernel's own address table and are given whole.

| Slot | Addresses | Walk words | GE7 start | What the stores carry | Source | Grade |
|---|---|---|---|---|---|---|
| 3 | `+0x4200c` | 1 | 1607 | The colour write mask. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58b58`; `hq2.bin` slot 3 | inferred |
| 4 | `+0x42010` | 1 | 1628 | The pixel-mode code from the context's visual: 4, 2 or 1 for an RGB visual whose component bits sum to 24, 12 or 8, 0xa, 9, 8 or 0xb for a colour-index width of 12, 8, 4 or 2, else 0. | `libGLcore.so` `MakeCurrent` at `0x0da59a38`, `GetPixModeValue` at `0x0da588a4`; `hq2.bin` slot 4 | software expectation for the value, inferred for the role |
| 6 | `+0x42018` | 1 | none | A zero word that is the whole of `Flush`; `SwapBuffers` and `MakeCurrent` send the same word first, and it asks the board to push out its queued state. | `libGLcore.so` `Flush` at `0x0da593e8`, `SwapBuffers` at `0x0da5920c`; `hq2.bin` slot 6 | inferred |
| 10 | `+0x42028` | 1 | 1752 | The depth write mask: the context's depth mask, or 0 when depth writes are off, resent after the depth test enable. | `libGLcore.so` `__glExpPassDepthMask`; `hq2.bin` slot 10 | inferred |
| 14 | `+0x42038` | 1 | 2115 | The stencil bit count of the board's visual, 0 when the context has no board stencil. | `libGLcore.so` `MakeCurrent` at `0x0da59a38`; `hq2.bin` slot 14 | inferred |
| 15 | `+0x4203c` | 7 | 2137 | The stencil state: `PassStencilMode` sends eight words and `EnableStencilTest` seven in one call each. | `libGLcore.so` `__glExpPassStencilMode`, `__glExpEnableStencilTest`; `hq2.bin` slot 15 | inferred |
| 16 | `+0x42040` | 1 | 2169 | The stencil write mask, two words per update. | `libGLcore.so` `__glExpPassStencilMask`; `hq2.bin` slot 16 | inferred |
| 17 | `+0x42044` | 1 | 1662 | The dither switch: 0 before and 1 after a clear when dithering is on and the clear colour is exactly representable, and the enable state itself from `EnableDither`. | `libGLcore.so` `Clear` at `0x0da67a8c`, `CZClear` at `0x0da67b34`; `hq2.bin` slot 17 | inferred |
| 19 | `+0x4204c` | 1 | 1587 | The shade model: 1 for smooth, 0 for flat. | `libGLcore.so` `__glExpPassShadeModel` at `0x0da671c4`; `hq2.bin` slot 19 | software expectation for the value, inferred for the effect |
| 20 | `+0x42050` | 1 | 1713 | The depth test enable: 1 only when the board has a Z buffer and the test is enabled, else 0. | `libGLcore.so` `__glExpEnableDepthTest`; `hq2.bin` slot 20 | inferred |
| 22 | `+0x42058` | 2 | 2580 | The line stipple: the 16-bit pattern, then a 1 or 0 flag that shares its condition with the line width flag of slot 23. | `libGLcore.so` `__glExpPassLineStipple`; `hq2.bin` slot 22 | software expectation for the senders and word count, inferred for the role |
| 23 | `+0x4205c` | 2 | 2620 | The line width truncated to an integer, then a 1 or 0 flag that selects the wide-line path (widths over 100 always, widths over 9 when the core's other tests pass). | `libGLcore.so` `__glExpPassLineWidth`; `hq2.bin` slot 23 | software expectation for the senders and word count, inferred for the role |
| 24 | `+0x42060` | 1 | 2599 | The line stipple repeat factor. | `libGLcore.so` `__glExpPassLineStipple`; `hq2.bin` slot 24 | software expectation for the senders and word count, inferred for the role |
| 26 | `+0x42068` | 1 | 1655 | The logic operation code, 3 (copy) when logic ops are off. | `libGLcore.so` `__glExpPassLogicOp`; `hq2.bin` slot 26 | inferred |
| 27 | `+0x4206c` | 1 | 2216 | The front-face cull setting, sent with the back-face word at +0x42070. | `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace`; `hq2.bin` slot 27 | inferred |
| 28 | `+0x42070` | 1 | 2201 | The back-face cull setting, sent together with the front-face word at +0x4206c whenever culling changes. | `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace`; `hq2.bin` slot 28 | inferred |
| 30 | `+0x42078` | 1 | 2242 | The polygon stipple enable: 0 when stippling is off. | `libGLcore.so` `__glExpEnablePolygonStipple`; `hq2.bin` slot 30 | inferred |
| 31 | `+0x4207c` | 32 | 2249 | The 32-by-32 polygon stipple pattern, one word per row. | `libGLcore.so` `__glExpPassPolygonStipple`; `hq2.bin` slot 31 | inferred |
| 32 | `+0x42080` | 1 | 1669 | The subpixel positioning flag, stored as 0 by `MakeCurrent` when it loads a context. | `libGLcore.so` `MakeCurrent` at `0x0da59a38`; `hq2.bin` slot 32 | software expectation for the store, inferred for the role |
| 33 | `+0x42084` | 1 | 2665 | Point antialiasing on (1) or off (0). | `libGLcore.so` `__glExpEnablePointSmooth`; `hq2.bin` slot 33 | software expectation for the senders, inferred for the role |
| 34 | `+0x42088` | 1 | 2632 | Line antialiasing on (1) or off (0), sent under the same kind of condition as the point word at +0x42084. | `libGLcore.so` `__glExpEnableLineSmooth`; `hq2.bin` slot 34 | software expectation for the senders, inferred for the role |
| 36 | `+0x42090` | 1 | 1736 | The depth comparison function, the GL function code masked with 7. | `libGLcore.so` `__glExpPassDepthFunc`; `hq2.bin` slot 36 | inferred |
| 37 | `+0x42094` | 3 | 2720 | The blend factors, three words sent when the blend function changes. | `libGLcore.so` `__glExpPassBlendFunc`; `hq2.bin` slot 37 | inferred |
| 38 | `+0x42098` | 1 | 2736 | The blend mode word, sent with the factors at +0x42094. | `libGLcore.so` `__glExpPassBlendFunc`; `hq2.bin` slot 38 | inferred |
| 40 | `+0x420a0` | 6 | 2753 | The fog parameters, six words: a mode, two numbers and the fog colour red, green and blue. | `libGLcore.so` `__glExpPassFog`; `hq2.bin` slot 40 | software expectation for the layout |
| 41 | `+0x420a4` | 6 | 31234 | The texture span set-up, six words per span, sent in the n32 build only. | `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan`; `hq2.bin` slot 41 | inferred |
| 42 | `+0x420a8` | 4 | 31242 | The texture span coordinates, four words per span. | `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan`; `hq2.bin` slot 42 | inferred |
| 45 | `+0x420b4` | 1 | 31242 | A one-word stipple companion sent with a stippled texture span. | `libGLcore.so` `__glExpTextureStippledSpan`; `hq2.bin` slot 45 | inferred |
| 46 | `+0x420b8` | 2 | 993 | The clip plane enable bits, two words. | `libGLcore.so` `__glExpEnableClipPlanes`; `hq2.bin` slot 46 | inferred |
| 47 | `+0x420bc` | 5 | 1012 | One clip plane's equation, five words per plane. | `libGLcore.so` `__glExpPassClipPlanes`; `hq2.bin` slot 47 | inferred |
| 55 | `+0x420dc` | 16 | 355 | The modelview matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState`; `hq2.bin` slot 55 | software expectation |
| 56 | `+0x420e0` | 16 | 298 | The projection matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState`; `hq2.bin` slot 56 | software expectation |
| 57 | `+0x420e4` | 9 | 480 | The normal matrix (the inverse transpose of the modelview matrix), nine floats, sent only when the modelview matrix changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`; `hq2.bin` slot 57 | software expectation |
| 58 | `+0x420e8` | 16 | 492 | The texture matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `libGLcore.so` `__glExpPassMatrix` at `0x0da6c064`, `__glExpUpdateMatrixState`; `hq2.bin` slot 58 | software expectation |
| 59 | `+0x420ec` | 7 | 501 | The viewport: 1.0f, then x, x+w-1, y, y+h-1, the depth scale and the depth centre as floats. | `libGLcore.so` `__glExpUpdateViewport` at `0x0da589f0`; `hq2.bin` slot 59 | inferred |
| 60 | `+0x420f0` | 4 | 879 | The scissor box: x0, y0, x1, y1, or 0 to 0x7ff when scissoring is off. | `libGLcore.so` `ApplyScissor` at `0x0da58af0`; `hq2.bin` slot 60 | software expectation |
| 70 | `+0x42118` | 4 | none | The begin token of a triangle strip or fan, one zero word. | `libGLcore.so` `__glExpBeginTStrip`, `__glExpBeginTFan`; `hq2.bin` slot 70 | inferred |
| 74 | `+0x42128` | 3 | none | The end token of a triangle strip or fan, one zero word. | `libGLcore.so` `__glExpEndTStrip`, `__glExpEndTFan`; `hq2.bin` slot 74 | inferred |
| 76 | `+0x42130` | 2 | none | The begin token of a quad strip, one zero word. | `libGLcore.so` `__glExpBeginQStrip`; `hq2.bin` slot 76 | inferred |
| 81 | `+0x42144` | 2 | none | The end token of a quad strip, one zero word. | `libGLcore.so` `__glExpEndQStrip`; `hq2.bin` slot 81 | inferred |
| 87 | `+0x4215c` | 5 | 15362 | The end token of a line strip or of separate lines, one zero word. | `libGLcore.so` `__glExpEndLStrip`, `__glExpEndLines`; `hq2.bin` slot 87 | inferred |
| 88 | `+0x42160` | 2 | none | The begin token of a line loop, one zero word. | `libGLcore.so` `__glExpBeginLLoop`; `hq2.bin` slot 88 | inferred |
| 90 | `+0x42168` | 1 | 15620 | The end token of a line loop, one zero word. | `libGLcore.so` `__glExpEndLLoop`; `hq2.bin` slot 90 | inferred |
| 113 | `+0x421c4` | 16 | none | Pixel words for a draw: word 0 here and words 1 to 15 on the data port, repeated in 16-word groups. | `libGLcore.so` `__glExpCopyToPipe4` at `0x0da61878`, `__glExpSwapToPipe4` at `0x0db24268`; `hq2.bin` slot 113 | software expectation |
| 116 | `+0x421d0` | 16 | 16268 | The specular exponent lookup table, 16 words per block. | `libGLcore.so` `__glExpLoadSpecLUT`; `hq2.bin` slot 116 | inferred |
| 117 | `+0x421d4` | 3 | 16212 | The ambient sum, three floats in the order red, green, blue (names inferred). | `libGLcore.so` `__glExpLoadAmbientSum`; `hq2.bin` slot 117 | software expectation for the stores and conditions, inferred for the field roles |
| 118 | `+0x421d8` | 3 | 16218 | The front-face material emission, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 118 | software expectation |
| 119 | `+0x421dc` | 3 | 16224 | The back-face material emission, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 119 | software expectation |
| 120 | `+0x421e0` | 3 | 16230 | The front-face material ambient colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 120 | software expectation |
| 121 | `+0x421e4` | 3 | 16236 | The back-face material ambient colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 121 | software expectation |
| 122 | `+0x421e8` | 4 | 16242 | The front-face material diffuse colour, red, green, blue and alpha. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 122 | software expectation |
| 123 | `+0x421ec` | 4 | 16249 | The back-face material diffuse colour, red, green, blue and alpha. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 123 | software expectation |
| 124 | `+0x421f0` | 3 | 16256 | The front-face material specular colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 124 | software expectation |
| 125 | `+0x421f4` | 3 | 16262 | The back-face material specular colour, red, green and blue. | `libGLcore.so` `__glExpValidateMaterial` at `0x0da5e990`; `hq2.bin` slot 125 | software expectation |
| 127 | `+0x421fc` | 4 | 16312 | A light's eye-space position x, y, z, w (a directional light sends its transformed direction and w = 0). | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 127 | software expectation |
| 128 | `+0x42200` | 2 | 15694 | The lighting control stream: (code, argument) float pairs such as 4.0 with the first enabled light and 10.0 with the light count, plus the material blocks and the light-source codes 5.0 and 31.0. | `libGLcore.so` `__glExpLoadLightSource`, `__glExpLoadSpotLUT`, `__glExpValidateLighting` at `0x0da5ee94`; `hq2.bin` slot 128 | software expectation for the pairs, inferred for the stream role |
| 129 | `+0x42204` | 2 | 15948 | The colour material setting: parameter code (1 emission, 2 ambient, 3 diffuse, 4 specular, 5 ambient and diffuse), face (0 front, 1 back, 2 both) and an enable flag, or 0, 0, 0 when it is off. | `libGLcore.so` `__glExpValidateColorMaterial` at `0x0da5ed44`; `hq2.bin` slot 129 | software expectation |
| 130 | `+0x42208` | 1 | 2187 | The normalise-normals switch, 0 or 1, sent with the word at +0x4238c. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6be7c`; `hq2.bin` slot 130 | software expectation |
| 131 | `+0x4220c` | 1 | 16460 | A 0.0f word that closes a material block or a light-path sequence. | `libGLcore.so` `__glExpValidateMaterial`, `__glExpLoadLightPath` at `0x0da5e460`; `hq2.bin` slot 131 | software expectation for the store |
| 132 | `+0x42210` | 3 | 16418 | A spot light's direction vector, three floats, sent once its cut-off and exponent table exists. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 132 | software expectation |
| 133 | `+0x42214` | 2 | 16145 | The light-path step stream: (step code, argument) float pairs, such as 6.0 with the local-viewer flag and the fixed 3.0, 4.0 and 5.0 sequences chosen by the light configuration. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460`, `__glExpInitLighting` at `0x0da5f37c`; `hq2.bin` slot 133 | software expectation for the pairs, inferred for the stream role |
| 134 | `+0x42218` | 16 | 16291 | A spot light's cut-off and exponent lookup table, 16 words per block. | `libGLcore.so` `__glExpLoadSpotLUT`; `hq2.bin` slot 134 | inferred |
| 160 | `+0x42280`, `+0x5c280`, `+0x5e280` | 5 | 25145 | The combined colour and depth clear: red here, then green, blue, 0, the scaled clear depth and 0xffffffff on the data port. The depth-only clear: 0 here, then the clear depth scaled by the depth range and 0 on the data port. | `libGLcore.so` `CZClear` at `0x0da67b34`; `hq2.bin` slot 160 | software expectation |
| 161 | `+0x42284` | 2 | 25322 | The stencil clear: the clear value, then a second word on the data port. | `libGLcore.so` `Clear` at `0x0da6adbc`; `hq2.bin` slot 161 | software expectation |
| 163 | `+0x4228c` | 1 | 2770 | The finish and read-back token, one zero word: the core sends it and then polls bit 0 of +0x6c040 and acknowledges through +0x6d000. | `libGLcore.so` `SwapBuffers` at `0x0da5920c`, `Finish` at `0x0da59370`; `hq2.bin` slot 163 | software expectation for the store, inferred for the role |
| 167 | `+0x4229c` | 1 | 27253 | A one-word pixel read parameter sent before a read-back or copy. | `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels`; `hq2.bin` slot 167 | inferred |
| 168 | `+0x422a0` | 1 | 27267 | A second one-word pixel read parameter sent in the same sequences as +0x4229c. | `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels`; `hq2.bin` slot 168 | inferred |
| 173 | `+0x422b4` | 7 | 26475 | The read-back request: origin x here, then seven words on the data port (origin y, source width, row count, words per row, two zeros). | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62e44`; `hq2.bin` slot 173 | software expectation for the stores, inferred for the word roles |
| 177 | `+0x422c4` | 1 | none | The start of a draw-pixel strip, one zero word. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620`, `__glExpDrawPixelsUnpack1` at `0x0da628a0`; `hq2.bin` slot 177 | software expectation |
| 178 | `+0x422c8` | 5 | none | The per-row descriptor of a draw-pixel strip: the row's x then y, the width twice and the direction, as the unpack routines send them. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620`, `__glExpDrawPixelsUnpack1`; `hq2.bin` slot 178 | software expectation for the stores, inferred for the word roles |
| 179 | `+0x422cc` | 1 | 26667 | The end of a draw-pixel row, one zero word. | `libGLcore.so` `__glExpDrawPixelsUnpack4` at `0x0da62620`; `hq2.bin` slot 179 | software expectation |
| 186 | `+0x422e8` | 6 | 26537 | The fast copy-pixels request, six words. | `libGLcore.so` `__glExpFastCopyPixels`; `hq2.bin` slot 186 | inferred |
| 187 | `+0x422ec` | 2 | 27281 | The pixel transfer zoom: 0.0f, the x zoom magnitude, then the y zoom magnitude (1.0f on the FIFO draw path and on read-back). | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62b88`, `__glExpReadPixelsPack1` at `0x0da62e44`; `hq2.bin` slot 187 | software expectation |
| 188 | `+0x422f0` | 1 | 27323 | The transfer direction word: 1 before a DMA draw, 0 before a read-back. | `libGLcore.so` `__glExpDrawPixelsKDMA` at `0x0da62b88`, `__glExpReadPixelsPack1` at `0x0da62e44`; `hq2.bin` slot 188 | software expectation for the values, inferred for the role |
| 189 | `+0x422f4` | 1 | 27302 | The read-back end marker, one zero word sent after the rows are read from shared RAM. | `libGLcore.so` `__glExpReadPixelsPack1` at `0x0da62e44`; `hq2.bin` slot 189 | software expectation for the store, inferred for the role |
| 205 | `+0x42334` | 1 | 1284 | The origin query sent by `GetOrigin`, one word. | `libGLcore.so` `__glExpGetOrigin`; `hq2.bin` slot 205 | inferred |
| 212 | `+0x42350` | 2 | 16145 | The two-sided lighting word of a light path: 1.0f, then the two-sided flag on the data port. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460`; `hq2.bin` slot 212 | software expectation |
| 226 | `+0x42388` | 1 | 2699 | The polygon mode: 1 fill, 2 point, 3 line. | `libGLcore.so` `__glExpPassPolygonMode`; `hq2.bin` slot 226 | software expectation for the codes |
| 227 | `+0x4238c` | 1 | 2194 | The second normalise word, 0 or 1, sent with +0x42208. | `libGLcore.so` `__glExpEnableNormalize` at `0x0da6be7c`; `hq2.bin` slot 227 | software expectation |
| 228 | `+0x42390` | 2 | 2713 | The polygon offset, two floats. | `libGLcore.so` `__glExpPassPolygonOffset` at `0x0da64ac0` (stores at `0x0da64b08` and `0x0da64b0c`, off case `0x0da64b1c` and `0x0da64b24`); `hq2.bin` slot 228 | software expectation for the stores and values, inferred for the field roles |
| 229 | `+0x42394` | 3 | 15859 | A light's ambient colour red, green and blue, sent by the n32 build. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 229 | software expectation |
| 230 | `+0x42398` | 1 | 206 | A context-load step: `MakeCurrent` stores 0 here in every release, and its effect on the board is unknown. | `libGLcore.so` `MakeCurrent` at `0x0da59a38`; `hq2.bin` slot 230 | software expectation for the store |
| 233 | `+0x423a4` | 1 | 1336 | The current colour or index query, one word. | `libGLcore.so` `__glExpGetColor`, `__glExpGetIndex`; `hq2.bin` slot 233 | inferred |
| 234 | `+0x423a8` | 1 | 1345 | The current normal query, one word. | `libGLcore.so` `__glExpGetNormal`; `hq2.bin` slot 234 | inferred |
| 240 | `+0x423c0` | 1 | none | The begin token of a triangle list, one zero word, followed by +0x433c8. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e58`; `hq2.bin` slot 240 | software expectation |
| 241 | `+0x423c4` | 1 | 4610 | The end token of a triangle list, one zero word, followed by +0x43194. | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e28`; `hq2.bin` slot 241 | software expectation |
| 243 | `+0x423cc` | 1 | none | The begin token of a quad list, one zero word. | `libGLcore.so` `__glExpBeginQuads`; `hq2.bin` slot 243 | inferred |
| 244 | `+0x423d0` | 1 | 5122 | The end token of a quad list, one zero word. | `libGLcore.so` `__glExpEndQuads`; `hq2.bin` slot 244 | inferred |
| 246 | `+0x423d8` | 1 | none | The polygon edge flag, 0 or 1, for the vertices that follow. | `libGLcore.so` `__glExpPassEdgeFlag`; `hq2.bin` slot 246 | software expectation for the senders, inferred for the role |
| 247 | `+0x423dc` | 4 | none | The begin token of a polygon, one zero word. | `libGLcore.so` `__glExpBeginPolygon`; `hq2.bin` slot 247 | inferred |
| 252 | `+0x423f0` | 1 | 3074 | The end token of a polygon, one zero word. | `libGLcore.so` `__glExpEndPolygon`; `hq2.bin` slot 252 | inferred |
| 253 | `+0x423f4` | 2 | none | The second end token of a polygon, one zero word. | `libGLcore.so` `__glExpEndPolygon`; `hq2.bin` slot 253 | inferred |
| 257 | `+0x42404` | 3 | 16398 | A light's diffuse colour red, green and blue, sent by the n32 build. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 257 | software expectation |
| 258 | `+0x42408` | 3 | 16408 | A light's specular colour red, green and blue. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 258 | software expectation |
| 260 | `+0x42410`, `+0x4e410` | 3 | 25115 | The colour clear: red here, then green, blue and alpha on the data port. The colour-index form of the colour clear, three words. | `libGLcore.so` `Clear` at `0x0da67a8c`; `hq2.bin` slot 260 | software expectation |
| 261 | `+0x42414` | 4 | 24366 | The raster position: a valid flag here, then window x, y, z, eye z, clip w and four colour floats scaled by 0.99609375 on the data port. | `libGLcore.so` `__glexpim_RasterPos2f` and the 23 other `RasterPos` forms; `hq2.bin` slot 261 | software expectation for the stores, inferred for the word roles |
| 262 | `+0x42418` | 10 | 1361 | The saved raster position data, ten words. | `libGLcore.so` `__glExpPassRasterPosData`; `hq2.bin` slot 262 | inferred |
| 263 | `+0x4241c` | 1 | 1374 | The raster position query, one word. | `libGLcore.so` `__glExpGetRasterPosData`; `hq2.bin` slot 263 | inferred |
| 264 | `+0x42420` | 1 | 2209 | The front face winding: 1 for counter-clockwise, 0 for clockwise. | `libGLcore.so` `__glExpPassFrontFace`; `hq2.bin` slot 264 | software expectation for the values |
| 265 | `+0x42424` | 3 | 15847 | A light's attenuation: linear, quadratic and constant factors. | `libGLcore.so` `__glExpLoadLightSource` at `0x0da5e5d4`; `hq2.bin` slot 265 | software expectation |
| 266 | `+0x42428` | 2 | 2062 | The read-buffer source selection, up to four words. | `libGLcore.so` `__glExpSetReadSource`, `__glExpSetReadBuffer`, `Fetch`; `hq2.bin` slot 266 | inferred |
| 267 | `+0x4242c` | 2 | 1614 | The draw-buffer write masks: the front and back masks, or two zeros when auxiliary buffers are in use. | `libGLcore.so` `__glExpSetPixWritemask` at `0x0da58b58`; `hq2.bin` slot 267 | software expectation for the values, inferred for the role |
| 269 | `+0x42434` | 1 | none | The current normal: nx, ny, nz. | `libGLcore.so` `__glExpPassNormal`, `__glexpim_Normal3f` at `0x0da6bb78`; `hq2.bin` slot 269 | software expectation |
| 270 | `+0x42438` | 4 | 16145 | The light path enable: 0.0f, then 1 (lighting on) or 0 (off) on the data port. | `libGLcore.so` `__glExpLoadLightPath` at `0x0da5e460`; `hq2.bin` slot 270 | software expectation |
| 285 | `+0x42474` | 1 | 13711 | The begin token of a point list, one zero word. | `libGLcore.so` `__glExpBeginPoints`; `hq2.bin` slot 285 | inferred |
| 360 | `+0x425a0` | 1 | 13570 | The end token of a point list, one zero word. | `libGLcore.so` `__glExpEndPoints`; `hq2.bin` slot 360 | inferred |
| 380 | `+0x425f0` | 2 | none | The begin token of a line strip or of separate lines, one zero word. | `libGLcore.so` `__glExpBeginLStrip`, `__glExpBeginLines`; `hq2.bin` slot 380 | inferred |
| 399 | `+0x4263c` | 1 | 2684 | The point size, one word, resent whenever the application changes the point size. | `libGLcore.so` `__glExpPassPointSize`; `hq2.bin` slot 399 | inferred |
| 479 | `+0x4277c`, `+0x4e77c`, `+0x5277c` | 34 | 2 | The data port: every operand word after the first of a multi-word token goes here, for example the four words of the draw-pixel row descriptor that follow x (+0x422c8). The data port with the colour-index attribute bit set. | `libGLcore.so` `ApplyScissor`, `CZClear`, `Clear`, `ReadColor`, `Fetch`, `__glExpDrawPixelsUnpack4`; `hq2.bin` slot 479 | software expectation for the port, inferred for the role |
| 487 | `+0x4279c` | 1 | 13406 | The displayed-buffer index (0 or 1), sent after a swap or at make-current. | `libGLcore.so` `SwapBuffers` at `0x0da5920c`, `MakeCurrent` at `0x0da59a38`; `hq2.bin` slot 487 | software expectation for the store |
| 71 | `+0x4311c` | 1 | 30210 | The second begin token of a triangle strip, one zero word. | `libGLcore.so` `__glExpBeginTStrip`; `hq2.bin` slot 71 | inferred |
| 77 | `+0x43134` | 1 | none | The second begin token of a quad strip, one zero word. | `libGLcore.so` `__glExpBeginQStrip`; `hq2.bin` slot 77 | inferred |
| 86 | `+0x43158` | 3 | 14338 | The second begin token of a line strip, one zero word. | `libGLcore.so` `__glExpBeginLStrip`; `hq2.bin` slot 86 | inferred |
| 89 | `+0x43164` | 3 | 14338 | The second begin token of a line loop, one zero word. | `libGLcore.so` `__glExpBeginLLoop`; `hq2.bin` slot 89 | inferred |
| 101 | `+0x43194` | 4 | 7940 | The generic end token every primitive sends after its own end token, one zero word. | `libGLcore.so` `__glExpEndTriangles` at `0x0da64e28`, `__glExpEndLines`; `hq2.bin` slot 101 | software expectation |
| 235 | `+0x433ac` | 3 | 14338 | The second begin token of separate lines, one zero word. | `libGLcore.so` `__glExpBeginLines`; `hq2.bin` slot 235 | inferred |
| 237 | `+0x433b4` | 1 | 30210 | The second begin token of a triangle fan, one zero word. | `libGLcore.so` `__glExpBeginTFan`; `hq2.bin` slot 237 | inferred |
| 242 | `+0x433c8` | 2 | none | The second begin token of a triangle list, one zero word, after +0x423c0. | `libGLcore.so` `__glExpBeginTriangles` at `0x0da64e58`; `hq2.bin` slot 242 | software expectation |
| 245 | `+0x433d4` | 2 | none | The second begin token of a quad list, one zero word. | `libGLcore.so` `__glExpBeginQuads`; `hq2.bin` slot 245 | inferred |
| 248 | `+0x433e0` | 2 | 3074 | The second begin token of a polygon, one zero word. | `libGLcore.so` `__glExpBeginPolygon`; `hq2.bin` slot 248 | inferred |
| 291 | `+0x4348c` | 1 | 13570 | The second begin token of a point list, one zero word. | `libGLcore.so` `__glExpBeginPoints`; `hq2.bin` slot 291 | inferred |
| 386 | `+0x48608`, `+0x4a608`, `+0x58608`, `+0x5a608` | 1 | none | One three-float colour: the three arguments or array elements in order, red, green, blue by the public `glColor3f` signature. One four-float colour, four stores: red, green, blue, alpha (names from the public signature). | `libGLcore.so` `__glexpim_Color3f` at `0x0da6b2c4` (stores `0x0da6b2cc` to `0x0da6b2d8`), `Color3fv` at `0x0da6b2dc`, `Color3d` at `0x0da6b270`, `Color3dv` at `0x0da6b294`; `hq2.bin` slot 386 | software expectation for the stores, inferred for the component names |
| 254 | `+0x4e3f8`, `+0x5e3f8` | 2 | none | One colour index, as a float, for a colour-index visual instead of an RGB colour. One colour index, one raw integer word: the argument or, through a pointer, the element sign-extended for a short and zero-extended for a byte. | `libGLcore.so` `__glExpPassIndex`, `__glexpim_Indexf`; `hq2.bin` slot 254 | inferred |
| 43 | `+0x520ac` | 7 | 31268 | A one-word texture environment value stored by the span store routines. | `libGLcore.so` `Store`, `Store_B`, `Store_ND`; `hq2.bin` slot 43 | inferred |
| 2 | `+0x40008` | 2 | 2804 | The screen's top row for the geometry engines. `Gr2SetMonitor` stores 0x6c, then the timing file's height minus 1 (`0x2970`, `0x297c`) before it loads a new mode. | `gr2.o` `Gr2SetMonitor`; `hq2.bin` slot 2 | software expectation for the stores, inferred for the role |
| 480 | `+0x40780` | 4 | 12765 | The per-window flag token: `Gr2DestroyDDRN` stores 1 at `0x2240` and 0 at `0x22b0`. | `gr2.o` `Gr2DestroyDDRN`; `hq2.bin` slot 480 | software expectation for the stores, inferred for the role |
| 485 | `+0x40794` | 15 | 13376 | The per-window set-up token: `Gr2ValidateClip` stores the window's x here (`0x22e8`) and follows it on the data port with the box, the clip rectangle count and the clip words. | `gr2.o` `Gr2ValidateClip`; `hq2.bin` slot 485 | software expectation for the store, inferred for the word roles |
| 486 | `+0x40798` | 1 | 13058 | The second per-window flag token, sent by `Gr2DestroyDDRN` with 1 (`0x22c0`) and 0 (`0x22cc`). | `gr2.o` `Gr2DestroyDDRN`; `hq2.bin` slot 486 | software expectation for the stores, inferred for the role |
| 496 | `+0x407c0` | 1 | 26344 | The render-node tag: the node's byte distance from the start of the resource manager's node array, stored by `Gr2PcxSwap` (`0xec4`, `0x1194`) and `Gr2DestroyDDRN` (`0x2118`, `0x21b4`) before the context type and size class on the data port. | `gr2.o` `Gr2PcxSwap`, `Gr2DestroyDDRN`; `hq2.bin` slot 496 | software expectation for the stores, inferred for the tag meaning |
| 396 | `+0x42630` | 15 | 24072 | A GL bitmap size class for a bitmap of up to 9 packed words: the width and height packed in one word, four floats from the bitmap record, a 1, then the packed row bytes on the data port, padded with zero words (up to 9 words in all). | `libGLcore.so` `__glExpRenderBitmap`, n32 at `0x0da577d4` and o32 at `0x0da45cb0`; `hq2.bin` slot 396 | software expectation for the sender and the word order, inferred for the role |
| 397 | `+0x42634` | 16 | 24072 | A GL bitmap size class for a bitmap of 10 to 17 packed words: the width and height packed in one word, four floats from the bitmap record, a 1, then the packed row bytes on the data port, padded with zero words (up to 17 words in all). | `libGLcore.so` `__glExpRenderBitmap`, n32 at `0x0da578e0` and o32 at `0x0da45cd0`; `hq2.bin` slot 397 | software expectation for the sender and the word order, inferred for the role |
| 398 | `+0x42638` | 16 | 24072 | A GL bitmap size class for a bitmap of 18 to 32 packed words: the width and height packed in one word, four floats from the bitmap record, a 1, then the packed row bytes on the data port, padded with zero words (up to 32 words in all). | `libGLcore.so` `__glExpRenderBitmap`, n32 at `0x0da578fc` and o32 at `0x0da45cc8`; `hq2.bin` slot 398 | software expectation for the sender and the word order, inferred for the role |
| 300 | `+0x404b0` | 1 | 32811 | The X server's reset token: `expInitHW` stores 0 here before any drawing, and the routine it starts writes the RE3 mode words back to their defaults (logic op copy, blend factors one and zero, dither clear, flat shading set, depth test and stencil enable clear). | `gr2.so` `expInitHW`; `hq2.bin` slot 300 | software expectation for the sender and the start, inferred for the default values' meaning |
| 296 | `+0x404a0` | 1 | 32811 | Walks to the same GE7 routine as slot 300, the X reset. No store to this slot was found in the X driver, the GL cores or the kernel objects, and its effect is unknown. | `gr2.so` `expInitHW` (slot 300 only); `hq2.bin` slot 296 | software expectation for the start |
| 297 | `+0x404a4` | 1 | 32811 | Walks to the same GE7 routine as slot 300, the X reset. No store to this slot was found in the X driver, the GL cores or the kernel objects, and its effect is unknown. | `gr2.so` `expInitHW` (slot 300 only); `hq2.bin` slot 297 | software expectation for the start |
| 298 | `+0x404a8` | 1 | 32811 | Walks to the same GE7 routine as slot 300, the X reset. No store to this slot was found in the X driver, the GL cores or the kernel objects, and its effect is unknown. | `gr2.so` `expInitHW` (slot 300 only); `hq2.bin` slot 298 | software expectation for the start |
| 299 | `+0x404ac` | 1 | 32811 | Walks to the same GE7 routine as slot 300, the X reset. No store to this slot was found in the X driver, the GL cores or the kernel objects, and its effect is unknown. | `gr2.so` `expInitHW` (slot 300 only); `hq2.bin` slot 299 | software expectation for the start |

### The routines those slots start

Each row is a routine of `ge7.bin` (the 6.5 image, [hq2-slot-table.md](hq2-slot-table.md)) that at least one of the slots above starts. Its role is the role of the slot that starts it: the routines are not decoded word by word, so the role is **inferred** from the slot. "RE3 addresses" lists every address the routine can write on any branch outcome until a stall, so it is an upper bound on what one run writes; the method and its limits are in [microcode.md](microcode.md).

| Routine | Started by | Words | RE3 addresses it can write | What it does | Source | Grade |
|---|---|---|---|---|---|---|
| 2 | slot 479 | 118 | 6c 6a 67 6b 64 25 20 21 22 00 5f 08 | Slot 479 is the data port, not a command: the operand words after the first of a multi-word token are stored there, and its HQ2 walk reads 34 of them before it starts this routine. What the routine does with those words is unknown, and it is not a per-token role. | `ge7.bin`; `libGLcore.so` `ApplyScissor`, `CZClear`, `Clear`, `ReadColor`, `Fetch`, `__glExpDrawPixelsUnpack4` | inferred |
| 206 | slot 230 | 9 | none | The routine behind slot 230, a context-load step: `MakeCurrent` stores 0 here in every release, and the effect on the board is unknown. | `ge7.bin`; `libGLcore.so` `MakeCurrent` | inferred |
| 298 | slot 56 | 306 | none | The routine behind slot 56, the projection matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `ge7.bin`; `libGLcore.so` `__glExpPassMatrix`, `__glExpUpdateMatrixState` | inferred |
| 355 | slot 55 | 137 | none | The routine behind slot 55, the modelview matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `ge7.bin`; `libGLcore.so` `__glExpPassMatrix`, `__glExpUpdateMatrixState` | inferred |
| 480 | slot 57 | 12 | none | The routine behind slot 57, the normal matrix (the inverse transpose of the modelview matrix), nine floats, sent only when the modelview matrix changes. | `ge7.bin`; `libGLcore.so` `__glExpPassMatrix` | inferred |
| 492 | slot 58 | 9 | none | The routine behind slot 58, the texture matrix as 16 floats, resent whenever the matrix or the matrix mode changes. | `ge7.bin`; `libGLcore.so` `__glExpPassMatrix`, `__glExpUpdateMatrixState` | inferred |
| 501 | slot 59 | 145 | none | The routine behind slot 59, the viewport: 1.0f, then x, x+w-1, y, y+h-1, the depth scale and the depth centre as floats. | `ge7.bin`; `libGLcore.so` `__glExpUpdateViewport` | inferred |
| 879 | slot 60 | 167 | 72 73 74 75 76 | The routine behind slot 60, the scissor box: x0, y0, x1, y1, or 0 to 0x7ff when scissoring is off. | `ge7.bin`; `libGLcore.so` `ApplyScissor` | inferred |
| 993 | slot 46 | 53 | none | The routine behind slot 46, the clip plane enable bits, two words. | `ge7.bin`; `libGLcore.so` `__glExpEnableClipPlanes` | inferred |
| 1012 | slot 47 | 41 | none | The routine behind slot 47, one clip plane's equation, five words per plane. | `ge7.bin`; `libGLcore.so` `__glExpPassClipPlanes` | inferred |
| 1284 | slot 205 | 7 | none | The routine behind slot 205, the origin query sent by `GetOrigin`, one word. | `ge7.bin`; `libGLcore.so` `__glExpGetOrigin` | inferred |
| 1336 | slot 233 | 9 | none | The routine behind slot 233, the current colour or index query, one word. | `ge7.bin`; `libGLcore.so` `__glExpGetColor`, `__glExpGetIndex` | inferred |
| 1345 | slot 234 | 6 | none | The routine behind slot 234, the current normal query, one word. | `ge7.bin`; `libGLcore.so` `__glExpGetNormal` | inferred |
| 1361 | slot 262 | 13 | none | The routine behind slot 262, the saved raster position data, ten words. | `ge7.bin`; `libGLcore.so` `__glExpPassRasterPosData` | inferred |
| 1374 | slot 263 | 12 | none | The routine behind slot 263, the raster position query, one word. | `ge7.bin`; `libGLcore.so` `__glExpGetRasterPosData` | inferred |
| 1587 | slot 19 | 40 | 63 | The routine behind slot 19, the shade model: 1 for smooth, 0 for flat. | `ge7.bin`; `libGLcore.so` `__glExpPassShadeModel` | inferred |
| 1607 | slot 3 | 7 | 62 | The routine behind slot 3, the colour write mask. | `ge7.bin`; `libGLcore.so` `__glExpSetPixWritemask` | inferred |
| 1614 | slot 267 | 41 | 60 63 | The routine behind slot 267, the draw-buffer write masks: the front and back masks, or two zeros when auxiliary buffers are in use. | `ge7.bin`; `libGLcore.so` `__glExpSetPixWritemask` | inferred |
| 1628 | slot 4 | 27 | 63 | The routine behind slot 4, the pixel-mode code from the context's visual: 4, 2 or 1 for an RGB visual whose component bits sum to 24, 12 or 8, 0xa, 9, 8 or 0xb for a colour-index width of 12, 8, 4 or 2, else 0. | `ge7.bin`; `libGLcore.so` `MakeCurrent`, `GetPixModeValue` | inferred |
| 1655 | slot 26 | 7 | 63 | The routine behind slot 26, the logic operation code, 3 (copy) when logic ops are off. | `ge7.bin`; `libGLcore.so` `__glExpPassLogicOp` | inferred |
| 1662 | slot 17 | 7 | 63 | The routine behind slot 17, the dither switch: 0 before and 1 after a clear when dithering is on and the clear colour is exactly representable, and the enable state itself from `EnableDither`. | `ge7.bin`; `libGLcore.so` `Clear`, `CZClear` | inferred |
| 1669 | slot 32 | 44 | 64 | The routine behind slot 32, the subpixel positioning flag, stored as 0 by `MakeCurrent` when it loads a context. | `ge7.bin`; `libGLcore.so` `MakeCurrent` | inferred |
| 1713 | slot 20 | 50 | 65 66 | The routine behind slot 20, the depth test enable: 1 only when the board has a Z buffer and the test is enabled, else 0. | `ge7.bin`; `libGLcore.so` `__glExpEnableDepthTest` | inferred |
| 1736 | slot 36 | 16 | 65 | The routine behind slot 36, the depth comparison function, the GL function code masked with 7. | `ge7.bin`; `libGLcore.so` `__glExpPassDepthFunc` | inferred |
| 1752 | slot 10 | 26 | 61 | The routine behind slot 10, the depth write mask: the context's depth mask, or 0 when depth writes are off, resent after the depth test enable. | `ge7.bin`; `libGLcore.so` `__glExpPassDepthMask` | inferred |
| 2062 | slot 266 | 81 | 6b 65 66 | The routine behind slot 266, the read-buffer source selection, up to four words. | `ge7.bin`; `libGLcore.so` `__glExpSetReadSource`, `__glExpSetReadBuffer`, `Fetch` | inferred |
| 2115 | slot 14 | 22 | 66 65 | The routine behind slot 14, the stencil bit count of the board's visual, 0 when the context has no board stencil. | `ge7.bin`; `libGLcore.so` `MakeCurrent` | inferred |
| 2137 | slot 15 | 32 | 66 | The routine behind slot 15, the stencil state: `PassStencilMode` sends eight words and `EnableStencilTest` seven in one call each. | `ge7.bin`; `libGLcore.so` `__glExpPassStencilMode`, `__glExpEnableStencilTest` | inferred |
| 2169 | slot 16 | 18 | 61 | The routine behind slot 16, the stencil write mask, two words per update. | `ge7.bin`; `libGLcore.so` `__glExpPassStencilMask` | inferred |
| 2187 | slot 130 | 7 | none | The routine behind slot 130, the normalise-normals switch, 0 or 1, sent with the word at +0x4238c. | `ge7.bin`; `libGLcore.so` `__glExpEnableNormalize` | inferred |
| 2194 | slot 227 | 7 | none | The routine behind slot 227, the second normalise word, 0 or 1, sent with +0x42208. | `ge7.bin`; `libGLcore.so` `__glExpEnableNormalize` | inferred |
| 2201 | slot 28 | 42 | none | The routine behind slot 28, the back-face cull setting, sent together with the front-face word at +0x4206c whenever culling changes. | `ge7.bin`; `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace` | inferred |
| 2209 | slot 264 | 7 | none | The routine behind slot 264, the front face winding: 1 for counter-clockwise, 0 for clockwise. | `ge7.bin`; `libGLcore.so` `__glExpPassFrontFace` | inferred |
| 2216 | slot 27 | 42 | none | The routine behind slot 27, the front-face cull setting, sent with the back-face word at +0x42070. | `ge7.bin`; `libGLcore.so` `__glExpPassCullFace`, `__glExpEnableCullFace` | inferred |
| 2242 | slot 30 | 7 | 63 | The routine behind slot 30, the polygon stipple enable: 0 when stippling is off. | `ge7.bin`; `libGLcore.so` `__glExpEnablePolygonStipple` | inferred |
| 2249 | slot 31 | 190 | 63 22 64 67 20 00 08 5f 21 5e | The routine behind slot 31, the 32-by-32 polygon stipple pattern, one word per row. | `ge7.bin`; `libGLcore.so` `__glExpPassPolygonStipple` | inferred |
| 2580 | slot 22 | 19 | 6d | The routine behind slot 22, the line stipple: the 16-bit pattern, then a 1 or 0 flag that shares its condition with the line width flag of slot 23. | `ge7.bin`; `libGLcore.so` `__glExpPassLineStipple` | inferred |
| 2599 | slot 24 | 21 | 64 6d | The routine behind slot 24, the line stipple repeat factor. | `ge7.bin`; `libGLcore.so` `__glExpPassLineStipple` | inferred |
| 2620 | slot 23 | 39 | none | The routine behind slot 23, the line width truncated to an integer, then a 1 or 0 flag that selects the wide-line path (widths over 100 always, widths over 9 when the core's other tests pass). | `ge7.bin`; `libGLcore.so` `__glExpPassLineWidth` | inferred |
| 2632 | slot 34 | 33 | 64 7d 7e | The routine behind slot 34, line antialiasing on (1) or off (0), sent under the same kind of condition as the point word at +0x42084. | `ge7.bin`; `libGLcore.so` `__glExpEnableLineSmooth` | inferred |
| 2665 | slot 33 | 19 | 7d 7e | The routine behind slot 33, point antialiasing on (1) or off (0). | `ge7.bin`; `libGLcore.so` `__glExpEnablePointSmooth` | inferred |
| 2684 | slot 399 | 8 | none | The routine behind slot 399, the point size, one word, resent whenever the application changes the point size. | `ge7.bin`; `libGLcore.so` `__glExpPassPointSize` | inferred |
| 2699 | slot 226 | 48 | none | The routine behind slot 226, the polygon mode: 1 fill, 2 point, 3 line. | `ge7.bin`; `libGLcore.so` `__glExpPassPolygonMode` | inferred |
| 2713 | slot 228 | 7 | none | The routine behind slot 228, the polygon offset, two floats. | `ge7.bin`; `libGLcore.so` `__glExpPassPolygonOffset` (stores and `0x0da64b0c`, off case `0x0da64b1c` and `0x0da64b24`) | inferred |
| 2720 | slot 37 | 43 | 63 | The routine behind slot 37, the blend factors, three words sent when the blend function changes. | `ge7.bin`; `libGLcore.so` `__glExpPassBlendFunc` | inferred |
| 2736 | slot 38 | 7 | 63 | The routine behind slot 38, the blend mode word, sent with the factors at +0x42094. | `ge7.bin`; `libGLcore.so` `__glExpPassBlendFunc` | inferred |
| 2753 | slot 40 | 49 | none | The routine behind slot 40, the fog parameters, six words: a mode, two numbers and the fog colour red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpPassFog` | inferred |
| 2770 | slot 163 | 30 | 64 67 20 21 22 00 5f 08 | The routine behind slot 163, the finish and read-back token, one zero word: the core sends it and then polls bit 0 of +0x6c040 and acknowledges through +0x6d000. | `ge7.bin`; `libGLcore.so` `SwapBuffers`, `Finish` | inferred |
| 2804 | slot 2 | 23 | 5e 00 | The routine behind slot 2, the screen's top row for the geometry engines. | `ge7.bin`; `gr2.o` `Gr2SetMonitor` | inferred |
| 3074 | slot 248, slot 252 | 4000 | 5f 4b 52 53 54 46 47 48 4c 4d 4e 20 22 00 08 40 41 42 21 45 44 57 56 55 43 64 6d 25 24 23 49 10 4f 4a 51 50 | The routine behind slot 248, the second begin token of a polygon, one zero word; and behind slot 252, the end token of a polygon, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpBeginPolygon` | inferred |
| 4610 | slot 241 | 4000 | 5f 4b 20 22 00 08 40 41 42 21 45 44 57 56 52 53 54 55 43 64 6d 46 47 48 25 24 23 49 10 4c 4d 4e 4f 4a 51 50 | The routine behind slot 241, the end token of a triangle list, one zero word, followed by +0x43194. | `ge7.bin`; `libGLcore.so` `__glExpEndTriangles` | inferred |
| 5122 | slot 244 | 4000 | 5f 4b 20 22 00 08 40 41 42 21 45 44 57 56 52 53 54 55 43 64 6d 46 47 48 25 24 23 49 10 4c 4d 4e 4f 4a 51 50 | The routine behind slot 244, the end token of a quad list, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpEndQuads` | inferred |
| 7940 | slot 101 | 2864 | 5f 4b | The routine behind slot 101, the generic end token every primitive sends after its own end token, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpEndTriangles`, `__glExpEndLines` | inferred |
| 12765 | slot 480 | 158 | none | The routine behind slot 480, the per-window flag token: `Gr2DestroyDDRN` stores 1 at `0x2240` and 0 at `0x22b0`. | `ge7.bin`; `gr2.o` `Gr2DestroyDDRN` | inferred |
| 13058 | slot 486 | 10 | none | The routine behind slot 486, the second per-window flag token, sent by `Gr2DestroyDDRN` with 1 (`0x22c0`) and 0 (`0x22cc`). | `ge7.bin`; `gr2.o` `Gr2DestroyDDRN` | inferred |
| 13376 | slot 485 | 573 | 69 22 64 67 20 00 08 5f 21 5e 72 73 74 75 76 60 63 6b 65 66 | The routine behind slot 485, the per-window set-up token: `Gr2ValidateClip` stores the window's x here (`0x22e8`) and follows it on the data port with the box, the clip rectangle count and the clip words. | `ge7.bin`; `gr2.o` `Gr2ValidateClip` | inferred |
| 13406 | slot 487 | 115 | 60 63 6b 65 66 | The routine behind slot 487, the displayed-buffer index (0 or 1), sent after a swap or at make-current. | `ge7.bin`; `libGLcore.so` `SwapBuffers`, `MakeCurrent` | inferred |
| 13570 | slot 291, slot 360 | 3057 | 08 00 21 20 22 40 41 42 5f 43 45 44 64 25 24 23 | The routine behind slot 291, the second begin token of a point list, one zero word; and behind slot 360, the end token of a point list, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpBeginPoints` | inferred |
| 13711 | slot 285 | 8 | 64 | The routine behind slot 285, the begin token of a point list, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpBeginPoints` | inferred |
| 14338 | slot 86, slot 89, slot 235 | 3746 | 20 21 22 00 40 41 42 5f 08 4b 6d 64 45 44 57 56 52 53 54 43 55 | The routine behind slot 86, the second begin token of a line strip, one zero word; and behind slot 89, the second begin token of a line loop, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpBeginLStrip` | inferred |
| 15362 | slot 87 | 3747 | 20 22 00 08 40 41 5f 42 64 6d 45 44 57 56 52 53 54 43 55 4b 21 | The routine behind slot 87, the end token of a line strip or of separate lines, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpEndLStrip`, `__glExpEndLines` | inferred |
| 15620 | slot 90 | 3744 | 20 22 00 08 40 41 5f 42 64 6d 45 44 57 56 52 53 54 43 55 4b 21 | The routine behind slot 90, the end token of a line loop, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpEndLLoop` | inferred |
| 15694 | slot 128 | 230 | none | The routine behind slot 128, the lighting control stream: (code, argument) float pairs such as 4.0 with the first enabled light and 10.0 with the light count, plus the material blocks and the light-source codes 5.0 and 31.0. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource`, `__glExpLoadSpotLUT`, `__glExpValidateLighting` | inferred |
| 15847 | slot 265 | 12 | none | The routine behind slot 265, a light's attenuation: linear, quadratic and constant factors. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 15859 | slot 229 | 12 | none | The routine behind slot 229, a light's ambient colour red, green and blue, sent by the n32 build. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 15948 | slot 129 | 3048 | none | The routine behind slot 129, the colour material setting: parameter code (1 emission, 2 ambient, 3 diffuse, 4 specular, 5 ambient and diffuse), face (0 front, 1 back, 2 both) and an enable flag, or 0, 0, 0 when it is off. | `ge7.bin`; `libGLcore.so` `__glExpValidateColorMaterial` | inferred |
| 16145 | slot 133, slot 212, slot 270 | 101 | none | The routine behind slot 133, the light-path step stream: (step code, argument) float pairs, such as 6.0 with the local-viewer flag and the fixed 3.0, 4.0 and 5.0 sequences chosen by the light configuration; and behind slot 212, the two-sided lighting word of a light path: 1.0f, then the two-sided flag on the data port. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightPath`, `__glExpInitLighting` | inferred |
| 16212 | slot 117 | 6 | none | The routine behind slot 117, the ambient sum, three floats in the order red, green, blue (names inferred). | `ge7.bin`; `libGLcore.so` `__glExpLoadAmbientSum` | inferred |
| 16218 | slot 118 | 6 | none | The routine behind slot 118, the front-face material emission, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16224 | slot 119 | 6 | none | The routine behind slot 119, the back-face material emission, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16230 | slot 120 | 6 | none | The routine behind slot 120, the front-face material ambient colour, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16236 | slot 121 | 6 | none | The routine behind slot 121, the back-face material ambient colour, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16242 | slot 122 | 7 | none | The routine behind slot 122, the front-face material diffuse colour, red, green, blue and alpha. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16249 | slot 123 | 7 | none | The routine behind slot 123, the back-face material diffuse colour, red, green, blue and alpha. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16256 | slot 124 | 6 | none | The routine behind slot 124, the front-face material specular colour, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16262 | slot 125 | 6 | none | The routine behind slot 125, the back-face material specular colour, red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial` | inferred |
| 16268 | slot 116 | 120 | none | The routine behind slot 116, the specular exponent lookup table, 16 words per block. | `ge7.bin`; `libGLcore.so` `__glExpLoadSpecLUT` | inferred |
| 16291 | slot 134 | 97 | none | The routine behind slot 134, a spot light's cut-off and exponent lookup table, 16 words per block. | `ge7.bin`; `libGLcore.so` `__glExpLoadSpotLUT` | inferred |
| 16312 | slot 127 | 76 | none | The routine behind slot 127, a light's eye-space position x, y, z, w (a directional light sends its transformed direction and w = 0). | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 16398 | slot 257 | 10 | none | The routine behind slot 257, a light's diffuse colour red, green and blue, sent by the n32 build. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 16408 | slot 258 | 10 | none | The routine behind slot 258, a light's specular colour red, green and blue. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 16418 | slot 132 | 42 | none | The routine behind slot 132, a spot light's direction vector, three floats, sent once its cut-off and exponent table exists. | `ge7.bin`; `libGLcore.so` `__glExpLoadLightSource` | inferred |
| 16460 | slot 131 | 167 | none | The routine behind slot 131, a 0.0f word that closes a material block or a light-path sequence. | `ge7.bin`; `libGLcore.so` `__glExpValidateMaterial`, `__glExpLoadLightPath` | inferred |
| 24366 | slot 261 | 137 | none | The routine behind slot 261, the raster position: a valid flag here, then window x, y, z, eye z, clip w and four colour floats scaled by 0.99609375 on the data port. | `ge7.bin`; `libGLcore.so` `__glexpim_RasterPos2f` and the 23 other `RasterPos` forms | inferred |
| 25115 | slot 260 | 119 | 63 64 65 66 7b 7c 00 08 40 41 42 69 20 21 23 24 5f 25 | The routine behind slot 260, the colour clear: red here, then green, blue and alpha on the data port. | `ge7.bin`; `libGLcore.so` `Clear` | inferred |
| 25145 | slot 160 | 316 | 6e 64 60 61 63 65 66 7b 7c 00 08 40 41 42 69 20 21 23 24 5f 25 | The routine behind slot 160, the combined colour and depth clear: red here, then green, blue, 0, the scaled clear depth and 0xffffffff on the data port. | `ge7.bin`; `libGLcore.so` `CZClear` | inferred |
| 25322 | slot 161 | 139 | 63 64 65 60 61 66 7b 7c 00 08 40 41 42 69 20 21 23 24 5f 25 | The routine behind slot 161, the stencil clear: the clear value, then a second word on the data port. | `ge7.bin`; `libGLcore.so` `Clear` | inferred |
| 26344 | slot 496 | 7 | none | The routine behind slot 496, the render-node tag: the node's byte distance from the start of the resource manager's node array, stored by `Gr2PcxSwap` (`0xec4`, `0x1194`) and `Gr2DestroyDDRN` (`0x2118`, `0x21b4`) before the context type and size class on the data port. | `ge7.bin`; `gr2.o` `Gr2PcxSwap`, `Gr2DestroyDDRN` | inferred |
| 26475 | slot 173 | 226 | 6e 67 20 21 00 08 25 23 5f 24 6b 56 57 5e 4b 71 22 | The routine behind slot 173, the read-back request: origin x here, then seven words on the data port (origin y, source width, row count, words per row, two zeros). | `ge7.bin`; `libGLcore.so` `__glExpReadPixelsPack1` | inferred |
| 26537 | slot 186 | 286 | 63 67 20 00 08 21 25 23 24 5f 6b 56 57 5e 4b 71 22 6e | The routine behind slot 186, the fast copy-pixels request, six words. | `ge7.bin`; `libGLcore.so` `__glExpFastCopyPixels` | inferred |
| 26667 | slot 179 | 151 | 56 57 67 21 20 08 00 23 24 5f 25 5e 4b 71 22 | The routine behind slot 179, the end of a draw-pixel row, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpDrawPixelsUnpack4` | inferred |
| 27253 | slot 167 | 7 | none | The routine behind slot 167, a one-word pixel read parameter sent before a read-back or copy. | `ge7.bin`; `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels` | inferred |
| 27267 | slot 168 | 7 | none | The routine behind slot 168, a second one-word pixel read parameter sent in the same sequences as +0x4229c. | `ge7.bin`; `libGLcore.so` `ReadColor`, `Fetch`, `__glExpFastReadPixels` | inferred |
| 27281 | slot 187 | 7 | 70 | The routine behind slot 187, the pixel transfer zoom: 0.0f, the x zoom magnitude, then the y zoom magnitude (1.0f on the FIFO draw path and on read-back). | `ge7.bin`; `libGLcore.so` `__glExpDrawPixelsKDMA`, `__glExpReadPixelsPack1` | inferred |
| 27302 | slot 189 | 7 | none | The routine behind slot 189, the read-back end marker, one zero word sent after the rows are read from shared RAM. | `ge7.bin`; `libGLcore.so` `__glExpReadPixelsPack1` | inferred |
| 27323 | slot 188 | 7 | none | The routine behind slot 188, the transfer direction word: 1 before a DMA draw, 0 before a read-back. | `ge7.bin`; `libGLcore.so` `__glExpDrawPixelsKDMA`, `__glExpReadPixelsPack1` | inferred |
| 30210 | slot 71, slot 237 | 4000 | 5f 4b 20 22 00 08 40 41 42 21 45 44 57 56 52 53 54 55 43 64 6d 46 47 48 25 24 23 49 10 4c 4d 4e 4f 4a 51 50 | The routine behind slot 71, the second begin token of a triangle strip, one zero word; and behind slot 237, the second begin token of a triangle fan, one zero word. | `ge7.bin`; `libGLcore.so` `__glExpBeginTStrip` | inferred |
| 31234 | slot 41 | 8 | none | The routine behind slot 41, the texture span set-up, six words per span, sent in the n32 build only. | `ge7.bin`; `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan` | inferred |
| 31242 | slot 42, slot 45 | 89 | 45 44 00 08 20 21 25 24 23 40 41 42 5f 43 | The routine behind slot 42, the texture span coordinates, four words per span; and behind slot 45, a one-word stipple companion sent with a stippled texture span. | `ge7.bin`; `libGLcore.so` `__glExpTextureSpan`, `__glExpTextureStippledSpan` | inferred |
| 31268 | slot 43 | 63 | 45 44 20 21 25 24 23 40 41 42 5f 43 | The routine behind slot 43, a one-word texture environment value stored by the span store routines. | `ge7.bin`; `libGLcore.so` `Store`, `Store_B`, `Store_ND` | inferred |
| 31746 | slot 301 | 82 | 20 21 08 00 5f 22 | The routine behind slot 301, line, fewer than 5 engines: token 0. | `ge7.bin`; `gr2.so` `expLineSS` | inferred |
| 32002 | slot 354 | 65 | 20 6d 21 08 00 22 5f | The routine behind slot 354, a line with a 16-bit stipple pattern. | `ge7.bin`; The X driver only: `expFastLineSD` (two sites) and `expInitHW` | inferred |
| 32258 | slot 355 | 91 | 5f 22 20 21 08 00 | The routine behind slot 355, line, 5 or more engines: token 0; what the routine does with the token is unknown. | `ge7.bin`; `gr2.so` `expLineSS` | inferred |
| 32514 | slot 303 | 12 | 08 00 21 22 5f 20 | The routine behind slot 303, the X point list: for one x, y pair it adds the state offsets and writes the RE3 addresses that draw one pixel. The X driver sends a list of pairs under one token, and how further pairs reach the routine is unknown. | `ge7.bin`; `gr2.so` `expDrawPoints`, `expPolyPoint`, `expZeroPolyArc` | inferred |
| 33026 | slot 304 | 16 | 00 08 21 23 24 25 5f 20 | The routine behind slot 304, rectangle list: token 0. | `ge7.bin`; `gr2.so` `expDrawSolidRects`, `expDrawCID` | inferred |
| 33282 | slot 305 | 14 | 08 21 22 00 5f 20 | The routine behind slot 305, span list: token 0. | `ge7.bin`; `gr2.so` `expSolidSpans` | inferred |
| 33545 | slot 331 | 7 | 63 | The routine behind slot 331, pixel mode: one word: the window code, usually with `0x1000` set. | `ge7.bin`; `gr2.so` `expDrawSolidRects`, `expDrawCID` | inferred |
| 33552 | slot 332 | 30 | 60 6b 63 40 41 42 | The routine behind slot 332, draw state: token = colour. | `ge7.bin`; `gr2.so` `expDrawSolidRects`, `expDrawCID` | inferred |
| 33589 | slot 313 | 7 | 63 | The routine behind slot 313, opaque bitmap bracket: one word that is non-zero at entry (`0x5ef47b00`) and zero at exit (`0x5ef48e28`) of the opaque bitmap function. | `ge7.bin`; `gr2.so` `expDrawOpaqueMonoImage` | inferred |
| 33603 | slot 309 | 7 | 62 | The routine behind slot 309, plane-bit select for small windows: one word: 0, or the plane mask limited to the window's plane bits. | `ge7.bin`; `gr2.so` `expDrawCID`, the bitmap preamble | inferred |
| 33617 | slot 336 | 7 | 69 | The routine behind slot 336, clip-ID write value: one word: `(CID << 8) \. | `ge7.bin`; 33617 | inferred |
| 33640 | slot 312 | 16 | 6f | The routine behind slot 312, bitmap foreground colour: one word: the drawing colour, which the bitmap preamble also gives slot 332. | `ge7.bin`; `gr2.so` `expDrawMonoImage`, `expDrawOpaqueMonoImage` (`0x5ef4241c`) | inferred |
| 33656 | slot 311 | 16 | 6e | The routine behind slot 311, bitmap background colour: one word stored only by the opaque bitmap function, before its bitmap words. | `ge7.bin`; `gr2.so` `expDrawOpaqueMonoImage` (`0x5ef47b84`) | inferred |
| 33681 | slot 337 | 7 | none | The routine behind slot 337, pixel packing: token = packing code. | `ge7.bin`; `gr2.so` `expDrawImage`, `expReadImage` | inferred |
| 33688 | slot 341 | 27 | 67 20 21 22 00 5f 08 | The routine behind slot 341, wait for idle: one word, 0. | `ge7.bin`; `gr2.so` `expDisplayCursor`, `expStoreNormalColors` | inferred |
| 33921 | slot 348 | 142 | 67 08 21 23 24 25 20 5f 00 | The routine behind slot 348, stippled rectangle fill: token 0 before each rectangle, then six data words: stipple origin x, x1, stipple origin y, y1, x2, y2. | `ge7.bin`; `gr2.so` `expStippledFillRects` | inferred |
| 35357 | slot 327 | 128 | 20 21 08 25 23 24 67 5f 00 22 | The routine behind slot 327, image write by DMA (board command): token = x. | `ge7.bin`; `gr2.so` `expDrawImage`, kernel `_Gr2MCDMAtrigger` | inferred |
| 35400 | slot 340 | 85 | 08 20 21 25 23 24 67 5f 00 | The routine behind slot 340, rectangle copy: token = words per row. | `ge7.bin`; `gr2.so` `expCopyRect` | inferred |
| 35485 | slot 344 | 130 | 08 20 21 25 23 24 67 5f 00 22 | The routine behind slot 344, image read: token = words per row. | `ge7.bin`; `gr2.so` `expReadImage` | inferred |
| 35514 | slot 342 | 48 | 67 20 21 08 25 23 24 5f 00 5e 4b | The routine behind slot 342, image write by FIFO: token = x. | `ge7.bin`; `gr2.so` `expDrawImage`, `expDrawImage24` | inferred |
| 24072 | slot 396, slot 397, slot 398 | 262 | 00 08 24 23 25 20 21 67 6f 5f 63 5e 68 4b 43 4a 57 56 45 44 | The routine behind the three GL bitmap size classes, slots 396 to 398: it draws the bitmap through the draw command `0x5f` and writes state words `0x67` and `0x6f` first; it also writes `0x63`, which flat-primitives.md reads as clearing bits 14 and 17 of the shadowed mode word for the draw. | `ge7.bin`; `libGLcore.so` `__glExpRenderBitmap` (n32 and o32) | inferred |
| 32811 | slot 296, slot 297, slot 298, slot 299, slot 300 | 53 | 6d 60 61 62 63 65 69 64 67 68 6b 66 72 73 74 6a 6c 6e 6f 70 71 7b 7c 7d 7e | The routine behind the X reset, slots 296 to 300: run with no operands it writes the RE3 mode words to fixed defaults, in the order given in flat-primitives.md, including the logic op, blend, dither, shade, depth and stencil words. | `ge7.bin`; `gr2.so` `expInitHW` | inferred |

### Slot 261: the raster position token

Slot 261 is not texture or pixel-transfer state. The GL cores of all three releases use it only for raster-position work (`glRasterPos` and the state save and restore around it), and what the board keeps from it is, inferred, the colour that `glBitmap` and `glDrawPixels` later draw in. How many words it takes depends on the release of the microcode image the host loaded, because the operand count is whatever the HQ2 slot code reads. [binary] `libGLcore.so`, `hq2.bin` and `ge7.bin` of each release (hashes in [binaries.md](../../references/binaries.md)); the HQ2 walk is decoded from the microcode image at slot 261.

| Release | Host stores to `+0x42414` | HQ2 slot 261 code | GE7 start |
|---|---|---|---|
| IRIX 5.3 | none: the o32 GL core's `RasterPos` entry points make no store (they call the software raster position code and stop). The microcode still has the slot | one operand read, no other loads | 24459 |
| IRIX 6.2 | one word, the value 0, after the software code has set the position. All 24 `__glexpim_RasterPos` forms; also `__glExpPassRasterPosData` and `MakeCurrent` (one word 0 in each) | no operand read; four loads from the HQ2 attribute store (`0xd3`, `0xf4`, `0x115`, `0x136`) | 1374 |
| IRIX 6.5 (o32 and n32) | four words: the x coordinate to `+0x42414`, then y, z and w on the data port `+0x4277c` (a 2-component form sends z = 0 and w = 1, converting integer and double inputs to float first). All 24 forms | four slot reads (`slot16` to `slot19`), then the same four attribute loads | 24366 |

Word counts: established [binary] for the host stores (every `RasterPos` entry point read in the 6.2 o32 build, the 6.5 n32 assembly and the 6.5 o32 build; a constant-tracking scan of the whole 5.3 o32 core finds no store to slot 261 outside two struct-field false positives). Software expectation [binary] for the HQ2 code of each image.

What the routines do: the four attribute loads are four values of the board's current colour (inferred from the 6.5 caller: it latches the colour at the position). In 6.2 the GE7 routine at 1374 stores four words to shared words `0x147`, `0x148`, `0x149` and `0x8d` (a stepping-model run with no inputs; the values come from the loads, inferred), and the read-back token 263 (GE7 1384 in 6.2) stores four words to the mailbox words `0x4022` to `0x4024` and `0x8d`, which `__glExpGetRasterPosData` reads as floats at `+0x12088` after polling bit 0 of `+0x6c040` (software expectation [binary] for the host's reads, inferred for the routine's data flow). So the visible effect of 261 is "latch the current colour as the raster colour"; in 6.5 it also carries the object-space position, which the GE transforms. A model that executes no microcode must, for 261, consume exactly the words the loaded image reads (one in 6.2, four in 6.5), latch the current colour, and answer 263 with it. Whether the one word's value matters is not shown: the 6.2 host always stores 0 and the HQ2 code has no read for it.

### Thirteen tokens, per command

Word counts, senders and visible effects of the slots an Indigo model meets that the catalogue above says least about. "Words" is the number of operand reads in the HQ2 slot code ([microcode.md](microcode.md#operand-counts-from-the-slot-code), the whole table in [hq2-slot-table.md](hq2-slot-table.md)); it is the same in the IRIX 5.3, 6.2 and 6.5 images for all thirteen, and "GE7" is the routine the slot starts. Senders are read from the shipped GL cores (OpenGL `libGLcore.so`, the o32 builds of 5.3, 6.2 and 6.5 and the 6.5 n32 build), the IrisGL `libgl.so` of 5.3 and 6.2 (it shares the slot numbers), the kernel archive `IP20boot/gr2.a` and `gfx.o` of 5.3 and 6.2, and the X driver `gr2.so`. [binary]; the host stores and the word counts are established (slot 303's two words are data words, the token word is not counted: see [its section](#slots-303-and-354-operands-re3-writes-flags-and-senders)), the purpose and the visible effect are inferred from the shipped function names unless a row says otherwise. "Must reproduce" is what a model has to do for the guest to look right.

| Slot | Offset | Words, GE7 | Senders | Purpose | Must a model reproduce it | Grade |
|---|---|---|---|---|---|---|
| 1 | `+0x40004` | 1; 30 (the routine stores nothing and stalls) | None by constant in the three GL cores, IrisGL `libgl.so`, `gfx.o` or the 5.3 `gr2.so`. The kernel object `gr2.o` stores 0, 1 or 2 in `Gr2PcxSwap`, chosen by a jump table on the context type. The IRIX source's diagnostic (`diag_finish` in `ge7diag.c`, `DIAG_FINISH2` in `diagcmds.h`) clears `fin2`, stores slot 1, waits, then tests status bit 1 [source] | A finish command: in the diagnostic image it sets finish flag 2. In the full images the slot code begins with the same control word as the shared finish helper (`call 2548`) that the GL `Finish`, image-read, DMA and context tokens run | Consume one word; raise finish flag 2 when it retires. Software expectation [source] for the diagnostic image, inferred for the full images (whether the full image sets flag 2 or another is not decoded) | |
| 22 | `+0x40058` | `hq2.bin` walk: 2; 2580 | `__glExpPassLineStipple` (all releases); IrisGL `setlinestyle` | Line stipple: the 16-bit pattern, then a 1 or 0 flag that shares its condition with the line width flag of slot 23 (1 selects the wide stippled line path). With stipple off the core sends pattern `0xffff` and 0 | Yes if the guest draws stippled lines: dashed lines are visible. Consume 2 words otherwise | software expectation for the stores and operand order, inferred for the stipple flag role |
| 23 | `+0x4005c` | `hq2.bin` walk: 2; 2620 | `__glExpPassLineWidth`; IrisGL `linewidth` and `linewidthf` | Line width: the width truncated to an integer, then a 1 or 0 flag (1 selects the wide line path: widths over 100 always, widths over 9 when the core's other tests pass; otherwise 0) | Yes: line width is visible | software expectation for the stores and operand order, inferred for the width flag role |
| 24 | `+0x40060` | `hq2.bin` walk: 1; 2599 | `__glExpPassLineStipple`; IrisGL `lsrepeat` | Line stipple repeat factor (the core sends 1 when stipple is off) | With 22 | software expectation for the repeat store, inferred for the repeat-factor role |
| 32 | `+0x40080` | `hq2.bin` walk: 1; 1669 | `MakeCurrent` (the core stores 0 here when it loads a context); IrisGL `subpixel` | Subpixel positioning flag | Store the flag; the effect (snapping of point and line positions) is small. An approximation is acceptable | software expectation for the store, inferred for the subpixel role |
| 33 | `+0x40084` | `hq2.bin` walk: 1; 2665 | `__glExpEnablePointSmooth`; IrisGL `pntsmooth` | Point antialiasing on (1) or off (0). The OpenGL core sends 1 only when smoothing is enabled, the point size is 1.0 and a context mode word is not 0x1102 | Visible as smooth point edges; a model without raster antialiasing ignores it and is approximate | software expectation for the stores, inferred for the point-smoothing role |
| 34 | `+0x40088` | `hq2.bin` walk: 1; 2632 | `__glExpEnableLineSmooth`; IrisGL `linesmooth` | Line antialiasing on (1) or off (0), sent by `__glExpEnableLineSmooth` the way slot 33 sends point antialiasing | As 33 | software expectation for the stores, inferred for the line-smoothing role |
| 133 | `+0x40214` | `hq2.bin` walk: 2 per dispatch; 16145 (also started by slots 212, 219 and 270) | `__glExpInitLighting` sends one dispatch, (7.0, 1.0), which is where the observed data word `0x40e00000` comes from; `__glExpLoadLightPath` sends up to four, then a store of 0 to slot 131; IrisGL `load_paths`, `load_localviewer` and `load_backmatdef` | The lighting path: a list of (step code, argument) pairs, both floats, with step codes 3.0 to 7.0 and arguments 0.0, 1.0 or a small count, that tell the GE7 which lighting arithmetic to run per vertex; slot 131 closes the list | Yes for lit scenes. The step meanings are not decoded; keep the pairs in order and run lighting from the GL state if the pairs are not interpreted. Purpose inferred | software expectation for the stores, inferred for the purpose |
| 228 | `+0x40390` | `hq2.bin` walk: 2 per dispatch; 2713 | `__glExpPassPolygonOffset` sends 4 words (two dispatches); IrisGL `displacepolygon` | Polygon offset: four floats in two 2-word dispatches (the role of each is not decoded) | Yes for decals and outlines drawn over filled polygons: the depth offset is visible | software expectation for the stores, inferred for the purpose |
| 230 | `+0x40398` | `hq2.bin` walk: 1; 206 | `MakeCurrent` stores 0 (all releases) | A context-load step; the effect is not known | Consume one word; nothing visible is known | software expectation for the stores, inferred for the purpose |
| 246 | `+0x403d8` | `hq2.bin` walk: 1; the walk reaches an end word right after the read, so the HQ2 appears to keep the word itself (the GE7 start 1336 listed for it in the GL token table lies past that end word and is the routine slot 233 starts) | `__glExpPassEdgeFlag` (0 or 1), reached from the GL edge-flag calls | The polygon edge flag for the following vertices | Yes in polygon modes that draw edges (hidden edges are not drawn); no visible effect otherwise. Inferred | software expectation for the stores, inferred for the edge-flag role |
| 303 | `+0x404bc` | `hq2.bin` walk: 2 data words, x then y; GE7 32514, 12 words. The token word is not an operand for slots 303 to 306 ([below](#slots-303-and-354-operands-re3-writes-flags-and-senders)) | The X driver only, established [binary] in `gr2.so` (6.5): `expDrawPoints`, `expPolyPoint` and `expZeroPolyArc`, which store 0 to the token and then an x, y pair per point (origin added) to the data port. No GL core, IrisGL `libgl.so`, kernel object or PROM image sends it | Draw one pixel for each x, y pair of the list the X driver sends under the one token | Yes: one pixel per pair, positions and RE3 values below | |
| 354 | `+0x40588` | `hq2.bin` walk: 6: the token word (read and dropped) and five data words, the line pattern, then x1, y1, x2, y2; GE7 32002 | The X driver only: `expFastLineSD` (two sites) and `expInitHW` | A line with a 16-bit stipple pattern. Each list ends with pattern `0xffff` and a zero-length segment, which restores RE3 `0x6d` to its solid reset value | Yes for stippled lines; the restoring call at start-up and list ends draws nothing that matters | |

The 354 call in `expInitHW` is the one a guest reports "after the VC1 stores": it comes from the X server's own start-up (`gr2.so` in 5.3, 6.2 and 6.5), not from the kernel. The three data words before it (`0xffffff`, 3, 0) belong to slot 332, which the same function sent just before. Software expectation [binary] for the sequence.

### Slot 417, the console image's pixel transfer

A fourteenth token, kept apart because it is not in the full microcode: `hq2.bin` of 6.5 has no word at slot 417 (walked here), and the slot table built from the 5.3, 6.2 and 6.5 images has no row for it ([hq2-slot-table.md](hq2-slot-table.md)). It exists only in the console image pair that the PROMs and the kernel carry. Read from the R3000 Indigo PROM 4.0.1 Rev C (`070-8088-xxx`, sha256 `00b95651...54c01`; the HQ2 image at file offset `0x3ab84` and the GE7 image at `0x38880`, addresses below are its own) and checked against Rev D (`070-8088-002`) and the kernel's built-in pair in `gr2_tpucode.o` of the IRIX 5.3 R3000-board `gr2.a`. [binary]

| Slot, offset | Words, GE7 | Senders | Purpose | Must a model reproduce it |
|---|---|---|---|---|
| 417, `+0x40684` | 5 (the token word, then four on the data port `+0x40000`); GE7 201 in the R3000 Indigo PROM's image, 208 in the kernel's built-in image, 245 in the IP20 PROM images (the numbering is 44 lower in the R3000 PROM's image, as in the kernel pair of [console-microcode-ip22.md](console-microcode-ip22.md)) | One store, `0xbfc06f84` in the routine at `0xbfc06efc` (`0xbfc07764` in Rev D), called twice by the PROM's "CPU to bitplanes DMA test" (`0xbfc07058`), which `0xbfc07be8` runs after the DAC, VC1 and XMAP tests of the power-on graphics check. No store in the IP20 PROMs, and none in `gr2.a`, `lg1.a` or `kernel.o` of the 5.3 R3000 set | A rectangle pixel transfer: token word 1 for a write into the bitplanes, 0 for a readback, then x0, y0, x1, y1; the pixels move by PIC1 DMA to the HQ2 DMA port `+0x6a068` | Yes, or the PROM's graphics power-on check fails: consume the five words, apply the rectangle and direction, and raise finish flag 1 (status bit 2) |

- **HQ2 side.** The word at 417 jumps to 581, which calls the pre-call at 600 (it starts GE7 252, an idle routine), reads RAM0 slots 8, 1, 2, 3 and 4 (the token word, then the four data words; slot 4 is the read-last) and starts GE7 201. Software expectation [binary] for the walk, which has the same shape in the kernel's built-in image (GE7 208) and in the IP20 4.0.5D console image (GE7 245). The GE7 routine at 201 is word for word the IP20 routine at 245, except 13 words whose low half differs: eleven constants-block indices lowered by 4 (the constants hold the same values) and one branch target lowered by 44. Software expectation [binary].
- **Host sequence** (R3000 PROM, `0xbfc06efc`; arguments: board base, direction, x0, y0, x1, y1, buffer). It builds a PIC1 descriptor array for the buffer (`0xbfc06d08`, one descriptor per page, see the PIC1 page of the chips repository), stores 0 to `fin1` (`+0x6a048`), stores 1 (write) or 0 (readback) to `+0x40684`, then x0, y0, x1, y1 to `+0x40000`, starts the PIC1 transfer and waits for it (`0xbfc06e64`), then polls status bit 2 up to 20 times with a 1000 microsecond delay each, printing "DMA test: GE7 not responding." when it never rises, and clears `fin1` on success. The test sends a 256-word ramp at (0, 0) to (255, 0) and again at row 1023, reads each row back and counts mismatches. Software expectation [binary].
- **What the routine writes.** With a stepping run on the R3000 PROM's GE7 image (the stepping model's data path is inferred, [microcode.md](microcode.md#the-data-path)): RE3 `0x67` = `0x180000` for flag 1 or `0x100000` for flag 0, `0x00` = 0, `0x08` = 0, `0x20` = (x0 + `0x800`) << 11, `0x25` = (y1 + `0x800`) << 11, `0x24` = (y0 - 1 + `0x800`) << 11, `0x23` = `0x200000`, `0x5f` = `0x200000`, `0x21` = ((x1 + `0x800`) << 11) | 1 and finally `0x67` = 0; one shared-RAM store of width times height minus one. These are the same values the diagnostic's slot 9, 11 and 56 routines write ([microcode.md](microcode.md#the-pixel-dma-routines-as-known-answers)). Inferred for the roles; the write list and values are the stepped path.
- **When fin1 rises.** At the routine's end, not at the end of the DMA: the flag-0 path ends in two control `0x34` words (GE7 231 with field 2, 232 with field 4) and the flag-1 path in 238 and 239, after the last RE3 write (`0x21`) and before the stall word, and no word in between waits on an input. Which of the two fields drives status bit 2, and whether the engine is held back until the pixel words arrive, is **unknown**: the routine alone does not show it. Inferred for the position. A model that raises the flag when it has consumed the five words, or when the PIC1 transfer ends, passes the PROM test either way, because the PROM clears `fin1` before the token and reads it only after the transfer has finished. Settling it: [questions/hq2.md](../../questions/hq2.md#12-when-does-finish-flag-1-rise-for-slot-417).
- **Not the IP20 test's token.** IP20 4.0.5G carries the same host routine at `0xbfc07aec` with the same steps (clear `fin1`, flag, four words, wait, 20 x 1000 microsecond polls) but stores its flag at `+0x40024`, slot 9 (`0xbfc07b7c`); the PROM's console image has no handler at slot 9 and nothing calls the test. IP20 4.0.5D has no pixel-transfer test and no store to either slot. The R3000 routine is the version that was adapted to its own image (slot 417), which supports reading the IP20 copy as carried-along diagnostic code (inferred). Software expectation [binary] for the stores and the absence of callers (a scan for stores to `+0x40024` and `+0x40684` after `lui 0x4`, which finds both known stores).
- **Not read.** Slots 418 (`+0x40688`, GE7 243 in this image) and 419 (`+0x4068c`, 258): no sender, purpose unknown.

### Slots 303 and 354: operands, RE3 writes, flags and senders

Read from the 6.5 base set: `hq2.bin` (`0c1fbe18...fc94`), `ge7.bin` (`085d9e92...4729`), `gr2.so` (`eb5aa0c9...`), the o32 and n32 GL cores and the IrisGL `libgl.so` of both ABIs. The 5.3 and 6.2 images were not held for this pass; their equal walks and GE7 starts stay as recorded in [hq2-slot-table.md](hq2-slot-table.md). Reproduce with the HQ2 decode of slots 303 and 354, a stepping run of the GE7 program with the pointer rules and the register-ALU rule on, and the reachability listing. Those two rules are what this section needs; the stepping model's default run does not carry them, which is why the earlier reading below was wrong. Pass each rule as its own argument: the model now rejects an unknown or combined option, where it used to ignore a combined argument silently.

**HQ2 side** (software expectation [binary] for the words).

| Slot | HQ2 words | Reads | GE7 start |
|---|---|---|---|
| 303 | 5480 to 5484: control `0x0009`, `0xa0` `0x0100`, read slot 0, read slot 1 | 2, into RAM0 0 and 1 | 32514 |
| 354 | 4794 to 4803: control `0x000d`, `0xa0` `0x0100`, `op40 0x3401`, control `0x0080`, then `op60` `0x2480`, `0x2400`, `0x2420`, `0x2440`, `0x2460` | 6: the `0x3401` read and five data words, the latter into RAM0 `0x24`, `0x20`, `0x21`, `0x22`, `0x23` | 32002 |

The RAM0 address of a `0x24nn` read is `0x20 + ((operand - 0x2400) >> 5)`. Inferred, strong: four routines read exactly the RAM0 words this gives (slot 301 at GE7 31746: `0x20` to `0x23`; slot 307 at 31835: operands `0x2400`, `0x2420`, `0x2520`, `0x24e0`, `0x2500`, `0x2540` against RAM0 `0x20`, `0x21`, `0x29`, `0x27`, `0x28`, `0x2a`; slot 335 at 35074; slot 354 itself).

**The token word of slots 303 to 306 is not an operand; that of 301 and 354 is read and dropped.** Slots 303 to 306 share the `0x0009` and `0xa0 0x0100` prefix and read 2, 4, 3 and 3 words: the data words of one element (point, rectangle, span; [x-server-tokens.md](x-server-tokens.md)), with no read left over for the token word, which the X driver always stores as 0. The 301, 354, 355 and 356 family starts with `op40 0x3401`, and there the count includes the token. Software expectation for the counts, the senders' word order and the GE7 arithmetic below; inferred for the claim that the HQ2 drops the token word of the first family (the `0x0009` control word is undecoded). It replaces this page's earlier reading of slot 303 as "token word, then one data word": with a token in RAM0 slot 0 the routine would add the origin to a constant 0 and take its y from x. Whether the HQ2 re-dispatches the routine for every further pair sent under one token (every sender does that), or how the data port stream is cut into elements: not decoded (the data-port code at HQ2 513 onward is not read).

**Operand layout.**

| Slot | Data words after the token, in order | Notes |
|---|---|---|
| 303 | x, y | the sender adds the drawable origin itself |
| 354 | pattern, x1, y1, x2, y2 | the pattern is the 16-bit line stipple, `0xffff` when solid; x1, y1 from RAM0 `0x20`, `0x21`, x2, y2 from `0x22`, `0x23`, the pattern from `0x24` |

Slots 301 and 354 start different GE7 routines but take their four coordinates the same way; 354 adds the pattern word (GE7 32032 reads RAM0 `0x24`, 301 has no such read). Software expectation [binary] for the words and the sender order, inferred for the names.

**State both routines read.** GE7 32514 and 32002 begin with a control `0x31` word loading the state pointer with `0x30`, then add state word `0x30` to each x and subtract each y from state word `0x31` (the pointer moves on after the first `0x37` word, [calls and returns](microcode.md#calls-and-returns)). Slot 334 (`+0x40538`, GE7 33538) writes `0x30` = operand 0 and `0x31` = 1023 minus operand 1 (a stepping run of GE7 33538 with the pointer rules). No program read sends slot 334, and the X driver adds the origin to every coordinate itself, so `0x30` and `0x31` stay at what the X reset routine (GE7 32811) leaves: it loads 0 and `K[0xa4]` = 1023 a few words before it stores both words from registers (REGE, not modelled), so the likely values are 0 and 1023. Inferred. The 1023 turns a top-down y into a bottom-up one: RE3 y is `1023 - y`.

**Slot 303: RE3 writes in order** (GE7 32514 to 32524, then 32525 after the stall; straight line, no branch; `K[n]` is constants word n). Software expectation [binary] for the order, the constants and the RE3 addresses. The `0x21` and `0x22` values are inferred, because they depend on the pointer rules; the `0x20` value is inferred too, because it depends on the register-ALU rule.

| Order | RE3 address | Value |
|---|---|---|
| 1 | `0x08` | `0x8000` |
| 2 | `0x00` | 0 |
| 3 | `0x21` | `((state31 - y) XOR 0x800) << 11` |
| 4 | `0x22` | the same value as `0x21` |
| 5 | `0x5f` | 2 (the PNT2I command) |
| 6, after the stall | `0x20` | `((state30 + x) XOR 0x800) << 11` |

With `state30` = 0, `state31` = 1023, x = 100 and y = 20, the pointer rules alone give `0x21` = `0x22` = `0x005f5800` and the register-ALU rule alone gives `0x20` = `0x00432000`, both as the formulas say; each rule alone gets the other write wrong (the pointer rules alone `0x20` = `0xfac00000`, the register-ALU rule alone `0x21` = `0xffbf6000`). **With both rules on, one run gives all three: `0x20` = `0x00432000`, `0x21` = `0x22` = `0x005f5800`**, and the formulas above hold on four more input sets (`state30`, `state31`, x, y = 7, 1000, 752, 5; 0, 1023, 0, 0; 0, 1023, 1279, 1023; -5, 1023, 3, 2000, the last with the 32-bit wrap), compared against a direct evaluation. The "combined run" that gave `0x20` = `0xfb000000` and `0x21` = `0xffbf6000`, the figures this section carried before, was an invocation fault and not a model fault: the two rule names were passed as one argument (an unquoted shell variable in zsh is not split), the model matched neither by exact name and ran with neither rule; the run with no rule at all gives exactly those two values. Fixed in the model (it now exits with an error on an unrecognised or space-joined option), not worked around. The formulas stay inferred, because each option is an inferred rule, but the two no longer conflict. The XOR with `0x800` flips bit 11, which is the `+ 0x800` bias of the console routines for coordinates inside the 12-bit signed range. The colour is not an operand: it is the RE3 colour words that the draw-state token (slot 332) wrote. The write of `0x20` comes after `0x5f`; whether RE3 draws with the new or the previous `0x20`, or latches the command until the next write, is unknown.

The `0x20` value rests on one rule the data-path model does not fix. Word 32520 puts the multiplier on the result bus (BUSEL) and XORs the register that holds `state30 + x` with `0x800` in the ALU; word 32523 multiplies `0x800` by a register that word 32521 loaded. If a register write keeps the bus value (the stepping model's default), `0x20` is `y' << 22` and neither x nor `state30` ever reaches RE3, so a point routine would ignore x and `0x20` would carry a function of y that no coordinate register can use. If it keeps the ALU result (the register-ALU rule), `0x20` is the biased x, as for `0x21`. Inferred for the second reading, on that dead-code argument; no known answer exercises a register write after a BUSEL word.

**Slot 354: RE3 writes in order, first pass of the loop** (GE7 32002 to 32057; the stepping model's no-branch path): `0x20`, `0x6d`, `0x6d`, `0x6d`, `0x21`, `0x08`, `0x08`, `0x08`, `0x00`, `0x22`, `0x5f` (= 2), `0x6d`. Words 32035 to 32057 are a loop (the cond 7 word at 32057 tests flag line `0x64` and jumps back to 32035), so a line issues one such group per pass; the pass count, and the polarity of the test, are not fixed by any known answer. One cond 4 word (32022, flag line `0x60`, polarity unknown) calls a register-only subroutine at 32060 to 32066 that writes nothing to RE3 (see the condition 4 bullet below). Software expectation [binary] for the order and the branch words.

- `0x6d` first write (word 32038) and last (32055, inferred, needs re-deriving) = `((pattern << 8) AND 0xffff00) OR 1`: word 32032 multiplies RAM0 `0x24` by `K[0xa3]` = `0x100`, 32033 masks with `K[0xb0]` = `0x00ffff00`, 32036 ORs `K[0x89]` = 1. With the pattern `0xffff` this is `0x00ffff01`, the value the microcode reset writes to `0x6d` ([devices/re3](../../devices/re3/README.md#addresses-the-microcode-writes)). Inferred (multiplier selects 4 and 6 as the model has them); it holds in every select variant the stepping model offers (`HELD`, `ZERO4`, `MPYB6`). Only these two of a pass's four `0x6d` writes follow the formula; the two between them are below.
- **What the words before the loop compute** (GE7 32003 to 32022, read word by word; the first sixteen words after the start are the same words as the start of the slot 301 routine at 31746, which is how the plain line routine begins). Inferred, strong for the arithmetic of each word (operands, operation and result taps as in [the data path](microcode.md#the-data-path)), inferred for the names. 32003 to 32006 form X2 and X1 (`state30` + x2, x1) and Y2 and Y1 (`state31` - y2, y1); 32007 DY = Y2 - Y1 = y1 - y2; 32008 DX = X2 - X1; 32009 and 32010 take the smaller and the larger magnitude of DX and DY (IMINABS, IMAXABS; the image has six such pairs, all in X line routines: GE7 31753, 31802, 31839, 32009, 32265 and 32316); 32010's bus word is 2 times the smaller one (the constant 2, `K[0x8a]`, times the previous ALU result); 32012 and 32013 give |DX| and |DY|, kept in registers 5 and 1 and in RAM1 word 4; 32014 is |DX| - |DY| and 32015 shifts it right by 31, its sign, which says which axis is the long one; 32016 and 32017 are SLRREG words (their constants-index fields, `0x89` and `0x8a`, name the constants 1 and 2, which fits a shift count; so does B = register 13, which holds |DX| - |DY|, and the stepping model cannot tell them apart), and the result of 32015 goes to register 12 and that of 32016 to register 2; 32020 subtracts RAM1 word 4 from register 4 (the larger-magnitude delta) and its flag is what 32022 tests. These are the quantities of an integer line walk (twice the smaller delta, the larger delta, an axis selector); register 6 starts as twice the smaller magnitude (32012). The roles of registers 2 and 6 in the loop are not shown by any known answer.
- **Condition 4 is a call, so the 32060 block is a subroutine, not an exit.** The word at 32022 (cond 4, flag line `0x60`, target 32060) is the only word in the image that reaches 32060, and the block 32060 to 32066 ends in a cond 9 return with its delay word and writes nothing to RE3. The earlier reading "skips to a register-only block" took cond 4 for a plain branch. Counted over the 6.5 `ge7.bin`, 88 of the 89 distinct targets of cond 4 words reach a cond 9 return, as 30 of 30 do for cond 2, 126 of 128 for cond 6 and 364 of 373 for cond 8, against 110 of 205 for cond 3, 282 of 534 for cond 7 and 18 of 45 for cond 1, so cond 4 is a conditional call like cond 8 ([calls and returns](microcode.md#calls-and-returns)). Rule: the targets of cond words with control `0x36`, `0x37`, `0x16` or `0x17`; from each target a walk takes every word in turn, ignoring branch targets, and counts as reaching a return at the first cond 9 word. It gives up at a cond 10 word with no target or after 400 words. Without the control filter, cond 3 and cond 7 have 207 and 537 targets, with the same counts. Inferred. For slot 354 the call re-writes registers 4, 8, 9, a, b and c and RAM1 words 4 and 5 (the values the lines before it computed from DX and DY), a re-orientation of the set-up, and the routine continues at 32023 with the new values. Whether it is taken for a y-major line (flag `0x60` tested on register 4 minus |DX|, equal when the long axis is x) is inferred from the compare alone; the polarity of `0x60` and whether a cond 4 call has a delay slot are not fixed by any known answer. The stepping model, its step and path modes and the reachability listing treat cond 4 as a branch, which is why every earlier run of 32002 either skipped this block or ended in it.
- **Why the stepping model never carried the end points to RE3.** The earlier note put the cause in the multiplier selects. The first cause is a missing ALU function: the stepping model's `alu` has no entry for functions 44, 45 and 46 (SLRREG, SARREG, SLLREG) and returns 0 for them, and 354 uses them at 32016 and 32017 (SLRREG), 32050 (SLRREG) and 32051 (SLLREG); the result of 32016 becomes register 2, which every pass uses. Software expectation for the missing entries and the four words. Three more fields of the routine are outside the model: the multiplier B select 2 at 32037, RAM2 destination 3 at 32034 and register destination 2 at 32036 (a store to RAM2 word 0 at 32034 and a read of it as multiplier B at 32037 pair up, so select 2 is probably RAM2 as selects 0 and 1 are RAM0 and RAM1; inferred, weak). A trial run on a patched copy of the stepping model with five guesses (SLRREG, SARREG and SLLREG shift A by the low five bits of B; IMINABS and IMAXABS return the absolute value of the operand they select; B select 2 reads RAM2 and RAM2 destination 3 writes it; cond 4 is a call with one delay word and cond 9 a return with one; flag `0x60` is high when the ALU result is non-zero) makes the first-pass `0x20`, second `0x6d`, second and third `0x08` and `0x22` depend on the end points, and the pass count and the other writes still come out wrong (`0x21` constant, the stipple word shifting left by two bits each pass, no exit within 400 steps), so at least one more rule is missing; none of the five has a known answer and none is in the model. Experiment, not evidence.
- **Where each write of a pass comes from** (software expectation [binary] for the source word and the operation, from the result-tap rule that a write sends the result of the word two earlier; a bus word sends the multiplier output, any other word the ALU result). `0x20` at 32037: the multiplier passing register 0 (32035; register 0 holds X1 from 32005 and is rewritten at 32026, 32031, 32043 and 32057). First `0x6d` at 32038: OR of the constant 1 and register 3 (32036), register 3 being the masked pattern from 32034 and rewritten at 32055. Second `0x6d` at 32039: ISUB of register 6 and register 2 (32037), the same operation as the loop test at 32055. Third `0x6d` at 32040: FIXA of the previous multiplier output (32038), a float converted to an integer. `0x21` at 32041: the multiplier passing register 1 (32039; register 1 is |DY| from 32014, rewritten at 32028 and 32045). `0x08` at 32042, 32043, 32044: the multiplier passing RAM1 word 1 (32040), then IADD of registers 4 and 5 (32041), then IADD of register 0 and the previous multiplier output (32042). `0x00` at 32047: the multiplier passing RAM1 word 0 (32045). `0x22` at 32049: IADD of register 15 and register 2 (32047; register 15 is X2 from 32004 and is rewritten at 32041). `0x5f` at 32052: the multiplier passing the constant 2, `K[0x8a]` (32050). Last `0x6d` at 32055: the same OR as the first (32053). Inferred; needs re-deriving, since 32055 is the ISUB.
- **The middle `0x6d` writes.** The second is a register difference (register 6 minus register 2, the loop test's operation), not a pattern word; the third is an integer converted from a float, probably from the reciprocal built at 32024 to 32031 (the seed ROM, MPYB 4, and two correction steps). Inferred, weak for the roles; the values are unknown because registers 2 and 6 depend on the shifts above. Only the first and last `0x6d` carry the pattern.
- **The pattern between passes: a 16-bit rotate by the low four bits of the `0x22` value.** Words 32047 to 32055, read in full. 32047 adds registers 15 and 2, and that sum is the value written to `0x22` two words later. 32048 ANDs it with `K[0x94]` = 15 (register 7 after 32049) and 32049 subtracts that from `K[0x95]` = 16 (register 14 after 32050). 32050 is SLRREG of register 3 by register 7 and 32051 SLLREG of register 3 by register 14, so with *t* the low four bits of the sum, 32052 ORs register 3 shifted right by *t* with it shifted left by 16 - *t*. 32053 ORs register 3 with `K[0x89]` (= 1); 32054 ANDs with `K[0xb0]` (`0x00ffff00`); 32055 is an ISUB of registers 6 and 2 with REGWR = 3. The claim that the `0x6d` write at 32055 sends the old register 3 ORed with 1 is inferred and needs re-deriving. Register 3 holds the pattern in bits 23:8 (32032 to 32034), so each pass rotates the 16-bit pattern right by *t* and the next pass's first `0x6d` carries the rotated pattern: the stipple phase advances by the low four bits of the `0x22` value. Software expectation [binary] for the words, the two constants and the register routing; inferred, strong, for the reading that the shift count of SLRREG and SLLREG is register B: the 16 - *t* operand exists only to complete a rotate under that rule, and all 264 SLRREG, SARREG and SLLREG words of `ge7.bin` take ALUB = 3 (register REGD), none a constant or a previous result. A model run of 32045 to 32055 with count = B and with select 6 taking the ALU result (not the BUSEL bus value of 32050) reproduced the exact 16-bit rotate for five pattern and *t* pairs (including *t* = 0 and *t* = 7); with the bus value as select 6 it does not. Model output, not a known answer: no host test fixes it. What stays open is the pass length: *t* depends on register 2, which words 32016 and 32017 set from a register shift whose count (register 13, `|DX| - |DY|` on the stepping model's path) cannot be a sensible shift, see [the open table](#still-unknown-and-what-would-settle-it).
- **The end points at `0x20`, `0x21` and `0x22`.** They are the register values listed above, not the end points themselves: `0x20` is register 0 and `0x21` register 1 (each held X1 and |DY| before the loop and is rewritten in it), `0x22` is register 15 plus register 2. The routine does not write the form `(v + 0x800) << 11` that slot 303 and the console routines write at `0x20`, `0x21` and `0x22`: no word of 32035 to 32057 XORs `0x800`. Whether RE3 takes another format for this command, or the model is wrong about those registers, is unknown. Values: unknown.
- **Pass count.** The loop is 32035 to 32057; the cond 7 word at 32057 branches back while the ISUB of registers 6 and 2 at 32055 is non-zero (line `0x64`, active low, the polarity the known answers fix), and 32056 then replaces register 6 by that difference. Each pass therefore subtracts register 2 from register 6, and the loop ends when the two are equal before the subtraction. Inferred from the words. The pass count for a given line is unknown: register 6 starts as twice the smaller magnitude and is also rewritten at 32047, and register 2 comes from the SLRREG at 32017.
- **Several segments in one call.** Established for the senders: one token word, then five words (pattern, x1, y1, x2, y2) per segment, then `0xffff`, 0, 0, 0, 0, then a store to slot 490. The HQ2 word list reads one token and five data words and starts GE7 32002 once; the control words before the reads (`0x000d`, then `0xa0` `0x0100`) are the same family as slots 301 and 355 and differ from the point, rectangle and span lists (`0x0009`) in one bit. How a list of several segments becomes several starts is not decoded (no word of the slot's list loops, and slot 490 has no HQ2 word), so whether the pattern word of segment 2 is read through the same code, whether the loop at 32035 handles one segment, and what the zero-length terminator does in the set-up (the DX and DY of 0 give a zero magnitude for both axes) are unknown. The old reading "a model may draw nothing for the zero-length group and must latch `0x6d`" stays an inference.
- Reading the sender, the pattern word is the GC's 16-bit dash pattern per segment (`expFastLineSD`, `lhu` at `0x5ef6918c`, stored at `0x5ef69250` before each segment's four coordinates), and every list ends with `0xffff`, 0, 0, 0, 0 (`0x5ef69b2c`): a zero-length segment with the solid pattern, which puts `0x00ffff01` back into RE3 `0x6d` so the next solid line is not stippled. `expInitHW` sends that same group once at start-up. Software expectation for the sends, inferred for the effect. A model may draw nothing for the zero-length group and must latch `0x6d`.

**Finish flags.** Neither routine, nor any word either can reach through all its branches, is a control `0x34` word, the word that raises a finish flag in the routines that do ([microcode.md](microcode.md#the-re3-output-path)); neither HQ2 word list calls the finish helper at HQ2 word 2548 that slots 340, 341, 342 and 344 call. So slots 303 and 354 raise neither `fin1` nor `fin2` (nor `fin3`). Software expectation [binary] for the walks; the HQ2 control words `0x0009`, `0x000d`, `0x0080` and `0x0100` are undecoded, so a flag raised by the sequencer itself is not excluded. No sender polls a flag after either token: the X driver's later polls follow slot 341 and 344 only. For comparison, slot 417 ends in two `0x34` words and the host polls `fin1` after it ([above](#slot-417-the-console-images-pixel-transfer)).

**Senders** (searched for stores at `+0x404bc` and `+0x40588` as displacement 1212 and 1416 from the FIFO base, and for the constants). Software expectation [binary]:

- The X driver `gr2.so` (6.5): slot 303 in `expDrawPoints` (`0x5ef4d354`; points of a PolyPoint, one token, then x and y with the origin added per point, then slot 490), `expPolyPoint` (`0x5ef5bd98`; only when both values fit in 11 bits after the origin is added) and `expZeroPolyArc` (four sites). Slot 354 in `expInitHW` (`0x5ef568dc`) and `expFastLineSD` (`0x5ef69190` and `0x5ef69cc0`).
- The OpenGL core (o32 and n32), the IrisGL `libgl.so` (o32 and n32), `gfxinit`, and the IP20 and IP22 `gr2.a`, `gfx.o` and `rrm.o`: no such store (the displacement hits in the GL cores are context-structure clears in `__glim_HistogramEXT` and the like). The kernel does not send either. The PROM console image has no HQ2 word at either slot (the HQ2 decode of the cut 4.0.5D image finds none), so the PROM cannot.

**What would settle the rest** (board experiments; no hardware measurement is planned, so these stay unknown): (1) draw one X point and one X line on a cleared window and read the whole framebuffer back, with `0x30` and `0x31` at their reset values: the pixel position gives the x and y formulas, and a drawable origin other than zero shows whether the origin is added twice. (2) Draw a short stippled line with pattern `0x0f0f` and a long one: the pixel pattern gives the role of `0x6d`, and a line longer than one pass of the loop shows the pass count. (3) Send slot 303 with a token word other than 0 and a first data word that differs from the second: only the data words should matter if the token is dropped.

The Indy and Indigo2 Express GL core stores the same offsets in the same order: [ip22-slot-comparison.md](ip22-slot-comparison.md).

## What the X server pushes

The X driver (`gr2.so`) forms its FIFO addresses as `base + 0x40000 + immediate`. Offsets seen in its drawing, window, glyph, image
and initialisation code (committed disassembly under `gr2_ddx/asm`): `+0x404b0`, `+0x404c0`, `+0x404c4`, `+0x404cc`, `+0x404d4` (most used
in window and solid-fill code), `+0x404dc`, `+0x404e0`, `+0x404e4`, `+0x404e8`, `+0x404ec`, `+0x404f0`, `+0x404f4`, `+0x404f8`, `+0x404fc`,
`+0x40500`, `+0x40510`, `+0x40514`, `+0x4052c`, `+0x40530` (the two most used), `+0x40540`, `+0x40544`, `+0x40550`, `+0x40558`, `+0x40568`,
`+0x40588`, `+0x4058c`, `+0x40590`, and `+0x407a8`; data goes to `+0x4077c`. Their GE routine starts are the range 31835 to 35514 in
`hq2.bin` (the X server has its own routines rather than the GL core's). Software expectation [binary] for the offsets (the token names
are unknown). Operand layouts of the rectangle, span, point, line, copy, image and clip-ID tokens are in [x-server-tokens.md](x-server-tokens.md); the rest are not catalogued.

## What a model needs

- **PROM console.** Probe words (`0xdeadbeef` at `+0x6a07c`, board revision, backend revision, GE count and revision, VC1 revision);
  the microcode load windows for HQ2 and GE7 that accept writes and read back with the verify masks; shared RAM; the INIT / COLOR /
  PNT2I / RECTI2D / CMOV2I / DRAWCHAR / RECTCOPY tokens implemented directly (their operand layouts are above) with a framebuffer
  the colour table and the XMAP5 colour mode map to the screen; the INT2 FIFO status bit. Executing the loaded microcode is not
  required: the images are fixed and the effect of nine tokens is described here. A model that wants to execute them needs the GE7
  and HQ2 instruction sets, which are unknown.
- **IRIX X.** Everything above plus the X server's FIFO tokens (about 30, unnamed), VC1 cursor and window-ID handling, XMAP5 modes, and
  pixel DMA through the MC. The tokens' operand layouts for 2D drawing, copies and images are in [x-server-tokens.md](x-server-tokens.md); stipples, tiles and glyph blits are not yet catalogued.
- **GL.** The 131 token addresses above with their operand layouts for lighting, matrices, primitives and pixel transfer, plus the **GE7 and
  RE3 behaviour behind them**: the results the engines produce for transform, clip, lighting, setup and rasterisation. Without a
  decoded instruction set the only route is a behavioural reimplementation of each routine, validated against the GL
  specification; the instruction set and the RE3 parameter format remain the open work (see the two question files).

## Review (2026-11-23)

Independent check against `hq2.bin`, `ge7.bin`, the 4.0.5D PROM, `gr2_tpucode.o` and the n32 `libGLcore.so` (SHA-256 `b6731da1...` confirmed; the survey's binaries list carried a different hash for it and is corrected). Details for the GE7 side are in [devices/ge7](../../devices/ge7/README.md#review-2026-11-23).

- CONFIRMED: slot = bits 10:2; console tokens at 401 to 409 with 403 absent in both images and 409 absent in `hq2.bin`; the six console GE starts; `hq2.bin` attribute reading of slot 99 (empty, resolved through the table) as stated; PROM flow control (`0xbfb801c3` bit 0 polled before the token store); RECTI2D and RECTCOPY operand order and the `1024 - y - height` flip; 4864/width budget; entries 3073 and 3074 written by `0xbfc0f590` as (255,0,0) and (255,255,255); data ports `+0x40000` (PROM) and `+0x4077c` (kernel image); HQ2 loader copies 16 words from `0xfc` to `+0x6a000` and writes records to `+0x60000 + 4 * address`; INIT at `+0x40644`.
- CONFIRMED: every row of the table reproduces its slot and GE routine from `hq2.bin` (script, 131 rows). Twelve function names confirmed in the GL core.
- WRONG (fixed): one markdown row had been fused with the last four rows of the n32-only list (`| 1351 || ...`); split.
- WRONG (fixed): the count "140 tokens" is 131 addresses in the table; text corrected.
- WRONG (flagged, not removable by this review): the row `+0x42000` (slot 0, "SwapToPipe4", GE 30). The function stores through a register holding `0x42000` only at displacements `+0x1c4` and `+0x77c`, never at displacement 0, and a constant-tracking scan of the whole n32 GL core finds no store to `+0x42000` at all. The row is the base of the `0x42000` window, so it is not an observed token; the same is probably true of `+0x4ec00` (no store found; a tracking miss in the o32-style path is possible). Both are now unverified, and "30 = buffer swap" is a name guess.
- GRADE (gap, not changed): the same scan finds stores to `+0x40000` (`SlowRenderBitmap`), `+0x420f4` to `+0x42114` (the nine slots 61 to 69, written by `PassMatrix`, evidently the nine elements of a 3 by 3 matrix) and `+0x42218`, none of them in the table. Slots 63 and 64 have no `hq2.bin` word, 65, 66, 68 and 69 have a word that starts no GE routine, 61, 62, 67 start 860, 812, 1565, and `+0x42218` (slot 134) starts 16291. The table is therefore not complete, and "the 131 token addresses above" should not be read as all of them.
- GRADE: "operand words" counts are inferred, as stated; not rechecked.
- UNVERIFIED: the X server offsets list and the o32 build (neither object is held); PROM 4.0.5G INIT value by board revision; the meanings of DRAWCHAR's x offset, y offset and advance words (the row word's bit order is settled above); the INT2 status-bit mapping (chips repository).

## Still unknown, and what would settle it

Slots 303 and 354 only; the other open points of this page sit in the sections that raise them.

| Unknown | What would settle it |
|---|---|
| Slot 303: whether RE3 draws with the `0x20` written after `0x5f`, and the reset values of state words `0x30` and `0x31` (probably 0 and 1023) | the RE3 command and register semantics (no shipped program writes them); a numeric run of the X reset routine at GE7 32811, which needs REGE modelled |
| Slot 354: the values written to `0x20`, `0x21`, `0x22` and the two middle `0x6d` words, and the pass count | Unknown (final); no hardware measurement is planned. Would settle it: the multiplier B select 2, the polarity of flag line `0x60`, the call semantics of cond 4, and what words 32016 and 32017 shift by (count = register B fits the pattern rotate at 32050 and 32051 but gives a count of 50 for the line (100,100)-(200,150) at 32016 and 32017, where register 13 holds `|DX| - |DY|`; whether register 13 is what the stepping model says, or those two words use another rule, is open). The diagnostic GE7 image in the `ide.IP20` of the newport re-root (four images with the same record counts as the Diagnostics 5.2 copy, 2203, 977, 150 and 308) has no word with ALU function 44, 45 or 46, so it holds no known answer for them either |
| Slot 354: the RE3 format of `0x20` to `0x22` (no `0x800` bias or shift in the loop words) | Unknown (final); no hardware measurement is planned. Would settle it: RE3 documentation or a capture of RE3 inputs for one line |
| Several segments under one token: how the HQ2 turns the list into repeated starts, and what the zero-length terminator does | Unknown (final); no hardware measurement is planned. Would settle it: decode the HQ2 control words `0x0009` and `0x000d` and the code behind slot 490 (no first-level word): the same open point as the finish flags |
