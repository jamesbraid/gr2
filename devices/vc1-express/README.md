# VC1 on the Express board: timing, cursor and display IDs

The Express-side port set, init and monitor-load sequences for the VC1, the chip that generates the video timing, the hardware
cursor and the per-pixel display ID. The Entry (LG1) board's use of the same part is on the newport repository's `devices/vc1`
page (the newport repository); this page does not repeat it and notes only where Express differs. Registers are in
[registers.toml](registers.toml).

Also searched as: VC1, L1A6654, video timing controller, video controller, cursor and display ID chip, vc1 `sysctl`, `testreg`, `addrlo`, `addrhi`,
`xmapmode`, `VID_ENAB`, `CUR_MODE`, `DID_HOR_DIV`, `BLKOUT`, dummy display ID, run-length window table.

Labels: **established**, **inferred**, **unknown** ([AGENTS.md](../../AGENTS.md)). Source classes: **[public]** (published docs and
public NetBSD `grtwo.c`/`grtworeg.h`), **[binary]** (shipped IRIX 6.5 `gr2.a` members `gr2_init.o`, `gr2.o`, `gr2_retrace.o`,
the `usr/gfx/ucode/GR2/vof` timing files, PROMs `070-8116-004` 4.0.5D and `070-8116-005` 4.0.5G), **[vendor-derived]** (upstream
`VC1.h`; hypothesis only), **[source]** (the IRIX 6.5.7 PROM library and the standalone diagnostics, read in 2026-12 and restated
in our words). Offsets are from the graphics window base. Nothing was read on a board.

## Chip identity

[public] Elan Graphics Technical Report (`docs/ElanTR - Elan Graphics Technical Report.html`) section 2.1: VC1 is a 50,000 gate design (the report gives no clock rate for it) providing "video timing control for the
output monitor, run-length encoded windowing tables, and the cursor"; section 4.4.1: a 32 by 32, three-colour cursor glyph, a
window display ID per pixel in a run-length table, up to 32 window styles, and these monitor types: 72, 60 and 30 Hz at 1280 by
1024; 72, 60 and 30 Hz at 1024 by 768; NTSC and PAL unencoded; 120 Hz stereo at both sizes. Same chip as the Entry board's
`L1A6654 VC1` (newport page). VC1 revision: [binary] addrhi 0, addrlo 5, read `testreg` (`+0x6c04c`), keep bits 2:0 (`Gr2ProbeVC1`,
`gr2_init.o` `0x148`; PROM `0xbfc0ed2c`). Unlike LG1 the driver stores the raw value (no subtract one). What a part returns: unknown.

## Ports (established)

Seven ports on a 4-byte stride from `+0x6c040`: `command` (half-word), `xmapmode` (not touched by the kernel or PROM; the standalone diagnostics use it, see [`xmapmode`](#xmapmode-is-the-display-id-mode-register-file)), `sram` (half-word),
`testreg` (byte, `+0x6c04c`; read-only except at address 3, [internal registers](#internal-registers)), `addrlo`, `addrhi`, `sysctl` (bytes). `command` and `sram` auto-advance the 16-bit address pair by 2 per
half-word (inferred from sequences: `Gr2LoadVC1SRAM` sets the pair once and streams up to 1024 half-words; the cursor x then y
writes land at 0x22 then 0x24 with one address set; reads advance too, since `_Gr2CreateDummyDID` reads a count and then that many
entries from one address). `addrlo`, `addrhi` and `sysctl` read back what was written (the retrace
shadow reads all three, `Gr2FillVc1Shadow`). The pair addresses either an internal register (small numbers, through `command`) or the
external SRAM (through `sram`); they are different windows selected by which port is used, not by the address.

Differences from LG1 (newport page): LG1 uses a selector and byte data with a "GO" alias; Express has a direct port per window and
half-word data; SRAM addresses are byte addresses here as there; the cursor glyph is at SRAM `0xa00` (kernel; PROM `0x200`) rather
than `0x3000`; the display-ID tables are half-word lists, not byte records (below).

## Every access to the six ports the kernel uses

One row per port, read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2_init.o`, `gr2.o`, `gr2_retrace.o`; `.text` offsets, whole routines). Writes to an internal
register go through `addrhi:addrlo` then `command`; SRAM goes through the same pair then `sram`.

| Offset | Access | What is written or read, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6c040` | half-word write | The value of the internal register the address pair names. `_Gr2RegisterInit` sets register `0x26` to 0 (`0x854`), register 0 to `0x800` or `0x900` by width (`0xa00`, `0xa08`), `0x14` to 0 (`0xa30`), `0x40` to `0xb00` (`0xa3c`), `0x42` to `0xb00` plus twice the height (`0xa40`), `0x44` to `0xff04` (`0xa48`) and `0x60` to 0 (`0xa58`); `initGr2Cursor` sets `0x20` to `0xa00` and `0x22`, `0x24`, `0x26` to 0 (`0xb5c` to `0xb6c`; the cursor y rule that `Gr2PositionCursor` applies later is in gr2 commits `10ff2ae` and `5c80099`); `Gr2SetMonitor` rewrites registers 0, `0x14` (`0x2000` for an interlaced file, else 0), `0x40` and `0x44` for the new mode (`0x2b0c`, `0x2b34`, `0x2b44`, `0x2bd0`, `0x2cf8`, `0x2d0c`, `0x2c44`, `0x2eb8`). Register `0x44` holds `(w / 5) << 8 \| (w % 5)` for a width `w` below 1280 and `(w - 1) / 5` the same way for exactly 1280, which gives `0xff04`. | `gr2_init.o`, `gr2.o` | established for the values, inferred for what each register means |
| `+0x6c048` | half-word write and read | The SRAM data port. `Gr2LoadVC1SRAM` streams a timing image to it, one half-word per store, after setting the pair (`0x624`, `0x62c`, loop `0x634` to `0x648`); `_Gr2RegisterInit` stores 0 and then the width at SRAM `0x9f0` and `0x9f2` (`0x860`, `0x868`); `Gr2SetMonitor` reads SRAM `0x9f0` back to remember the old interlace word (`0x2c88`) and stores 16 and the new width there (`0x2ca8`, `0x2cb0`); `_Gr2CreateDummyDID` reads display-ID words at SRAM `0x12fe` (`0x2790`, `0x2810`) and at a computed address (`0x2674`, `0x26b8`). | `gr2_init.o`, `gr2.o` | established |
| `+0x6c04c` | byte read | The test register, read once, to probe the VC1 revision: `Gr2ProbeVC1` (`0x148`) writes 0 to the address pair's high byte and 5 to its low byte, reads this port and keeps bits 2:0; the PROM does the same (`0xbfc0ed2c`). No shipped code writes it. | `gr2_init.o` | established |
| `+0x6c050` | byte write and read | Low byte of the address pair, 0 to 255, written before every register or SRAM access (`Gr2ProbeVC1` writes 5 at `0x158`; `Gr2SetMonitor` writes `0xfc` for SRAM `0x12fc` at `0x2f3c` and `0xf4` for `0x9f4` at `0x2f78`). `Gr2SetMonitor` reads it first and writes it back last (`0x2948`, `0x2d60`), restoring the pair it found; `Gr2FillVc1Shadow` reads it into the shadow (`gr2_retrace.o` `0x914`). | `gr2_init.o`, `gr2.o`, `gr2_retrace.o` | established |
| `+0x6c054` | byte write and read | High byte of the address pair. Written 0 for the internal registers and SRAM below `0x100`, 9 for the interlace, width and `0x9f4` words (`Gr2SetMonitor` `0x2c80`, `0x2f74`), 18 for the display-ID tail at `0x12fc` and `0x12fe` (`0x2f38`, `0x2788`). Saved and restored by `Gr2SetMonitor` (`0x295c`, `0x2d58`) and shadowed by `Gr2FillVc1Shadow` (`gr2_retrace.o` `0x920`). | `gr2_init.o`, `gr2.o`, `gr2_retrace.o` | established |
| `+0x6c058` | byte write and read | The system control byte. `_Gr2RegisterInit` stores 1 first (`0x848`) and `0x0c` last (`0xa68`). `Gr2SetMonitor` saves it (`0x2944`), stores 3 while it loads the timing image (`0x296c`), then writes the saved value with bit 6 clear and clears bits 1:0 (`0x2d38`, `0x2d50`). `Gr2AdjGenlock` saves it (`0x30a8`), clears bit 6 while it reprograms the clock (`0x30d0`, `0x3128`), stores 3 during its two SRAM loads (`0x3268`) and restores the saved value with bit 6 set (`0x30ec`, `0x321c`), so bit 6 means genlock is on. | `gr2_init.o`, `gr2.o` | established for the stores, inferred for bit 6 |

## Init (kernel `_Gr2RegisterInit`, `gr2_init.o` `0x7a8`; PROM `0xbfc0ed5c`)

All established, in order:

1. Pulse INT2 port register `0x1fb801df` bit 3 (clear, then set): the retrace interrupt latch clear (chips interrupts page).
2. Initialise the three Bt457 DACs ([bt457](../bt457/README.md)).
3. `sysctl = 1`, `addrhi = 0`, `addrlo = 0x26`, `command = 0` (internal register 0x26, cursor mode); `addrhi = 9`, `addrlo = 0xf0`,
   `sram = 0` (interlace half-word at `0x9f0`), then `sram = width` (at `0x9f2`; the probe's width: 1280, or 1024 for monitor code 6; `Gr2SetMonitor` later stores the timing file's width, 1025 for the 1024-class files, so the two sites differ by one for the same mode: established as stores, the reason unknown).
4. Load timing images by monitor code (next section) with `Gr2LoadVC1SRAM(addr, image, count)`: set `addrhi:addrlo` to the SRAM
   address, then write `count` half-words to `sram`.
5. Set register 0 (`VID_EP`) to the frame table pointer: `0x800` if the width is below 1026, else `0x900`.
6. Build the display-ID tables (below), set register `0x14` to 0, `0x40` to `0xb00`, `0x42` to `0xb00 + 2 * height`, `0x44` to `0xff04`,
   `0x60` to 0.
7. `initGr2Cursor`: write 256 zero bytes at SRAM `0xa00` (128 half-words), then register `0x20 = 0xa00` and three zero half-words
   (registers `0x22` x, `0x24` y, `0x26` mode).
8. `sysctl = 0x0c`, then the XMAP5 init ([xmap5](../xmap5/README.md#initialisation-as-shipped)).

The PROM matches except its own tables (its monitor code 1 image sizes are 122, 25, 128, 25 half-words; others 165, 24, 163, 24;
the data are in the PROM, not in `.u` files), a cursor glyph at SRAM `0x200` (a 256-half-word load of which the glyph is the first 128, [below](#cursor-glyph-and-pixel-arithmetic)), a final `sysctl` of `0x3c` (adds the
cursor logic and cursor display bits), and `0xff04` for register `0x44` at 1280 wide.

## Monitor codes and the kernel's built-in tables

The monitor code is read from the board configuration ports ([clock](../clock/README.md)). `_Gr2RegisterInit` picks images by
`code`, [binary]:

| Monitor code | Images loaded | Same bytes as |
|---|---|---|
| 1 and 9 | set B: line list 400 bytes at `0x0`, frame table 56 bytes at `0x800`, cursor line list 384 bytes at `0x400`, cursor frame table 56 bytes at `0x900` | `vof/72hz.u` (byte for byte, checked) |
| 6 and 14 | none | the timing is loaded later by the monitor-set ioctl |
| everything else | set A: 474, 50, 436 and 50 bytes at the same four addresses | `vof/60hz.u` (byte for byte, checked) |

So on an unconfigured board the codes mean (inferred from the match): 1 and 9 are 72 Hz 1280 by 1024, 6 and 14 await a user timing
file, all others are 60 Hz 1280 by 1024. The probe sets the screen to 1024 by 768 only for code 6 (at any board revision) and 1280 by 1024
otherwise. Which physical monitor each code means: unknown (no document ties code to monitor). The port-derived codes are 0 to 15 ([clock](../clock/README.md#decoding-established-as-software-expectation)); `0x82` is not one of them: the IP22 kernel and PROM store it in the board record in place of the port code when a flat panel answers on the I2C window (record value only, set in [IP22 start-up](../../platforms/express/ip22-startup.md)), and it selects a 1025 by 768 timing set.

## Timing image format

One timing file (`.u`) is a block loaded by `Gr2SetMonitor` (`gr2.o` `0x2860`) from user space; layout from the code, [binary]:

| File offset | Content |
|---|---|
| `0x000` | big-endian 32-bit byte count, then the line-program list loaded to SRAM `0x0000` |
| `0x3bc` | count, then the frame table loaded to `0x0800` |
| `0x424` | count, then the cursor line list loaded to `0x0400` |
| `0x7e0` | count, then the cursor frame table loaded to `0x0900` |
| `0x848` | 32-bit clock selector (board revision below 4: port0) |
| `0x84c` | 17 clock command bytes (below 4) |
| `0x860` | width, height, interlaced flag, cursor x adjustment, cursor y adjustment (five 32-bit words) |
| `0x874` | 32-bit format id (stored at byte 55 of the board record: 1 60 Hz, 2 NTSC, 9 PAL, 23 72 Hz, ...) |
| `0x878` | 7 clock bytes (revision 4 and up), 8 bytes with a pad |

Every file is 2176 bytes (checked on all of those held). The built-in sets are exactly `60hz.u` and `72hz.u`. The files held (extracted from the IRIX 6.5 media, sizes
in [references/binaries.md](../../references/binaries.md)):

| File | Resolution | Interlaced | Cursor x/y adj | Format id | Selector | Rev 4+ clock bytes |
|---|---|---|---|---|---|---|
| `30hz.u` | 1280x1024 | yes | 130 / 53 | 0 | 4 | `00 20 00 15 18 01 0f` |
| `48hz.u` | 1280x1024 | no | 250 / 168 | 30 | 1 | `00 10 00 15 18 01 0f` |
| `50hz.u` | 1280x1024 | no | 250 / 35 | 24 | 4 | `00 10 00 15 1b 05 15` |
| `60hz.u` | 1280x1024 | no | 250 / 35 | 1 | 1 | `00 10 00 15 18 01 0f` |
| `72hz.u` | 1280x1024 | no | 240 / 34 | 23 | 2 | `00 00 00 04 05 04 06` |
| `ccir50.u` | 1280x1024 | no | 250 / 35 | 24 | 4 | `00 10 00 05 2c 05 1f` |
| `ccir60.u` | 1280x1024 | no | 250 / 35 | 1 | 1 | `00 00 00 05 27 05 2e` |
| `iris3k.u` | 1025x768 | no | 150 / 39 | 5 | 4 | `00 10 00 04 06 03 07` |
| `presenter.u` | 1025x768 | no | 145 / 30 | 29 | 4 | `00 10 00 04 06 03 07` |
| `presenter1280.u` | 1280x1024 | no | 250 / 35 | 1 | 4 | `00 10 00 15 18 01 0f` |
| `st492.u` | 1280x1024 | no | 250 / 34 | 15 | 1 | `00 10 00 15 18 01 0f` |
| `ntsc.u` | 640x485 | yes | 60 / 14 | 2 | 4 | `00 20 00 04 05 05 12` |
| `pal.u` | 780x575 | yes | 90 / 20 | 9 | 4 | `00 20 00 04 18 03 39` |
| `rs343a.u` | 1280x960 | yes | 150 / 26 | 14 | 4 | `00 20 00 15 2c 01 1e` |

Three files are told apart only by their bytes, since no code names them:

- `48hz.u` in `usr/gfx/ucode/GR2/vof/48hz.u`
  **Established** as bytes. A progressive 1280 by 1024 timing: frame table at file offset `0x3bc` totals 1331 lines of 336 ticks,
  format id 30 at `0x874`, clock selector 1 at `0x848`, cursor adjustments 250 and 168 at `0x86c`, giving 48.01 Hz.
- `ccir60.u` in `usr/gfx/ucode/GR2/vof/ccir60.u`
  **Established** as bytes. A progressive 1280 by 1024 timing whose line lists differ from `60hz.u`: 370 ticks per line over 1065
  lines, format id 1 at `0x874`, clock selector 1 at `0x848`, revision 4 clock bytes `00 00 00 05 27 05 2e` at `0x878`.
- `st492.u` in `usr/gfx/ucode/GR2/vof/st492.u`
  **Established** as bytes. A progressive 1280 by 1024 timing of 1064 lines of 336 ticks, format id 15 at `0x874`, selector 1, the
  same seven clock bytes as `60hz.u`, cursor adjustments 250 and 34 at `0x86c`.

(All established as bytes, read in full. A 1024-wide mode is stored in the timing file with width 1025; the probe's own width for monitor code 6 is 1024. The `00 10`/`00 20` leading bytes of the
revision 4 clock stream track progressive versus interlaced; meaning inferred.) 120 Hz stereo and the 1024 by 768 60 and 72 Hz
files named in the TR are not among the files held; the held `iris3k.u` and `presenter.u` are 1024-class.

`Gr2SetMonitor` sequence, [binary]: blank the screen (`Gr2BlankScreen`, arg 1); save `sysctl` and the address pair; `sysctl = 3`;
send two FIFO commands to the HQ2 (token 108 then height - 1 at `+0x40008`, outside this page's scope); wait for HQ2 status bit 0;
start the pixel clock ([clock](../clock/README.md)); set register 0 to `0x800` or `0x900` (see the cursor rule below); load the four
images; register `0x14` = 0 for a progressive file, 8192 (bit 5 of its high byte) for an interlaced one; update the board record width, height, format id and cursor adjustments;
register `0x44 = ((w-1)/5) << 8 | ((w-1)%5)` for width 1280 (`w/5, w%5` below 1280, untouched above); SRAM `0x9f0` = 0 or 16 (progressive
or interlaced file) then width at `0x9f2`; rebuild the display-ID tables; restore `sysctl & ~0x43` and the address pair; unblank.

### Frame table and line programs

Decoded from the 14 held timing files (bytes read in full; every line list parses to its end with the rule below, every next-line
pointer lands on a line-program start). The layout is established as bytes; what the fields do in the chip is **inferred** from the
arithmetic that follows.

- **Frame table.** A 16-bit total line count, then 3-byte records (16-bit SRAM address of a line program, 8-bit number of lines), then
  `ff ff` (some files carry one `00` before it). In every file the record counts add up to the total: 1065 for `60hz.u`, 525 for
  `ntsc.u`, 625 for `pal.u`, 813 for `iris3k.u`.
- **Line program.** A string of tokens. A byte with bit 7 clear is one byte long and sets state without taking time. A byte with bit 7
  set is followed by a count: bits 6:0 are a duration in ticks and bit 7 marks the last token of the line. Then come a `00` byte and the
  16-bit address of the next line's program (usually its own; two-line chains give alternate lines), then usually four `00` bytes.
- **Line length.** All programs a file uses add up to the same number of ticks. A tick is five pixels (**inferred**): with the pixel
  clocks on the [clock page](../clock/README.md#pixel-clock-sources) the frame rate comes out at the file's name.

| File | Ticks per line | Pixels per line | Lines per frame | Lines beyond the picture height | Pixel clock, MHz | Frame rate, Hz |
|---|---|---|---|---|---|---|
| `30hz.u` | 316 | 1580 | 1131 | 107 | 53.676 | 30.04 |
| `48hz.u` | 336 | 1680 | 1331 | 307 | 107.352 | 48.01 |
| `50hz.u` | 336 | 1680 | 1065 | 41 | 89.460 | 50.00 |
| `60hz.u` | 336 | 1680 | 1065 | 41 | 107.352 | 60.00 |
| `72hz.u` | 338 | 1690 | 1064 | 40 | 130 | 72.30 |
| `ccir50.u` | 336 | 1680 | 1164 | 140 | 97.750 | 49.99 |
| `ccir60.u` | 370 | 1850 | 1065 | 41 | 107.352 | 54.49 |
| `iris3k.u` | 264 | 1320 | 813 | 45 | 63.978 | 59.62 |
| `ntsc.u` | 156 | 780 | 525 | 40 | 12.273 | 29.97 |
| `pal.u` | 192 | 960 | 625 | 50 | 15.000 | 25.00 |
| `presenter.u` | 264 | 1320 | 803 | 35 | 63.978 | 60.36 |
| `presenter1280.u` | 336 | 1680 | 1063 | 39 | 106.875 | 59.85 |
| `rs343a.u` | 324 | 1620 | 1023 | 63 | 49.719 | 30.00 |
| `st492.u` | 336 | 1680 | 1064 | 40 | 107.352 | 60.06 |

`ccir60.u` is the one that misses: its name suggests 60 Hz and its selector picks the 107.352 MHz crystal, which gives 54.5 Hz
(**unknown** why; decoding its seven revision-4 clock bytes, or finding what outputs it serves, would settle it). The lines beyond the
picture are the frame table's blanking and sync lines; in `60hz.u` the 1024 picture lines are the records for `0xf1` (1023 lines) and
`0x185` (one), and the other 41 are the rest of the table. The line counts are whole frames, so an interlaced file's records cover both
fields. The Entry board's 1024 by 768 tables (the newport repository's `devices/vc1` timing-tables page) parse by the same rule: 813
lines, 264 ticks on every line, the figures of `iris3k.u`.

What the state bytes' bits mean (which drive sync, blanking and cursor timing) is **unknown**; the LSI Logic VC1 data sheet, or a
correlation of the states with the pixel positions of every file, would settle it. A model needs only the frame period
(total lines times ticks per line times five, over the pixel clock) and the number of non-picture lines.

## Display IDs

[binary] `_Gr2RegisterInit`, `_Gr2CreateDummyDID` (IRIX 6.5 `IP20boot/gr2.a`, `gr2.o` `0x2630`; the IRIX 5.3 archive's copy is at `0x10002c50`, below):

- DID frame table at SRAM `0xb00`: one half-word per screen line holding the SRAM address of that line's line table. At init every
  line holds `0x1400` except the last, `0x1404`. Registers `0x40 = 0xb00` and `0x42 = 0xb00 + 2 * height` bound the table (`Gr2SetMonitor`, not
  the init, moves the table to start at `0x1300 - 2 * height` when the height is below 1024).
- Default line table at `0x1400`: half-words `1, 0` (count 1, entry display ID 0 from x 0), then at `0x1404` `5, 0, 0, 0, 0, 0` (count 5, four
  of them dummy). Established as the init bytes. The dummy-ID builder reads a line table (count first, then entries), appends four
  zero half-words and adds 4 to the count: the "four dummy IDs" requirement is a hardware quirk worked around in software
  (inferred from the code; the reason is [vendor-derived] only).
- Entry encoding `(x << 5) | id`: [binary] the builder shifts entries right by 5 and compares with the width; so a line table is
  `count`, then `count` half-words, each a start x (11 bits) and a 5-bit display ID, which feeds mode table entry `id` of every XMAP5.
  Established. [public] TR: 32 window styles.
- **How a line's run list ends, and the last line's four zero entries (established as the software contract; the chip's own rule is unknown).**
  A line table is its count word and then exactly that many entries, each a start x and a display ID (`(x << 5) | id`), left to right; on every line but the last
  the count is the number of real runs and nothing follows them that the chip is told to read. **The last screen line is special.** Every shipped writer
  gives the last line's table four extra entries, all zero (x 0, ID 0), and counts them: count = real entries + 4. The PROM library's own init builds the pair
  `[1, 0]` for the lines and `[5, 0, 0, 0, 0, 0]` for the last one under a comment that blames a VC1 bug and asks for four dummy IDs ([source] the PROM library's GR2 initialisation code,
  `Gr2RegisterInit`); the diagnostic's table builder copies the last line's runs, adds 4 to the count and appends four zero pairs ([source] the diagnostic's double-buffer test code,
  `gr2_setdid` and the low-resolution table code); the kernel does it in `_Gr2CreateDummyDID` ([binary] IRIX 5.3 `IP20boot/gr2.a` `gr2.o` `0x10002c50`, count store `0x10002d74` to `0x10002d78`,
  zero fill `0x10002d54` to `0x10002d70`); and the 5.3 X server does it for line 1023 (software expectation from an emulator run of an IRIX 5.3 guest, which shows what the guest wrote and not what hardware does: `[5, 0x0003, 0, 0, 0, 0]` with no window at the
  bottom edge and `[7, 0x0003, 0x45c6, 0x8e43, 0, 0, 0, 0]` with one, the three real runs being x 0 ID 3, x 558 ID 6 and x 1138 ID 3). So **the count on the last line includes the four
  zero entries; on other lines it does not.** The vendor's reason is only the comment (a VC1 bug); the mechanism is unknown.
  What the chip does with those four entries is not read from anything. The software says three things about them: they are counted, so the chip reads them; they are
  zero, so x does not rise; and the kernel's builder, when it reads a table back to extend it, **cuts the run list before the first entry after the first whose x is 0 or is not below the screen width**
  (`_Gr2CreateDummyDID` `0x10002cf4` to `0x10002d44`), i.e. it treats an entry whose x does not increase as the end of the real runs. A decoder that applied the four
  zeros as runs "from x 0, ID 0" would blank the last line from pixel 0, which no shipped software intends.
  **What the model must do:** read a line's entries up to the count, but stop at the first entry (after the first) whose x is not greater than the previous entry's x (or is at or past the width), and
  let the last real run's ID continue to the end of the line; a table `[5, 0x0003, 0, 0, 0, 0]` reads as ID 3 across the whole line. That stop rule is an approximation of the chip (inferred from the
  kernel's scan and the trailers, not measured); it is discriminated by the table above and by `[7, 0x0003, 0x45c6, 0x8e43, 0, 0, 0, 0]`, which must read ID 3, then 6 from x 558, then 3 from x 1138 to the end.

- **Who picks a window's display ID (inferred, read 2026-12-10).** The kernel takes display IDs from the request instead of allocating them. Its load-display-mode routine (`RRM_LoadDisplayMode`, `rrm.o` in the IP20 boot set,
  the whole function) takes the ID from the request, refuses it when it is negative or not below the board's mode count, passes it with the mode word to the board's load-mode entry (two indirect calls, targets not resolved) and keeps the
  request's flags word in a per-ID table. The slot allocator `rrmAllocPcxid` hands out rendering-context slots, not display IDs (by its name and use). So which of the 32 IDs a window of each visual gets is the X server's choice; XMAP5
  pixel modes 4 and 5 are the 12-bit double-buffered modes and a swap is one mode-word write per window ([xmap5](../xmap5/README.md)). `expvc1ComputeDIDTable` (6.5 `gr2.so`, decompiled listing `gr2_ddx/decomp/exp_vc1.c`) does not choose IDs: for each window it walks the window's box list, keeps the boxes whose start x is below the screen width, and emits `(x << 5) | id` with the ID read from a field of the window's own record (offset 6 of each list entry), then writes the per-line tables into SRAM, switching between two table areas on alternate calls and placing the second downward from `0x8000` (inferred from the decompiled loops; the routine is about 1,350 lines of goto-form output and was read for these points only). So the ID is supplied before it runs. Which routine fills that field, and so which of the 32 IDs a window of each visual receives, is **unknown**; would be settled by tracing the writers of that field in the window routines (`gr2_ddx/decomp/exp_window.c` and `gr2_ddx/asm`).

- Register `0x44` (`0xff04` for 1280 wide) splits the 1280 columns into five-pixel groups; NPIX columns 1276 to 1279 reuse the previous
  group's ID ([vendor-derived] reading of the constant; the arithmetic `(w-1)/5, (w-1)%5` is [binary]).

## Cursor

**The hot spot is software's, not a VC1 field.** The glyph is 32 by 32 in two bit planes (128 half-words at SRAM `0xa00` from the kernel and
the X server, `0x200` from the PROM), and VC1 internal register `0x20` points at it. The chip puts the glyph's top-left pixel at the
position held in registers `0x22` (x) and `0x24` (y); it has no notion of where inside the glyph the pointer is. The hot spot is a pair
of small integers that the owner of the cursor image supplies and the driver subtracts before it writes the position:

- The X server's `expInstallCursor` (IRIX 5.3 `gr2.so`; the 6.5 disassembly in `gr2_ddx/asm/exp_cursor.s`) loads the 128 half-words at
  SRAM `0xa00`, writes register `0x26` (cursor mode) = 0 and register `0x20` = `0xa00`, then issues the `GR2_SETCURSOR_HOTSPOT` ioctl
  (request 15003) with the cursor's hot spot as two 16-bit values. Its error text is "GR2_SETCURSOR_HOTSPOT failed". Established [binary].
- The kernel keeps the pair in the board's record (`0x74`, `0x78`) and the pointer position in `0x6c`, `0x70`; `Gr2SetCursorHotspot`
  and `Gr2PositionCursor` (`gr2_retrace.o` `0x10000c34`, `0x10000958`) recompute and write the two position registers (back to back, from
  address `0x22`, with the address pair saved and restored). Established [binary].
- The PROM text port does the same with its own pair (`tp_ptr_x_hot`, `tp_ptr_y_hot` in the IRIX source's PROM text-port code): x = pointer x minus the hot spot, y = pointer y minus the hot spot.

Register values, in the kernel's words: x register = pointer x minus hot x, plus the timing file's x adjustment; y register = pointer
y minus hot y, plus the timing file's y adjustment, plus the clamped term `max(0, pointer y + height - 1024)` (see below). The adjustments
come from the timing file (table above); the 60 Hz file carries 250 and 35, `72hz` 240 and 34, `iris3k` 150 and 39. They convert screen
coordinates into the VC1's video-timing coordinates (the origin is the start of the line and of the frame, not the first visible pixel),
which is why they differ per timing file. On a screen wider than 1025 the x adjustment applies only while the glyph's left edge is under
32 (`CURSOR_X_THRESHOLD`) and register 0 holds `0x800`; at or beyond 32 register 0 holds `0x900` (the frame table built for the cursor)
and no x adjustment is added. The PROM does exactly this split in its text-port code: below 32, add the offset and use the standard frame
table; otherwise use the cursor frame table. A move that crosses the threshold on a wide screen is not written at once: `Gr2PositionCursor` sets a pending flag and the retrace
handler applies it, so the frame-table switch lands in vertical blanking (the reason is inferred); other moves, and every move on a screen
under 1026 wide, are written immediately. Established [binary] for the branches, [source] for the PROM's split; the retrace handler's
own cursor code was not read in full.

**What the X server puts in the glyph (established [binary]; `gr2_ddx/asm/exp_cursor.s`, IRIX 6.5 `gr2.so`).** `expRealizeCursor` (line 676)
builds a 256-byte buffer from the X cursor's source and mask bitmaps. For each of up to 32 rows it takes one 32-bit word of each, keeps the
columns inside the cursor's width (a left-justified mask, `-1 << (32 - width)`), and writes two words: `source & mask` at byte offset `4 * row` and
`~source & mask` at `128 + 4 * row` (lines 769 to 795 and 851; the second store lands 128 bytes after the first, with the destination pointer advanced 4 between them). A cursor 16 columns or narrower is
shifted right by 16 first, so its columns sit in the low half-word of each row word. `expInstallCursor` (line 597) sets the SRAM address to
`0xa00` (address pair 0x0a and 0, lines 612 to 618) and streams the buffer out as 128 half-words in memory order, high half-word of each
big-endian word first (data port stores, lines 620 to 642), then writes register `0x26` = 0 and register `0x20` = `0xa00` (lines 643 to 648). So the first 64 half-words are plane A (pixels where the X cursor shows its
foreground) and the next 64 are plane B (pixels where it shows its background); the two planes never overlap, so the code 3 combination never
appears. Rows run top to bottom and column 0 of a 32-wide cursor is bit 31 of the row word (the mask keeps the high bits). The hardware plane
order is **inferred**: plane A is taken to be code bit 0 and plane B code bit 1, so foreground is code 1 and background is code 2. That pairs
with `expDisplayCursor` (lines 103 to 593; the colour-table constants are only at lines 202 to 208 of that routine), which builds a three-entry
record on its stack: the count at offset 0, the index words `0x1c01`, `0x1c02` and `0x1c03` at offsets 2, 8 and 14, the X cursor's foreground RGB bytes at 4 to 6,
the background RGB at 10 to 12 and the third entry's RGB at 16 to 18 (lines 156 to 208), then a loop (lines 259 onward) writes each entry to the XMAP5 colour
table by reading the index word at `+2` and the three colour bytes at `+4` to `+6` of each 6-byte step. So the server writes the foreground colour to colour-table
index `0x1c01`, the background to `0x1c02` and a third
entry (a colour read through a pointer in the cursor's per-screen record, which `expRealizeCursor` leaves zero, so black unless something else sets it) to `0x1c03` (the colour bytes are the high
bytes of the X cursor's 16-bit colour components, `lhu` then `sra` 8). **Established** for what the server writes. Which glyph pixels pick
which entry is **inferred**, not read: the `GR2_SETCURSOR_HOTSPOT` ioctl (15003) only carries the hot spot (kernel `Gr2SetCursorHotspot`, above), so no
shipped consumer reads the colours or the plane order, and the plane-to-code and code-to-index order are the chip's. The PROM's own glyph is decoded in [Cursor glyph and pixel arithmetic](#cursor-glyph-and-pixel-arithmetic); it takes plane 0 as colour 1 and plane 1 as colour 2, the same pairing.

The cursor appears when `sysctl` bit 5 is set; the retrace handler sets or clears it at vertical retrace from pending flags. Cursor
colours are three entries in the XMAP5s: foreground at colour-table index `0x1c01`, background at `0x1c02`, a third at `0x1c03`
([xmap5](../xmap5/README.md)).

**What the clamped y term is for, and where a mode smaller than 1280 by 1024 sits (inferred).** All offsets are in the IRIX 6.5 base
set's IP22 `gr2_retrace.o`, `gr2.o` and `gr2_tport.o` (archive and member hashes in the
[start-up page](../../platforms/express/ip22-startup.md#sources)), read to the end of each function. The 6.5.22 update's archive (SHA-256
`6e4dde1c...0aa2`) has the same logic at other offsets: `Gr2PositionCursor` `0xad0` to `0xd78` (monitor-code test `0xb18` to `0xb24`, clamp `0xb2c` to `0xb38`),
and in `Gr2SetMonitor` (`0x2bdc`) the 769 test at `0x3164`, height plus 255 at `0x3174` and the register `0x40` stores at `0x2fc8` and `0x2fdc`.

- **The rule, established.** `Gr2PositionCursor` (`0xaac` to `0xd7c`) writes the y register as the timing file's y adjustment, minus the hot spot,
  plus `max(0, pointer y + height - 1024)` (`0xb04` to `0xb38`). When the board's monitor code is `0x82` (a flat panel found on the I2C window) the
  term is `max(0, pointer y)` instead (the test at `0xaf0` to `0xafc`, the move at `0xd24`). Nothing earlier on the path changes y ([questions](../../questions/vc1-express.md) 7).
- **Where short pictures sit, established constants.** Four places agree that a 1024-row bottom-origin space is the frame of reference and that the
  picture is offset inside it. (1) `Gr2SetMonitor` queues HQ2 token slot 2 with `0x6c` and then a top-row value: height minus 1, or for a
  panel with a timing height of at most 768, height plus 255 (`0x2f08` to `0x2f34`, `0x3378` to `0x3390`). (2) It starts the display-ID frame table (register `0x40`) at
  `0x1300 - 2 * height`, or for such a panel at `0xb00 + 2 * (768 - height)` (`0x31d8` to `0x3204`: the store is the half-word write at `0x3204` after register `0x40` is selected at `0x31ec`; `0x3384`). (3) `Gr2PcxSwap`
  limits the y of a window's bounding box to height minus 1, plus 256 for such a panel (`0x179c` to `0x17b8`, `0x1a1c` to `0x1a30`), and `Gr2ValidateClip` flips window y with the constants 1024
  and 1023 (`0x2814`, `0x2844`). (4) The kernel text port adds 256 to the y of CMOV2I, SBOXFI and PNT2I when the monitor code is `0x82` (`Gr2TpInit` `0x3c` to `0x58`;
  `Gr2TpCmov2i` `0x808` to `0x820`), and the IP22 PROM does the same (`0xbfc3d984`, `0xbfc3db84` to `0xbfc3db8c`).
- **Reading, inferred.** Nothing adds half the missing lines, so no mode is centred. A 768-line flat panel is the **top** 768 rows of the 1024-row space
  (rows 256 to 1023, bottom-origin; top-aligned), and the cursor term needs no correction for it. A short CRT mode is rows 0 to height minus 1: the **bottom**
  `height` rows of the space, which in a top-origin 1024-line pointer space (the space the flip by 1024 implies) starts at line `1024 - height`.
  That is exactly what the clamped term undoes: it subtracts `1024 - height` from the pointer y to get the picture's own line number, and clamps
  at 0 for a pointer above the picture. So **pointer y is top-origin and counted in the 1024-line space**, and the term is the conversion to the
  VC1's per-picture line count (register `0x40` starts the line table at the picture's first line in both cases). Each constant above is established; that they
  mean this is a reading, and the X server's input code, which fills the queue (`Xsgi`), was not traced to confirm the pointer space.
- **A datum that does not fit.** The IP22 PROM's RECTCOPY (`0xbfc3e1a0`) flips y with 768 on a panel and with 1024 otherwise and adds no 256; if the
  panel picture is rows 256 to 1023 the copy routine must add the offset itself, and for a short CRT the PROM's 1024 would be wrong. Whether the GE7 routine does (routine 201 in the Indigo PROM's image, 208 in the IP22 pair, 44 words) is **unknown**: the microword layout is not known, so neither was stepped. Decoding those words once the layout is known, or running them in a model, settles it.
  The PROM does not use the cursor term at all (its cursor routine `0xbfc3e0cc` only adds the timing file's adjustments). A model that supports
  only the 1280 by 1024 modes is unaffected.

## Retrace interrupt

[binary] The retrace handler (`gr2_retr_intr`, IRIX 5.3 `IP20boot/gr2.a` `gr2.o` `0x100000c0`) re-arms the INT2 port register bit 3 by
clearing then setting it, then runs `Gr2RetraceHandler`, which applies the pending cursor, display-mode and buffer-swap changes. The
pulse source is the VC1 (the board has no other video source and no acknowledge register).

What enables it, in three layers:

1. **INT2 mask.** `gr2_init` (`gr2.o` `0x10000774`) calls `setgiovector(2, 2, gr2_retr_intr, 0)`: GIO line 2, slot 2. The kernel's
   `setgiovector` (`kernel.o` `0x100053c0`) installs the shared line handler with `setlclvector(0xf, ...)`, which unmasks INT2 local 1
   bit 7. No GR2 code writes the local 1 mask (`0xbfb801cf`); the only INT2 mask byte it touches is the local 0 mask the FIFO handler toggles. Established [binary]. `Gr2Start` re-points the same line at `Gr2RetraceInterrupt`
   (`gr2.o` `0x1000011c`) without touching the mask.
2. **VC1 `sysctl` bit 0.** The shipped values are 1 at the start of init, 3 while `Gr2SetMonitor` loads tables (restored with `& ~0x43`
   afterwards), `0x0c` at the end of the kernel's init and `0x3c` at the end of the PROM's. Every final value has bit 0 clear, and every
   value written while tables load has it set. The IRIX 6.5.7 PROM library (its GR2 initialisation code) writes
   `0x1` under a comment that says it disables the interrupt to the VC1 and blacks out the display, and the diagnostic video-timing
   routines (the diagnostic's double-buffer test code) name `0x3` "disable interrupt and VC1 function" and `0x3c` "enable".
   So bit 0 is an active-high **disable** for the VC1's vertical interrupt: set masks it, clear lets it through. Grade: established for the values [binary]; the polarity
   rests on the source comments [source], so inferred as a hardware statement. Bit 1 is set together with bit 0 in the same two
   places (`0x3`) and is read as the timing-generator or video-output disable: inferred, no code writes it alone.
3. **The latch.** The pulse is a latch in INT2 local 1 bit 7 that stays set until the host pulses INT2 port bit 3 low and high
   (`0xbfb801df`); the live vertical status is bit 0 of `0xbfb801d3`, which **reads 1 during vertical blanking and 0 while lines are scanned out**
   ([source] the diagnostics' comments, [binary] the kernel handler and both PROMs; the evidence and the numbers are on the chips repository's
   `devices/int2` page, section "Vertical-blanking status in VME status bit 0"). `Gr2RetraceHandler` polls it up to ten times at 1 microsecond for a 1 before it
   touches XMAP5, and the 4.0.5G PROM's power-on test spins on it without a bound (0, then 1), so it must change every frame (routing in the chips repository's
   `platforms/ip20/interrupts.md`; [host contract section 5](../../platforms/express/host-contract.md#5-board-outputs-to-int2)). Whether it still toggles while `sysctl` bit 0 is
   set is unknown (hardware-only: no document or shipped code read for this page settles it). The 4.0.5G power-on test's spin is at `0xbfc068f4` to `0xbfc06914` (entered from `0xbfc0715c`); it writes no `sysctl` itself, and the only two `sysctl` stores in the whole image are 1 (`0xbfc11b7c`, early in the graphics init) and `0x3c` (`0xbfc11ee4`, its last act), so the spin runs with bit 0 clear if the init has finished (inferred from call order, not traced).

The PROM leaves `sysctl` at `0x3c` (bit 0 clear) but does not unmask the INT2 bit, so the latch sets every frame and nothing is taken.

For a model of the board: while `sysctl` bit 0 is clear (and the timing generator runs), set the INT2 local 1 bit 7 latch once per frame at
the start of vertical retrace and, in the same instant, raise INT2 VME status bit 0 for the blanking interval; clear the latch only on the INT2 port bit 3 pulse;
let the INT2 mask decide whether the CPU is interrupted.
A qtest can write `sysctl = 1`, confirm no latch sets across a frame, write `0x0c`, and confirm it sets again.

## Status

Established: ports and offsets, address-pair behaviour, SRAM map for the loaded images, init and `Gr2SetMonitor` sequences, the
two built-in images, the timing-file layout and contents of the 14 held files, DID table shapes, cursor register sequence.
Inferred: the line-program and frame-table field meanings, the five-pixel tick, monitor code meaning, sysctl bit roles other than bit 5 (the polarity of bit 0 and the meaning of bit 6 included), offsets of the internal registers that no software writes, what
the chip does with the four trailing display-ID entries. Unknown: line-program state bits, reset values, SRAM size,
what the VC1 returns on a read of a register it does not implement.

## Internal registers

[source] The IRIX standalone diagnostics list every VC1 internal register with its width in bits and read it back through the
address pair; a 1-byte register sits in the high byte of a half-word (the diagnostic's own advice is to always write bytes in pairs).
Offsets here are the running sum of the widths, each register taking whole bytes, with the diagnostic's own "dummy" entries as anchors (0x0e to 0x10,
0x15 to 0x20, 0x2c to 0x2e, 0x2f to 0x30, 0x32 to 0x40, 0x4e to 0x60). The newport repository's `devices/vc1` page lists the same set for the Entry board. **Names and
widths are a software expectation** (a list in the vendor's diagnostics, not a hardware document); **offsets of registers no shipped code writes are inferred** from the sum. Offsets for
registers that the kernel or PROM writes (0, 0x14, 0x20 to 0x26, 0x40 to 0x44, 0x60) are established as what that software stores; what each register does in the chip is inferred.

| Offset | Name | Bits | Written by shipped code | What it is |
|---|---|---|---|---|
| `0x00` | `VID_EP` | 16 | yes | video frame table pointer (SRAM address) |
| `0x02` | `VID_LC` | 12 | no | unknown |
| `0x04` | `VID_SC` | 10 | no | unknown |
| `0x06` `0x07` `0x08` | `VID_TSA`, `VID_TSB`, `VID_TSC` | 7 each | no | unknown |
| `0x09` | `VID_LP` | 16 | no | unknown |
| `0x0b` | `VID_LS_EP` | 16 | no | unknown |
| `0x0d` | `VID_LR` | 8 | no | unknown |
| `0x10` | `VID_FC` | 32 | no | unknown (frame count by its name) |
| `0x14` | `VID_ENAB` | 6 | yes | video enable word; bit 5 of the byte is the interlace flag, a low-resolution diagnostic mode sets two more bits, the rest unknown |
| `0x20` | `CUR_EP` | 16 | yes | cursor glyph SRAM address |
| `0x22` `0x24` | `CUR_XL`, `CUR_YL` | 11, 12 | yes | cursor position |
| `0x26` | `CUR_MODE` | 8 | yes | cursor mode: 0 normal 32 by 32, high byte 1 plus a byte count a user-sized pattern, 3 a crosshair (diagnostics only) |
| `0x27` | `CUR_BX` | 8 | diag | bytes per row of the special pattern |
| `0x28` | `CUR_LY` | 11 | diag | rows of the special pattern |
| `0x2a` | `CUR_YC` | 12 | diag reads | the diagnostics read it as the current video line count, to wait for vertical blanking before touching the XMAP5 chips ([xmap5](../xmap5/README.md#adjacent-window-0x6c1c0-to-0x6c1fc)); software expectation, the chip's own definition is unknown |
| `0x2e` `0x30` | `CUR_CC`, `CUR_RC` | 8, 12 | no | unknown |
| `0x40` `0x42` | `DID_EP`, `DID_END_EP` | 16 | yes | display-ID frame table start and end |
| `0x44` `0x45` | `DID_HOR_DIV`, `DID_HOR_MOD` | 8, 3 | yes | columns per display-ID group and the remainder |
| `0x46` `0x48` `0x4a` `0x4c` | `DID_LP`, `DID_LS_EP`, `DID_WC`, `DID_RC` | 16 each | no | unknown |
| `0x60` `0x61` `0x62` | `BLKOUT_EVEN`, `BLKOUT_ODD`, `AUXVIDEO_MAP` | 8 each | `0x60` yes | blackout colour index for the even and odd XMAP5 chips; the auxiliary video map is unknown |

Read-back rules from the diagnostic's register test ([source], software expectation, not a hardware measurement): a register reads back only the bits its width gives, so the diagnostic masks each readback
to that width (for the 6-bit enable word the mask is the low six bits of the high byte, and for the divide pair the first byte plus three bits of the second); registers
that come in pairs only take the second after the first has been written (`CUR_YL` after `CUR_XL`, `CUR_BX` after `CUR_MODE`, `DID_HOR_MOD` after `DID_HOR_DIV`,
`BLKOUT_ODD` after `BLKOUT_EVEN`). The `testreg` port is writable at address 3 only, and the revision is read at address 5.

### `xmapmode` is the display-ID mode register file

[source] The diagnostics' name for the `xmapmode` port is the display-ID mode register file: 64 entries of 16 bits, an even half at
addresses 0x00 to 0x3e and an odd half at 0x40 to 0x7e of the address pair, each entry written as two byte stores, high byte first, and the diagnostic writes `3 + 0x10 * n`
to entry n with a comment that it reaches both the odd and even XMAP. The kernel and the PROM do not touch the port, and neither does the X server: its assembly (`gr2_ddx/asm`, all ten members) has no access at the displacement that reaches `+0x6c044` from the `+0x70000` base it uses for every other VC1 port (zero hits; other base forms are not excluded), which is inferred to be because the mode words live in the XMAP5 chips on this board ([xmap5](../xmap5/README.md#mode-word)).
Grade: the access protocol is the diagnostics' software expectation; whether the chip forwards the words to the XMAP5 chips or holds them itself is unknown, so a model can store the words and nothing else.

## Reset state

Unknown: the VC1's own power-on contents (internal registers, `sysctl`, the address pair, the SRAM); would be settled by the LSI Logic VC1 data sheet (searched under `VC1`, `L1A6654` and
the Library, not held). No board read is proposed, so this is hardware-only: the model starts from zero, an approximation.

What is known: the VC1 has its own reset line, driven by bit 6 of the board configuration register at `+0x6c004` (low holds it in reset, high lets it run; [clock](../clock/README.md#port-bit-roles)), and the graphics reset
is followed by a full rewrite of the VC1's state ([host contract section 6](../../platforms/express/host-contract.md#6-what-the-graphics-reset-clears)). The code read (kernel, PROMs, diagnostics) reads a VC1 register to probe the revision,
to save and restore the address pair and `sysctl`, or to read back tables that init stored, so nothing it does depends on a power-on value. The kernel's first act is `sysctl = 1` and the PROM's is `sysctl = 1` under a comment that it disables the interrupt and blacks out the display.

## Byte order

Big-endian host, 4-byte stride ports. [binary] The byte ports (`testreg`, `addrlo`, `addrhi`, `sysctl`) are only ever accessed as a byte at the first (most significant) byte of the word; `command` and `sram` as
half-words at the same position; see [host contract section 12](../../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus) for how a model answers other widths. Inside a half-word write to an internal register
the 16-bit value is the register's value for a 16-bit register, and the high byte is the register for an 8-bit register (VC1 diagnostic mask for the enable word, the divide pair and the auxiliary map). Display-ID table entries and
line tables are 16-bit values with `(x << 5) | id`; the cursor glyph is read most significant bit first (below). Whether the chip is wired for a little-endian host: unknown (no such board).

## Error behaviour

No error register or error interrupt is known: none is read or handled by the software read for this work, and the retrace pulse is the only interrupt. Software-visible oddities: on VC1 revision 1 the SRAM cannot be read back and the divide pair
must be written as one 16-bit value (the diagnostic's own comments, [source]); a read of any port returns the value last written for `addrlo`, `addrhi` and `sysctl`, the revision for `testreg`.
What the chip returns for a read of an unimplemented internal register, for a write to a read-only port, or for an address pair past the SRAM: **Unknown**; would be settled by the VC1 data sheet.
Suggested for a model (not hardware behaviour): log the access and return zero. A table entry that ends the run list early is the display-ID rule above, not an error.

## Timing and ordering

[source], established as the software contract (the chip's own auto-advance is **inferred** from those sequences, as in [Ports](#ports-established)):

- The address pair is set before each register or SRAM access and `command` and `sram` auto-advance it by 2, so a sequence of half-word writes after one pair set fills consecutive registers or SRAM words. The cursor x and y registers are written back to back for this reason, and
  `CUR_YL` only takes effect after `CUR_XL` is written.
- The timing image loads while `sysctl` has bit 0 and bit 1 set (value 3, VC1 function disabled), and the display runs again when software writes the enable value (`0x3c` in the PROM and diagnostics, `0x0c` in the kernel).
- A change of the frame-table pointer (register 0, the cursor-threshold crossing) is deferred to vertical blanking by the kernel through a pending flag; the chip's own latching point is unknown.
- The retrace pulse and the INT2 latch are described in [Retrace interrupt](#retrace-interrupt). The delay from the pixel clock starting to the first retrace: unknown (no capture). The frame rate before software loads a table has no source: the kernel and PROM load the 60 Hz built-in set for monitor codes other than 1, 6, 9 and 14 and the 72 Hz set for 1 and 9 ([monitor codes](#monitor-codes-and-the-kernels-built-in-tables)), so a model should take its retrace period from the table it is given and treat a fixed default as an approximation.
- The pixel clock is started before the timing images load in `Gr2SetMonitor` ([bring-up order](../clock/README.md#bring-up-order) for the board's first start).

## Revision differences

[binary] Revision is `testreg` bit 2 to 0 (the kernel keeps the raw value; the LG1 driver subtracts one). Known values: the Indigo's part reads 2 (inferred from gfxinfo's decode and the captures; no direct read); revision 1 is a value the diagnostics name, with the SRAM read-back and divide-pair defects above, and no board or capture is known to read it (that it is an earlier part is inferred from the diagnostics' comments). The kernel only records the revision and the other software read does not switch on it except the diagnostics, so no other behaviour split is known. Express and Entry boards use the same part with different port sets
(the first section of this page). The data sheet that would list the revisions is not held; Unknown beyond these: would be settled by the LSI Logic VC1 data sheet.

Observed marking: the held photograph of an Express graphics board (assembly 030-8117-001 revision A; Library `photos/bukosek-indigo/express/indigo_express_gr2_with_missing_ge7_front.jpg`, read 2026-12-13) shows the VC1 as
`LSI L1A6654 VC1 REV B`, `SGI 9700835`, date code 9305. A part marked REV B reading 2 fits revision 1 being an earlier REV A (inferred; one board only).

## What the VC2 specification says about the VC1

The Library holds the VC2 specification (the Indy's successor part; `graphics/indy/erikarn-sgi_indy_vc2.pdf`, Rev. 2.0, 17 May 1993, SGI proprietary and confidential banner, a published copy). It is a different chip, so
everything here is a lead for the VC1, **inferred**, never established. It says the VC2's tables in external RAM are "similar to those used in the VC1" (PDF page 2) and, on page 42, lists what changed from the VC1:

- The VC2's external RAM grew to 64 K bytes (32 K by 16 bits); the VC1's was smaller (its size is not given), its table entries sat on byte rather than 16-bit boundaries, and its host registers had other addresses and formats.
- The VC1 had a "special cursor mode", dropped in the VC2: this agrees with the diagnostics' special-pattern cursor mode and the `CUR_MODE` register above.
- The VC1's display-ID frame table carried a line repeat count and its scan-line table a word count, and the frame table was ended by a pointer to its end (the VC2 replaced them with line pointers, end-of-line and end-of-frame flags). That agrees with the `DID_END_EP` register and the count-first line tables here.
- The VC1's video-timing frame table carried a line count per entry (the VC2 uses an end-of-frame flag), which agrees with the `address, lines` records of the frame table above.
- The VC1 cursor position was not relative to a point 31 pixels above and left of the visible area as the VC2's is (the page lists this as a change): so the timing file's x and y cursor adjustments are the VC1's way of doing it.
- Page 17: in VC1 timing tables "a line is always followed by a pointer to itself". The held files agree: each line program ends in the address of the next line's program ([frame table and line programs](#frame-table-and-line-programs)). The VC2's state words differ, so it gives no meaning for the VC1's state bits.

Reset state: the VC2 text does not describe the VC1's, so the reset row stays Unknown.

## Cursor glyph and pixel arithmetic

[source] The PROM's glyph is a 16 row by 16 column arrow stored as two bit images (fill and outline) of 16 rows by two bytes each. Each row is stored in the first half-word of a 32-pixel row, so the glyph occupies the
left 16 columns of a 32 by 32 cell, and **the leftmost pixel is the most significant bit of the half-word**. Plane 0 (the fill) goes to SRAM `0x200` and plane 1 (the outline) 64 half-words (128 bytes) after it; the PROM's load call writes 256 half-words at `0x200` (`0xbfc11e7c` to `0xbfc11e84`, established), twice the 128 the glyph needs, and what the second 128 hold was not decoded (inferred zero padding, harmless since the chip reads only the 128 half-words from register `0x20`). The PROM then
sets cursor colour 1 to red and colour 2 to white in the XMAP5 colour table. So both the PROM and the X server put the foreground (fill) in plane 0 and read it as colour 1, and the background (outline) in plane 1 as colour 2;
the chip's own code for a pixel set in both planes is unknown (the X server's two planes never overlap; the PROM's fill and outline were not compared).

The diagnostics load a 128 byte X logo bit-reversed so column 0 is the high bit of each byte, with the second plane zero: plane 0 alone shows, as colour 1. The special-pattern cursor mode (`CUR_MODE` high byte 1) shows a pattern of `CUR_LY` rows
by `CUR_BX` bytes per row from the cursor SRAM address; crosshair mode (high byte 3) draws a full-screen crosshair; their pixel rules are Unknown and only the diagnostics use them.

Arithmetic with fixed answers ([binary] and [source]): the display-ID column divider is `(w - 1) / 5` over `(w - 1) % 5` for 1280 wide (`0xff04`), `w / 5` over `w % 5` below it (the PROM source calls the 1280 value a software workaround, and the
1025-wide low-resolution diagnostic table `0xcd00` writes the last four pixels); the cursor position is the pointer minus the hot spot plus the timing file's adjustments ([Cursor](#cursor)); a 1024-wide mode is stored as width 1025.

## Software expectations

- **Kernel** (`Gr2Probe`, `_Gr2RegisterInit`, `Gr2SetMonitor`, `Gr2PositionCursor`, the retrace handler): everything in this page's tables and sequences.
- **PROM** (both held PROMs and the 6.5.7 PROM library source): the same init with its own tables, the glyph above, a final `sysctl` of `0x3c`.
- **X server** (`gr2.so`, [binary]): loads the glyph and sets the hot spot by ioctl, builds the display-ID tables (`expvc1ComputeDIDTable`, the routine the [Display IDs](#display-ids) section notes as not read in full) and writes the cursor glyph and the cursor registers itself ([Cursor](#cursor)); it reads two kinds of VC1 state and no other port (a search of all ten members of the listing in `gr2_ddx/asm` for loads at the port displacements from its `+0x70000` base; other base forms are not excluded). `expvc1ComputeDIDTable` reads the SRAM half-words at `0x9f0` (tests bit 4, the interlace flag the driver stores as 16) and `0x9f2` (the width) through the data port with the address pair set to `0x9f0`, and `expBlankScreen` and the cursor routines read `sysctl` and write it back with bits 5:4 changed (`0x30` set to unblank or show the cursor, cleared with mask `0xcf` to blank). Nothing reads `testreg`, `addrlo`, `addrhi` or `command`. Established as stores and loads [binary]; that bits 5:4 are the cursor logic and display bits is the same reading as the PROM's `0x3c`.
- **Standalone diagnostics** ([source]): read every internal register back through the width masks, test the SRAM by half-word patterns (0, 0x5555, 0xaaaa, 0xffff; the full test walks addresses 0 to 0xffff, the short test starts at
  0x8000), and load the timing and display-ID tables for a high-resolution, low-resolution and interlaced mode. Those tables point every line at the default line table and give the last visible line (and, interlaced,
  the one before it) the dummy-ID table.
- **Linux and NetBSD**: NetBSD's `grtwo.c` touches the VC1 only for the console cursor: it writes the position registers through
  `command` and toggles the cursor-display bit of `sysctl`; its glyph set-up is compiled out and its revision read is commented out,
  so it relies on the PROM's init ([public]). Linux only identifies the board (`ip22-gio.c`) and has no Express display driver.
- **gfxinfo**: its decode of the revision and monitor names is the only other reader known.

## Errata and driver workarounds

All [source] or [binary]; the cause in each case is the vendor's comment only, not a datasheet:

- The last screen line's display-ID table carries four extra zero entries (and the count is raised by 4); a PROM comment calls it a VC1 bug (see [Display IDs](#display-ids)). The kernel, PROM, diagnostics and X server all do it.
- The divide pair `(1279 / 5) << 8 | (1279 % 5)` is called a software workaround for the last pixels of a 1280-wide line.
- On revision 1 the divide pair must be one 16-bit write and the SRAM cannot be read.
- The cursor's left-edge workaround: a pointer whose left edge is under 32 pixels uses the standard frame table and the position adjustment, otherwise the cursor's own frame table; see [Cursor](#cursor).
- `CUR_YL` and the other second registers of a pair only latch after their first is written.

## Board wiring

[binary] [source] The retrace pulse reaches INT2 as GIO line 2 (local 1 bit 7, cleared through INT2 port bit 3; [Retrace interrupt](#retrace-interrupt)). The chip's SRAM is outboard and reached only through the address pair. The per-pixel display ID goes to the
XMAP5 chips ([xmap5](../xmap5/README.md)); the cursor reaches them as a code that picks one of their cursor colour entries (inferred from the colour-table writes above, not read from a schematic). The pixel clock is on the [clock](../clock/README.md) page.
Observed on the held photograph of the graphics board (030-8117-001 revision A): next to the VC1 sits one Paradigm `PDM41256LA15SO` static RAM (U2), the only SRAM beside it, so that is the VC1 SRAM (inferred; the traces are not followed). The part number says 256 kilobits, which would be 32 K bytes (organisation not checked against a datasheet); the VC2 specification says the VC1's RAM was below 64 K bytes (above), consistent with that. The X server's second display-ID table area is placed downward from `0x8000`, which is consistent with 32 K bytes (inferred). Unknown: the exact size and which address lines are wired; would be settled by the part's datasheet and the Express board schematic, neither held. The ports sit at `+0x6c040` to `+0x6c058` in the graphics window, 4-byte stride, set by the board's decode
([host contract](../../platforms/express/host-contract.md)).

## Routines

Each routine is from the IRIX 6.5 base set or the 4.0.5D PROM; all offsets are in the named object. The IP22 copies of
`Gr2LoadVC1SRAM` and `Gr2FillVc1Shadow` are the same code as the IP20 ones.

- `sub_bfc0ed5c` in `firmware/ip20prom-070-8116-004-4.0.5D.bin()` at 0xbfc0ed5c
  **Established.** The PROM's register init. It pulses INT2 `0xbfb801df` bit 3, calls `0xbfc0e9d4` for the DACs at `+0x6c0a0`,
  `0x6c0c0` and `0x6c0e0`, writes 1 to `sysctl`, loads the four timing images by the monitor code's low three bits (1: 122, 25, 128,
  25 half-words; 6: none; others: 165, 24, 163, 24), builds 1024 display-ID frame entries of `0x1400` (the last `0x1404`), sets
  registers `0x00` = `0x900`, `0x14` = 0, `0x40` = `0xb00`, `0x42` = `0x1300`, `0x44` = `0xff04`, `0x60` = 0, loads 256 half-words of
  glyph at `0x200` and ends with `sysctl` = `0x3c` (`0xbfc0f140`).
- `_Gr2CreateDummyDID` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2.o)` at 0x2630
  **Established.** Reads the line table at the given SRAM address (count, then that many entries, through the data port at `0x2674`
  and `0x26b8`), cuts the list before the first later entry whose x is 0 or not below the screen width, appends four zero entries,
  adds 4 to the count, stores the table with `Gr2LoadVC1SRAM` at the requested place (or computed from a negative argument; if it
  would pass `0x8000` or fall below `0x1400` it keeps the table address found at `0x12fe`) and writes that address into the caller's
  frame-table slot.
- `_Gr2CreateDummyDID` in `usr/cpu/sysgen/IP22boot/gr2.a(gr2.o)` at 0x2b50
  **Established.** The IP22 copy of the same builder, with one addition: when board-record byte 45 is `0x82` (flat panel) it takes
  768 rather than 1024 lines, so the fallback slot read at `0x2ccc` and `0x2d70` is `2 * 768 + 2814` = `0x10fe` instead of `0x12fe`.
- `Gr2LoadVC1SRAM` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2_init.o)` at 0x614
  **Established.** Writes the high byte of the SRAM address to `+0x6c054` and the low byte to `+0x6c050`, then stores the given count
  of half-words from the source buffer, one per store, to the data port `+0x6c048` (`0x630` to `0x648`).
- `Gr2FillVc1Shadow` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2_retrace.o)` at 0x8e0
  **Established.** With interrupts masked (`splhi` to `splx`) it reads `addrlo` and writes it straight back (`0x914`, `0x91c`), reads
  `addrhi` and stores the joined 16-bit pair at shadow offset 4, the `sysctl` byte at offset 6 and its second argument at offset 8.
- `Gr2SetCursorHotspot` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2_retrace.o)` at 0xce4
  **Established.** Stores the hot spot at board-record offsets `0x8c` and `0x90`, recomputes the position (y gains the clamped
  `pointer y + height - 1024` term at `0xd34`) and, unless a crossing of the 32-pixel threshold on a screen over 1025 wide must wait
  for retrace (pending flag at offset `0x314`), writes registers `0x22` and `0x24` from address `0x22` and restores the address pair.
- `Gr2SetCursorHotspot` in `usr/cpu/sysgen/IP22boot/gr2.a(gr2_retrace.o)` at 0xd7c
  **Established.** As the IP20 routine, except that for monitor code `0x82` (byte 45 of the board record, test at `0xdd0`) the y
  correction is the pointer y itself, clamped at 0 (`0x1040`).
- `Gr2TpInit` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2_tport.o)` at 0x0
  **Established.** An empty routine, two instructions (`jr ra`, `nop` at `0x4`): the IP20 text port has no panel set-up and no
  VC1 access.
- `Gr2TpInit` in `usr/cpu/sysgen/IP22boot/gr2.a(gr2_tport.o)` at 0x0
  **Established.** Finds the board record through `gr2_base2index` and, when its byte 45 is `0x82` (`0x3c` to `0x44`), sets the
  flag byte that makes the text port add 256 to y. It touches no VC1 port.
- `Gr2TpCmov2i` in `usr/cpu/sysgen/IP20boot/gr2.a(gr2_tport.o)` at 0x2ec
  **Established.** Spins while bit 0 of INT2 `0xbfb801c3` is set (FIFO level), then stores x at window offset `0x40658` and y at
  `0x4077c`: a current-position FIFO command, no VC1 access.
- `Gr2TpCmov2i` in `usr/cpu/sysgen/IP22boot/gr2.a(gr2_tport.o)` at 0x800
  **Established.** The IP20 routine with 256 added to y when the panel flag is set (`0x820`) and the FIFO level read from the INT2
  copy chosen by `is_ioc1` (`0x1fbd9880` or `0x1fbd9000`).
- `GfxProto` in `usr/cpu/sysgen/IP20boot/gfx.o` at 0x1610
  **Established.** Dispatches a stream message by its first word: type 102 or `0x53485149` calls board-table slot `+0x18` with
  message words 1 and 2 (`0x16a4`) and replies with byte 138 set when it returns nonzero; `0x53484d51` stores two half-words at the
  screen record's offsets 24 and 26 and replies `0x514d4853`; anything else is logged and freed.
- `RRM_LoadDisplayMode` in `usr/cpu/sysgen/IP20boot/rrm.o` at 0x2d40
  **Established.** Returns 22 when the pane has flag bit 3 set or the display ID is negative or not below the count at board offset
  52. Otherwise calls the board's slot `+0x50` with the ID and mode word (`0x2dd4`), keeps the request's flags word in the per-ID
  table at offset 56, and on a result of 1 invalidates the pane's rendering node, calling slot `+0x4c` if that returns 0. It writes no VC1 port.
- `rrmAllocPcxid` in `usr/cpu/sysgen/IP20boot/rrm.o` at 0x2fbc
  **Established.** Hands out a rendering-context slot, not a display ID: with one slot it returns the word at offset 4; else it moves
  the context to the tail of a least-recently-used list (links at `+0x40` and `+0x44`) or takes a free slot from the array at offset
  16, stealing the oldest when none is free (`0x30f4`). The slot number is kept at context offset `0x38`.
- `expValidateSwapbuf` in `usr/lib/X11/dyDDX/gr2.so` at 0x5ef52ed4
  **Established.** Sends ioctl 1012 with three words from the window (`0x5ef52f20`), bumps `globalSerialNumber` (wrapping above
  `0x10000000`) into the window at offset `0x14`, and on first use sets bit 3 of the window record's byte 4 and clears bit 3 of byte
  5. It reads and writes no VC1 port.
- `expBlankScreen` in `usr/lib/X11/dyDDX/gr2.so` at 0x5ef56594
  **Established.** With a zero argument it writes `0xff` to register 4 (read mask) of all three Bt457s and sets `sysctl` bits 5:4
  (`0x5ef56638`); with a nonzero one it clears those bits (`0x5ef565ec`) and writes read mask 0. It does nothing if a screen-private
  flag is already set.
- `expvc1ComputeDIDTable` in `usr/lib/X11/dyDDX/gr2.so` at 0x5ef583b8
  **Inferred.** Reads SRAM `0x9f0` and `0x9f2` (interlace bit `0x10` at `0x5ef58418`, width), turns the window records' box lists into
  per-band line tables of `(x << 5) | id` with four extra entries in the count, and writes their addresses into the frame table at
  `0xb00 + 2 * y`. It alternates between an area growing up from `0x1400` and one growing down from `0x8000` on a flag at
  screen-private offset `0x350` (`0x5ef58ac4`). Reviewed to these points only; the loops between them were not traced.
- `expRealizeCursor` in `usr/lib/X11/dyDDX/gr2.so` at 0x5ef60be4
  **Established.** Builds the 256-byte two-plane glyph from the X source and mask bitmaps (`source & mask` at offset 0,
  `~source & mask` at 128), as described under [Cursor](#cursor); it allocates with 16 and 256 byte requests at `0x5ef60c24` and
  `0x5ef60c48` and touches no port.
- `expInstallCursor` in `usr/lib/X11/dyDDX/gr2.so` at 0x5ef60e70
  **Established.** Sets the address pair to `0x0a00`, streams 128 half-words of the glyph to the data port, writes register `0x26` = 0
  and register `0x20` = `0x0a00` through the command port, then issues ioctl 15003 (`0x5ef60f48`) with the two hot spot half-words.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Internal registers](#internal-registers) |
| reset values | Unknown: the VC1's own power-on contents; would be settled by the LSI Logic VC1 data sheet (not held); hardware-only, no board read proposed |
| bring-up sequence | [Init](#init-kernel-_gr2registerinit-gr2_inito-0x7a8-prom-0xbfc0ed5c) |
| interrupts | [Retrace interrupt](#retrace-interrupt) |
| DMA and descriptor formats | [Frame table and line programs](#frame-table-and-line-programs): the chip reads its own tables from its SRAM, the CPU stores them word by word, and the display-ID tables are under [Display IDs](#display-ids); there is no bus mastering |
| byte order | [Byte order](#byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | [Cursor glyph and pixel arithmetic](#cursor-glyph-and-pixel-arithmetic) |
| algorithms | [Display IDs](#display-ids) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Cold read

Last read at d26bef2537b8 on 2026-12-28, against `hw/display/sgi-gr2.c` and the GR2 QEMU manual page: the frame period and retrace share
are answered above; 2 hardware-only items remain.

Hardware-only:

- The VC1's power-on contents (registers, `sysctl`, address pair, SRAM).
- Whether the retrace status and pulse run before software loads timing tables, and while `sysctl` bit 0 is set. The model's 60 Hz
  default before a table is loaded is an approximation.

Also open, and not needed to model the chip: what the line-program state bits drive, the `ccir60.u` rate, the registers no
software writes, and which display ID the X server gives each window ([open questions](../../questions/vc1-express.md)).

Where the model differs from this page (model work, not open questions):

- The retrace period comes from the monitor code, and an interlaced or loaded file keeps the previous one. The
  [timing tables](#frame-table-and-line-programs) give it for any file.
- The retrace status is high for 40 of 1065 lines whatever the timing; `60hz.u` has 41 lines outside the picture, `72hz.u` 40.
- The retrace pulse ignores `sysctl` bit 0 ([retrace interrupt](#retrace-interrupt)).
