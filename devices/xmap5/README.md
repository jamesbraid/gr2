# XMAP5: window and colour mapper (five per Express board)

What the five XMAP5 chips do between the VC1 and the DACs, where the host reaches them, and what the Indigo PROM and IRIX IP20
driver write. Registers and grades are in [registers.toml](registers.toml). Labels follow [AGENTS.md](../../AGENTS.md):
**established**, **inferred**, **unknown**. Every fact also carries a source class: **[public]** (published datasheets and the
Elan Graphics Technical Report, the public NetBSD `grtwo.c` and `grtworeg.h`), **[binary]** (shipped IRIX 6.5 `gr2.a` members
`gr2_init.o`, `gr2.o`, `gr2_retrace.o`, `gr2_tport.o`, PROM 4.0.5D `070-8116-004` and 4.0.5G `070-8116-005`), **[source]** (the IRIX 6.5.7 diagnostic program's XMAP5 test, its test file and the small header beside it, in the IRIX source tree; first-rank evidence under [AGENTS.md](../../AGENTS.md)), or
**[vendor-derived]** (the upstream `XMAP5.h`, generated from vendor source: a hypothesis only, never the sole support of an
established fact, not cited from QEMU pages). Offsets are from the graphics window base (physical `0x1f000000` on the
Indigo). Nothing was read on a board.

Also searched as: XMAP5, XMAP, XMAP7 (the later part on the Indy and Indigo2 video boards), Multimode Graphics Processor, MGP, window mapper, mode table, display mode word, colour lookup table, CLUT, colour map, `xmap[]`, `xmapall`, `GR2_XMAP`, `_Gr2XMAPInit1`, `Gr2SetDisplayMode`, `Gr2TpMapcolor`, `fifostatus`, `addrlo`, `addrhi`, `bytecnt`, `crc`, `xmaptest1`.

## What it is

[public] Elan Graphics Technical Report 1.0, section 4.4.2: five Multimode Graphics Processors (XMAP5) receive the cursor
information from the VC1 and the display ID of each pixel; the display ID decides how image data is routed to the DACs; overlay
and underlay planes take precedence over the image planes, a 16 by 24 auxiliary lookup table colours them, the cursor has the
highest precedence and a three-entry, 24-bit cursor colour table; each chip is 18,000 gates at 25 MHz (section 2.1). Section 4.4.3:
in colour-index mode a pixel indexes a 12-bit-in, 24-bit-out map (4096 colours simultaneously visible). Five chips because the
board has five parallel pixel pipes whose output the Bt457 DACs multiplex 5:1 (see [Bt457](../bt457/README.md)); which pixel
column goes to which chip is **inferred** (x modulo 5; the VC1's width divider is by five, see
[VC1](../vc1-express/README.md#timing-image-format)).

Chip count per variant: five is established for the Elan ([public] TR; the board schematic of the Indy XZ set, `VB-3_Schematic.pdf`,
shows XMAP LUT channels A to E, but that is a different host and board, so it only corroborates the part count). The IP20 driver
does not branch on variant for any XMAP5 access (it uses the broadcast window and chip 0), so XS, XS24 and XZ carry
five as well; that is **inferred**, nothing shipped counts XMAPs.

## Addressing: five windows and a broadcast window

Each chip has a 0x20-byte window with eight registers on a 4-byte stride. Chip n is at `+0x6c100 + 0x20 * n`; the broadcast
("all") window is the next one, `+0x6c1a0`. Register layout in a window (from [registers.toml](registers.toml)):

| Window offset | Register | Access seen | Grade |
|---|---|---|---|
| `+0x00` | misc | byte writes | established as a port; contents inferred |
| `+0x04` | mode | word writes | established |
| `+0x08` | clut | byte writes (kernel, PROM) and 32-bit word stores (X server) | established |
| `+0x0c` | crc | none | unknown |
| `+0x10` | addrlo | byte read and write | established |
| `+0x14` | addrhi | byte read and write | established |
| `+0x18` | bytecount | none | unknown |
| `+0x1c` | fifostatus | byte read | established |

Establishing the window layout from the shipped driver, not from NetBSD: [binary] `Gr2RetraceHandler` (`gr2_retrace.o` `0x0`)
reads chip 0's address pair from `+0x6c110` and `+0x6c114` and restores it through `+0x6c1b0` and `+0x6c1b4`; the status is read at
`+0x6c11c` (chip 0 window `+0x1c`); mode and colour writes go to `+0x6c1a4` and `+0x6c1a8`; `_Gr2XMAPInit1` to `3` and the PROM
(`0xbfc0eafc`) write the broadcast pair at `+0x6c1b0` and `+0x6c1b4`. All of that is consistent with the broadcast window
being the sixth 0x20 window, so its address registers sit at window offsets `+0x10` and `+0x14`. Established.

NetBSD's `grtworeg.h` [public] puts the broadcast address registers at `+0x6c190` and `+0x6c194`
(and its CLUT writes through `+0x6c1a8`). Those two addresses are window offsets `+0x10` and `+0x14` of chip 4 (`+0x6c180`), not
of the broadcast window. The IRIX driver and PROM use `+0x6c1b0` and `+0x6c1b4` everywhere (every one of the five `_Gr2XMAPInit*`
and `Gr2TpMapcolor` sites), so for a model the broadcast address pair is `+0x6c1b0` and `+0x6c1b4`. NetBSD's console loads colours
0 to 7 by setting chip 4's pointer alone and then broadcasting three CLUT bytes per colour; chips 0 to 3 then store at whatever pointer they
already held. It only works if the PROM left every chip at address 0 (inferred). Do not model `+0x6c190` as a broadcast alias.

A write through the broadcast window updates all five chips (the mode, CLUT, misc and address ports). **Inferred** from the window's
name and the driver's use (the driver never writes a single chip; no binary or public text states the fan-out). Reads from the broadcast window are never used; chip 0's window is the only one read.

## The address pair and the three data ports

The pair (addrhi, addrlo) is a 13-bit pointer into whichever table the next data-port access targets:

- **Mode table** (`mode`, word): 32 entries, one per display ID, **byte-addressed** as `4 * ID` (so addrhi 0, addrlo 0 to 124).
  [binary] `Gr2SetDisplayMode` (`gr2_retrace.o` `0x480`) and the retrace swap loop write `addrlo = ID << 2`, `addrhi = 0`, then
  store the 32-bit word. [public] TR 4.4.1: up to 32 simultaneous window styles. The driver sets the address before every
  write, so the driver does not depend on an advance. The diagnostic assumes a word access advances it by 4 ([Software expectations](#software-expectations)); that is inferred for the hardware, not read.
- **Colour table** (`clut`, bytes R, G, B): index = `(addrhi << 8) | addrlo`, addrhi masked to five bits, so 8192 entries of
  24 bits. [binary] `Gr2TpMapcolor` (`gr2_tport.o` `0x8`) writes index = 4096 + colour as `addrhi = (index & 0x1f00) >> 8`,
  `addrlo = index`, then R, G, B. [public] NetBSD uses the same mask. The pointer advances after the B byte (established from the init
  clear: 31 passes of 256 entries with no address write between them, `_Gr2XMAPInit3` `0x6e0`), carrying from low into high.
- **Misc** (`misc`, bytes): after `addrhi = addrlo = 0`, `_Gr2XMAPInit1` writes five bytes `0, 0, 0, 14, 0` to the one port, so it
  auto-increments through at least five internal registers (inferred). The IRIX diagnostic's XMAP5 test and header name them (blackout colour R, G, B, a popup page value, a cursor value) [source]; the upstream header agrees. The names are a software expectation and the roles are inferred; the only shipped reader or writer after init found is the 4.0.5G PROM's [XMAP5 test](#initialisation-as-shipped).

All three tables share the one pointer, so a write sequence must set the pair first. A qtest can discriminate: after a CLUT write
the pointer reads back advanced by one entry; the mode and misc increments are the diagnostic's expectation (inferred; see [Open items](#open-items)).

## fifostatus

[binary] Only chip 0's status (`+0x6c11c`) is ever read, always as a byte.

- Bit 0 set means busy: `Gr2BlankScreen` (`gr2_init.o` `0xfe8`) polls up to 10000 times with a 1 microsecond delay for it to clear
  before touching the DACs; the retrace handler (`gr2_retrace.o` `0x130`, `0x458`) and `Gr2SetGammaRamp` (`0xfe8`) poll without
  a bound; each does so before XMAP or DAC writes. Established for the polls; the meaning "busy" is a software expectation. The PROM 4.0.5G graphics test (routine `0xbfc0687c`, called from `0xbfc0715c` with window base `0xbf000000`) also polls bit 0 here with no bound, then polls the VME status at `0xbfb801d3` ([binary], read in the held 4.0.5G image; the QEMU gr2 manual page, Retrace status section, records the same poll).
- Bit 1 set means the FIFO has room for a burst: `_Gr2XMAPInit3` waits for it to be set before every 256-entry block of CLUT
  writes, giving up after 10000 microseconds and writing anyway. Established for the poll; the meaning "room" is a software expectation.
- An idle chip therefore reads bit 0 clear and bit 1 set. `0x02` satisfies every poll in the kernel and PROMs; the diagnostic also needs bit 2 set (next bullet), so the idle value is `0x06` (inferred as hardware from the diagnostic).
- **[source]** The diagnostic program's XMAP5 test names bit 0 "empty", bit 1 "half full" and bit 2 "overflow" and gives the FIFO a depth of 512 entries. Its uses fix the polarity of all three: before every chip access it waits while bit 0 is set (matching the kernel's "busy"); after a burst of writes it prints "Overflow" when bit 2 is **clear**; and the kernel waits for bit 1 to be **set** before a burst. So each bit reads 1 when the named condition is false: bit 0 set means not empty (busy), bit 1 set means not half full (room), bit 2 set means no overflow. An idle chip then reads bits 0, 1 and 2 as 0, 1, 1, that is `0x06`; the kernel only tests bits 0 and 1, so `0x02` satisfies every kernel poll and `0x06` satisfies the diagnostic too. Established [source] for the three uses; the active-low reading is inferred from them. Bit 2 is read only by the diagnostic; no kernel or PROM code reads it.
NetBSD [public] never polls it; `grtwo_wait_gfifo` waits on the INT2 FIFO line instead.

## Initialisation as shipped

`_Gr2RegisterInit` (`gr2_init.o` `0x7a8`) calls the three XMAP routines last, after VC1 setup and the DACs. Each step is read in
full, so established as a sequence of stores:

1. `_Gr2XMAPInit1` (`0x654`): broadcast `addrhi = 0`, `addrlo = 0`; word `0x82000000` to the broadcast `mode` port (mode table entry 0);
   `addrhi = addrlo = 0` again; five bytes `0, 0, 0, 14, 0` to the broadcast `misc` port.
2. `_Gr2XMAPInit2` (`0x690`): `addrhi = 16`, `addrlo = 0`; then eight three-byte entries to the broadcast `clut` port: black, red
   (255, 0, 0), green, yellow, blue, magenta, cyan, white. These are the text port's eight colours at CLUT index 4096 to 4103.
3. `_Gr2XMAPInit3` (`0x6e0`): `addrhi = 1`, `addrlo = 0`; then 7936 zero entries (indices 256 to 8191), waiting on chip 0's status
   bit 1 before each block of 256. Index 4096 to 4103 are inside that range, so step 2's colours are overwritten with black. The
   kernel's text port reloads them through `Gr2TpMapcolor` (`+4096`). Index 0 to 255 are not written, left as the hardware had them.

PROM 4.0.5D does only the first step (`0xbfc0ea9c` to `0xbfc0eb74`, the same ten stores; on a board whose backend revision byte is 1 it first
waits up to 20000 microseconds for the retrace status bit, see the [platform page](../../platforms/express/display.md)). It
has no routine that clears or loads the CLUT in bulk: the only CLUT writer in the image is its text port's mapcolor at `0xbfc2cce8`,
which adds 4096 to the colour number exactly as `Gr2TpMapcolor` does. So after the PROM only mode entry 0 is written and the colour table is
whatever the power-on state was, plus the text port's colours. Mode entries 1 to 31 and CLUT entries below 4096 are unspecified
after either path.

The 4.0.5G image also has an XMAP5 test, the routine at `0xbfc0687c` that polls the status ([binary], read in full). It writes through
the broadcast window and reads back from chip 0, waiting on status bit 0 and the retrace status in between:

- the address pair, with the values `0x00`, `0x55`, `0xaa`, `0xff` (high byte masked to five bits);
- the mode word at address 0, the same four values, comparing the low byte read back;
- five `misc` bytes, with byte 3 written as four bits and byte 4 as five;
- the eight text-port colours at CLUT index 4096, read back as 24 consecutive bytes with the address set only once.

It saves and restores the five `misc` bytes. Of mode entry 0 it saves only the low byte and writes that back as the word, so after a boot word of
`0x82000000` the entry is left 0 unless something rewrites it. These are the test's expectations, not evidence of what the chip does.

## Every access to the status, address, data and mode ports

Read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2_init.o`, `gr2_retrace.o`, `gr2_tport.o`) and, for the flat-panel rows, the base set's `IP22boot/gr2.a`
(`gr2_init.o`, `gr2_corona_i2c.o`), `.text` offsets, whole routines. Window offsets `+0x1c`, `+0x10`, `+0x14` are the status, address-low and address-high registers.

| Offset | Access | What is written or read, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6c11c` | byte read | Chip 0's status. `_Gr2XMAPInit3` waits for bit 1 before each 256-entry block of colour table writes (`0x728`); `Gr2BlankScreen` (`0x100c`), `Gr2SetGammaRamp` (`0x101c`, `0x10f4`, `0x1110`, `0x1134`) and `Gr2RetraceHandler` (`0x130`, `0x458`) wait for bit 0 to clear before they touch the DACs, the address pair or the mode table. The PROM 4.0.5G graphics test (`0xbfc0687c`) waits for bit 0 to clear with no bound ([binary]). | `gr2_init.o`, `gr2_retrace.o`, PROM 4.0.5G | established |
| `+0x6c11c` | byte write | Flat panels only; chip 0's window offset `0x1c` is `fifostatus`, which the diagnostic treats as read-only, so these five stores (this row and the four below, each at its chip's window offset `0x1c`) are not XMAP5 register writes as far as the XMAP5 test is concerned. What answers them on the IP22 flat-panel board, and whether the XMAP5 ignores them, is unknown (topology does not transfer from the Indigo board; the schematic is not held). The IP22 `_Gr2RegisterInit` stores 15 here at `0xee0`, after `_Gr2XMAPInit3`, when the monitor code is `0x82` or `0x83`, or when its low three bits are 7 and board byte 57 (the panel marker) is `0xff`. The flag that gates the stores (`beqz` at `0xed0`) is set at `0x1030` on the `0x82` path (branch at `0xc8c`) and at `0xff4` on the other two (branches at `0xc94` and `0xcb0`); no shipped code reads it back. | `gr2_init.o` (IP22) | established for the store, inferred for the condition |
| `+0x6c13c` | byte write | Chip 1, flat panels only. `_Gr2RegisterInit` (IP22) stores 12 here, the sysctl value it has just written, at `0xee4`. | `gr2_init.o` (IP22) | established for the store |
| `+0x6c15c` | byte write | Chip 2, flat panels only. `_Gr2RegisterInit` (IP22) stores 13 here at `0xee8`. | `gr2_init.o` (IP22) | established for the store |
| `+0x6c17c` | byte write | Chip 3, flat panels only. `_Gr2RegisterInit` (IP22) stores 14 here at `0xeec`. | `gr2_init.o` (IP22) | established for the store |
| `+0x6c19c` | byte write | Chip 4, flat panels only. The same IP22 block stores 15 at `0xef4`, in the delay slot of the call to `gr2_i2cPanelOn`. | `gr2_init.o` (IP22) | established for the store |
| `+0x6c1a0` | byte write | Broadcast `misc` port. `_Gr2XMAPInit1` stores the five bytes 0, 0, 0, 14, 0 (`0x678` to `0x68c`), once in the Indigo object and once in the IP22 object (`0xa60` to `0xa74`). | `gr2_init.o` | established |
| `+0x6c1a4` | word write | Broadcast `mode` port. `_Gr2XMAPInit1` stores `0x82000000` for mode entry 0 (`0x66c`); `Gr2RetraceHandler` (`0x1a4`) and `Gr2SetDisplayMode` (`0x500`) store the new mode word of a window when its buffer swap falls due. | `gr2_init.o`, `gr2_retrace.o` | established |
| `+0x6c1a8` | byte write | Broadcast `clut` data port, three bytes per entry. `_Gr2XMAPInit2` stores the eight text-port colours (`0x6c8` to `0x6d4`); `_Gr2XMAPInit3` stores 7936 zero entries as 31 blocks of 256 (`0x740` to `0x75c`); `Gr2TpMapcolor` stores one console colour (`gr2_tport.o` `0x48` to `0x54`). | `gr2_init.o`, `gr2_tport.o` | established |
| `+0x6c1a8` | word write | Broadcast `clut` data port, X server only: `expStoreNormalColors` (`gr2.so`, decompiled in `gr2_ddx/decomp/exp_cmap.c`) sets the address pair at `+0x6c1b0` and `+0x6c1b4` to the entry index, waits for chip 0's status bit 1 (`+0x6c11c`), then stores one 32-bit word: red in bits 31:24, green in 23:16, blue in 15:8 and, in bits 7:0, the red byte of entry index + 1 (taken from the next entry of the same request when it is the next index, else from the server's own copy of that entry), so the word is an entry plus a rewrite of the next entry's red with the value it has. The same function then keeps its copy of the table. The same pattern is in the other colour store routines of that file by their record shapes (not read in full). | `gr2.so` (6.5) | established for the stores; that the chip serialises the word most significant byte first, advancing after the blue byte, is inferred (the other order would damage the next entry) |
| `+0x6c1b0` | byte write | Broadcast address-low port. Set to 0 by `_Gr2XMAPInit1` (`0x664`, `0x670`), `_Gr2XMAPInit2` (`0x6ac`) and `_Gr2XMAPInit3` (`0x714`); set to four times the window id by `Gr2RetraceHandler` (`0x198`) and `Gr2SetDisplayMode` (`0x4fc`), and to the low byte of the colour index plus 4096 by `Gr2TpMapcolor` (`0x44`). | `gr2_init.o`, `gr2_retrace.o`, `gr2_tport.o` | established |
| `+0x6c1b4` | byte write | Broadcast address-high port. Set to 0 by `_Gr2XMAPInit1` (`0x668`, `0x674`), to 16 by `_Gr2XMAPInit2` (`0x6a8`, colour table index 4096) and to 1 by `_Gr2XMAPInit3` (`0x70c`, index 256); set to 0 by `Gr2RetraceHandler` (`0x160`) and `Gr2SetDisplayMode` (`0x4f8`) before a mode write, and to the high byte of the colour index plus 4096 by `Gr2TpMapcolor` (`0x40`). | `gr2_init.o`, `gr2_retrace.o`, `gr2_tport.o` | established |
| `+0x6c1e0` | byte write and read | The flat-panel probe port, IP22 only. `gr2_i2cProbe` stores 0 (`0x130`), `0x55` (`0x148`) and, only when `0x55` came back, `0xaa` (`0x198`). The 0 is never read back. Each of the other two is followed by a load whose result goes to `$zero` (`0x158`, `0x1ac`), then a load that is compared: `0x55` (`0x16c`) and `0xaa` (`0x1c0`); a mismatch at either step returns 0 and leaves the panel marker clear. | `gr2_corona_i2c.o` (IP22) | established |

## Mode word

One 32-bit word per display ID. The boot word for display ID 0 is `0x82000000`. Field boundaries and the value codes are **established** from the IRIX source:
the diagnostic program's XMAP5 test (its test file and the small header beside it)
composes mode words from named fields, and the shipped X server and kernel agree with it where they touch the word. The roles are read from the
field names and from which values the diagnostic pairs, so a role says **inferred** where the table below says so.

| Bits | Field | Values | Grade and basis |
|---|---|---|---|
| 31:27 | pixel page | CLUT page (256 entries) read by colour-index pixels; 0 to 31 | Established [source] field, [binary] the boot word is page 16 and the text port's colours sit at CLUT index 4096 (`Gr2TpMapcolor`); the X server builds `page << 27` from a word of its hardware colormap record, the page number (`expValidateMode`, `gr2.so` `0x5ef52fe8`, the shift at `0x5ef530fc`; that the word is the page number is inferred from the use) |
| 26:24 | pixel mode | 0 and 1 four-bit, 2 and 3 eight-bit, 4 and 5 twelve-bit (bank 0 and 1), 6 sixteen-bit, 7 twenty-four-bit | Established [source] codes. The low bit is the bank: `expValidateMode` sets or clears bit 24 from two flag bits of the request record (`0x5ef53114` to `0x5ef53128`, `0x5ef531c8`: flag bit 1 present, bit 2 chooses the bank), the same bank the retrace handler flips |
| 23:20 | overlay enables | four bits | Established [source] field; the X server ORs `0xf00000` whenever bit 8 is clear (`0x5ef531bc`). Which overlay plane each bit enables is inferred |
| 19:18 | alternate video | 0 off, 1 over, 2 under, 3 replace | Established [source] field and codes; zero in every word the diagnostic composes and in everything shipped read here, so what the XMAP does with it is unknown; the XMAP9 specification gives the same four codes to its video-mode field, which makes the role inferred ([XMAP9 comparison](#the-xmap9-specification-compared)) |
| 17:16 | pixel data format | 0 colour index, 1 direct RGB, 2 colour-index multimode, 3 blackout | Established [source] codes for 0 to 2; 3 (blackout) is inferred, as the only source for it is a header constant's name. The diagnostic pairs RGB with 24, 16, 12 and 8-bit and four-bit pixel modes, colour index with 12, 8 and four-bit, and multimode with the two four-bit modes only |
| 15:14 | popup pixel, popup override | one bit each | Names only [source]; inferred, nothing read sets them |
| 13:9 | auxiliary page | five bits | Established [source] field; the X server ORs `0x800` into every word, which is page 4 (`0x5ef53100`) |
| 8 | underlay enable | one bit | Established [source] field; the X server tests it (`0x5ef53108`) |
| 7 | not assigned | none | The header's popup-pixel and popup-override bits sit at 15:14 and its popup mode at 6:5, so no named field covers bit 7; the diagnostic and the X server never set it. Role unknown, would be settled by the XMAP5 data sheet |
| 6:5, 4:0 | popup mode, popup page | codes off, eight-bit, four-bit bank 0, four-bit bank 1; page of five bits | Names and codes only [source]; the diagnostic writes a page (the value `0x1a`) and never a mode. The same header also defines a two-bit popup multimode field at bits 8:7, but nothing uses that definition and it collides with the underlay bit at 8 (which both the diagnostic and the X server use, the X server by testing it); the table takes bit 8 as the underlay enable and leaves bits 8:7 as that field's stale definition (inferred; the X server's word assembly never touches bit 7) |

What this answers for a driver or model:

- **Eight-bit colour index:** pixel mode 2 (bank 0) or 3 (bank 1), format 0, page in bits 31:27. The boot word is exactly this with page 16 and every other field zero (its low 24 bits are zero).
- **Twenty-four-bit RGB:** pixel mode 7, format 1; the page is ignored for direct pixels (inferred: the diagnostic writes it zero for RGB). **Twelve-bit double-buffered RGB** is pixel mode 4 or 5 with format 1, the bank being the buffer; **twelve-bit colour index** is the same modes with format 0 and a page.
- **Which CLUT page the default window reads:** whatever page its mode word names. The text port uses page 16 (index 4096 to 4103); the kernel's `Gr2TpMapcolor` writes `4096 + n`; the 4.0.5D PROM loads its two console colours at 3073 and 3074, which lie in page 12 (entries 1 and 2 of 3072 to 3327), not in the page 16 its own boot word selects: nothing read says what selects page 12, so which window those two colours serve is unknown.
- **Cursor colours:** not in the mode word. The X server writes the cursor's colours as three ordinary colour-table entries at **CLUT indices `0x1c01`, `0x1c02` and `0x1c03`** (`expDisplayCursor`, `gr2.so` `0x5ef6115c`: it builds a three-entry write record, indices at `0x5ef612cc`, `0x5ef612d8` and `0x5ef612dc`, and the first two entries take the cursor's two colours; the third takes a further colour or zero). The first entry (`0x1c01`) takes the X cursor's foreground colour and the second (`0x1c02`) its background colour (`exp_cursor.s` lines 156 to 208 build the record, lines 259 to 277 write it; index words at stack offsets 2, 8 and 14, foreground RGB at 4 to 6, background RGB at 10 to 12; established [binary] for what is written). Which cursor pixels use which entry is inferred (see the [VC1 page](../vc1-express/README.md#cursor)). Established [binary] for the indices and the byte order of the record; that these entries are the XMAP's cursor colour table is inferred from the number and the TR's three-entry cursor table. The X server's pixel-read conversion (`expReadConvertPixels`, `0x5ef63574`) looks overlay pixels up at `0x1c00` ORed with the pixel and a page term (`0x5ef637a8`, `0x5ef637e4`, `0x5ef63818`; the term was not traced), so CLUT page 28 (`0x1c00` to `0x1cff`) holds the overlay and cursor colours; that agrees with the vendor-derived note that the auxiliary block sits at `0x1c00 + 16 * aux page`, which stays a hypothesis for the block's exact layout.
- **Display IDs and clip IDs:** the per-pixel 5-bit display ID comes from the VC1's line tables and selects the mode-table entry ([VC1](../vc1-express/README.md#display-ids)); the XMAP5 mode word has no clip-ID field. Clip IDs are a separate four-bit plane set that the X server draws into with rectangle tokens ([x-server-tokens.md](../../platforms/express/x-server-tokens.md#clip-id-draw)), so the XMAP does not see them.
- **Writing a window's word at run time:** the X server's `expValidateMode` assembles the word and asks the kernel to apply it (`ioctl` request 1017, `RRM_LOADDISPLAYMODE` in the shipped `sys/rrm.h`, with a five-word record: a context word, the X window id, the display ID, the mode word and the flags); `Gr2SetDisplayMode` writes `addrlo = ID << 2`, `addrhi = 0`, then the word; that the request reaches it through the resource manager is inferred. The kernel's `RRM_LoadDisplayMode` (`rrm.o`) was read: it range-checks the display ID from word 2 of the request against a per-board count and applies the mode word through the board's load-mode entry, and does not choose the ID ([open question 8](../../questions/vc1-express.md)). A double-buffer swap rewrites the word for the window at the next retrace (below).

The `misc` bytes: the same diagnostic names the first three blackout red, green and blue, the fourth a popup page value and the fifth a cursor value, and sizes the file at six bytes [source]. Init writes `0, 0, 0, 14, 0`, so it sets the popup page value to 14 and the cursor value to 0 where the diagnostic uses 0 and 15. Inferred roles; no shipped code but the 4.0.5G PROM's test reads them back.

## Double-buffer swap

[binary] `Gr2RetraceHandler` walks the 32 pending-swap slots in the retrace interrupt; for each slot flagged pending it writes
`addrlo = ID * 4`, `addrhi = 0`, then the slot's new mode word to the broadcast `mode` port, bracketing the loop by saving chip 0's
pointer and restoring it through the broadcast pair. It first waits for `fifostatus` bit 0 clear. Established. The swap is
therefore one mode-word write per window, applied at retrace.

## What a model needs

Per chip: 32 mode words, 8192 CLUT entries of 3 bytes (a 32-bit store to the CLUT port is one entry, see [the X server's store](#every-access-to-the-status-address-data-and-mode-ports)), a misc register file, an address pointer that advances after a CLUT triple and after a mode word access, and a status register (`0x06` idle, `0x02` also passes the kernel). Broadcast writes fan out to all five chips. The diagnostic reads misc, mode, CLUT and the address pair back from each chip window ([Software expectations](#software-expectations)), so per-chip reads must return what was written. For scan-out the model needs the mode word interpretation (the table above) and the per-pixel display ID from the [VC1](../vc1-express/README.md). Discriminating qtests: (a) broadcast write of `0x82000000` at address 0, then read it back from each chip's `mode` port; (b) a CLUT three-byte write increments the pointer and reads back as three bytes; (c) status reads `0x06` idle.

Open items: [questions/xmap5.md](../../questions/xmap5.md).

## Reset values

Unknown: no shipped program reads an XMAP5 register before writing it, so no source states what the mode table, the colour table, the misc bytes, the address pointer or the status register hold after power-on or reset; would be settled by reading the chips straight after power-on, before the PROM touches the board (hardware only, not planned). What software does: the PROM and kernel write mode entry 0 (`0x82000000`) and five misc bytes; the kernel also writes CLUT entries 256 to 8191 with zero. CLUT entries 0 to 255 and mode entries 1 to 31 are never written by shipped init, so a program that wants them defined must write them. The status register reads busy-clear and room-set when idle (inferred; [fifostatus](#fifostatus)).

## Interrupts

No shipped program uses an XMAP5 interrupt, and none is known. Whether the chip has an interrupt output is unknown; would be settled by its data sheet or the video board schematic's XMAP pin list, neither read for this page. The retrace interrupt is the VC1's ([retrace interrupt](../vc1-express/README.md#retrace-interrupt)); the XMAP5 only applies mode-table updates the driver writes at that interrupt ([Double-buffer swap](#double-buffer-swap)).

## DMA

No shipped access involves DMA with the XMAP5 (inferred: the chip is only ever written and read by CPU stores). The host writes it through the HQ2's display-bus path with CPU stores (one byte per port access, or a word to `mode`), and the chips sit behind a 512-entry write FIFO that the status register describes ([fifostatus](#fifostatus)). Pixel transfers do not touch it.

## Byte order

The `mode` port takes a 32-bit word, and the X server also stores a 32-bit word to `clut` (red most significant, then green, blue and the next entry's red); `misc`, `addrlo`, `addrhi`, `fifostatus` are byte ports at the first byte of a word, as every other board port is ([host contract section 12](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus)). The board side of every narrow port is an 8-bit bus behind the HQ2, so a word store to `mode` is serialised into byte writes in an order no source states: unknown (would be settled by the HQ2 write path or a read of a mode word written with distinct bytes; the diagnostic reads back only patterns whose bytes are equal or zero). The mode word's bit numbering (31:27 is the pixel page) is in value terms, so it is the same for a big-endian CPU; whether a little-endian narrow access reaches the chip is the open byte-lane question of the host contract. The CLUT order within an entry is red, green, blue as written by the drivers; the diagnostic writes three equal bytes, so it does not discriminate the read order.

## Error behaviour

- **Write FIFO overflow.** The status bit 2 reads 0 after an overflow (the diagnostic prints "Overflow" then). What the chip does with a write while the FIFO is full (stall the bus, drop the write or overwrite) is unknown; the retrace handler, the blanking routine, the gamma writer and the CLUT clear wait on bit 0 or bit 1 first, while `_Gr2XMAPInit1`, `_Gr2XMAPInit2` and `Gr2TpMapcolor` write without any wait, and the diagnostic waits on bit 0. Would be settled by writing a burst beyond 512 entries on a board; marked unknown (a model that never sets overflow is an approximation).
- **Out-of-range pointers.** Address bytes are masked by the drivers (`addrhi` to five bits). The diagnostic reports a write past the misc range (0 to 6), the mode range (0 to `0x7f` as a byte address) or the CLUT range (0 to `0x1fff`) as a test error; what the chip does with such a write is unknown.
- **Read-only registers.** The diagnostic refuses writes to `fifostatus`, `bytecount` and `crc` ("read only"). A model should ignore them.
- **Reads of the broadcast window** are never made by any shipped program; the result is unknown.
- **Rejected values:** no mode word value is rejected by any code; unknown whether the chip ignores any field.

## Timing and ordering

- **Before touching a chip,** the retrace handler, `Gr2BlankScreen` and `Gr2SetGammaRamp` wait for status bit 0 to clear (bounded in `Gr2BlankScreen`, 10000 polls of 1 microsecond; unbounded in the retrace handler and gamma writer). The kernel's CLUT clear waits for bit 1 before each 256-entry block (10000 microseconds, then writes anyway).
- **Set the pointer first.** The address pair is written before the first data byte or word; the pointer is then advanced by the chip ([above](#the-address-pair-and-the-three-data-ports)).
- **Single-chip accesses in the diagnostic wait for vertical blanking.** Before every access to one chip's window (not the broadcast window) the diagnostic polls the VC1 internal register it names `GR2_CUR_YC` (read as the current line count; its variable is `lncount`) and proceeds only when the count is at or above 1059 or at or below 29 (its constants `1059` for the start of the front porch and `34` for the end of the back porch less 5). Established [source] for the loop; the reason (an access during active video disturbs the picture, or the mode table is only safe to read then) is not stated and is unknown. The shipped drivers write only the broadcast window, and only after the status poll, with the double-buffer mode writes done in the retrace handler.
- **Mode updates land at retrace** for double-buffered windows ([Double-buffer swap](#double-buffer-swap)); a program that writes a window's mode outside the handler takes effect when the chip applies the write (immediately as far as any source shows; inferred).
- **Clock:** 25 MHz per chip (Technical Report). Whether a mode word takes effect on the next pixel or the next line after the write is unknown for the XMAP5. The XMAP9 holds queued mode writes until blanking ([XMAP9 comparison](#the-xmap9-specification-compared)); that the XMAP5 does the same is inferred and fits the diagnostic's wait for blanking, but no XMAP5 source states it.

## Revision differences

- **XMAP5 and XMAP7.** The Indy XZ video board and the later board generation carry a part the schematic and the diagnostic's location table call XMAP7, with different board positions; the diagnostic treats the five chips the same way for the later boards and uses one set of `U` numbers per generation ([Board wiring](#board-wiring)). Behavioural differences between the two parts are unknown; would be settled by the XMAP7 data sheet.
- **Revision register.** The diagnostic's read of the `crc` port is labelled "crc register or revision": the port may return a chip revision when read (the XMAP9 has a read-only revision register counting from 0, which makes a revision port plausible; [XMAP9 comparison](#the-xmap9-specification-compared)). No program prints it, and no value is known; would be settled by reading `+0x6c10c` on a board. `gfxinfo` prints no XMAP revision.
- **Count per variant.** Five on every board the drivers handle (inferred for XS, XS24 and XZ, established for the Elan). The Indy XZ video board schematic draws five channels of the later part.
- Nothing in the kernel branches on the XMAP revision.

## Software expectations

- **IRIX kernel:** broadcast-window writes only; chip 0's status polled; chip 0's address pair saved and restored around the retrace handler; mode, CLUT and address as in [Every access](#every-access-to-the-status-address-data-and-mode-ports).
- **PROMs:** the same three-step init (4.0.5D only the first step) plus the text port's two console colours.
- **X server:** builds mode words from window records and asks the kernel to apply them; writes colour table entries itself, one 32-bit store each through the broadcast `clut` port, and cursor and overlay colours as ordinary entries ([Mode word](#mode-word); [the store](#every-access-to-the-status-address-data-and-mode-ports)).
- **Diagnostic program** (with the 4.0.5G PROM's [XMAP5 test](#initialisation-as-shipped), which reads chip 0 only, the only reader of the data ports) expects, per chip and also through the broadcast window: the address pair reads back what was written (low byte 0 to 255, high byte 0 to 31); the pointer advances by 4 after each `mode` access and by one after each three CLUT bytes (reading `mode` 64 times carries the low byte into the high byte); misc takes 6 bytes where byte index 3 keeps 4 bits and index 4 keeps 5 bits (the popup page and cursor value, read back masked) and the rest all 8 bits; each of the 32 mode words reads back what was written; each CLUT entry reads back three equal bytes written; `fifostatus`, `bytecount` and `crc` are read-only. [source] the test file and its header; established as the diagnostic's expectation, **inferred** as hardware behaviour. Whether a read of `mode` also advances the pointer is inferred from the loop that carries the high byte by reading it.
- **NetBSD:** loads colours 0 to 7 via the pointer; not evidence for the other behaviour.

## Pixel formats and arithmetic

The mode word fields and pixel modes are in [Mode word](#mode-word): pixel modes (4, 8, 12, 16, 24 bit), colour-index, direct RGB, colour-index multimode and blackout formats, overlay and underlay enables, popup and auxiliary pages. The colour table is 24 bits per entry (red, green, blue, 8 bits each) with 8192 entries; the Technical Report gives the 12-bit-in, 24-bit-out colour-index path and the precedence cursor over overlay over image. Plane layout and bank interleave: [RE3 plane packing](../re3/README.md#plane-packing-and-bank-interleave). No rounding or arithmetic is done by the chip beyond selection: a pixel is routed or looked up, never computed on, as far as any source shows (inferred).

## Algorithms

- **Precedence:** cursor over overlay and underlay over image planes, as stated by the Technical Report ([What it is](#what-it-is)). The finer rules (which overlay bit enables which plane, popup override, alternate video) are in [questions/xmap5.md](../../questions/xmap5.md).
- **CRC:** a `crc` port exists and is read-only per the diagnostic. Unknown: the polynomial, the data it covers (pixel stream, CLUT, or configuration) and when it is cleared; would be settled by the XMAP5 data sheet, or reading `crc` before and after a frame of known pixels on a board.
- No hash, filter or other algorithm is documented.

## Errata and driver workarounds

- **NetBSD's broadcast address alias** `+0x6c190` and `+0x6c194` is chip 4's window, not the broadcast window; the IRIX driver uses `+0x6c1b0` and `+0x6c1b4`. A driver relying on NetBSD's alias loads colours only into chip 4 unless every chip's pointer is already 0 ([Addressing](#addressing-five-windows-and-a-broadcast-window)).
- **The kernel's CLUT clear skips index 0 to 255** and the PROM clears none; so a colour read there after boot is whatever power-on left.
- **Diagnostic blanking wait** for single-chip accesses ([Timing](#timing-and-ordering)): the vendor works around something here; the reason is not stated.
- No other XMAP5 erratum or workaround is recorded in the kernel, the PROMs, the diagnostic source or the PROM library source. Unknown whether any exist; would be settled by the chip errata list (not held).

## Board wiring

- **Windows:** chip n at `+0x6c100 + 0x20 * n`, the broadcast window at `+0x6c1a0`, with the register select (three bits) in window offset bits 4:2 ([Addressing](#addressing-five-windows-and-a-broadcast-window)). On the VB-3 video board schematic the decode is by the display-bus device number (devices 8 to 12 are the five XMAP chips, 13 all five together) and the registers are the 3-bit command ([host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)); that board is another topology and has the later XMAP7. Writes to the chips go through two 9-bit FIFOs there [vendor-derived]; that this is what the status register describes is inferred.
- **Which pixel column goes to which chip:** inferred as `x mod 5`: the diagnostic's VRAM location code assigns column `x` to bank `x mod 5`, and the five chips follow the five banks ([RE3 plane packing](../re3/README.md#plane-packing-and-bank-interleave)).
- **Board positions** (diagnostic failure reports [source]): on the Indigo's video board, chips 0 to 4 are `U16`, `U15`, `U14`, `U1`, `U17`; on the later video board generation (called VB2 there) `U8`, `U31`, `U7`, `U30`, `U6` (the XMAP7 part), with another set for Indy.
- **Outputs:** the five chips feed the three Bt457 DACs, one per colour component, which multiplex the five pixel streams 5:1 ([Bt457](../bt457/README.md)); no interrupt pin is used by software.
- **Flat-panel stores** to each chip's status offset (`+0x1c`) happen on the later hosts only: see [Every access](#every-access-to-the-status-address-data-and-mode-ports).

## Adjacent window `+0x6c1c0` to `+0x6c1fc`

Not an XMAP5 register. On the Indy and Indigo2 kernels `+0x6c1c0` (data) and `+0x6c1c4` (control) are a byte-wide I2C controller for the flat-panel adapter ([ip22-startup.md](../../platforms/express/ip22-startup.md#the-i2c-window)). NetBSD labels two chips "Kaleidoscope" in the same range (its register header names them AB1 at `+0x6c1c0` and CC1 at `+0x6c1e0` and uses neither). Neither Indigo PROM (4.0.5D, 4.0.5G) has a store or load in `+0x6c1c0` to `+0x6c1fc` (a scan of the disassembly for the displacement forms found only string pointers), and the IP22 kernel's `gr2.a` has only the I2C code above in it ([scan](../../platforms/express/ip22-slot-comparison.md#kernel-gr2a-and-the-0x6c1c0-window)). What sits at these addresses on an Indigo board is unknown, and nothing in software needs it there. The Indigo diagnostic's own code was not held, so it is the one possible accessor not excluded; the Indigo's board set or the diagnostic would settle it. Moved from the RE3 question list.

## The XMAP9 specification compared

Source: XMAP9 Specification, revision 2.1, 29 October 1993 (two copies in the Library under `graphics/indy`, `erikarn-sgi_indy_xmap9.pdf` and `bukosek-sgi_indy_xmap9.pdf`, the same text). The XMAP9 is the Newport (Indy) successor on a different host bus, with a 24-bit mode word, a three-entry mode FIFO and its own register set, so none of its register facts apply here. It names the XMAP5 as its ancestor (section 3.1.3, page 14: "Many of the modes of XMAP5 have been eliminated", which is why its word is 24 bits and not 32; that agrees with the 32-bit `mode` word above) and says a rule holds "consistent with XMAP5/7" (section 3.3, page 16). What it adds, all [vendor-derived] and **inferred** at most for the XMAP5:

- **Mode writes wait for blanking.** XMAP9 mode writes go into a FIFO that is read only during blanking (section 3.1.3, page 14; section 5.5). That fits the diagnostic's wait for blanking before single-chip accesses and the retrace handler's mode writes. It does not give the XMAP5's FIFO depth or status bits, which differ (the diagnostic's 512 entries against three; an entries-available register against the status bits above).
- **Alternate video codes.** The XMAP9 video-mode field uses 0 off, 1 video overlay, 2 video underlay, 3 replace pixel (Table 3c, page 14), the same four codes as bits 19:18 of the XMAP5 word. Its pixel-size field also uses 4, 8, 12 and 24 bits, matching the XMAP5 pixel modes. The role of bits 19:18 is therefore the video-input mix, inferred. The one selection rule the specification ties to the XMAP5 is the last resort: in replace mode with no key match, video data is chosen regardless of the key (section 3.3, page 16). Its full priority order (cursor, pop-up, overlay, video, pixel, underlay) is the XMAP9's and is not claimed for the XMAP5.
- **Cursor colour table.** The XMAP9 cursor is two bits per pixel indexing a four-entry colour map, 0 transparent (section 3.3 and 3.4.4, pages 16 and 21). The X server's three cursor colours at colour-table entries `0x1c01` to `0x1c03` fit the same shape, which supports (does not establish) that entries 1 to 3 are the cursor colours.
- **Revision register.** Read-only, hardwired, counting from 0 (section 3.1.2.2, page 13).
- **Not transferable.** The XMAP9 configuration register is zero after reset, but that is its own register; no XMAP5 reset value follows.

## Open items

- **Pointer advance after a mode or misc access**: answered above: the diagnostic assumes a word access to `mode` advances the pointer by 4, and misc advances by one per byte; both are the diagnostic's expectation (inferred for hardware). The cursor colours' role (second half) stays open below.
- **FIFO depth and write stalls**: the depth is the diagnostic's 512 entries; what a write to a full FIFO does is unknown with the route in [Error behaviour](#error-behaviour); no software route exists.
- **`crc` port; the sixth misc byte**: the diagnostic sizes misc at six bytes and refuses writes past index 6, so a sixth byte exists (a seventh is unknown); no program names or uses them. Unknown; the diagnostic's misc test is the only code that names the size, nothing shipped that was read writes a sixth byte, and the XMAP5 data sheet is not held, which would settle it. The `crc` port is read-only; whether it holds a revision is unknown ([Revision differences](#revision-differences)).

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Addressing: five windows and a broadcast window](#addressing-five-windows-and-a-broadcast-window) |
| reset values | Unknown: what the mode table, colour table, address pointer and status register hold after power-on or reset; would be settled by reading the chips straight after power-on before the PROM touches the board (hardware only, not planned) ([section](#reset-values)) |
| bring-up sequence | [Initialisation as shipped](#initialisation-as-shipped) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [DMA](#dma) |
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

## Cold read

Last read at a2c4472d5dba on 2026-12-24: 5 gaps fixed, 6 hardware-only, 10 model approximations listed below.

- Power-on values of the mode table, CLUT, misc bytes, pointer and status: model zeroes them and reads status `0x06` at reset.
- Mode entries 1 to 31 and CLUT entries 0 to 255 before any write: model zeroes them.
- Write FIFO overflow: model never sets status bit 2 and accepts every write.
- Out-of-range pointers and port writes: model masks addrhi to five bits and ignores writes past the misc, mode and CLUT ranges.
- Broadcast-window reads: model returns chip 0's value.
- `crc`, `bytecount` and any revision read: model returns 0.
- Alternate video (bits 19:18), popup bits and mode bit 7: model stores them and acts on none.
- Mode and CLUT write timing: model applies a write at once, with no blanking queue. Partial: whether a mode write takes effect on the next pixel or the next line.
- Pointer advance after a mode or misc access: model advances by 4 for mode and 1 per byte for misc, as the diagnostic expects. Partial: whether a read of the mode port advances the pointer.
- Colour-index path: model uses the Technical Report's 12-bit-in, 24-bit-out lookup, cursor over overlay over image.
