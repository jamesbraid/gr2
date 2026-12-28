# Board configuration ports and the pixel clock

The four byte-wide ports at `+0x6c000` to `+0x6c00c` and the clock data port at `+0x6c020` of the Express graphics window. Read side:
board revision, backend revision, monitor code, frame-buffer slots, Z buffer, colour depth. Write side: pixel clock select and
load. Registers: [registers.toml](registers.toml). Labels follow [AGENTS.md](../../AGENTS.md); source classes: **[public]**
(NetBSD `grtworeg.h`, `grtwo.c` at `0747dc05`; OpenBSD `sys/arch/sgi/gio/grtwo.c` at `e0c3e559`), **[binary]** (IRIX 6.5 IP20boot `gr2.a`, PROMs
`070-8116-004` 4.0.5D and `070-8116-005` 4.0.5G, and `setmon`, sha256 `a59868a5...98f`), **[vendor-derived]** (the Indy XZ board schematic `VB-3_Schematic.pdf`, another board's), **[source]** (IRIX 6.5.7 standalone PROM library and diagnostics, read in own words). Nothing was read on a board.

Also searched as: board version register, `bdvers`, `rd0`, `rd1`, `rd2`, `rd3` (the four ports), HI1 (the diagnostics' name for the gate array behind them), board revision, GR2 version, monitor ID, monitor type, `GfxBoardRev`, `MonitorType`, pixel clock, video clock select, programmable clock, `clock.write`, `Gr2StartClock`, `Gr2Probe`, genlock, sync select, framelock, `setmon`, `Gr2AdjGenlock`, `Gr2GetMonitor`, 107.352 MHz crystal, 132 MHz crystal, ICS1562, `+0x6c000`, `+0x6c020`.

## Read side: the byte lane the shipped software reads

[binary] Every board configuration read is a byte load at the first byte of its word: `Gr2Probe` (`gr2_init.o` `0x16c`: `lbu` at `+0x6c000`,
`+0x6c004`, `+0x6c008`, `+0x6c00c`) and the PROM probe (`0xbfc0e720`, `lbu` at `+0x6c000`). On the big-endian host that is bits 31:24 of the
word. NetBSD [public] reads the word and masks low bits of the same registers (`bus_space_read_4`; for example board revision =
`~word & 0xf`), which on the same host is the opposite lane. Both cannot see the same value unless the gate array drives every byte
lane the same. OpenBSD [public] reads `rd0` to `rd3` as bytes at the same first-byte offsets (`grtwo_setup_hw`), and a comment there says its author ran it on a revision 2 board, so a byte read of the first byte returns the board's configuration on hardware (**inferred**, from that comment). A faithful model for the shipped drivers returns the value in the most significant lane; replicating the byte across all four lanes also satisfies
NetBSD. What the other three lanes return is **unknown** and stays open; the model rule and the full list of byte accesses are in the [host contract](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant). Do not rely on the NetBSD behaviour as evidence.

## Decoding (established as software expectation)

`Gr2Probe` builds the board record. Board revision = `~port0 & 0xf` (zero means no board). Then:

| Item | Below revision 4 | Revision 4 and up |
|---|---|---|
| Backend revision | `(~port2 & 0xc) >> 2`, zero fails | `port1 & 3`, 3 fails |
| Monitor code | `(port1 & 1) | (port2 & 3) << 1` (0 to 7) | `port0 >> 4` (0 to 15) |
| Colour depth | slots A, B, C at `port3` bits 1:0, 3:2, 5:4, empty when both bits set: 24 with all three, 16 with A and B, else 8 | `port1` bit 4: 24, else 8 |
| Z buffer | present unless `port1` bits 3:2 are both set | `port1` bit 5 |
| Screen | 1280 by 1024, or 1024 by 768 when monitor code is 6 | same |

NetBSD agrees on the slot fields and, for the three populations the board has (A; A and B; A, B and C), on the depth [public] (it multiplies the populated count by 8), but treats the Z buffer as present only when both of `port1` bits 3:2 are
clear (`!(rd1 & 0xc)`), the opposite polarity of the binary. The kernel, both PROMs, the diagnostic program and OpenBSD [public] all use both-set as
absent (the IRIX source's diagnostic decode labels a field value of 3 "not installed" for every board slot), so for software the
polarity is settled; NetBSD's reading is the odd one and is unexplained. The option-board field, the record byte at offset 56, is the
inverted two-bit revision of an optional video board: `~(port2 >> 4) & 3` below revision 4 and `~(port1 >> 2) & 3` from
revision 4 up (registers.toml: `port2.option_rev_n_rev3` and word `PORT1_READ_REV4`) (`Gr2Probe`, `gr2_init.o`, read in the decompiled listing `gr2_kernel/decomp/gr2_init.c`). The byte is forced to 0 when the I2C probe succeeds, and on Indy ELAN (`Gr2Probe`, `gr2_kernel/decomp/gr2_init.c` around lines 245-256). **Established.** Below revision 4, `port1` bit 1 is the Z DRAM type (64K by 16 or 256K by 4 in the diagnostic's labels), read only by the diagnostic program [source]; no kernel or PROM code reads it. `gfxinfo` prints the backend revision as `VB1.n` with n the inverted `port2` bits 3:2 minus one, so the listings' VB1.1 is wire bits `01` ([host contract](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant), software expectation). The values an Indigo (revision 2) board reads are inferred from this decode and the listings, not listed by any source: the same section has them. The
IRIX diagnostic header labels both fields the super video board option revision, 3 meaning not installed (`GR2.h`); gfxinfo
prints a "Video board revision" line when the inverted value is nonzero ([host contract](../../platforms/express/host-contract.md)), so a board
with none fitted reads 3 on the wires and 0 in the record. The IP22 kernel's `gr2.a` stores the same byte under the name
`corona_rev` (flat-panel Corona revision), and its retrace routine calls `ev1_dropevent` on every retrace when it is nonzero, so a model of an
Indigo2 must leave the field at 3 on the wires unless it models that board (**established** as software behaviour, `gr2_retrace.c`).

The rest of `Gr2Probe`'s record (HQ2 and GE7 revisions) is in [hq2](../hq2/README.md).

## Write side: clock select and load

[binary] Start of the sequence in `gr2_earlyinit`/`Gr2Initialize` (`gr2.o` `0x59c`, `0x1988`): `Gr2Reset`, `Gr2StartClock`, `Gr2Init`;
`Gr2SetMonitor` repeats the clock load for a new timing file. Two protocols, chosen by board revision, which is `~port0 & 0xf`, kept in byte 46 of the board record (established):
`Gr2StartClock` tests it for below 4 (`gr2_init.o` `0x460`), as do `Gr2SetMonitor` (`gr2.o` `0x29f0`) and the 4.0.5G PROM
(`0xbfc115a8`). The 4.0.5D PROM's clock routine (`0xbfc0e91c`) has no such test and always sends 17 bytes.

**Below revision 4** (`Gr2StartClock` `gr2_init.o` `0x454`): `port0` = 2 for monitor code 1, 1 for other codes (code 6 writes neither
`port0` nor the 17 bytes; the 4.0.5D PROM, `0xbfc0e958` to `0xbfc0e970`, then writes 4 as well when the backend revision is 1, for any monitor code; the 4.0.5G PROM does not); `port1 = 0`; then the 17 command bytes of the table to `data`; `port1 = 0x40`. `Gr2SetMonitor` writes the
timing file's selector (1, 2 or 4) to `port0` first, then the file's 17 bytes, writes `port1 = 0`, waits 1 ms, then writes `0x40` (`0x41` for an
interlaced file), and at the very end writes `0xa5` to `data`. The 17 bytes of the built-in table (`gr2_init.o` `.data+0x788`, also in the
4.0.5D PROM at `0xbfc4cea4` and the 4.0.5G PROM at `0xbfc508d8`) are `c4 0f 15 20 30 4c 50 60 70 80 91 a5 b6 d1 e0 f0 c4`. Each byte is a register number in the high nibble and its
value in the low one ([the 17-byte load](#the-17-byte-load-below-revision-4)). The Entry board's two clock tables (newport
`devices/vc1/timing-tables.md`) have the same shape and the same tail `b6 d1 e0 f0 c4` but different values in several bytes (1 to 3, 5, 6, 8, 10, 11), so
they are the same family of command stream, not the same table (inferred). The 17-byte table is identical in the 60 Hz and 72 Hz
files; the difference between them is the `port0` selector (1 versus 2), so below revision 4 the pixel frequency is chosen by
the `port0` selector, which picks one of two crystals or the programmable clock ([pixel clock sources](#pixel-clock-sources), established [source]), and the 17 command bytes configure the programmable clock, which the driver loads even when a crystal is selected. The other timing files change
only bytes 1 to 3, 5, 6 and 10, counting from 0 (read in the 14 timing files extracted from the IRIX 6.5 media).

**Revision 4 and up** (`Gr2StartClock` `0x500` onward): `port0 = 7`; then seven bytes (a different table per monitor, below)
sent as 56 single-bit writes to `data`, least significant bit first, the last bit with bit 1 also set;
`port1 = 0`, wait 3 microseconds, `port1 = 1` (`Gr2SetMonitor`: `port1 = 0`, wait 1 ms, then 1 or 5 for an interlaced file). Monitor code (low three
bits) 1 uses `00 00 00 04 05 04 06`, 6 (and 14) skips the load, every other code uses `00 10 00 15 18 01 0f` (the 60 Hz file's bytes).
The 72 Hz and 60 Hz sets are those two. The per-file bytes are in [vc1-express](../vc1-express/README.md#monitor-codes-and-the-kernels-built-in-tables).

## Every access to ports 1 to 3 and the clock data port

Each row is one register, read from the IRIX 6.5 base set's `IP20boot/gr2.a`, members `gr2_init.o` and `gr2.o`, whole routines. Offsets in the
third column are object `.text` offsets. The IP22 base-set archive holds the same routines at other offsets and the 6.5.22 update at others again; neither was
re-read per row here. A store that sits in the delay slot of `us_delay` runs before the wait, so the wait follows it. The byte-lane routes tried for the `+3` lane of these ports are in gr2 commit `ab89e3b`.

| Offset | Access | What is read or written, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6c004` | byte read | Revisions below 4: bit 0 is monitor code bit 0 (`Gr2Probe` at `0x2c8`) and bits 3:2 both set mean no Z board (`0x248`). Revision 4 and up: bits 1:0 are the backend revision and both set fail the probe (`0x3ec`), bits 3:2 inverted are the option-board revision (`0x3a8`), bit 4 picks 24 or 8 bit colour (`0x374`), bit 5 means a Z board is fitted (`0x358`). | `gr2_init.o` | established |
| `+0x6c004` | byte write | Board configuration register (the diagnostics' name is the HI1 configuration register; bit roles in [port bit roles](#port-bit-roles)). Below revision 4 bit 6 low holds the VC1 in reset, so `0` and then `0x40` is a VC1 reset pulse around the clock load, not a clock strobe. Below revision 4: `0` before the 17 clock bytes (`Gr2StartClock` at `0x494`), then `0x40` to latch them (`0x4d0`); `Gr2SetMonitor` writes `0`, waits 1 ms, then writes `0x41` for an interlaced timing file or `0x40` (`0x2aa4`, `0x2ac4`, `0x2ec0`). Revision 4 and up: `0`, a 3 microsecond wait, then `1` (`0x4e0`, `0x4ec`); `Gr2SetMonitor` writes `0`, waits 1 ms, then `5` for an interlaced file or `1` (`0x2acc`, `0x2ae4`, `0x2ecc`). `Gr2AdjGenlock` also writes this port ([genlock](#genlock)). | `gr2_init.o`, `gr2.o` | established for the values and their order; the VC1 reset role below revision 4 is a software expectation [source] (the diagnostics' own comment; inferred as hardware behaviour, like the table's `LOAD_REV3`); the role of the same writes at revision 4 and up is inferred (the same shape, reset then run) |
| `+0x6c008` | byte read | Below revision 4 only. Bits 3:2 inverted are the backend revision and zero fails the probe (`Gr2Probe` at `0x224`); bits 1:0 shifted left one are monitor code bits 2:1 (`0x2cc`); bits 5:4 inverted are the option-board revision (`0x2ec`). Revision 4 and up never reads it. | `gr2_init.o` | established |
| `+0x6c00c` | byte read | Below revision 4 only. Bits 1:0, 3:2 and 5:4 are the presence fields of frame-buffer slots A, B and C, empty when both bits of a field are set (`Gr2Probe` at `0x264`, `0x27c`, `0x294`): all three present gives 24 bit colour, A and B give 16, anything else 8. | `gr2_init.o` | established |
| `+0x6c020` | byte write | The clock data port. Below revision 4 it takes the 17 bytes of the clock table, one store each (`Gr2StartClock` loop at `0x4b8` to `0x4c4`; `Gr2SetMonitor` stores the timing file's 17 bytes at `0x2a98`), and `0xa5` after a timing change (`0x2d24`). Revision 4 and up it takes seven bytes as 56 single bit stores, low bit first, with bit 1 also set on the last bit (`0x558`, `0x588`; `Gr2SetMonitor` `0x2a3c`, `0x2a70`). | `gr2_init.o`, `gr2.o` | established for the stores; what the bytes program is inferred ([the 17-byte load](#the-17-byte-load-below-revision-4)) |
| `+0x6c020` | byte write, genlock | `Gr2AdjGenlock`. Below revision 4 it stores only single command bytes: `0xa5` (`0x30c8` on the short reload, `0x3248` before the image loads) and `0xa6` (`0x35bc`, and `0x3504` last). Revision 4 and up it stores the first ten bytes of the 17-byte genlock clock table, then `0x94` for timing id 2 or `0x93` for id 9 in place of the eleventh byte (other ids send none), then the last six (`0x3158` to `0x3190`, `0x32d4` to `0x331c`, `0x3574` to `0x35a0`), followed by seven bytes bit by bit (`0x31d4`, `0x3358`). | `gr2.o` | inferred (the flag word that selects each path is only partly traced) |

## The 17-byte load below revision 4

**Order** (established): 17 byte stores, table index 0 first, with no other access to the window between them and no latch
write of their own. `Gr2StartClock` and both PROMs store `port1 = 0` before the bytes and `0x40` after; `Gr2SetMonitor`
stores the bytes first, then `port1 = 0`, a 1 ms wait and `0x40` or `0x41` (`gr2.o` `0x2a74` to `0x2ac4`).

**Format** (inferred: every timing file fits it): high nibble register number, low nibble value. The order of register
numbers is the same in all 14 files held: `c`, `0` to `b`, `d`, `e`, `f`, `c`, with `c` set to 4 both times (why it is
written twice is unknown). The fields that vary between files:

| Field | Registers, low nibble first | Bytes (from 0) |
|---|---|---|
| feedback divider N | 0, 1, 2, 3 | 1 to 4 |
| reference divider R | 4, 5, 6 | 5 to 7 |
| post-divider exponent P | 9 | 10 |

The pixel clock is `27 MHz * N / R / 2^P` (inferred). The formula and the 27 MHz reference are a fit, not read from a
document or a board. It gives 12.2727 MHz for `ntsc.u` (square-pixel NTSC), 15.0 MHz for `pal.u` (780 active pixels in
52 us) and 53.676 MHz, exactly half the 107.352 MHz crystal, for the interlaced `30hz.u`.

`Gr2SetMonitor` writes each file's selector at `0x848` to `port0` and its 17 bytes to `data` (`gr2.o` `0x2a98`); the bytes are established, the frequencies inferred.

| File (in `usr/gfx/ucode/GR2/vof/`, bytes at `0x84c`) | `port0` (`0x848`) | N | R | P | Formula, MHz | What the load does |
|---|---|---|---|---|---|---|
| `60hz.u`, built-in table | 1 | 95 | 12 | 1 | 106.875 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 at 60 Hz; the screen runs from the 107.352 MHz crystal and the loaded clock is unused |
| `72hz.u` | 2 | 95 | 12 | 1 | 106.875 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 at 72 Hz; the screen runs from the faster crystal and the loaded clock is unused |
| `48hz.u` | 1 | 95 | 12 | 1 | 106.875 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 at 48 Hz on the 107.352 MHz crystal, the loaded clock unused |
| `st492.u` | 1 | 95 | 12 | 1 | 106.875 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 for the st492 format on the 107.352 MHz crystal, the loaded clock unused |
| `ccir60.u` | 1 | 787 | 180 | 0 | 118.050 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 ccir60 format on the 107.352 MHz crystal; this 118 MHz clock is loaded and never on screen |
| `presenter1280.u` | 4 | 95 | 12 | 1 | 106.875 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 presenter format, pixels from the programmable clock |
| `30hz.u` | 4 | 994 | 125 | 2 | 53.676 | Inferred, store `gr2.o` `+0x2a98`: interlaced 1280 by 1024 at 30 Hz, pixels from the programmable clock |
| `50hz.u` | 4 | 497 | 75 | 1 | 89.460 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 at 50 Hz, pixels from the programmable clock |
| `ccir50.u` | 4 | 782 | 108 | 1 | 97.750 | Inferred, store `gr2.o` `+0x2a98`: 1280 by 1024 ccir50 format, pixels from the programmable clock |
| `ntsc.u` | 4 | 560 | 77 | 4 | 12.273 | Inferred, store `gr2.o` `+0x2a98`: interlaced 640 by 485 NTSC, pixels from the programmable clock |
| `pal.u` | 4 | 280 | 63 | 3 | 15.000 | Inferred, store `gr2.o` `+0x2a98`: interlaced 780 by 575 PAL, pixels from the programmable clock |
| `iris3k.u` | 4 | 218 | 46 | 1 | 63.978 | Inferred, store `gr2.o` `+0x2a98`: 1025 by 768 IRIS 3000 format, pixels from the programmable clock |
| `presenter.u` | 4 | 218 | 46 | 1 | 63.978 | Inferred, store `gr2.o` `+0x2a98`: 1025 by 768 presenter format, pixels from the programmable clock |
| `rs343a.u` | 4 | 1591 | 216 | 2 | 49.719 | Inferred, store `gr2.o` `+0x2a98`: interlaced 1280 by 960 RS-343A, pixels from the programmable clock |

So 60 Hz and 72 Hz differ only in the `port0` byte (established): 1 selects the 107.352 MHz crystal and 2 the faster one,
132 MHz by name and 130 MHz by the marking on one board ([pixel clock sources](#pixel-clock-sources)). A model can take
the pixel clock from `port0` for values 1 and 2 and needs the 17 bytes only for value 4. With value 4 and the built-in
table, which is what the 4.0.5D PROM sets up on backend revision 1, the formula gives 106.875 MHz. Each byte names its own
register, so a model can latch every byte written to `data` into one of 16 four-bit registers, with no count and no
sequence state; the single command bytes `0xa5` and `0xa6` then need no special case (inferred).

Registers `a` and `b` are 5 and 6 in every file. The single byte `0xa5` that ends `Gr2SetMonitor` therefore rewrites
register `a` with its table value, and the genlock-on byte `0xa6` changes it to 6; that register `a` picks the reference
source is inferred from those two commands ([genlock](#genlock)).

## Which part

Below revision 4 the programmable part is **inferred** to be a National DP8531. No source, binary or held photograph on the Indigo names it. Three things point to it. The VB-3 schematic draws one (not fitted) with the address and data nibbles on the same display bus bits. US patent 5,402,148 describes the DP8531 as 16 four-bit registers behind one byte port, register number in the top four bits. US patent 5,325,195 prints DP8531 settings in which registers 0 to 3 make up the feedback divider, low nibble first, and register 9 = 1 goes with a divide by 2 (its figures are not all consistent: one column disagrees with the rest). The DP8531 datasheet is not held; it would settle the reference divider, the other registers and the formula. The photographed VB1 revision D carries a Bt438 (U31, marked Bt438KPJ), but that is the RAMDAC clock and load generator, not the programmable part: the Brooktree databook entry (Library
`graphics/brooktree-1991-product-databook.pdf`, PDF pages 979 to 982) describes it as taking an ECL oscillator and dividing it by 3, 4, 5 or 8 for the load signals through two TTL divide pins, with no serial or byte-wide programming port. A divide by 5 would match the Bt457's 5:1 multiplexing (inferred). A photograph of a back end that has the programmable part
(VB1.1 is not held) or the Indigo back end schematics (not held) would confirm it.
For revision 4 and up a 56-bit serial load into what is **inferred** to be an ICS1562 (serial variant, ICS1562B-201 or its predecessor). Three things agree. Sheet 20 of the Indy XZ video board schematic (`VB-3_Schematic.pdf`, "Pixel Clock: ICS1562") wires an ICS1562 with its DATA pin on display bus bit 0 and HOLD on bit 1, the two bits the driver stores, and clocks it from a 22.75 MHz oscillator (Y1). The part takes 56 bits shifted in first bit first, with HOLD high on the last (ICS1562B datasheet, Integrated Circuit Systems, pages 3, 6 and 11 to 14, from the Internet Archive's 2019-08-24 copy of `idt.com/document/dst/1562b-datasheet`, sha256 `95cd9722...72b5b6`; not in the Library). And the driver's two words decode into its fields with every reserved bit zero. That board is the Indy XZ (GR4 plus VB3), not the Indigo's; board revision 4 and up is only the driver's name for a later generation of the Express back end.

Datasheet bit 1 is bit 0 of the first byte. The output is `22.75 MHz * N / (R + 1) / post`, where `N = (M + 1) * 6 + A`, or `(M + 1) * 7` when `A` is 0.

| Bits | Field | `00 00 00 04 05 04 06` | `00 10 00 15 18 01 0f` |
|---|---|---|---|
| 1-4 | LOAD output divider code | 0 (divide by 3) | 0 |
| 13-14 | post-scaler (1, 2, 4) | 1 | 2 |
| 25-27 | VCO gain code | 4 | 5 |
| 29-30 | phase detector gain | 0 | 1 |
| 33-38 | M | 5 | 24 |
| 41-44 | A | 4 | 1 |
| 49-55 | R | 6 | 15 |
| all others | reset, mode and polarity controls, phase detector tuning, second divider | 0 | 0 |
| | N, output | 40, 130.000 MHz | 151, 107.352 MHz |

Both VCO frequencies (130 and 214.7 MHz) are a little above the datasheet's limit for their gain code (120 and 200 MHz). The public Linux TGA driver (`drivers/video/fbdev/tgafb.c`, `tgafb_set_pll`, Linux commit db2ddb871435) builds the same 56-bit layout for its ICS1562 with bit 1 also set on the last store, against a 14.318 MHz reference.

The same sheet also draws, marked not fitted, a National DP8531 clock generator with address inputs A0 to A3 on display bus bits 4 to 7 and data inputs D0 to D3 on bits 0 to 3. The 17-byte stream below revision 4 fits that port ([the 17-byte load](#the-17-byte-load-below-revision-4)).

## Port bit roles

One table for the four ports and the clock data port, so a model needs no other page. "Read" is what the software decodes ([decoding](#decoding-established-as-software-expectation)); "write" is what it stores. Established [binary] for every value stored; the bit
names in the last column are the IDE diagnostics' own comment for the configuration register [source], so the roles of those bits are established as the source states them and inferred as hardware behaviour.

| Port | Read | Write, revision below 4 | Write, revision 4 and up |
|---|---|---|---|
| `port0` `+0x6c000` | bits 3:0 inverted board revision; revision 4 and up bits 7:4 monitor code; below revision 4 bit 5 is read only by the diagnostic program, which takes it as "two render engines" ([RE3 count](../re3/README.md#how-many-per-board)): no kernel or PROM code reads it, and what the board drives on it is unknown (inferred only to be a strap) | pixel clock source: `1` 107.352 MHz crystal, `2` 132 MHz crystal, `4` programmable clock (the selector in a timing file; none for monitor code 6). The diagnostics' menu offers `0`, `2` and `4`; bit 0 of the `1` the driver writes is unexplained | `7`, or `0x47` on a board that is not the first graphics board (the PROM library writes `0x47` for every board); the genlock code of the IP20 archive writes `0x01`, `0x83`, `0x82` or `((n & 7) * 8) \| 0x82`, `n` being the request's first word; the IP22 archive ORs in `0x40` for a second board. Bit roles unknown |
| `port1` `+0x6c004` | below 4: bit 0 monitor code bit 0, bits 3:2 Z board; 4 and up: bits 1:0 backend revision, bit 4 depth, bit 5 Z board | configuration register (word `PORT1_WRITE_REV3` in registers.toml): bit 7 soft reset (1 = reset), **bit 6 VC1 reset (0 = in reset, 1 = running)**, bit 5 expanded back end (0 = installed), bit 4 video transmit (0 = active), bits 3:1 shift-register select, bit 0 SGI monitor (0 = active). The driver stores `0` (VC1 held in reset), loads the clock, then `0x40`; `0x41` for an interlaced file, the driver sets bit 0 exactly for an interlaced file (`0x41`): the diagnostic's comment gives it as "SGI monitor", 0 active and 1 inactive, so an interlaced (video-rate) timing declares the SGI-monitor mode off (software expectation [source]; that the pin selects a sync mode is inferred). `Gr2AdjGenlock` writes `0x41 \| (n & 7) << 1`, `n` being the request's first word, when `n` is not negative, so it drives the shift-register select field. | `0`, wait 3 microseconds, `1` (`5` for an interlaced file). Genlock writes `0x15`, then bits 7:5 as inverted sync selects ([genlock](#genlock)); the roles of bits 4:0 are unknown (the same reset-then-run shape, inferred) |
| `port2` `+0x6c008` | below 4: backend revision, monitor code bits 2:1, option-board revision; revision 4 and up never read | never written | never written |
| `port3` `+0x6c00c` | below 4: frame-buffer slot presence; revision 4 and up never read | never written | never written |
| data `+0x6c020` | never read | the 17 command bytes, `0xa5` tail | seven bytes as 56 serial bits: bit 0 data, bit 1 set on the last (HOLD, **inferred**, [which part](#which-part)) |

## Pixel clock sources

Software expectation [source] (vendor source comments, not a hardware measurement): the IDE diagnostics' clock-select command names the three choices below revision 4 as the 107.352 MHz crystal, the 132 MHz crystal and "programmable, back end revision 1"; the PROM library says the same in its own comments
for selector values `1` and `2`, and that **the programmable clock must be initialised even when a crystal is chosen, or it runs at its maximum speed and may disturb the system**. So the 17 command bytes of the built-in table
(named for 107 MHz in the PROM library) configure the programmable clock generator and are loaded on every board below revision 4 except for monitor code 6; the 60 Hz file selects the 107.352 MHz crystal
and the 72 Hz file the 132 MHz crystal, and the timing files with selector 4 (30 Hz, 50 Hz, the two PAL and NTSC files, the 1024-class files, `rs343a`) run from the programmable clock with their own 17 bytes. Revision 4 and up has no crystals in the driver's
view: its two seven-byte sets are named for 132 MHz (`00 00 00 04 05 04 06`, monitor code 1, the 72 Hz timing) and 107 MHz (`00 10 00 15 18 01 0f`, the other codes). Decoded as ICS1562 words against a 22.75 MHz reference they give 130.000 and 107.352 MHz (**inferred**, [which part](#which-part)), so "132 MHz" is a loose name for 130.

**What a photograph of the board shows (observed).** The one held photograph of an Express video board (VB1, assembly 030-8093-002 revision D; Library `photos/bukosek-indigo/express/indigo_express_vb1_front.jpg`, read 2026-12-13) carries two crystal oscillators, marked
107.352 MHz and **130 MHz**, not 132. So the source comments' "132 MHz crystal" and the board's marking disagree by 2 MHz: the comments may round, or that board differs from the one the PROM comments describe. The same photograph has no programmable clock
generator on it, so the 17-byte part of the board revision below 4 path is on another back end (the diagnostics' name for it is back end revision 1) or is not one of the photographed parts. Which selector value the 130 MHz oscillator answers to is the 72 Hz file's
value 2 (inferred from the source comments). The crystal frequencies are therefore **observed** for that board and **software expectation** for the selector mapping.

## Reset state

The read ports show board straps, so they have no reset value of their own. [vendor-derived] On the Indy XZ's video board the version byte comes from jumper-strapped lines and the monitor-type lines
([host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)), which fits a read that never changes; whether the Indigo's ports are strapped the same way is inferred, not read. After the graphics reset (MC `cpuctrl0` bit 10 pulsed low, 10 microseconds)
the shipped code rewrites every write-side port before relying on it ([host contract section 6](../../platforms/express/host-contract.md#6-what-the-graphics-reset-clears)). Unknown: the power-up and post-reset values of the write-side ports, and whether a read of `port0` or `port1` after a write
still returns the strap bits. Would be settled by the Indigo back end schematics (not held); no other route is held, so the model keeps it as an approximation.

## Bring-up order

[binary] [source] After the graphics reset and before the VC1 or the DACs: below revision 4, select the crystal (`port0`), hold the VC1 in reset (`port1 = 0`), load the 17 bytes, release the VC1 (`port1 = 0x40`); at revision 4 and up, `port0 = 7` or `0x47`, the 56 serial bits, `port1 = 0`, 3 microseconds, `port1 = 1`.
Everything else follows in [display bring-up](../../platforms/express/display.md#bring-up-order-as-shipped-established). Established as store order.

## Error behaviour

Established [binary] for what the software decides from the ports: board revision 0 means no board (the probe fails and the board is skipped); a backend revision of 0 below revision 4, or 3 at revision 4 and up, fails the probe; monitor code 6 makes the
IRIX kernel refuse the board while the PROM carries on with a 1024 by 768 screen ([host contract](../../platforms/express/host-contract.md#monitor-codes-the-kernel-refusal-and-gfxinfos-names)). No port reports a clock fault and no shipped code checks that the clock started.
What a read returns while the clock is mid-load, and any bus error for an address between the ports: unknown, and no shipped code relies on either.

## Timing and ordering

Established [binary]: below revision 4 the VC1 is held in reset for the whole clock load; `Gr2SetMonitor` waits 1 ms between `port1 = 0` and the release; revision 4 and up waits 3 microseconds between `0` and `1` in the start-up path and 1 ms in `Gr2SetMonitor`;
`Gr2AdjGenlock` waits about 15 microseconds after its clock load before it restores `sysctl` (inferred from the decompiled delay argument). The PROM library's own comment says the VC1 must be given time to reset and the release must not follow the reset
immediately. The clock bytes go out one store each in order, bit 0 first at revision 4 and up. No minimum spacing between data stores is stated anywhere.

## Software expectations

The IRIX kernel (`Gr2Probe`, `Gr2StartClock`, `Gr2SetMonitor`, `Gr2AdjGenlock`, `Gr2GetMonitor`), both Indigo PROMs, the PROM library's own copy of the probe and clock code [source], the IDE diagnostics (`hwinv` prints the decoded fields, a clock-select
command writes `port0`, a configuration command writes `port1`) and `gfxinfo` and `hinv` (through the board record) use these ports. Every shipped access is a byte at the first byte of the word. NetBSD [public] reads the same ports as words and masks low bits, which does not agree with the IRIX byte lane (see above). OpenBSD [public] reads them as bytes. Neither driver writes `port0`, `port1` or `data`, so both rely on the PROM to have started the clock (established, both `grtwo.c` files).

`Gr2GetMonitor` (`usr/cpu/sysgen/IP20boot/gr2.a(gr2.o)` `0x2f8c`; `usr/cpu/sysgen/IP22boot/gr2.a(gr2.o)` `0x3640`, the same code): answers private ioctl `0x3aa0` of the IP20 driver. It copies out 8 bytes for a user program: the format id from byte 55 of the board record, then a flags byte. Bit 0 is bit 6 of the VC1 system control byte at `+0x6c058`, the genlock state. Bits 3:1 are the sync-select flags `0x02`, `0x04` and `0x08` that the last genlock request left in a driver word, and all read set below revision 4 or when no request has stored one. Established [binary], read from the instructions at `0x2fa0` to `0x3020`, the flag word loaded at `0x2fc4`.

## Errata and driver workarounds

Software expectation [source]: the programmable clock must always be loaded (above). The diagnostics' configuration command writes `0x40` as the default "take the VC1 out of reset, expanded back end" value. NetBSD tests the Z buffer with the opposite polarity to OpenBSD and every IRIX program
(unexplained, see the decoding table). No hardware erratum for the board or the ports is named in the source or binaries read.

## Genlock

The driver side is read; what the command bytes do inside the clock is unknown. [source] The standalone diagnostics switch genlock with two fixed commands. Below revision 4 they clear `sysctl` bit 6 (the VC1 genlock-sync bit, [vc1-express](../vc1-express/README.md#ports-established)), send a single command byte to the programmable clock's data port (`0xa6` turns genlock on, `0xa5` off) and then set bit 6 again when it is on. `Gr2SetMonitor` ends every timing change with `0xa5`, so it leaves genlock off (inferred from those labels). At revision 4 and up the diagnostics write `port0` = `0xc2` and `port1` = `5` to turn it on, and `port0` = `0xc7` and `port1` = `5` to turn it off (the diagnostic's own labels). What the command bytes do inside the clock would be settled by the DP8531 datasheet (not held); what the upper `port0` bits, `port1` bits 4:0 and the select field drive would be settled by the back end schematics (not held).

**The request** [binary]. `Gr2AdjGenlock` (`gr2.o` `0x3050`) is private ioctl `0x3aa8` in the IP20 archive and `0x3aa9` in the IP22 one (`Gr2Private`). The 24-byte argument holds a select word at 0, a length and pointer for the VC1 SRAM `0x0000` image at 4 and 8, the same for the `0x0800` image at 12 and 16, and a flags byte at 20. Images are copied only for a positive length. Established, IP20 archive:

| Flag | Effect |
|---|---|
| `0x10` | Short reload. Clears `sysctl` bit 6, writes `0xa5` to `data` below revision 4 (`port1` = `0x41` too when `0x40` is set) or `port0` = `0x01` at revision 4 and up (`0x83` with `0x40`), waits 15 microseconds, sets bit 6 |
| `0x01` | Genlock on. Below revision 4, sends `0xa6` with `sysctl` bit 6 clear around it. At revision 4 and up, the long reload: `port1` = `0x15`, ten clock bytes, `0x94` for format id 2 or `0x93` for 9, the last six, the stored flags ORed with `0x0d` to `port1`, seven serial bytes, `port0` = `0x82` |
| `0x02`, `0x04`, `0x08`, `0x20` | Revision 4 and up only, at the end of the call: `port1` = bits 5, 6 and 7 set for each of `0x02`, `0x04` and `0x08` that is **clear**, ORed with 1 (5 for format id 2 or 9) and with 8 once the long reload has run since the last mode set. `0x20` alone leaves all three bits set; with any of the others the driver also logs a message |

With a positive first length the call also loads both images with `sysctl` = 3, after `0xa5` below revision 4. It then reloads the clock: below revision 4, when the select word `n` is not negative, `port1` = `0x41 | (n & 7) << 1` and `0xa6` to `data`; at revision 4 and up the long sequence again, ending `port0` = `0x82 | (n & 7) << 3` (`0x82` for `n` of 0 or less).

**Who sets the flags** [binary]. `setmon` builds them in its Express routine (`0x1000bec0`, ioctl `0x3aa9`): `-s r`, `g` and `b` give `0x02`, `0x04` and `0x08`, `-s n` gives `0x20`, `-F n` (framelock) gives `0x10` and `-F i` gives `0x50` (established). `-G` sets `0x01` and the green select, and `0x01` is left off when a genlock delay is given (inferred: the option letters come from the getopt handlers and the usage string). So `port1` bits 5, 6 and 7 are active-low selects of red, green and blue as the sync input (inferred). `setmon` passes a select word of -1 and both lengths -1, so it never loads an SRAM image and never drives the select field.

`adjntsc.bin` and `adjpal.bin` are not binary images: each is ASCII text, a list of comma-separated hexadecimal byte constants in the style of a C array initialiser (`0x04, 0x70, 0xcd, ...`), 760 bytes for NTSC and 866 for PAL, ending `0xff, 0xff`. The byte values (`0x2c`, `0xb7`, `0x84`, runs of zeros and the same shape of line program) look like the VC1 line programs in the timing files ([vc1-express](../vc1-express/README.md)), **inferred**; the driver takes a byte buffer and a length, so a program would have to turn the text into bytes first. Neither `setmon` nor any other binary held for this driver set names the two files, and `setmon` passes no image, so no shipped software found depends on their content.

## What revision 4 and up is

A later Express back end that Indigo does not ship. [source] The PROM library names the board to ARCS from the revision on builds other than IP20: 0 to 3 `SGI-GR2`, 4 `SGI-GR3`, 9 to 11 `SGI-GR5`, anything else `SGI-GU1`; IP20 builds call every board `SGI-GR2` (established as software naming). Its two clock words decode cleanly for the ICS1562 and 22.75 MHz oscillator of the Indy XZ's VB3 ([which part](#which-part)), which fits that back end (**inferred**). The driver treats it as a back end with four monitor-code bits, a serial clock word and (in the IP22 kernel) two flat-panel byte sets ([IP22 start-up](../../platforms/express/ip22-startup.md#clock-and-timing-tables-per-monitor-code)). Every Indigo report seen reads revision 2 [public].

## Board wiring

[binary] The ports are the first two devices of the board's byte-wide display bus: `+0x6c000` the version and configuration device, `+0x6c020` the clock; the three Bt457 are devices 5 to 7 and the VC1 device 2. [vendor-derived] The Indy XZ video board's decoder (VB-3 sheet 23) numbers them the same
way ([host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)), but that is another board. Observed on the VB1 revision D photograph: the oscillators (107.352 and 130 MHz) feed a Bt438 clock generator (U31) beside the three Bt457, with two Motorola 10H-series ECL parts near the oscillators (the ECL conversion is inferred from the Bt438's ECL inputs); the Bt438's divide strapping is not readable from the photograph. Which strap, jumper or cable pin feeds each read bit on the Indigo, and what the programmable clock part's pins are, is unknown; it would be settled by the Indigo back end schematics (VB1 and VB1.1, not held) or a photograph of a back end that has the programmable clock. The ports raise no interrupt.

## Qtests

(a) A byte read at `port0` returns the complemented board revision in its low nibble; (b) a clock load below revision 4 is 17 `data`
writes per load, at revision 4 and up 56; (c) `Gr2Probe` against the model reads depth, Z and monitor as configured.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Port bit roles](#port-bit-roles) |
| reset values | Unknown: the power-up and post-reset values of the write-side ports, and whether a read after a write still returns the strap bits; would be settled by the Indigo back end schematics (not held), the only route held ([Reset state](#reset-state)) |
| bring-up sequence | [Bring-up order](#bring-up-order) |
| interrupts | Unknown: whether the gate array behind the ports can raise an interrupt; no shipped software takes one from them (the only board lines used are the FIFO on GIO line 0 and retrace on GIO line 2, [host contract section 5](../../platforms/express/host-contract.md#5-board-outputs-to-int2)); would be settled by the Indigo back end schematics (not held) |
| DMA and descriptor formats | Not applicable: the ports are byte registers and the clock load is a loop of 17 or 56 CPU byte stores ([write side](#write-side-clock-select-and-load)), with no table in memory for the board to fetch |
| byte order | [Read side](#read-side-the-byte-lane-the-shipped-software-reads) |
| error behaviour | Unknown: what a read returns mid clock load and whether an address between the ports gives a bus error; would be settled by the Indigo back end schematics (not held), the only route held ([Error behaviour](#error-behaviour)) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Decoding](#decoding-established-as-software-expectation) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | Not applicable: the ports carry configuration and clock programming, no pixel data |
| algorithms | [Write side: clock select and load](#write-side-clock-select-and-load) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Cold read

Last read at d0f12d810609 on 2026-12-28 against the QEMU model (`hw/display/sgi-gr2.c`, `sgi-origami` at `0adb7c17ae11`): 8 gaps fixed, 5 hardware-only, 3 model approximations listed below.

Hardware-only, or waiting on a document not held:

- Power-up and post-reset values of the write-side ports, and whether a read after a write still returns the strap bits.
- Byte lanes 1 to 3 of each port word.
- Interrupts, mid-load reads and bus errors at the addresses between the ports.
- What the programmable part is, what its command bytes do beyond the divider fit, and its pins (DP8531 datasheet, back end schematics).
- What the `port0` upper bits, `port1` bits 4:0 at revision 4 and up, and the select field drive.

Model approximations:

- Clock port `+0x6c020`: the model accepts the bytes and does not decode them, so the `port0` selector and the clock load do not change the pixel rate.
- Byte lane: the model ignores the lane and answers any access in a port's word with the port value.
- Probe ports 0 to 3 are fixed configuration values handed to the engine; writes to them are stored and never change a later read.
