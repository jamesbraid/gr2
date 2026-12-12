# Board configuration ports and the pixel clock

The four byte-wide ports at `+0x6c000` to `+0x6c00c` and the clock data port at `+0x6c020` of the Express graphics window. Read side:
board revision, backend revision, monitor code, frame-buffer slots, Z buffer, colour depth. Write side: pixel clock select and
load. Registers: [registers.toml](registers.toml). Labels follow [AGENTS.md](../../AGENTS.md); source classes: **[public]**
(NetBSD `grtworeg.h`, `grtwo.c`; the Indy XZ board schematic `VB-3_Schematic.pdf`), **[binary]** (IRIX 6.5 IP20boot `gr2.a` and PROMs
`070-8116-004` 4.0.5D and `070-8116-005` 4.0.5G), **[vendor-derived]** (none used). Nothing was read on a board.

## Read side: the byte-lane question is settled for the IRIX software

[binary] Every board configuration read is a byte load at the first byte of its word: `Gr2Probe` (`gr2_init.o` `0x16c`: `lbu` at `+0x6c000`,
`+0x6c004`, `+0x6c008`, `+0x6c00c`) and the PROM probe (`0xbfc0e720`, `lbu` at `+0x6c000`). On the big-endian host that is bits 31:24 of the
word. NetBSD [public] reads the word and masks low bits of the same registers (`bus_space_read_4`; for example board revision =
`~word & 0xf`), which on the same host is the opposite lane. Both cannot see the same value unless the gate array drives every byte
lane the same. A faithful model for the shipped drivers returns the value in the most significant lane; replicating the byte across all four lanes also satisfies
NetBSD. Which the hardware does is **unknown**; the model rule and the full list of byte accesses are in the [host contract](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant). Do not rely on the NetBSD behaviour as evidence.

## Decoding (established as software expectation)

`Gr2Probe` builds the board record. Board revision = `~port0 & 0xf` (zero means no board). Then:

| Item | Below revision 4 | Revision 4 and up |
|---|---|---|
| Backend revision | `(~port2 & 0xc) >> 2`, zero fails | `port1 & 3`, 3 fails |
| Monitor code | `(port1 & 1) | (port2 & 3) << 1` (0 to 7) | `port0 >> 4` (0 to 15) |
| Colour depth | slots A, B, C at `port3` bits 1:0, 3:2, 5:4, empty when both bits set: 24 with all three, 16 with A and B, else 8 | `port1` bit 4: 24, else 8 |
| Z buffer | present unless `port1` bits 3:2 are both set | `port1` bit 5 |
| Screen | 1280 by 1024, or 1024 by 768 when monitor code is 6 | same |

NetBSD agrees on the slot and depth tables [public] but treats the Z buffer as present only when both of `port1` bits 3:2 are
clear (`!(rd1 & 0xc)`), the opposite polarity of the binary. The kernel, both PROMs and the diagnostic program all use both-set as
absent (the IRIX source's diagnostic decode labels a field value of 3 "not installed" for every board slot), so for software the
polarity is settled; NetBSD's reading is the odd one and is unexplained. The option-board field, the record byte at offset 56, is the
inverted two-bit revision of an optional video board: `~(port2 >> 4) & 3` below revision 4 and `~(port1 >> 2) & 3` from
revision 4 up (`Gr2Probe`, `gr2_init.o`, read in the decompiled listing `gr2_kernel/decomp/gr2_init.c`). The byte is forced to 0 when the I2C probe succeeds, and on Indy ELAN (`Gr2Probe`, `gr2_kernel/decomp/gr2_init.c` around lines 245-256). **Established.** The
IRIX diagnostic header labels both fields the super video board option revision, 3 meaning not installed (`GR2.h`); gfxinfo
prints a "Video board revision" line when the inverted value is nonzero ([host contract](../../platforms/express/host-contract.md)), so a board
with none fitted reads 3 on the wires and 0 in the record. The IP22 kernel's `gr2.a` stores the same byte under the name
`corona_rev` (flat-panel Corona revision), and its retrace routine calls `ev1_dropevent` on every retrace when it is nonzero, so a model of an
Indigo2 must leave the field at 3 on the wires unless it models that board (**established** as software behaviour, `gr2_retrace.c`).

The rest of `Gr2Probe`'s record (HQ2 and GE7 revisions) is in [hq2](../hq2/README.md).

## Write side: clock select and load

[binary] Start of the sequence in `gr2_earlyinit`/`Gr2Initialize` (`gr2.o` `0x59c`, `0x1988`): `Gr2Reset`, `Gr2StartClock`, `Gr2Init`;
`Gr2SetMonitor` repeats the clock load for a new timing file. Two protocols, chosen by board revision:

**Below revision 4** (`Gr2StartClock` `gr2_init.o` `0x454`): `port0` = 2 for monitor code 1, 1 for other codes (code 6 writes neither
`port0` nor the 17 bytes); `port1 = 0`; then the 17 command bytes of the table to `data`; `port1 = 0x40`. `Gr2SetMonitor` writes the
timing file's selector (1, 2 or 4) to `port0` first, then the file's 17 bytes, writes `port1 = 0`, waits 1 ms, then writes `0x40` (`0x41` for an
interlaced file), and at the very end writes `0xa5` to `data`. The 17 bytes of the built-in table (`gr2_init.o` `.data+0x788`, also in the
4.0.5D PROM at `0xbfc4cea4`) are `c4 0f 15 20 30 4c 50 60 70 80 91 a5 b6 d1 e0 f0 c4`. They have a visible shape: the high nibble steps 0 to
f and the low nibble carries a value, one command per nibble of a register file. The Entry board's two clock tables (newport
`devices/vc1/timing-tables.md`) have the same shape and the same tail `b6 d1 e0 f0 c4` but different values in several bytes (1 to 3, 5, 6, 8, 10, 11), so
they are the same family of command stream, not the same table (inferred). The 17-byte table is identical in the 60 Hz and 72 Hz
files; the difference between them is the `port0` selector (1 versus 2), so below revision 4 the pixel frequency appears to be chosen by
hardware selection (inferred: an oscillator switch) and the command bytes configure something else (inferred). The other timing files change
only bytes 1 to 3, 5, 6 and 10.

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
| `+0x6c004` | byte write | The clock load strobe. Below revision 4: `0` before the 17 clock bytes (`Gr2StartClock` at `0x494`), then `0x40` to latch them (`0x4d0`); `Gr2SetMonitor` writes `0`, waits 1 ms, then writes `0x41` for an interlaced timing file or `0x40` (`0x2aa4`, `0x2ac4`, `0x2ec0`). Revision 4 and up: `0`, a 3 microsecond wait, then `1` (`0x4e0`, `0x4ec`); `Gr2SetMonitor` writes `0`, waits 1 ms, then `5` for an interlaced file or `1` (`0x2acc`, `0x2ae4`, `0x2ecc`). | `gr2_init.o`, `gr2.o` | established for the values and their order; the strobe role is inferred |
| `+0x6c008` | byte read | Below revision 4 only. Bits 3:2 inverted are the backend revision and zero fails the probe (`Gr2Probe` at `0x224`); bits 1:0 shifted left one are monitor code bits 2:1 (`0x2cc`); bits 5:4 inverted are the option-board revision (`0x2ec`). Revision 4 and up never reads it. | `gr2_init.o` | established |
| `+0x6c00c` | byte read | Below revision 4 only. Bits 1:0, 3:2 and 5:4 are the presence fields of frame-buffer slots A, B and C, empty when both bits of a field are set (`Gr2Probe` at `0x264`, `0x27c`, `0x294`): all three present gives 24 bit colour, A and B give 16, anything else 8. | `gr2_init.o` | established |
| `+0x6c020` | byte write | The clock data port. Below revision 4 it takes the 17 bytes of the clock table, one store each (`Gr2StartClock` loop at `0x4b8` to `0x4c4`; `Gr2SetMonitor` stores the timing file's 17 bytes at `0x2a98`), and `0xa5` after a timing change (`0x2d24`). Revision 4 and up it takes seven bytes as 56 single bit stores, low bit first, with bit 1 also set on the last bit (`0x558`, `0x588`; `Gr2SetMonitor` `0x2a3c`, `0x2a70`). | `gr2_init.o`, `gr2.o` | established for the stores; what the bytes program is inferred |
| `+0x6c020` | byte write, genlock | `Gr2AdjGenlock` reloads the clock the same way. Below revision 4 it stores `0xa5` (`0x30c8`, `0x3248`), the first ten bytes of the 17-byte genlock clock table, then `0x94` for timing id 2 or `0x93` for id 9 in place of the eleventh byte (other ids send none), then the last six (`0x3158`, `0x357c` to `0x35a0`), and `0xa6` last (`0x3504`, `0x35bc`). Revision 4 and up it stores the same seven-byte sets as `Gr2StartClock` bit by bit (`0x31d4`, `0x3358`). | `gr2.o` | inferred (the flag word that selects each path is only partly traced) |

## Which part

Unknown for revision below 4: nothing names it. For revision 4 and up a 56-bit serial load, **inferred only** to match the ICS1562
pixel clock generator that sheet 20 of the Indy XZ video board schematic (`VB-3_Schematic.pdf`, sheet title "Pixel Clock: ICS1562")
carries, together with a Bt438 clock part on sheet 22 for genlock. That board is the Indy XZ (GR4 plus VB3) not the Indigo's, so
topology does not transfer; board revision 4 and up is only the driver's name for a later generation of the Express back end. No
ICS1562 datasheet is held in the Library (searched `ICS1562`, text and artifact modes, no hits), so the 56-bit word is not decoded.
What frequency each byte set produces: unknown. The 1280 by 1024 files at 60 Hz and 72 Hz imply roughly 108 and 130 MHz
pixel clocks if timing totals are conventional; unverified (the line-program format is not decoded).

## Qtests

(a) A byte read at `port0` returns the complemented board revision in its low nibble; (b) a clock load below revision 4 is 17 `data`
writes, at revision 4 and up 56; (c) `Gr2Probe` against the model reads depth, Z and monitor as configured.

Open items: [questions/display.md](../../questions/display.md).
