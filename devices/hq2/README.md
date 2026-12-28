# HQ2: the host-visible window

What the Indigo PROM and the IRIX IP20 kernel driver touch in the HQ2's part of the graphics slot, as offsets from the board
base (`0x1f000000`). This is the window only; the HQ2's instruction set, token numbering and DMA engine are not covered (the operand count and
GE7 start of each FIFO slot, per IRIX release, are in [the slot table](../../platforms/express/hq2-slot-table.md)). The board as a whole is described in [the survey](../../platforms/express/README.md); the register map is [registers.toml](registers.toml) (generated reference
[registers.md](registers.md)) and the host-side contract (flow control, completion flags, context switch, pixel DMA, probe answers) is
[platforms/express/host-contract.md](../../platforms/express/host-contract.md). The shipped IRIX diagnostic program names every HQ2 register and
status field; its names are used below next to NetBSD's. Provenance: `[binary]` shipped binary, `[public]` NetBSD or published document.

Also searched as: HQ2, HQ2.1, HQ-2, Express command engine, GR2 command processor, command and FIFO controller, graphics FIFO, `hq`, `hq2.bin`, `gr2_hq`, `struct hq2` in `sys/gr2hw.h`, `Gr2HQ2RegInit`, `gr2_inithq`, `gr2_wrHQ2reg`, `gr2_rdHQ2reg`, FIFO full, finish flag, `fin1`, `fin2`, `finish3`, `gedma`, `numge`, `refresh`, `attrjmp`, `unstall`, `mystery`, `0xdeadbeef`, status word `+0x6a040`.

Sources: IP20 kernel objects `gr2_init.o` and `gr2.o` (member offsets, disassembly with relocations; SHA-256 in
[references/binaries.md](../../references/binaries.md)); NetBSD `grtwo.c` and `grtworeg.h` (software expectation); the Elan
Graphics Technical Report for the chip's existence and the FIFO. Names in the "Name" column are NetBSD's where it has one and
are not the vendor's. Labels as in [AGENTS.md](../../AGENTS.md).

All accesses are from the IP20 driver as 32-bit loads and stores unless a width is given. No source states a reset value for any register
here, so none is given except the constant probe word. Per-register qtest discriminators are in `registers.toml`.

## Regions

| Offset | Size | Region | Grade and source |
|---|---|---|---|
| `+0x00000` | `0x20000` | Shared data RAM (CPU and GE7 communication). The microcode loader writes 512 constant words at its start; its last word `+0x1fffc` is a flag the driver writes 0 or 1 to. | established for the accesses (`Gr2DownloadGE7`, `Gr2TpSetup`, `Gr2Download`); the role as "shared with the GE7" is NetBSD's and the loader's error text. |
| `+0x40000` | `0x20000` | Graphics FIFO. Address bits 10:2 select the microcode entry (the slot), bits 15:12 and bit 16 an attribute shape, and the stored value is the first operand; further operands go to the data port, slot 479 (`+0x4077c`) or slot 0. A write to `+0x40644` (init), `+0x40648` (colour), `+0x4064c`, `+0x40650`, `+0x40654`, `+0x40658`, `+0x4065c`, `+0x40660`, `+0x40664` selects a command, and `+0x4077c` takes data words. | NetBSD offsets; kernel touches `+0x40644`, `+0x40648`, `+0x40654`, `+0x4077c` (`gr2_tpucode.o` `Gr2TpSetup`). Role of each token: inferred. The bit split is inferred ([modifier bits](../../platforms/express/host-contract.md#modifier-bits)). No source held shows software reading the window other than the pixel read-back through the data port, so what a read returns is unknown. |
| `+0x60000` | `0x8000` | HQ2 microcode store, 32-bit words, address = `(offset - 0x60000) / 4`. The loader writes then reads back each word it loaded. | established (`Gr2DownloadHQ2` `0xeac`). Size from NetBSD's map (8,192 words). The records of the 6.5 `hq2.bin` (5,642 of them) reach address `0x1716` and those of the kernel's console image reach 629 ([console image table](../../platforms/express/console-microcode-ip22.md)), so both fit; whether the part decodes the whole span is unknown. |
| `+0x68000` | `0x2000` | Eight GE7 slots of `0x400` bytes each. See below. | established for the probe and load accesses (`_Gr2ProbeGEs`, `Gr2DownloadGE7`). |
| `+0x6a000` | `0x2000` | HQ2 registers (`+0x6a000` to `+0x6a080`) and the finish-flag-3 port at `+0x6b000`. See below. | established for each offset in the next two tables; NetBSD's `+0x6a100` is unknown. |
| `+0x6c000` | | Board revision (read) and clock (write); DACs, VC1, XMAP5 and RE3 windows. Outside this page. | See the survey. |

## HQ2 registers (`+0x6a000`)

| Offset | Name | Access seen in IRIX | Grade |
|---|---|---|---|
| `+0x6a000` to `+0x6a03c` | attribute jump table (NetBSD: `ATTRJUMP`) | the microcode loader writes 16 words from image offset `0xfc`, reads them back | established as a 16-word table (`Gr2DownloadHQ2`). Meaning inferred from NetBSD's name. |
| `+0x6a040` | status (ide: "HQ2 version register"; NetBSD: `VERSION`) | read in `Gr2FIFOHandler` (`gr2.o` `0x2a0`), `Gr2FIFOPollLowater` (`0x158`), `Gr2FIFOTimeoutCallback` (`0x1f8`), `_Gr2UcodeReady`, the DMA triggers and `Gr2SetMonitor`. Decoded in full by the diagnostic program (`gr2_rdHQ2reg`): bit 0 finish flag 3, bit 1 finish flag 2, bit 2 finish flag 1, bits 4:3 DMA sync source, bit 5 FIFO overflow, bits 12:6 FIFO count, bit 13 FIFO low water, bits 15:14 zero, bits 19:16 `ge_ctr`, bits 22:20 `ge_ptr`, bits 31:23 HQ2 version. | established [binary] for the field names and boundaries of every field except the version, whose width is inferred (below); the roles of `ge_ctr`, `ge_ptr` and low water are unknown (the HQ2 ops are only partly decoded, [questions/hq2.md](../../questions/hq2.md)). The diagnostic prints bits 31:23 as the HQ2 version, so the field is nine bits wide; both PROMs store a byte of `word >> 23`, that is bits 30:23, and NetBSD's mask `0xff000000` with shift 23 selects bits 31:24, a different field that nothing else supports. That bits 4:3 read back the value last stored to `DMASYNC` is inferred from the shared field name and value range; no program compares the two. For the value every Indigo shows (0) all three agree. Whether bit 31 belongs to the version is **unknown** (a board that reports a version of 256 or more, or the HQ2 data sheet, would settle it). |
| `+0x6a044` | `NUMGE` | write: GE count (from `_Gr2ProbeGEs`), or count with bit 4 set when it is 8 (`_Gr2HQ2RegInit` `0xb70`). The diagnostic program reads it back and compares ("HQ2: Wrong NUMGE") | established |
| `+0x6a048` | `FIN1` (ide: Finish Flag 1) | write 0 by the diagnostic program, the 4.0.5G PROM and the R3000 Indigo PROM before a pixel DMA, which then poll status bit 2 | established [binary] for the stores; that the store clears status bit 2 is inferred (every writer clears and then polls; none reads the bit dropping) |
| `+0x6a04c` | `FIN2` (ide: Finish Flag 2) | write 0 before every context switch, microcode start and DMA command; clears status bit 1 | established [binary] |
| `+0x6a050` | `DMASYNC` (ide: DMA sync source) | write 2 before every DMA; write 0 in early init; values 0 vertical interrupt, 1 video sync, 2 clear, 3 set | established for the stores and the value names; effect inferred |
| `+0x6a054` | `FIFO_FULL_TIMEOUT` | write `100` | established value; NetBSD's name |
| `+0x6a058` | `FIFO_EMPTY_TIMEOUT` | write `255` | established value; NetBSD's name |
| `+0x6a05c` | `FIFO_FULL` | write `40` at init; `Gr2FIFOPollLowater` (`0x158`) writes 40 back when it finds the count below 35; the handler (`0x2a0`) writes the count plus one, clamped to 40..63 | established value; the field is a fill threshold, inferred from the compares against the status field |
| `+0x6a060` | `FIFO_EMPTY` | write `1` | established value; NetBSD's name |
| `+0x6a064` | `GE7_LOAD_UCODE` | write: fifth word of each GE7 microcode record; read back masked with `0x03dfffff` | established (`Gr2DownloadGE7`) |
| `+0x6a068` | `GEDMA` | the GIO address of every MC graphics DMA to or from the board; the kernel writes 0 twice after a DMA timeout | established [binary]; see [host-contract](../../platforms/express/host-contract.md) section 3 |
| `+0x6a06c` | `HQ_GEPC` | read by `gr2_error` (low 16 bits logged as "GE PC") and by `_Gr2ProbeChipRev`, which keeps bits 23:16 in the probe-record byte the PROMs fill from status bits 31:23. The diagnostic program reads and prints it with "can't read - hw bug" | established that it is read and how; whether bits 23:16 are a revision is **inferred either way** (see the review below) |
| `+0x6a070` | `GEPC` | write: GE microstore address (counts up to 0xffff when clearing the store; set to each record's address when loading); written 0 by `Gr2TpSetup` | established |
| `+0x6a074` | `INTR` (ide: "Intr bit (cleared by host)") | not touched by the IP20 driver or PROMs; the diagnostic program can write it | inferred role as a host-cleared interrupt bit; which interrupt it raises unknown |
| `+0x6a078` | `UNSTALL` | `Gr2TpSetup` writes 0 after the microcode loads | established that a 0 is written; the name's meaning is NetBSD's |
| `+0x6a07c` | probe word (`MYSTERY`) | read in `Gr2Probe` after `badaddr`; must equal `0xdeadbeef` | established (also the PROM probe, via the chips gio page) |
| `+0x6a080` | `REFRESH` | write `16` | established value; NetBSD's name. Inferred role: the refresh interval of the GE7 microcode DRAM that HQ2 drives (GR4 board schematic sheets 7, 9, 10, [vendor-derived]; [host contract section 11](../../platforms/express/host-contract.md#11-across-a-little-endian-restart)); the effect of the value is not measured |
| `+0x6a100` | `FIN3` (NetBSD) | not touched by any shipped program, and not used by NetBSD's driver either; the third finish flag's write port in every shipped program is `+0x6b000` below, so this is a different address, not a second name for it. Whether it aliases the port or is an error in NetBSD's header is unknown | unknown; a write to it followed by a read of status bit 0 on a board would settle it |
| `+0x6b000` | Finish Flag 3 write port (ide) | write 0 to clear status bit 0 before a command; `Gr2PcxSwap` restores the saved bit of the incoming context here; the X server clears it before image reads and writes | established [binary] |

The roles of NetBSD's `FIN1`, `FIN2`, `DMASYNC` and `GEDMA` offsets, listed as untouched in the first pass, are settled by the kernel DMA and context
routines and by the diagnostic program's HQ2 register menu (which prints "Finish Flag 1/2/3", "DMA sync source", "GE DMA", "Intr bit").

## GE7 slots (`+0x68000`)

- Slot `n` (0 to 7) is at `+0x68000 + 0x400 * n` (established from the stride and from `_Gr2ProbeGEs`).
- Probe (`gr2_init.o` `0x50`): slot 0 is taken as present. For each of slots 1 to 7 in turn, the five words `0x1f1f1f1f`,
  `0x2e2e2e2e`, `0x3d3d3d3d`, `0x4c4c4c4c`, `0x5b5b5b5b` are written at slot offsets `+0x0`, `+0x7c`, `+0xfc`, `+0x17c`, `+0x1fc` and
  read back. A failing slot does not end the loop: all of slots 1 to 7 are tried, and the count byte is rewritten to the
  slot's index plus one whenever a slot returns all five. The result is the highest responding slot plus one, which is
  1 plus the run of responding slots only when the responding slots are contiguous. Established (whole routine read). A qtest can discriminate: a GE slot returns what was written
  at those five offsets and an absent slot does not; whether an absent slot answers with a bus error or with other data is
  **unknown** (the PROM and kernel use plain loads here, with no fault catcher).
- Microcode load window `+0x683e0`, `+0x683e4`, `+0x683e8`, `+0x683ec` (slot 0, offsets `0x3e0`..`0x3ec`) together with
  `+0x6a064` and the address in `+0x6a070` (established). The load goes to every populated GE at once, inferred from there being
  one window rather than one per slot.
- `+0x683f4`: the kernel writes 0, reads the word back, and keeps bits 7:5 of the low byte (`_Gr2ProbeChipRev` `0x108`). Established
  that this happens; treated as the GE7 revision by inference. NetBSD instead reads a revision at `+0x680fc`; the two differ.

## Every host access to the HQ2 registers, GE7 slots and shared RAM

One row per offset, read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2_init.o`, `gr2.o`, `gr2_dma.o`; `.text` offsets, whole routines). The tables above give each register's
name and meaning; these rows say which routine reaches it, with what value and when. The IP22 and 6.5.22 archives were not re-read per row.

| Offset | Access | What is written or read, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6a004` | word write | Word 1 of the 16-word attribute table. `Gr2DownloadHQ2` copies image bytes `0x100` to `+0x6a004` (`0xef8`) after it has checked that the image starts with the half-word `0x965e` (`0xeb4`) and before it writes any microstore word; the same store writes words 4, 7, 10 and 13 on later steps of the copy loop. | `gr2_init.o` | established |
| `+0x6a008` | word write | Word 2 of the same table, from image bytes `0x104`: the third store of each three-word step of `Gr2DownloadHQ2`'s copy loop (`0xf14`), which also writes words 5, 8, 11 and 14 from image bytes `0x110`, `0x11c`, `0x128` and `0x134`. | `gr2_init.o` | established |
| `+0x6a044` | word write | The geometry-engine count. `_Gr2HQ2RegInit` stores the probe record's count byte (`0xb8c`), or the count with bit 4 set when it is 8 (`0xbbc`), once at start-up. | `gr2_init.o` | established |
| `+0x6a050` | word write | The DMA sync source. 0 in `gr2_earlyinit` (`0x6ec`); 2 before every board-to-memory or memory-to-board transfer in `_Gr2CXSaveRestore` (`0xc1c`), `_Gr2DMAtrigger` (`gr2_dma.o` `0x9d0`) and `_Gr2MCDMAtrigger` (`0xae4`, `0xc54`),. | `gr2.o`, `gr2_dma.o` | established |
| `+0x6a054` | word write | The FIFO-full timeout. `_Gr2HQ2RegInit` stores 100 (`0xba0`); no other routine writes it. | `gr2_init.o` | established |
| `+0x6a058` | word write | The FIFO-empty timeout. `_Gr2HQ2RegInit` stores 255 (`0xba4`); no other routine writes it. | `gr2_init.o` | established |
| `+0x6a05c` | word write | The FIFO fill threshold. `_Gr2HQ2RegInit` stores 40 (`0xba8`); `Gr2FIFOPollLowater` stores 40 again when it finds the count below 35 (`0x1e0`); `Gr2FIFOHandler` stores 40 on one path (`0x50c`) and the count plus one, clamped to 40 to 63, on the others. | `gr2_init.o`, `gr2.o` | established for the values, inferred for the threshold role |
| `+0x6a060` | word write | The FIFO-empty setting. `_Gr2HQ2RegInit` stores 1 (`0xbb0`); no other routine writes it. | `gr2_init.o` | established |
| `+0x6a068` | word write | The GIO address of a graphics DMA. `_Gr2MCDMAtrigger` stores the transfer address here for each memory-controller DMA and, after a wait that exceeds its retry limit, zero twice (`gr2_dma.o` `0xc18`, `0xc20`). | `gr2_dma.o` | established for the zero stores, inferred for the address store |
| `+0x6a06c` | word read | The GE program counter. `_Gr2ProbeChipRev` loads it (`0x124`) and keeps bits 23:16 as probe record byte 48 (`0x128`, `0x12c`); `gr2_error` logs its low 16 bits as the engine's counter, as the register table above says. That bits 23:16 are a revision is inferred from the use of the record byte, and nothing in the IP20 kernel contradicts it. | `gr2_init.o`, `gr2.o` | established for the reads, inferred for the revision meaning |
| `+0x6a070` | word write | The GE7 microstore address. `Gr2DownloadGE7` counts it 0 to `0xffff` to clear the store (`0xcc0`), then stores each record's address before its words (`0xd18`, and `0xe4c` in the verify pass); `Gr2Start` stores 0 (`0x18ac`) so the engines start at address 0, and `Gr2TpSetup` stores 0 the same way (`gr2_tpucode.o` `0x114`). | `gr2_init.o`, `gr2.o` | established |
| `+0x6a078` | word write | Releases the GE7 engines. `Gr2Start` stores 0 (`0x18b0`) right after the microstore address and before the finish-flag-2 clear (`0x18b4`) and the first command; `Gr2TpSetup` stores 0 the same way (`gr2_tpucode.o` `0x118`). | `gr2.o` | established for the store, inferred for the release role |
| `+0x6a07c` | word read | The probe word. `Gr2Probe` checks the window with `badaddr` and then loads this word and compares it with `0xdeadbeef` (`0x1c0`); a different value ends the probe with no board. | `gr2_init.o` | established |
| `+0x6a080` | word write | The refresh interval. `_Gr2HQ2RegInit` stores 16 (`0xb98`); no other routine writes it. | `gr2_init.o` | established |
| `+0x6b000` | word write | Finish flag 3. `Gr2SetMonitor` stores 0 (`0x29e8`); `Gr2PcxSwap` (`0x15b0`) and `Gr2DestroyDDRN` (`0x22a0`) store back the flag value they saved from the outgoing context, 0 or 1. | `gr2.o` | established |
| `+0x683e0` | word write and read | First word of the GE7 microcode record. `Gr2DownloadGE7` clears it for the whole store (`0xccc`), stores image half-words 20 and 22 for each record (`0xd2c`) and reads it back to compare (`0xdac`). | `gr2_init.o` | established |
| `+0x683e4` | word write and read | Second word of the record: `Gr2DownloadGE7` stores half-words 16 and 18 here (`0xd40`), clears it for the whole store at `0xcd0` and compares it in the verify pass (`0xdcc`). | `gr2_init.o` | established |
| `+0x683e8` | word write and read | Third word of the record: `Gr2DownloadGE7` stores half-words 12 and 14 here (`0xd54`), clears it for the whole store at `0xcd4` and compares it in the verify pass (`0xdec`). | `gr2_init.o` | established |
| `+0x683ec` | word write and read | Fourth word of the record: `Gr2DownloadGE7` stores half-words 8 and 10 here (`0xd68`), clears it for the whole store at `0xcd8` and compares only its low 7 bits in the verify pass (`0xe04`). | `gr2_init.o` | established |
| `+0x68400` | word write and read | The first probe word of GE slot 1 (the kernel probes slots 1 to 7 at a `0x400` stride; the 4.0.5D PROM probes slot 1 only). `_Gr2ProbeGEs` stores `0x1f1f1f1f` (`0xa8`) and reads it back (`0xbc`); a mismatch moves on to the next slot. | `gr2_init.o` | established |
| `+0x6847c` | word write and read | The second probe word of slot 1: `_Gr2ProbeGEs` stores `0x2e2e2e2e` here (`0xac`) and reads it back (`0xc8`); a mismatch moves on to the next slot. | `gr2_init.o` | established |
| `+0x684fc` | word write and read | The third probe word of slot 1: `_Gr2ProbeGEs` stores `0x3d3d3d3d` here (`0xb0`) and reads it back (`0xd4`); a mismatch moves on to the next slot. | `gr2_init.o` | established |
| `+0x6857c` | word write and read | The fourth probe word of slot 1: `_Gr2ProbeGEs` stores `0x4c4c4c4c` here (`0xb4`) and reads it back (`0xe0`); a mismatch moves on to the next slot. | `gr2_init.o` | established |
| `+0x685fc` | word write and read | The fifth probe word of slot 1: `_Gr2ProbeGEs` stores `0x5b5b5b5b` here (`0xb8`) and reads it back (`0xec`); when all five match it writes the slot's index plus one to the probe record (`0xfc`). | `gr2_init.o` | established |
| `+0x4` | word write | Word 1 of the shared RAM image. `Gr2DownloadGE7` copies the first 512 words of the GE7 image (from image byte `0xfc`) to `+0x0` upward, three words per loop step (`0xc00`, `0xc18`, `0xc34`), then reads them back and counts differences (`0xc7c`). | `gr2_init.o` | established |
| `+0x8` | word write | Word 2 of the same copy: `Gr2DownloadGE7` makes this the third store of each loop step (`0xc34`) and verifies it in the read-back pass. | `gr2_init.o` | established |
| `+0xc08` | word read | The count, in words, of the initial image the microcode wants saved for a context. `Gr2PcxSwap` multiplies it by 4 to size the allocation (`0x1304`, `0x15ec`). | `gr2.o` | established for the reads, inferred for the count meaning |
| `+0xc10` | word read | The word count of state buffer 0; `Gr2PcxSwap` reallocates the node's buffer when it grows (`0xf58`). | `gr2.o` | established for the read, inferred for the count meaning |
| `+0x1fffc` | word write | The microcode-ready word. `Gr2Download` stores 0 when the image is rejected or loading fails (`0x1b18`, `0x1b5c`, `0x1bdc`); `Gr2TpSetup` stores 1 once the console image pair is loaded (`gr2_tpucode.o` `0x19c`) and 0 if loading fails (`0x1b4`, `0x1d4`); `Gr2Start` stores 2 after the engines are started (`0x1970`). | `gr2.o` | established for the stores, inferred for the ready role |

## Microcode image format

`hq2.bin` and the console image embedded in the 4.0.5D PROM share the GE7 image's header and record layout ([the GE7 page](../ge7/README.md#microcode-image-format)), with a four-byte data field in place of twenty (the half-word at `0xf8` reads 4, so each record is 10 bytes). Established [binary] from `Gr2DownloadHQ2` and the header of `hq2.bin`: the magic is `0x965e` (the loader returns 0 when the first half-word differs); the u32 at `0x0c` is the offset of the record table (`0x8cc`); a record is a u16 microstore address, a u16 that the loader ignores (1 in every record), a 32-bit word as two half-words (high first) and a checksum half-word the loader ignores; a table ends at an address of `0xffff`. The loader writes each record's word to `+0x60000 + 4 * address`, reads every word back and counts mismatches. Before the records it copies the 16 words at image offset `0xfc` to the attribute jump table at `+0x6a000`. The record checksum is the same sum as the GE7 image's, [Image record checksum](../ge7/README.md#algorithms).

## What would settle the unknowns

HQ2 reset values: none stated by the PROM, the kernel or the diagnostic program (which only writes and reads back). The sequencer ISA, the
meaning of `ge_ctr`, `ge_ptr` and the low-water bit, the two timeout units, and what raises `INTR` need the microcode decoded. Open items:
[questions/hq2.md](../../questions/hq2.md).

## Reset values

Unknown: no shipped program reads an HQ2 register before writing it, so no source states a power-on or reset value for any register, the three finish flags, or the status word; would be settled by reading the register window straight after power-on, before the PROM touches the board (hardware only, not planned). The only constant is the read-only probe word `0xdeadbeef` at `+0x6a07c`. What software does instead is write every register it needs before use. The values it writes, by program:

| Register | IRIX kernel `_Gr2HQ2RegInit` [binary] | PROM library `Gr2HQ2RegInit` [source] | Diagnostic `gr2_inithq` [source] |
|---|---|---|---|
| `NUMGE` (`+0x6a044`) | probed GE count; bit 4 also set when it is 8 | same | same |
| `REFRESH` (`+0x6a080`) | `0x10` | `0x10` | `0xf0` |
| `FIFO_FULL_TIMEOUT` (`+0x6a054`) | 100 | 100 | 10 |
| `FIFO_EMPTY_TIMEOUT` (`+0x6a058`) | 255 | 10 (source comment: value "to be finalized") | 40 |
| `FIFO_FULL` (`+0x6a05c`) | 40 | 40 | 48 |
| `FIFO_EMPTY` (`+0x6a060`) | 1 | 1 ("not used", per the source comment) | 16 |

The kernel's and PROM library's `FIFO_EMPTY_TIMEOUT` differ (255 against 10); both are established as stores, and the hardware effect of the field is unknown (nothing reads it back). After a graphics reset the kernel writes no finish flag and no `INTR`, so it assumes both are cleared by the reset: inferred, see [host contract section 6](../../platforms/express/host-contract.md#6-what-the-graphics-reset-clears). A model may start every register at 0, accept the writes above, and return `0xdeadbeef` from the probe word.

**Status word after reset: unknown.** The FIFO count (bits 12:6) and overflow (bit 5) are only meaningful after software has written the thresholds; an empty FIFO reading count 0 with overflow clear is inferred (a reset is the only recovery the kernel uses after overflow, [Error behaviour](#error-behaviour)). **Bit 13 (FIFO low water) has no source for a reset value or for its condition**: IRIX never reads it and the diagnostic only prints it, so whether it reads 1 or 0 on an empty FIFO is unknown (a low-water flag set when the FIFO is below its mark would read 1, which is inferred from the name only). It would be settled by the HQ2 data sheet or by reading the status word on a board straight after reset.

## Interrupts

- **FIFO line.** The board drives GIO interrupt 0 (INT2 local-0 bit 0), a level that follows the FIFO fill count against `FIFO_FULL`. Established [binary] for the registration and for the polling; the rule "asserted while count is at or above `FIFO_FULL`" is **inferred**, and whether the hardware compare is greater-than or greater-or-equal is **unknown**: both `count + 1` raises in the kernel handler and the diagnostic text suit either. Would be settled by writing `FIFO_FULL` = N, queueing N words with nothing consuming them and reading the line (a board only; nothing shipped does it, and a qtest pins only the model's choice). The model uses greater-or-equal. The kernel installs the line's handler (`setgiovector`) after `Gr2Init` has stored `FIFO_FULL` ([host contract section 10](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order)), and the PROMs poll the line before each console token, which follows their register init (inferred), so no shipped software is known to observe the line while `FIFO_FULL` still holds its power-on value. What a board does then (a threshold of 0 would assert a literal `>=` at count 0) is **unknown**; a board read of INT2 local 0 straight after power-on would settle it. Detail: [host contract section 1](../../platforms/express/host-contract.md#what-raises-the-fifo-interrupt-and-how-it-clears).
- **The kernel handler** (`Gr2FIFOHandler`) masks INT2 local-0 bit 0 on entry, checks overflow (status bit 5), and either returns or raises `FIFO_FULL` to the count plus one (clamped 40 to 63). It never writes a clear register: the line drops when the count falls below the threshold or the threshold is raised.
- **`INTR` (`+0x6a074`)** is a host-cleared interrupt bit named by the diagnostic ("Intr bit (cleared by host)"). No driver touches it, and which line it drives is unknown. The HQ2 op that sets it is not identified: the ops beyond the console set are only partly decoded, and the `0x80` control words that select status bits have unknown bit meanings ([HQ2 words beyond the console set](../../platforms/express/microcode.md#hq2-words-beyond-the-console-set)), so no op can be tied to INTR from the code. Would be settled by the diagnostic's write menu run on a board, or the HQ2 data sheet. Whether either FIFO timeout raises the line is likewise unknown.
- **Timeouts.** `FIFO_FULL_TIMEOUT` and `FIFO_EMPTY_TIMEOUT` are never read back. Whether a timeout raises the line is unknown. The kernel's "FIFO TIMEOUT" messages come from a software timer (`Gr2FIFOTimeoutCallback`), not from a status bit.
- **Other lines.** Vertical retrace is GIO line 2 and belongs to the VC1 ([retrace interrupt](../vc1-express/README.md#retrace-interrupt)); the MC graphics DMA done interrupt is the MC's. No other board interrupt is used by shipped software ([host contract section 5](../../platforms/express/host-contract.md#5-board-outputs-to-int2)).

## DMA

The HQ2 never starts a transfer. The host programs the MC graphics DMA engine with the GIO address of `GEDMA` (`+0x6a068`, physical `0x1f06a068`), and the HQ2 answers as a GIO slave, accepting or returning 32-bit pixel or context words in the order the queued board command selects. Established [binary][source] for all shipped software; whether the silicon could master the bus is unknown. The descriptor is the MC's: mode `0x54` (host to board) or `0x56` (board to host: long burst, incrementing address, wait for graphics sync), size, stride, zoom 1, then the GIO address, which starts the run. No shipped IP20 path sets any other mode bit: the driver's own stores are `0x54` and `0x56`, and the kernel's generic virtual-DMA helper that the driver also calls composes the same increment, long-burst and sync bits plus the direction bit [source], so no endian bit is ever set (established for the IP20 driver and that helper; other drivers and the PROMs' pixel DMA were not read for this). Handshake: store 2 to `DMASYNC`, store 0 to a finish flag, queue the board command, start the MC, poll the flag (finish flag 2 for the kernel, flag 1 for the PROM and diagnostic). The register-level layout, page-table entry, fault causes and board command operand layouts are in [host contract section 3](../../platforms/express/host-contract.md#3-pixel-dma-gr2_dmao). What the board does when the port is read before its words exist is the open item in [questions/README.md](../../questions/README.md#a-pixel-port-read-before-its-words-exist-2026-12-09).

## Byte order

Every HQ2 register, the FIFO, the microstore and the GE7 slots are 32-bit word ports and the shipped code only uses word accesses to them, so a value has the same bit pattern for a big-endian or a little-endian CPU (inferred from the GIO bus carrying values on word cycles; [host contract section 12](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus)). The only big-endian structures are the microcode images, read as half-words and composed `(first << 16) | second` ([GE7 image format](../ge7/README.md#microcode-image-format)); a little-endian loader must read each half-word big-endian. Packed pixel words reach the board with byte 0 as the most significant byte: inferred. Unknown whether the MC's DMA descriptor has an endian bit (the MC specification's history mentions one; no shipped header names it), and how the HQ2 handles narrow accesses (none shipped); both are in the host contract section above with the routes that would settle them.

## Error behaviour

- **FIFO depth: 63 words** (software expectation). The developer header `sys/gr2hw.h` that the IRIX 5.3 and 6.2 discs install defines the maximum FIFO depth as 63, commented as the hardware limit, with 40 as the high-water depth and 35 as the low-water depth (hashes in [binaries](../../references/binaries.md#irix-62-install-disc-round-10); the same values in both releases). The kernel agrees: it programs `FIFO_FULL` at 40, treats room as a count below 35 and clamps a raised threshold to 63. The seven-bit count field could hold more, so 63 is the header's limit, not the field's; no measurement shows the depth.
- **FIFO overflow** (status bit 5): a word arrived with 63 queued, inferred from that depth and the flag's name. The kernel treats the flag as fatal data loss: it prints "FIFO overflowed, data is destroyed - Reset graphics" and `gr2_error` logs the GE program counter, flags the board, kills graphics clients and resets the graphics. Established [binary] for the kernel's reaction. Nothing clears the bit but a reset (inferred).
- **Write to a full FIFO:** stall or drop, or stall for `FIFO_FULL_TIMEOUT` then drop: unknown; would be settled by the HQ2's internal logic or a board test. The GR4 schematic wires a `GRXDLY` back-pressure pin and a separate FIFO-full pin ([host contract](../../platforms/express/host-contract.md#the-fifo-rules-a-driver-has-to-obey)). Drivers never rely on either outcome: they wait for INT2 local-0 bit 0 to clear and send at most 25 words.
- **A store to a slot with no HQ2 word** (for example slot 490, which the X server sends at the end of every list): must be accepted and consumed with no effect; shipped software does it constantly. Not decided by any code. Inferred route: like slot 99 it would be resolved through the attribute jump table (address bits 15:12 are 0, entry 0, a short routine of attribute loads at microstore `0x304`; [host contract](../../platforms/express/host-contract.md#the-fifo-rules-a-driver-has-to-obey)); the op set is only partly decoded, so what that routine does with the word is unknown. Decoding the routine at `0x304` in `hq2.bin` once the control-write ops are decoded would settle it.
- **Probe failure:** a board that is not present times out on the MC bus; the kernel's `badaddr` turns that into "no board". An absent GE slot must not fault ([GE7 probe](../ge7/README.md#probe)). Unmapped offsets inside the 4 MiB window: unknown, see [host contract section 4](../../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant).
- **Wait failures** are software budgets, not status: finish flag 2 wait 100000 us in the DMA triggers, 1000000 us for the start-up wait (message "RE version read back failed"), 300000 us in `Gr2SetMonitor`; a stalled DMA is aborted by two zero stores to `GEDMA` (the abort meaning is inferred). Microcode image load errors are the loader's read-back compare, not a hardware status.

## Timing and ordering

- **Order that software relies on:** store 0 to the finish-flag port, queue the command, poll the status bit. The flag stays set until the host clears it, and the command that raises it runs after every earlier command (established as software expectation; [finish flags](../../platforms/express/host-contract.md#finish-flags-and-the-finish--sync-mechanism)).
- **Microcode load:** attribute jump table, then microstore words (each written then read back); for the GE7: shared-RAM constants, a zero fill of the whole GE7 microstore, then per record the address register, the four window words and last `+0x6a064`; finally `GEPC` = 0 then `UNSTALL` = 0 to run ([bring-up](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order)).
- **Before any DMA:** `DMASYNC` = 2 and the finish flag cleared, then the command, then the MC start.
- **Delays the drivers insert:** 10 us low pulse on the graphics reset; a 9 us delay after the console `INIT` token; 1 us poll steps for flags. The PROM gives the pixel-DMA flag 20 polls of 1 ms. No source gives a minimum time between two register writes.
- **Drain rate:** unknown. Nothing shipped or published gives HQ2 cycles per FIFO word; the Elan technical report gives clock rates only (HQ2 up to 33 MHz, each GE7 32 MFLOPS, RE3 50 MHz). The GE7 routine behind a token runs for hundreds to thousands of microwords for the GL tokens, and for the console tokens the straight-line lengths are INIT 41, COLOR 7, PNT2I 11, RECTI2D 20, LINE2I 18, CMOV2I 8 and DRAWCHAR 86 microwords (word counts of the PROM image, [console tokens](../../platforms/express/microcode.md#the-console-tokens); **inferred** as a floor, since branches add words). So the engines pace the drain. How long one microword or one HQ2 word takes is **unknown**: the Elan report gives clock rates only, and neither the HQ2 front end's own pacing nor the microword time is stated anywhere held. A model's drain rate is an approximation. Would be settled by the HQ2 and GE7 data sheets or a timed run on a board.
- **GIO write stall:** a GIO32 slave that holds a write for more than 25 microseconds ends in an arbiter bus error ([GIO specification](../../platforms/express/host-contract.md#the-fifo-rules-a-driver-has-to-obey)): the HQ2 may stall a write for at most that long.

## Revision differences

- **HQ2 and HQ2.1.** `gfxinfo` prints "HQ2 rev A" when the probe record's byte `0x30` is 0 and "HQ2.1 rev A" when it is 1; every Indigo prints rev A, and later Indy and Indigo2 boards print HQ2.1. The kernel fills the byte from `HQ_GEPC` bits 23:16, the PROMs from status bits 31:23. Which register is the revision is unknown; the model returns 0 from both ([host contract](../../platforms/express/host-contract.md#the-hq2-revision-prom-or-kernel)). The driver code treats the two alike, and any silicon difference (FIFO depth, finish flags, token set) is unknown ([ip22-startup.md](../../platforms/express/ip22-startup.md#hq21-and-gio64)). Would be settled by a board that reads non-zero in one field, or the HQ2 data sheet.
- **`NUMGE` bit 4.** Set together with the count when it is 8; the IRIX source comment ties it to a fast shared-RAM buffer on the eight-engine board. That an eight-engine Indigo board shipped is unknown; the later boards are not the Indigo's topology.
- **Board revision** (port 0 of the board page) selects the class word sent with `INIT` (0 for revisions 1 to 3, every Indigo): [host contract section 10](../../platforms/express/host-contract.md#c-console-images-gr2tpsetup-gr2_tporto-and-gr2_tpucodeo). Microcode differs per IRIX release; hashes are in [host contract section 8](../../platforms/express/host-contract.md#8-microcode-image-checksums), and the comparison of the 5.3 and 6.2 `hq2.bin` with the 6.5 image is still open ([questions/hq2.md](../../questions/hq2.md)).

## Software expectations

- **IRIX kernel (IP20 `gr2` driver):** probe word, register init, microcode loaders, FIFO flow control, finish-flag waits, MC DMA and context save and restore. Every access is in the tables above and [host contract](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order).
- **PROMs (4.0.5D, 4.0.5G, and the R3000 Indigo PROMs):** the same probe and register init, the built-in console microcode pair, INT2 FIFO-bit polling before each token (at most 25 words after it clears). The 4.0.5G PROM leaves `ucode_ready` at 1 and the kernel's reuse path relies on it.
- **Diagnostic program (`ide`):** names every register and status field and offers a write and read menu; it also writes `FIFO_FULL` 48 and `REFRESH` `0xf0`. Its tests expect: `NUMGE` reads back as written, each GE sees its own index and the engine count in its first RAM words, and the three finish flags and the DMA sync field behave as above.
- **GL core and X server (user mapping):** poll status bit 0 and write the finish-3 port, read results from shared RAM, send tokens by CPU store; see [pipeline.md](../../platforms/express/pipeline.md).
- **NetBSD:** a console driver that reads `VERSION` and writes the FIFO window; not evidence for hardware behaviour.
- `var/sysgen/master.d/gr2`, the driver's kernel configuration: one line, flag `s`, prefix `gr2_`, dependency `gfx`.
  It gives no major number and no device count. `lboot` reads `s` as a software driver (`SOFT`, `lboot/boothdr.h`), so
  loading it needs no entry in the hardware inventory, it gets one controller when none was configured, and `gfx` is
  loaded with it (`lboot/drivers.c`). Whether a board is present is left to the probe word at run time. Established
  [binary] for the file and [source] for what `lboot` does with it.

## Errata and driver workarounds

- **`HQ_GEPC` is unreadable per the diagnostic.** `ide` reads `+0x6a06c`, prints it, and labels the line "Currently, can't read - hw bug" [source]. The kernel still reads it (probe-record byte and `gr2_error`) and every Indigo returns 0 in bits 23:16, which fits a register that does not return a program counter. Inferred; also the reason the revision reading from this register is weak.
- **GE7 microstore is cleared before every load.** The PROM library comment says the zero fill works around a microcode and RAM initialisation problem; `Gr2DownloadGE7` does the same (a pass over all 65536 addresses). The board schematic shows the microstore as dynamic RAM, so the fill may also touch every row ([host contract section 11](../../platforms/express/host-contract.md#11-across-a-little-endian-restart)); the reason is inferred.
- **No fault guard on the GE slot probe**, and none on the loads. The shipped probe relies on the board not bus-erroring there.
- **DMA sync note.** The diagnostic's write menu says the DMA sync source must not be written through the "HQ version register"; the note is not explained and no driver does it. Unknown meaning; would be settled by decoding the HQ2 write decode.
- Nothing else in the IRIX kernel, PROMs, diagnostic or source library is labelled as a workaround for this chip. The VC1 four-dummy-ID workaround is the VC1 page's.

## Board wiring

- **Window:** the HQ2's pages inside the 4 MiB graphics window at physical `0x1f000000`, as in [Regions](#regions); the GIO slot is the Indigo's graphics slot, interrupt lines GIO 0 (FIFO) and GIO 2 (retrace) on INT2.
- **GR4 board schematic** (Indy Elan, GIO64, a different topology; the chips are the same), read from the page images [vendor-derived]: FIFO-full output pin 209 goes to the connector as `GFX_FIFOFULL_N`, the line software sees as INT2 local-0 bit 0 (inferred from the name); `GRXDLY` pin 216 goes through a register to `PG_GFX_GFXDLY` (write back-pressure); reset input from `GFX_RST_B_N`, made on sheet 2 from the connector's graphics reset and a power-up pulse; microstore is three 8K by 8 static RAMs, the GE7 microstore eight 64K by 16 dynamic RAMs driven by HQ2 (row and column strobes, write enable, 8-bit multiplexed address), with a `GE7STALL` net to the GE7 `REFRESH` pin; the shared RAM is four 32K by 8 static RAMs; an 8-bit display bus with a 4-bit device select and 3-bit register command goes to the DACs, VC1 and XMAP chips ([host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)). The package pin-to-signal mapping is not verified.
- **Chip positions on the GR2 board** (rev A, December 1991), from the diagnostic's failure reports [source], as `U` numbers: HQ2 `U68`; HQ2 microcode RAM bytes `U86`, `U87`, `U88`; shared RAM bytes `U57` to `U60`; GE7 engines `U43`, `U35`, `U34`, `U42` (engines 0 to 3); RE3 `U64`; VC1 `U8`; GE7 microcode RAM sixteen-bit slices `U51`, `U56`, `U61`, `U66`, `U67`, `U76`, `U79`, `U84`. The numbers are the diagnostic's labels; no board photograph was held to check them. The later board generation in the same tables uses other numbers and is not the Indigo's.

## Open items

- **The FIFO line condition and timeouts**: settled as far as software goes. The model uses `>=`; the hardware compare, the effect of the two timeouts and the action at a full FIFO are unknown, with the route in [Interrupts](#interrupts) and [Error behaviour](#error-behaviour); no further software route exists.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [HQ2 registers](#hq2-registers-0x6a000) |
| reset values | Unknown: the power-on and reset value of every HQ2 register, the finish flags and the status word; would be settled by reading the window straight after power-on before the PROM touches the board (hardware only, not planned) ([section](#reset-values)) |
| bring-up sequence | [Host contract: boot sequence](../../platforms/express/host-contract.md#10-boot-sequence-what-the-kernel-writes-in-order) |
| interrupts | [Interrupts](#interrupts) |
| DMA and descriptor formats | [DMA](#dma) |
| byte order | [Byte order](#byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | [DMA](#dma) and [Byte order](#byte-order): the HQ2 carries pixel and context words unchanged, byte 0 in the most significant byte (inferred); the pixel arithmetic is in the [GE7](../ge7/README.md#pixel-formats-and-arithmetic) and [RE3](../re3/README.md#pixel-formats-and-arithmetic) pages |
| algorithms | [Image record checksum](../ge7/README.md#algorithms) and [Microcode image format](#microcode-image-format) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Cold read

Last read at d0f12d810609 on 2026-12-28 against the QEMU `sgi-gr2` device and its engine: 2 gaps fixed (the `DMASYNC` read-back, the kernel configuration file).

Hardware-only gaps left, each with what would settle it in the section named:

- Power-on and reset values of the registers, finish flags and status word ([reset values](#reset-values)).
- Whether the FIFO line compares greater-than or greater-or-equal, what the two timeouts do and what a write to a full FIFO does ([interrupts](#interrupts), [error behaviour](#error-behaviour)).
- The condition for status bit 13 (low water), the meaning of `ge_ctr` and `ge_ptr`, and what raises `INTR` ([what would settle the unknowns](#what-would-settle-the-unknowns)).
- The FIFO drain rate ([timing and ordering](#timing-and-ordering)).
- Which register is the HQ2 revision and whether status bit 31 is part of it ([revision differences](#revision-differences)).
- What `+0x6a100`, narrow accesses, FIFO window reads and undecoded offsets do ([regions](#regions), [byte order](#byte-order)).

Where the model departs from this page or fills one of those gaps:

- Status bit 13 reads 1 from reset whatever the count.
- Status bits 4:3, 19:16 and 22:20 read 0, and bit 5 is never set: the count is held at 63.
- The FIFO count drains one word every 121 ns of machine time.
- The FIFO line is held low while `FIFO_FULL` is 0, so a literal `>=` never asserts it at power-on.
- A status read can wait up to 2 s for a finish flag 2 the driver is polling for, and flag 3 reads clear while a finish token is still queued.
- `+0x6a100` is decoded as the same finish flag as the port at `+0x6b000`.
- Both revision words return 0 (the status field and `HQ_GEPC` bits 23:16), and the GE7 revision at `+0x683f4` reads revision A although every capture held prints B ([the GE7 page](../ge7/README.md)).
- 8, 16 and 64-bit accesses are accepted, and a 64-bit store is taken as two words; shipped software uses only byte probe loads and 32-bit accesses.
- Reads of the FIFO window and of offsets no register decodes answer 0 and stray stores are dropped.
- The microcode is stored and read back but not run: the command words are interpreted directly.
