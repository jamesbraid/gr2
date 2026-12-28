# Bt457: the three colour DACs on the Express board

Three Brooktree Bt457 RAMDACs, one per colour, take the five XMAP5 pixel streams multiplexed 5:1 and produce the analogue video.
Registers: [registers.toml](registers.toml). Labels: **established**, **inferred**, **unknown**. A [binary] or [source] fact is what shipped software does, not what the hardware does. Source classes: **[public]**
(the Brooktree Bt457/Bt458 datasheet, `docs/Bt457.pdf`; NetBSD `grtworeg.h`), **[binary]** (shipped IRIX 6.5 `gr2.a` and the PROMs),
**[vendor-derived]** (vendor schematics, parts lists and headers, used only for board wiring), **[source]** (IRIX 6.5.7 standalone PROM library and diagnostics, read in own words). Nothing was read on a board.

Also searched as: Bt457, BT457, Brooktree RAMDAC, colour DAC, RAMDAC, gamma table, colour palette, palette RAM, read mask, `reddac`, `grndac`, `bluedac`, `paltram`, `cmd2`, `ovrlay`, `_Gr2DacInit`, `Gr2SetGammaRamp`, `Gr2BlankScreen`, sync on green, composite sync, SOG, `setmon -s`, `Gr2AdjGenlock`, `SYNC_ON_GREEN_N`, the three DACs at `+0x6c0a0`, `+0x6c0c0`, `+0x6c0e0`.

## Identity and count

[public] NetBSD's memory map comment lists "BT457 DAC (red) 0x1f06c0a0, (green) 0x1f06c0c0, (blue) 0x1f06c0e0" and a "BT479 triple
DAC" read and write pair at `+0x6c060` and `+0x6c080`. [binary] The IP20 driver and both PROMs write exactly the three Bt457
windows (`_Gr2DacInit`, `gr2_init.o` `0x5a0`; `Gr2BlankScreen` `0xfe8`; `Gr2SetGammaRamp`, `gr2_retrace.o` `0xfe8`; PROM `0xbfc0e9d4`,
`0xbfc2cc00`) and never the `+0x6c060` and `+0x6c080` addresses (greps of all five driver objects and both PROM images: the only hit is
data). So the Indigo Express boards carry **three Bt457**, one per channel, and **no Express video board carries a Bt479** (established, [vendor-derived]): SGI's parts
lists for VB1 (`030-8061-001`), VB1.1 (`030-8093`), VB1.2 (`030-8113-001`), VB2 (`030-8105`), VB2-XSM (`030-8125`) and VB3 (`030-8235`) each list three Bt457 and one Bt438 and no other RAMDAC
(OASIS III 2.1.1 CD, March 1995, `parts/boms/<part number>`; Library `irix-mirrors`, `jrra.zone/sgi/tar/`), and no parts list on that CD names a Bt479. On the Indy XZ video board the display-bus decoder has two
outputs named for Bt479 read and write strobes that go nowhere (VB-3 sheet 23). The Bt475/Bt477 datasheet in `docs/` has no match in any shipped Express binary or in the Indy XZ schematic
(`VB-3_Schematic.pdf` names three BT457 on sheets 14 to 16, red, green and blue): see [bt475](../bt475/README.md).

Board facts, [public]: the Elan TR (4.4.3) describes DACs fed with up to 24 bits per pixel, eight per colour, multiplexed to handle
the five parallel pixel pipes, with RAMDAC gamma correction under application control (any 8-bit to 8-bit mapping, applied to both
RGB and colour index pixels).

## Windows and ports

| Chip | Window (graphics base `+`) |
|---|---|
| red | `0x6c0a0` |
| green | `0x6c0c0` |
| blue | `0x6c0e0` |

Each chip has four byte ports on a 4-byte stride, which are the datasheet's C1 and C0 input values (offset bit 2 is C0, bit 3 is
C1): `+0` address register, `+4` colour palette RAM, `+8` control registers, `+0xc` overlay colours. [public] datasheet Table 3. The
driver accesses are all byte stores at stride offset 0, so the data is in the most significant byte lane of the word on a
big-endian CPU (established, every shipped DAC access is `sb`).

Because the three chips have their own windows, the board works in the datasheet's *normal mode* (one byte per colour per chip)
not RGB mode (three consecutive bytes to a shared chip): [binary] each palette store is one `sb` to one chip, and the three chips
are written alternately in `Gr2SetGammaRamp`. That each chip has its own chip enable follows from the separate windows (inferred; the board decode is not held).

## Every access to the three windows

Read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2_init.o` and `gr2_retrace.o`, `.text` offsets, whole routines). The three chips are written by identical code at
three window bases, so the table lists the address, palette and control port of each. The colour names are those of the window table above; the kernel only
passes the first, second and third table of a ramp to the first, second and third window.

| Offset | Access | What is written, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6c0a0` | byte write | Address register of the red chip. `Gr2BlankScreen` (`gr2_init.o`) stores 4 here to select the read-mask register before it blanks or unblanks (`0x1044, 0x1074`); `Gr2SetGammaRamp` (`gr2_retrace.o`) stores 0 here to rewind the palette address before it loads 256 entries (`0x1058`); `_Gr2DacInit` stores 4, 5, 6, 7 and 0 here in turn. | `gr2_init.o`, `gr2_retrace.o` | established |
| `+0x6c0a4` | byte write | Palette RAM of the red chip. `Gr2SetGammaRamp` stores the caller's 256-byte red table here, one byte per entry with the address left to advance by itself (`0x1070`); `_Gr2DacInit` stores the identity ramp 0 to 255 the same way. | `gr2_retrace.o`, `gr2_init.o` | established |
| `+0x6c0a8` | byte write | Control registers of the red chip, selected by the address register. `Gr2BlankScreen` stores 0 after address 4 to blank the screen (`0x1048`) and `0xff` to show it (`0x1078`); `_Gr2DacInit` stores `0xc1` after address 6 for the command register. | `gr2_init.o` | established |
| `+0x6c0ac` | byte write | Overlay colours of the red chip. `_Gr2DacInit` stores 0 to the address register, then 0, 1, 2, 3 here (init step 6); nothing else writes it. | `gr2_init.o` | established |
| `+0x6c0c0` | byte write | Address register of the green chip. `Gr2BlankScreen` (`gr2_init.o`) stores 4 here to select the read-mask register before it blanks or unblanks (`0x104c, 0x107c`); `Gr2SetGammaRamp` (`gr2_retrace.o`) stores 0 here to rewind the palette address before it loads 256 entries (`0x105c`); `_Gr2DacInit` stores 4, 5, 6, 7 and 0 here in turn. | `gr2_init.o`, `gr2_retrace.o` | established |
| `+0x6c0c4` | byte write | Palette RAM of the green chip. `Gr2SetGammaRamp` stores the caller's 256-byte green table here, one byte per entry with the address left to advance by itself (`0x1084`); `_Gr2DacInit` stores the identity ramp 0 to 255 the same way. | `gr2_retrace.o`, `gr2_init.o` | established |
| `+0x6c0c8` | byte write | Control registers of the green chip, selected by the address register. `Gr2BlankScreen` stores 0 after address 4 to blank the screen (`0x1050`) and `0xff` to show it (`0x1080`); `_Gr2DacInit` stores `0xc1` after address 6 for the command register. | `gr2_init.o` | established |
| `+0x6c0cc` | byte write | Overlay colours of the green chip, same use as the red chip's. | `gr2_init.o` | established |
| `+0x6c0e0` | byte write | Address register of the blue chip. `Gr2BlankScreen` (`gr2_init.o`) stores 4 here to select the read-mask register before it blanks or unblanks (`0x1054, 0x1084`); `Gr2SetGammaRamp` (`gr2_retrace.o`) stores 0 here to rewind the palette address before it loads 256 entries (`0x1060`); `_Gr2DacInit` stores 4, 5, 6, 7 and 0 here in turn. | `gr2_init.o`, `gr2_retrace.o` | established |
| `+0x6c0e4` | byte write | Palette RAM of the blue chip. `Gr2SetGammaRamp` stores the caller's 256-byte blue table here, one byte per entry with the address left to advance by itself (`0x1098`); `_Gr2DacInit` stores the identity ramp 0 to 255 the same way. | `gr2_retrace.o`, `gr2_init.o` | established |
| `+0x6c0e8` | byte write | Control registers of the blue chip, selected by the address register. `Gr2BlankScreen` stores 0 after address 4 to blank the screen (`0x1058`) and `0xff` to show it (`0x108c`); `_Gr2DacInit` stores `0xc1` after address 6 for the command register. | `gr2_init.o` | established |
| `+0x6c0ec` | byte write | Overlay colours of the blue chip, same use as the red chip's. | `gr2_init.o` | established |

## Initialisation (`_Gr2DacInit`, established)

Per chip, byte stores, in order:

1. `addr = 4`, `ctrl = 0` (read mask 0: no plane addresses the palette; every pixel reads entry 0, which is black).
2. `addr = 5`, `ctrl = 0` (blink mask 0).
3. `addr = 6`, `ctrl = 0xc1` (command register: 5:1 multiplexing, palette RAM enabled, blink off, overlay 0 enabled, overlay 1 disabled).
4. `addr = 7`, `ctrl = 0` (test register).
5. `addr = 0`, then 256 byte writes of 0 to 255 to `palette`: an identity ramp for each colour. The address wraps to 0 after 255.
6. `addr = 0`, then four byte writes 0, 1, 2, 3 to `overlay`.

The screen therefore stays black after init because the read mask is 0. The driver (and PROM) unblank later with
`Gr2BlankScreen(board, 0)`: poll XMAP5 chip 0 `fifostatus` bit 0 clear (up to 10 ms), then on all three chips `addr = 4` and
`ctrl = 0xff`. Blank (`Gr2BlankScreen(board, 1)`) writes `ctrl = 0` the same way. Established as stores. The sequence is the same in PROM
4.0.5D at `0xbfc0e9d4` and `0xbfc2cc00`.

## Test register (address 7)

Datasheet [public], established. Bit 0 red enable, bit 1 green enable, bit 2 blue enable, bit 3 nibble select (1 low, 0 high); bits 7:4 are ignored on a write. A read returns the four colour bits at the DAC input in bits 7:4 and, in bits 3:0, what was last written, so only the low nibble reads back and the high nibble is live pixel data. All three enable bits clear is normal mode; at most one may be set, and that chip then takes data only in its own colour's cycle of a red-green-blue triple ([registers.toml](registers.toml), `TEST`). The board's `ctrl` port is `rw` for this reason. Init writes 0 (normal mode); nothing shipped writes a non-zero value or reads the register (established as stores, [binary]); the diagnostics write four-bit patterns and read them back ([error behaviour](#error-behaviour)).

## Colour map path

Colour index and RGB pixels do not go through the Bt457 palette in the default state: the XMAP5 chips already produce 24 bits per
pixel (the XMAP5's own 8192-entry colour table does the indexing, see [xmap5](../xmap5/README.md)), and the DAC's palette holds the
identity ramp, so it is transparent. The driver changes the ramp only through [the gamma ramp loader](#the-gamma-ramp-loader). That is the TR's "RAMDAC gamma correction under
application control" ([public]).

## The gamma ramp loader

`Gr2SetGammaRamp` (`gr2_retrace.o` `0xfe8`) replaces the three palettes with the caller's three 256-byte tables, red, green and blue. It waits with no time limit for bit 0 of the byte at `+0x6c11c` to clear, writes 0 to the three address registers, then stores 256 bytes to each palette port. Established [binary], whole routine read.

The wait is on XMAP5 chip 0 `fifostatus`. The routine runs at raised interrupt level; after entries 0, 100 and 200 it restores the level, raises it again and repeats the wait. It writes no control or overlay register and returns 0. The IP22 kernel's copy at `0x1098` is the same code, and the caller is private graphics ioctl 15006 ([who writes the DAC](#who-writes-the-dac)).

## Reset state

The datasheet states the command, read mask, blink mask and test registers are not initialised at power-up and the palette
contents are not specified: a model should not give them reset values. A guest that does not run the driver init sees undefined
colours (inferred: nothing shipped depends on them).

## Byte order

The chip has only byte registers and an eight-bit data bus (D0 least significant), so it has no byte order of its own. Every access the
shipped code makes is a byte at the first byte of a four-byte stride, the most significant lane on the big-endian host ([windows and ports](#windows-and-ports)).
A palette entry is one byte per chip: the red table goes only to the red chip. What a little-endian CPU must do to reach the same lane is unknown and
is the open byte-lane question of the whole port block ([host contract](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus)).

## Who writes the DAC

Established [binary] [source]: the IP20 kernel (`_Gr2DacInit`, `Gr2BlankScreen`, `Gr2SetGammaRamp`), both PROMs and the PROM library's
textport (`Gr2DacInit` and `Gr2TpBlankscreen`: read mask 0 to blank, `0xff` to show) write the chips; the PROM's console textport leaves the identity ramp alone.

**The X server reaches the DAC through the kernel** ([binary]). No store to the DAC windows was found in the Express X server driver (`gr2.so`; a text search of its listing for the window offsets, so an address built from a base register would not show). At screen start it builds a 256-entry table with an
exponent taken from the server's gamma option (the same table for red, green and blue), and when a 24-bit colour map is installed or removed it packs that map's
red, green and blue bytes into three 256-byte tables. Both cases send one 768-byte block (red, then green, then blue) with ioctl request 15006 (`0x3a9e`), which the kernel
hands to `Gr2SetGammaRamp`; removing a 24-bit map sends the screen's default table again (`gr2.c` ioctl switch; `exp_init.c` and `exp_cmap.c` of the driver listing). Established as the call chain [binary]; that the first
table is the identity ramp for gamma 1 is inferred from the shape of the computation. The `libGLcore.so` disassembly has no use of the request number (searched for the constant). A scan of the whole `.text` of the Express `libGLcore.so` (IP12GR232) found no `+0x6c0a0`, `+0x6c0c0` or `+0x6c0e0` constant, no byte store or load at the kernel's displacements (`-0x3f60`, `-0x3f40`, `-0x3f20` from `+0x70000`) and no byte access at displacements 0xa0, 0xc0 and 0xe0 or their four-byte-stride neighbours that pairs the three chips (the only hits are single fields of a context structure at offset 0xe0). So no user-space path to the DAC windows through that library was found (inferred: a displacement scan cannot exclude an address built another way). `libgl.so` was not scanned.

**Overlay colours.** Init stores 0 to 3 into the four overlay entries and nothing reads or changes them afterwards; command bit 0 enables overlay 0 and bit 1 disables overlay 1. The
overlay input wiring on the Indigo board is a board matter ([board wiring](#board-wiring)).

## Error behaviour

Datasheet [public], established as facts about the part: an address the chip does not decode is ignored on a write and returns undefined data on a read; control registers may be
read and written at any time and reads do not move the address; the test register keeps only its low nibble on a write. The chip has no status or error pin, and the Express
code read (kernel, both PROMs, the X server's DAC paths) has no check of a DAC for failure.

The diagnostics do check. [source] The IDE diagnostics' power-on test and full DAC test write 0, `0x55`, `0xaa`, `0xff` (and every value 0 to 255 in the full test) to the read mask, blink mask and
command registers, four-bit patterns to the test register, and to each palette and overlay entry, read each back and compare; the full test also walks the address register
through all 256 values. For the control port the full test tries every address 0 to 255, and expects the byte just written to read back at each of them, with nine addresses left out
(7, 8, 9, `0x6b` to `0x6d`, `0xcf` to `0xd1`; neither the routine nor its callers say why; address 7 is the test register whose high nibble reads live pixel data, so it cannot echo, inferred; the other eight have no stated or inferable reason). The datasheet says such an address returns undefined data, so that expectation, not the datasheet, is what a model passes if it echoes the last write.
Whether a real chip echoes it: unknown, settled only by reading a board; whether any board passed the full test is not recorded.

**Palette and overlay reads.** Datasheet [public], established as facts about the part: in normal mode a read of the palette port or the overlay port returns the entry the address register names and then advances the address, wrapping 255 to 0 for the palette and stepping past overlay 3 to 4; reads of the control port do not advance it. No shipped Express code reads the palette or overlay ports (every access in the table above is a store), so no software expectation exists beyond the diagnostics' read-back compares, which expect the value last written.

## Timing and ordering

Datasheet [public], established: the MPU port is asynchronous to the pixel clock and the palette is dual-ported. A palette or overlay write that hits an entry being displayed can disturb
at most one pixel when the write data is valid throughout the chip-enable time. The address register advances after each palette or overlay data access and wraps 255 to 0 (overlay
3 to 4); control accesses never advance it. Chip enable must be low at least 50 ns and high at least 25 ns; write data needs 35 ns setup and 3 ns hold and read data is valid 75 ns after chip
enable (135 MHz and 165 MHz parts). The command register must be rewritten after a change of the multiplexing mode. The pipeline from pixel latch to analog output is 6 to 10 clocks
unless a reset sequence fixes it at 8. A blink counter counts vertical retrace intervals, recognised as blank low for at least 256 load cycles.

Ordering the shipped code relies on [binary]: `Gr2BlankScreen` and `Gr2SetGammaRamp` first wait for XMAP5 chip 0 `fifostatus` bit 0 to clear (up to 10 ms for blanking), `Gr2SetGammaRamp` runs at raised
interrupt level and drops and re-raises it every 100 entries, and init writes the read mask 0 before the palette so the screen stays black while the ramp loads. Why the XMAP5 FIFO is
waited on is not stated; the wait fits keeping DAC writes from racing pixels still in the XMAP5 pipeline (inferred).

## Revision differences

The Bt457 is the single-channel part of the Bt457/Bt458 pair, pin and software compatible with the triple-channel Bt458 (datasheet [public]). It differs in its control/test register:
with the three enable bits clear the part loads one byte per cycle ("normal mode", which this board uses) and with one set it takes only its own colour out of a red-green-blue cycle
("RGB mode"). The 1991 Brooktree product databook's entry (Library `graphics/brooktree-1991-product-databook.pdf`, PDF pages 305 to 337) agrees on every register and port statement used here and lists only the 165, 125, 110 and 80 MHz grades, so the 135 MHz grade came later. Datasheet revisions I to N (Revision History, `docs/Bt457_Bt458.pdf` section 5.5) change only speed grades (80, 110, 125, 135, 165 MHz), layout advice, supply-current limits, PLL feedback circuitry and timing numbers, not registers. Which speed grade a board fits (established, [vendor-derived], the parts lists cited under [identity](#identity-and-count)): **110 MHz** on the first VB1 (`030-8061-001`), **135 MHz** on VB1.1, VB1.2, VB2, VB2-XSM and VB3. Established (photograph): the held photograph of one Express video board (assembly `030-8093-002` revision D, which the parts list names VB1.1; Library `photos/bukosek-indigo/express/indigo_express_vb1_front.jpg`, read 2026-12-13) shows three chips marked `Bt457KPJ135 RAMDAC 01 572 9239` (date code 1992 week 39). In the Bt457 ordering information `KPJ` is the 84-pin plastic J-lead package and `135` the 135 MHz speed grade (`docs/Bt457_Bt458.pdf`).

## Pixel formats and arithmetic

Datasheet [public], established. Each of the five multiplexed pixels is an eight-bit palette index P7:0 and two overlay bits. The index is ANDed bit by bit with the read mask; each overlay bit is forced
to 0 when its display-enable bit (command bits 1 and 0) is 0. The overlay value picks overlay colour 1, 2 or 3 outright; with overlay 00 the chip uses palette entry
(index AND mask) when command bit 6 is set and overlay colour 0 when it is clear. A bit plane blinks only when both its read-mask and blink-mask bits are set; overlay planes blink
by their blink-enable bits. The chip applies no dither, gamma or rounding of its own: the eight-bit palette value drives the eight-bit converter directly. Read mask 0 therefore
selects palette entry 0 for every pixel, which is black only while that entry is 0 (the identity ramp and the X server's ramp both leave entry 0 at 0). Blanking in the analog sense (the
BLANK* input) is a separate pin; the Indy XZ video board drives it from the VC1 composite blank ([board wiring](#board-wiring)).

## Errata and driver workarounds

The datasheet's revision history lists no functional errata. Driver-side behaviour that looks like a workaround or constraint, [binary]: always initialise all four control registers before the
palette (a power-up value is unspecified); keep the blink mask 0 and overlay blink off (the datasheet advises this when several chips run in parallel with a reset pipeline, because their blink counters then drift apart); wait for the XMAP5 FIFO before touching the DAC. No Bt457 specific bug is named in the IRIX source or the binaries read.

## Board wiring

[binary] The drivers address three byte windows, red `+0x6c0a0`, green `+0x6c0c0`, blue `+0x6c0e0`, with the datasheet's C0 and C1 select inputs taken from window offset bits 2 and 3 (inferred from the stride and the datasheet's port table; the board decode is not held) ([windows and ports](#windows-and-ports)).
A photograph of the VB1.1 (`030-8093-002` revision D) shows that three Bt457 (red, green, blue by the windows) sit beside the five LSI XMAP5 chips, one Bt438 clock generator (U31) and two crystal oscillators ([clock](../clock/README.md#pixel-clock-sources)).
[vendor-derived] the VB-3 schematic of the Indy XZ video board (a different board, its sheets 14 to 16 hold the three Bt457) decodes the red, green and blue strobes as display-bus
devices 5, 6 and 7, ([host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)); the topology does not transfer. The same board carries a
Bt438 clock generator, the part the datasheet recommends for the clock and load signals and the fixed pipeline delay (Brooktree 1991 databook, PDF pages 979 to 982); the Indigo VB1.1 revision D photograph has one too (U31), so the Bt438 feeds the Bt457 clock and load pins by inference.

**The DAC pins on the Indy XZ video board** (established for that board, [vendor-derived]: `docs/VB-3_Schematic.pdf` sheets 14 to 16, 18, 22, 23 and 25; it is not the Indigo's board):

| Bt457 pins | Connected to |
|---|---|
| overlay inputs OL0 and OL1, all five pixel phases | pulled to ground through 470 ohm, so the overlay select is always 00, overlay colours 1 to 3 are never displayed (colour 0 still is while command bit 6 is clear) and command bits 0 and 1 have no visible effect (inferred from the datasheet's selection rule) |
| pixel inputs P0 to P7, phases A to E | the five XMAP channels' colour buses: bits 7:0 to red, 15:8 to green, 23:16 to blue |
| CLOCK, CLOCK*, LD* | the Bt438 clock section (sheet 22) |
| BLANK* | the VC1 composite blank |
| SYNC* | the VC1 composite sync, gated per channel by a sync-on-red, -green or -blue enable held in a display-bus latch (sheet 23; [sync on the video outputs](#sync-on-the-video-outputs)) |
| PLL | ground |
| CE*, R/W, C0, C1, D0 to D7 | that chip's strobe from the display decoder, the display-bus read/write line, command bits 1:0 and the display data bus |

**The same pins on the Indigo boards** (VB1, VB1.1, VB1.2; no schematic held, so none of this is read off a netlist):

| Bt457 pins | Indigo boards |
|---|---|
| CLOCK, CLOCK*, LD* | from the Bt438 (inferred, above) |
| BLANK* | driven from the VC1's video timing, possibly through board logic (inferred: the VB1.1 photograph shows no VC1 on the video board, the VC1 is on the graphics board ([vc1-express](../vc1-express/README.md#revision-differences)), and no other timing generator is seen) |
| OL0, OL1 | OL0 stays low during normal display (inferred: init's command byte `0xc1` enables OL0, so a high OL0 would replace the pixel with overlay colour 1, which init loads with the near-black value 1). The same byte masks OL1 to 0, so its level is not seen. Whether the pins are grounded or driven by a source that stays idle does not change what software sees |
| PLL | unused (inferred: the output only serves subpixel synchronisation through an external PLL and the datasheet says to ground it otherwise, `docs/Bt457.pdf`, PLL pin description; the VB1.1 photograph shows a Bt438 and no PLL part for it) |
| SYNC* | composite sync most likely reaches the green output and software cannot move it (inferred, [sync on the video outputs](#sync-on-the-video-outputs)). Unknown: whether the green chip's SYNC* pin is what carries it, and whether the red and blue chips' pins carry it too. The DAC's register model does not depend on it. It would be settled by the VB1 schematics (for VB1.1, `032-8093-002` in its parts list; not held) or a measurement of the three outputs on a board |

## Sync on the video outputs

[public] The `setmon(1G)` manual page shipped with IRIX 6.4 takes `-s` followed by any of `r`, `g`, `b` and `a` to choose which video cables carry sync, or `n` for the separate sync cable, and says sync goes on green when `-s` is not given. The SGI Hardware Developer's Handbook 2.0 (pages 4-71 to 4-75) gives the Indigo's 13W3 connector a composite sync output on pin 3 as well as the three colours, and says all the monitors it lists can take sync on green.

No Bt457 register selects sync: SYNC* is a pin, and the board drives it. What the software does depends on the board revision (established [binary]):

- `setmon` (IRIX 6.4 `/usr/gfx/setmon`, `gr2_setmon` at `0x1000ab94`, SHA-256 `8a28c9b2...dd941`) builds a flags byte: 2 sync on red, 4 on green, 8 on blue, `0x20` none (1 is genlock). Green is preset. It passes the byte at offset 20 of a 24-byte argument to private ioctl 15017.
- The kernel's `Gr2AdjGenlock` (IP20 `gr2.o` `0x3050`) acts on the sync flags only when the board revision is 4 or more. It refuses `0x20` together with a colour (it logs a warning), and writes `+0x6c004` with bit 5 set when red is not selected, bit 6 when green is not, bit 7 when blue is not, plus the low bits 1 or 5 and sometimes 8.
- A monitor timing change (`Gr2SetMonitor`) writes `+0x6c004` as 0, then 1 or 5 ([clock](../clock/README.md#every-access-to-ports-1-to-3-and-the-clock-data-port)), which leaves bits 5 to 7 clear until the next ioctl.

On the Indy XZ video board (established [vendor-derived], VB-3 sheet 23) an 8-bit latch on the display bus drives VC1RESET_N from bit 0 and SYNC_ON_RED_N, SYNC_ON_GREEN_N and SYNC_ON_BLUE_N from bits 5, 6 and 7. That the latch is the one at `+0x6c004` is inferred: the kernel's bit 0 reset pulse and its active-low colour bits both fit. So on a revision 4 board sync is selectable per channel, and all three channels carry it after a timing change until `setmon` or another caller of the ioctl narrows it (inferred).

The Indigo boards are below revision 4, so the kernel drops the sync flags and `+0x6c004` has other bit roles ([clock](../clock/README.md#port-bit-roles)): the selection cannot be changed by software (established [binary]). Sync on green by default is what the manual page and the SGI monitors expect, so the Indigo's green output most likely carries composite sync, fixed (inferred). The wiring that would settle it is under [board wiring](#board-wiring).

## Qtests

Discriminators: (a) write `addr = 255`, two bytes to `palette`, read `addr`: wraps to 0 then 1 (datasheet); (b) `ctrl` access does not
advance `addr`; (c) a `ctrl` write with `addr = 4` of 0 then 0xff changes scan-out from black to the framebuffer; (d) the identity
ramp loaded by init leaves colours unchanged.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Windows and ports](#windows-and-ports) |
| reset values | [Reset state](#reset-state) |
| bring-up sequence | [Initialisation](#initialisation-_gr2dacinit-established) |
| interrupts | Not applicable: the pin list has no interrupt output; Brooktree 1991 product databook, Library `graphics/brooktree-1991-product-databook.pdf`, PDF page 305 (feature list, block diagram) and pages 315 and 316 (pin descriptions: only video, clock, load, analog, chip enable CE*, R/W, C0, C1 and the D0 to D7 bus); datasheet `docs/Bt457.pdf` Rev. M, PDF pages 5 to 8 |
| DMA and descriptor formats | Not applicable: the chip is a passive slave on the MPU bus (CE*, R/W, C0, C1, D0 to D7 inputs and data only; no request, grant or address output), databook PDF pages 306 (MPU interface, register access by address register) and 316; datasheet PDF pages 6 to 8 |
| byte order | [Byte order](#byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Who writes the DAC](#who-writes-the-dac) |
| pixel formats and arithmetic | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| algorithms | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring), [sync on the video outputs](#sync-on-the-video-outputs) |

Checklist: complete

## Cold read

Last read at d26bef2537b8 on 2026-12-28: 3 gaps fixed, 3 hardware-only, 2 model approximations listed below. Partial: whether composite sync reaches the SYNC* pins on the Indigo boards and on which of red and blue besides green; whether a real chip echoes a control write at an address other than 4 to 7; which byte lane a little-endian CPU must use.

The model read is the DAC in the GR2 engine QEMU builds (`iris-gr2/src/bt457.rs`, iris fork at `2ae6ead2513c`):

- It picks the control register from the address register's low three bits, so address `0x0c` reaches the read mask where the datasheet says only 4 to 7 decode. A read at an address whose low bits are 0 to 3 gives 0, so the diagnostics' full test would not get its echo ([error behaviour](#error-behaviour)).
- Its pixel path is the read mask then the palette. It stores the command, blink mask, test and overlay values without using them, which shows the same picture for the values shipped software writes.
