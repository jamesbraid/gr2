# VC1 on the Express board: timing, cursor and display IDs

The Express-side port set, init and monitor-load sequences for the VC1, the chip that generates the video timing, the hardware
cursor and the per-pixel display ID. The Entry (LG1) board's use of the same part is on the newport repository's `devices/vc1`
page (the newport repository); this page does not repeat it and notes only where Express differs. Registers are in
[registers.toml](registers.toml).

Labels: **established**, **inferred**, **unknown** ([AGENTS.md](../../AGENTS.md)). Source classes: **[public]** (published docs and
public NetBSD `grtwo.c`/`grtworeg.h`), **[binary]** (shipped IRIX 6.5 `gr2.a` members `gr2_init.o`, `gr2.o`, `gr2_retrace.o`,
the `usr/gfx/ucode/GR2/vof` timing files, PROMs `070-8116-004` 4.0.5D and `070-8116-005` 4.0.5G), **[vendor-derived]** (upstream
`VC1.h`; hypothesis only). Offsets are from the graphics window base. Nothing was read on a board.

## Chip identity

[public] Elan Graphics Technical Report section 2.1: VC1 is a 50,000 gate, 50 MHz design providing "video timing control for the
output monitor, run-length encoded windowing tables, and the cursor"; section 4.4.1: a 32 by 32, three-colour cursor glyph, a
window display ID per pixel in a run-length table, up to 32 window styles, and these monitor types: 72, 60 and 30 Hz at 1280 by
1024; 72, 60 and 30 Hz at 1024 by 768; NTSC and PAL unencoded; 120 Hz stereo at both sizes. Same chip as the Entry board's
`L1A6654 VC1` (newport page). VC1 revision: [binary] addrhi 0, addrlo 5, read `testreg`, keep bits 2:0 (`Gr2ProbeVC1`,
`gr2_init.o` `0x148`; PROM `0xbfc0ed2c`). Unlike LG1 the driver stores the raw value (no subtract one). What a part returns: unknown.

## Ports (established)

Seven ports on a 4-byte stride from `+0x6c040`: `command` (half-word), `xmapmode` (never touched, unknown), `sram` (half-word),
`testreg` (byte, read-only), `addrlo`, `addrhi`, `sysctl` (bytes). `command` and `sram` auto-advance the 16-bit address pair by 2 per
half-word (inferred from sequences: `Gr2LoadVC1SRAM` sets the pair once and streams up to 1024 half-words; the cursor x then y
writes land at 0x22 then 0x24 with one address set). `addrlo`, `addrhi` and `sysctl` read back what was written (the retrace
shadow reads all three, `Gr2FillVc1Shadow`). The pair addresses either an internal register (small numbers, through `command`) or the
external SRAM (through `sram`); they are different windows selected by which port is used, not by the address.

Differences from LG1 (newport page): LG1 uses a selector and byte data with a "GO" alias; Express has a direct port per window and
half-word data; SRAM addresses are byte addresses here as there; the cursor glyph is at SRAM `0xa00` (kernel; PROM `0x200`) rather
than `0x3000`; the display-ID tables are half-word lists, not byte records (below).

## Every access to the five working ports

One row per port, read from the IRIX 6.5 base set's `IP20boot/gr2.a` (`gr2_init.o`, `gr2.o`, `gr2_retrace.o`; `.text` offsets, whole routines). Writes to an internal
register go through `addrhi:addrlo` then `command`; SRAM goes through the same pair then `sram`.

| Offset | Access | What is written or read, and when | Source | Grade |
|---|---|---|---|---|
| `+0x6c040` | half-word write | The value of the internal register the address pair names. `_Gr2RegisterInit` sets register `0x26` to 0 (`0x854`), register 0 to `0x800` or `0x900` by width (`0xa00`, `0xa08`), `0x14` to 0 (`0xa30`), `0x40` to `0xb00` (`0xa3c`), `0x42` to `0xb00` plus twice the height (`0xa40`), `0x44` to `0xff04` (`0xa48`) and `0x60` to 0 (`0xa58`); `initGr2Cursor` sets `0x20` to `0xa00` and `0x22`, `0x24`, `0x26` to 0 (`0xb5c` to `0xb6c`; the cursor y rule that `Gr2PositionCursor` applies later is in gr2 commits `10ff2ae` and `5c80099`); `Gr2SetMonitor` rewrites registers 0, `0x14` (`0x2000` for an interlaced file, else 0), `0x40` and `0x44` for the new mode (`0x2b0c`, `0x2b34`, `0x2b44`, `0x2bd0`, `0x2cf8`, `0x2d0c`, `0x2c44`, `0x2eb8`). Register `0x44` holds `(w / 5) << 8 \| (w % 5)` for a width `w` below 1280 and `(w - 1) / 5` the same way for exactly 1280, which gives `0xff04`. | `gr2_init.o`, `gr2.o` | established for the values, inferred for what each register means |
| `+0x6c048` | half-word write and read | The SRAM data port. `Gr2LoadVC1SRAM` streams a timing image to it, one half-word per store, after setting the pair (`0x624`, `0x62c`, loop `0x634` to `0x648`); `_Gr2RegisterInit` stores 0 and then the width at SRAM `0x9f0` and `0x9f2` (`0x860`, `0x868`); `Gr2SetMonitor` reads SRAM `0x9f0` back to remember the old interlace word (`0x2c88`) and stores 16 and the new width there (`0x2ca8`, `0x2cb0`); `_Gr2CreateDummyDID` reads display-ID words at SRAM `0x12fe` (`0x2790`, `0x2810`) and at a computed address (`0x2674`, `0x26b8`). | `gr2_init.o`, `gr2.o` | established |
| `+0x6c050` | byte write and read | Low byte of the address pair, 0 to 255, written before every register or SRAM access (`Gr2ProbeVC1` writes 5 at `0x158`; `Gr2SetMonitor` writes `0xfc` for SRAM `0x12fc` at `0x2f3c` and `0xf4` for `0x9f4` at `0x2f78`). `Gr2SetMonitor` reads it first and writes it back last (`0x2948`, `0x2d60`), restoring the pair it found; `Gr2FillVc1Shadow` reads it into the shadow (`gr2_retrace.o` `0x914`). | `gr2_init.o`, `gr2.o`, `gr2_retrace.o` | established |
| `+0x6c054` | byte write and read | High byte of the address pair. Written 0 for the internal registers and SRAM below `0x100`, 9 for the interlace, width and `0x9f4` words (`Gr2SetMonitor` `0x2c80`, `0x2f74`), 18 for the display-ID tail at `0x12fc` and `0x12fe` (`0x2f38`, `0x2788`). Saved and restored by `Gr2SetMonitor` (`0x295c`, `0x2d58`) and shadowed by `Gr2FillVc1Shadow` (`gr2_retrace.o` `0x920`). | `gr2_init.o`, `gr2.o`, `gr2_retrace.o` | established |
| `+0x6c058` | byte write and read | The system control byte. `_Gr2RegisterInit` stores 1 first (`0x848`) and `0x0c` last (`0xa68`). `Gr2SetMonitor` saves it (`0x2944`), stores 3 while it loads the timing image (`0x296c`), then writes the saved value with bit 6 clear and clears bits 1:0 (`0x2d38`, `0x2d50`). `Gr2AdjGenlock` saves it (`0x30a8`), clears bit 6 while it reprograms the clock (`0x30d0`, `0x3128`), stores 3 during its two SRAM loads (`0x3268`) and restores the saved value with bit 6 set (`0x30ec`, `0x321c`), so bit 6 means genlock is on. | `gr2_init.o`, `gr2.o` | established for the stores, inferred for bit 6 |

## Init (kernel `_Gr2RegisterInit`, `gr2_init.o` `0x7a8`; PROM `0xbfc0ed5c`)

All established, in order:

1. Pulse INT2 port register `0x1fb801df` bit 3 (clear, then set): the retrace interrupt latch clear (chips interrupts page).
2. Initialise the three Bt457 DACs ([bt457](../bt457/README.md)).
3. `sysctl = 1`, `addrhi = 0`, `addrlo = 0x26`, `command = 0` (internal register 0x26, cursor mode); `addrhi = 9`, `addrlo = 0xf0`,
   `sram = 0` (interlace half-word at `0x9f0`), then `sram = width` (at `0x9f2`; width from the probe: 1280, or 1024 for monitor code 6).
4. Load timing images by monitor code (next section) with `Gr2LoadVC1SRAM(addr, image, count)`: set `addrhi:addrlo` to the SRAM
   address, then write `count` half-words to `sram`.
5. Set register 0 (`VID_EP`) to the frame table pointer: `0x800` if the width is below 1026, else `0x900`.
6. Build the display-ID tables (below), set register `0x14` to 0, `0x40` to `0xb00`, `0x42` to `0xb00 + 2 * height`, `0x44` to `0xff04`,
   `0x60` to 0.
7. `initGr2Cursor`: write 256 zero bytes at SRAM `0xa00` (128 half-words), then register `0x20 = 0xa00` and three zero half-words
   (registers `0x22` x, `0x24` y, `0x26` mode).
8. `sysctl = 0x0c`, then the XMAP5 init ([xmap5](../xmap5/README.md#initialisation-as-shipped)).

The PROM matches except its own tables (its monitor code 1 image sizes are 122, 25, 128, 25 half-words; others 165, 24, 163, 24;
the data are in the PROM, not in `.u` files), a cursor glyph at SRAM `0x200` (256 half-words), a final `sysctl` of `0x3c` (adds the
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
file, all others are 60 Hz 1280 by 1024. The probe sets the screen to 1024 by 768 only for code 6 (revision below 4) and 1280 by 1024
otherwise. Which physical monitor each code means: unknown (no document ties code to monitor).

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

Files are 2176 bytes. The built-in sets are exactly `60hz.u` and `72hz.u`. The files held (extracted from the IRIX 6.5 media, sizes
in [references/binaries.md](../../references/binaries.md)):

| File | Size | Interlaced | Cursor x/y adj | Format id | Selector | Rev 4+ clock bytes |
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

(All established as bytes, read in full. A 1024-wide mode is stored with width 1025. The `00 10`/`00 20` leading bytes of the
revision 4 clock stream track progressive versus interlaced; meaning inferred.) 120 Hz stereo and the 1024 by 768 60 and 72 Hz
files named in the TR are not among the files held; the held `iris3k.u` and `presenter.u` are 1024-class.

`Gr2SetMonitor` sequence, [binary]: blank the screen (`Gr2BlankScreen`, arg 1); save `sysctl` and the address pair; `sysctl = 3`;
send two FIFO commands to the HQ2 (token 108 then height - 1 at `+0x40008`, outside this page's scope); wait for HQ2 status bit 0;
start the pixel clock ([clock](../clock/README.md)); set register 0 to `0x800` or `0x900` (see the cursor rule below); load the four
images; register `0x14 = 8192` for a loaded file; update the board record width, height, format id and cursor adjustments;
register `0x44 = ((w-1)/5) << 8 | ((w-1)%5)` for width 1280 (`w/5, w%5` below 1280, untouched above); SRAM `0x9f0` = 0 or 16 (progressive
or interlaced file) then width at `0x9f2`; rebuild the display-ID tables; restore `sysctl & ~0x43` and the address pair; unblank.

### Frame table and line programs

Frame table entries, established as bytes and as a shape: a header byte (4 for the 1280 files), then 3-byte records
(line count, 16-bit line-program address in the first list), ending with `ff ff`. The 60 Hz table decodes as 41 lines at `0x5c`, 3 at `0x0`,
2 at `0x2f`, 1 at `0x5c`, 34 at `0xbe`, 1 at `0xf1`, eight records of 126 lines at `0xf1`, 15 at `0x185`; the program addresses fall on
line-program boundaries. **Unestablished**: the line-count total (1105 for 60 Hz; 72 Hz sums to 1101 up to the 15-line record and 1103 with its two trailing one-line records) does not match a conventional
1066 or 1072 line total, so whether the field is a count, a count minus one or a repeat is unknown, and the line-program word
encoding (the images are 237 and 200 half-words) is **unknown**. [vendor-derived] `VC1.h` proposes a word layout (duration, sync bits,
end-of-line flag); no binary evidence confirms it. A QEMU model can skip timing programs: pick width and height from the loaded
file or monitor code and generate frames at the nominal rate (approximation; needs the stated limitation).

## Display IDs

[binary] `_Gr2RegisterInit`, `_Gr2CreateDummyDID` (`gr2.o` `0x2630`):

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
  `[1, 0]` for the lines and `[5, 0, 0, 0, 0, 0]` for the last one under a comment that blames a VC1 bug and asks for four dummy IDs ([source] `stand/arcs/lib/libsk/graphics/EXPRESS/gr2_init.c`,
  `Gr2RegisterInit`); the diagnostic's table builder copies the last line's runs, adds 4 to the count and appends four zero pairs ([source] `stand/arcs/ide/fforward/graphics/EXPRESS/db.c`,
  `gr2_setdid` and the low-resolution table code); the kernel does it in `_Gr2CreateDummyDID` ([binary] IRIX 5.3 `IP20boot/gr2.a` `gr2.o` `0x10002c50`, count store `0x10002d74` to `0x10002d78`,
  zero fill `0x10002d54` to `0x10002d70`); and the 5.3 X server does it for line 1023 (observed in a model run of the guest: `[5, 0x0003, 0, 0, 0, 0]` with no window at the
  bottom edge and `[7, 0x0003, 0x45c6, 0x8e43, 0, 0, 0, 0]` with one, the three real runs being x 0 ID 3, x 558 ID 6 and x 1138 ID 3). So **the count on the last line includes the four
  zero entries; on other lines it does not.** The vendor's reason is only the comment (a VC1 bug); the mechanism is unknown.
  What the chip does with those four entries is not read from anything. The software says three things about them: they are counted, so the chip reads them; they are
  zero, so x does not rise; and the kernel's builder, when it reads a table back to extend it, **cuts the run list before the first entry after the first whose x is 0 or is not below the screen width**
  (`_Gr2CreateDummyDID` `0x10002cf4` to `0x10002d44`), i.e. it treats an entry whose x does not increase as the end of the real runs. A decoder that applied the four
  zeros as runs "from x 0, ID 0" would blank the last line from pixel 0, which no shipped software intends.
  **What the model must do:** read a line's entries up to the count, but stop at the first entry (after the first) whose x is not greater than the previous entry's x (or is at or past the width), and
  let the last real run's ID continue to the end of the line; a table `[5, 0x0003, 0, 0, 0, 0]` reads as ID 3 across the whole line. That stop rule is an approximation of the chip (inferred from the
  kernel's scan and the trailers, not measured); it is discriminated by the table above and by `[7, 0x0003, 0x45c6, 0x8e43, 0, 0, 0, 0]`, which must read ID 3, then 6 from x 558, then 3 from x 1138 to the end.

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
- The PROM text port does the same with its own pair (`tp_ptr_x_hot`, `tp_ptr_y_hot` in the IRIX source's `gr2_tp.c`): x = pointer x minus the hot spot, y = pointer y minus the hot spot.

Register values, in the kernel's words: x register = pointer x minus hot x, plus the timing file's x adjustment; y register = pointer
y minus hot y, plus the timing file's y adjustment, plus the clamped term `max(0, pointer y + height - 1024)` (see below). The adjustments
come from the timing file (table above); the 60 Hz file carries 250 and 35, `72hz` 240 and 34, `iris3k` 150 and 39. They convert screen
coordinates into the VC1's video-timing coordinates (the origin is the start of the line and of the frame, not the first visible pixel),
which is why they differ per timing file. On a screen wider than 1025 the x adjustment applies only while the glyph's left edge is under
32 (`CURSOR_X_THRESHOLD`) and register 0 holds `0x800`; at or beyond 32 register 0 holds `0x900` (the frame table built for the cursor)
and no x adjustment is added. The PROM does exactly this split in `gr2_tp.c`: below 32, add the offset and use the standard frame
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
shipped consumer reads the colours or the plane order, and the plane-to-code and code-to-index order are the chip's. The PROM's own glyph at SRAM `0x200` (256 half-words, twice the kernel's size) was not decoded.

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
  panel picture is rows 256 to 1023 the copy routine must add the offset itself (GE routine 201, not decoded for this), and for a short CRT the PROM's 1024 would be wrong.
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
   value written while tables load has it set. The IRIX 6.5.7 PROM library (`stand/arcs/lib/libsk/graphics/EXPRESS/gr2_init.c`) writes
   `0x1` under a comment that says it disables the interrupt to the VC1 and blacks out the display, and the diagnostic video-timing
   routines (`stand/arcs/ide/fforward/graphics/EXPRESS/db.c`) name `0x3` "disable interrupt and VC1 function" and `0x3c` "enable".
   So bit 0 is an active-high **disable** for the VC1's vertical interrupt: set masks it, clear lets it through. This answers the
   earlier puzzle of an interrupt arriving with the kernel's final `0x0c`. Grade: established for the values [binary]; the polarity
   rests on the source comments [source], so inferred as a hardware statement. Bit 1 is set together with bit 0 in the same two
   places (`0x3`) and is read as the timing-generator or video-output disable: inferred, no code writes it alone.
3. **The latch.** The pulse is a latch in INT2 local 1 bit 7 that stays set until the host pulses INT2 port bit 3 low and high
   (`0xbfb801df`); the live vertical status is bit 0 of `0xbfb801d3`, which **reads 1 during vertical blanking and 0 while lines are scanned out**
   ([source] the diagnostics' comments, [binary] the kernel handler and both PROMs; the evidence and the numbers are on the chips repository's
   `devices/int2` page, section "Vertical-blanking status in VME status bit 0"). `Gr2RetraceHandler` polls it up to ten times at 1 microsecond for a 1 before it
   touches XMAP5, and the 4.0.5G PROM's power-on test spins on it without a bound (0, then 1), so it must change every frame (routing in the chips repository's
   `platforms/ip20/interrupts.md`; [host contract section 5](../../platforms/express/host-contract.md#5-board-outputs-to-int2)). Whether it still toggles while `sysctl` bit 0 is
   set is unknown (the PROM waits were not traced for the `sysctl` value they run under).

The PROM leaves `sysctl` at `0x3c` (bit 0 clear) but does not unmask the INT2 bit, so the latch sets every frame and nothing is taken.

For a QEMU model: while `sysctl` bit 0 is clear (and the timing generator runs), set the INT2 local 1 bit 7 latch once per frame at
the start of vertical retrace and, in the same instant, raise INT2 VME status bit 0 for the blanking interval; clear the latch only on the INT2 port bit 3 pulse;
let the INT2 mask decide whether the CPU is interrupted.
A qtest can write `sysctl = 1`, confirm no latch sets across a frame, write `0x0c`, and confirm it sets again.

## Status

Established: ports and offsets, address-pair behaviour, SRAM map for the loaded images, init and `Gr2SetMonitor` sequences, the
two built-in images, the timing-file layout and contents of the 14 held files, DID table shapes, cursor register sequence.
Inferred: monitor code meaning, sysctl bit roles other than bits 0 and 5, glyph plane layout. Unknown: line-program format, line-count
semantics, cursor colour location, `xmapmode` port, reset values.
