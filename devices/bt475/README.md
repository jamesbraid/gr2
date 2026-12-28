# Bt475 and Bt477: datasheet only, fitted to no listed Express video board

The repository holds the Brooktree Bt475/Bt477 datasheet (`docs/Brooktree_Bt475_477.pdf`, revision J; the 1991 Brooktree product databook in the Library, `graphics/brooktree-1991-product-databook.pdf`, PDF pages 737 to 762, is an older revision of the same datasheet). No shipped Indigo or Express binary reads
or writes such a part: the IP20 driver and both PROMs address only the three Bt457 windows ([bt457](../bt457/README.md)), and the
Indy XZ board schematic (`VB-3_Schematic.pdf`) shows three BT457 and no BT475. The Entry (LG1) board uses a separate colour map
documented in the newport repository's `devices/bt479`. SGI's parts lists for the Express video boards VB1, VB1.1, VB1.2, VB2, VB2-XSM and VB3 name three Bt457 RAMDACs, one Bt438 clock generator and no other RAMDAC, so the part is **not fitted** to any of them ([is it on an Express board](#is-it-on-an-express-board)). None of this is needed to model the Express display path.

Also searched as: Bt475, Bt477, BT475, BT477, Brooktree RAMDAC, PS/2 power-down RAMDAC, triple DAC, Bt471-compatible, Bt479 (NetBSD's name for the
triple DAC at `+0x6c060` and `+0x6c080`; the Bt479 itself is a different part, see the newport repository).

Labels: **established**, **inferred**, **unknown**. **[public]** is the datasheet; **[vendor-derived]** is a vendor parts list or a schematic of another board. Nothing was read on a board.

## Is it on an Express board

**No, on every Express video board in SGI's parts lists** (established, [vendor-derived]). The lists for VB1 (`030-8061-001`), VB1.1 (`030-8093-001` and `-002`), VB1.2 (`030-8113-001`), VB2 (`030-8105-001` to `-006`), VB2-XSM (`030-8125-001` and `-002`) and VB3 (`030-8235-001` and `-002`) each name three Bt457 RAMDACs, one Bt438 clock generator and no other RAMDAC, and no parts list on the same CD names a Bt475, Bt477 or Bt479 (OASIS III 2.1.1 CD, March 1995, `parts/boms/<part number>`; Library `irix-mirrors`, `jrra.zone/sgi/tar/`). A board revision issued after that CD is not covered.

Other evidence agrees. No IP20 driver object or PROM image stores to `+0x6c060` or `+0x6c080`, which NetBSD's map gives to a Bt479 pair; the IRIX Express standalone code and diagnostics name only the Bt457; the Indy XZ schematic shows no such part. A photograph of a VB1.1 board (`030-8093-002` revision D; Library `photos/bukosek-indigo/express/indigo_express_vb1_front.jpg`, read 2026-12-13) shows three Bt457KPJ135, one Bt438KPJ and no other DAC (established for that board).

## Bt479 and the windows NetBSD gives it

NetBSD's memory map lists a "Bt479 triple DAC" read window at `+0x6c060` and write window at `+0x6c080`. The Bt475, Bt477 and Bt479 share one MPU interface (separate read and write strobes plus select inputs RS2 to RS0, [public] datasheet Table 1), so a read window and a write window of 0x20 bytes each fit eight registers at a four-byte stride, with the
selects on host address bits 4:2 (inferred). That fits the Indy XZ video board's decoder, which gives devices 3 and 4 to "Bt479 read" and "Bt479 write" strobes (VB-3 sheet 23, [vendor-derived] and another board: [host contract](../../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)). No Indigo software touches those windows.

The Bt479 itself (Brooktree 1991 product databook, Library `graphics/brooktree-1991-product-databook.pdf`, printed pages from 4-481, PDF pages 763 to 796; pages 763 to 770 read, datasheet revision E, "Preliminary Information") is a 1,024-entry by 24-bit palette with a 16-window priority encoder that picks one of
sixteen 4-bit palettes, sixteen 6-bit palettes, four 8-bit palettes or the single 10-bit palette, plus 15 overlay colours, a flood colour and per-window coordinate registers reached through the control-register window. It uses the same RS2 to RS0 truth table as the Bt475/477 with an
extra "control registers" selection (110), and with its 479/471 pin low it acts as a Bt471 and ignores the control registers. Its behaviour on the Entry board is in the newport repository's
`devices/bt479` page; none of that is known to apply to an Express board.

## Datasheet facts

[public], established as facts about the part, kept in [registers.toml](registers.toml) so a later finding can be checked against them.

- Triple 6-bit DAC (Bt475, 256 x 18 palette, 15 overlay colours) or triple 8-bit DAC (Bt477, 256 x 24). The MPU port has three select inputs RS2 to RS0 and an eight-bit data bus, D0 least significant. Table 1:
  000 address register (write mode), 001 palette data, 010 pixel read mask, 011 address register (read mode), 100 address register (overlay write mode), 101 overlay data, 110 command register, 111 address register (overlay read mode).
- One palette or overlay access is three byte cycles, red then green then blue; the entry is written on the blue cycle and the address then advances. Writing the address register in a read mode copies that entry into the RGB registers and increments the address; after each blue read cycle the next entry is copied and the address increments again, so the register reads back one ahead of the entry being read (inferred from that sequence). The MPU may read the address register at any time without changing its contents or the read or write mode, and may access the pixel read mask at any time. The address register
  has two hidden modulo-three counter bits, cleared by a write to the address register but not by a read. Palette addresses wrap 255 to 0; overlay addresses ignore the upper four bits (colours 1 to 15, address 0 reserved). A Bt475 or Bt477 with the 475/471 pin low
  behaves as a Bt471: six-bit data on D5:0, command register disabled; with it high the command register is available. In six-bit mode D7:6 read as zero.
- The Bt457's scheme is different (two selects C1 and C0 plus an in-chip control register address, one byte per colour chip): do not substitute one for the other.

## Command register

Datasheet [public], established ([registers.toml](registers.toml), `COMMAND`). Bit 0 SLEEP, bit 1 six or eight bit select (Bt477 only; the Bt475 must write 0), bits 2, 3 and 4 sync on red, green and blue, bit 5 SETUP (7.5 IRE pedestal), bit 6 reserved and written 1, bit 7 reserved and written 0. The register only operates while the 475/471 pin is high. The MPU may read or write it at any time; the datasheet gives no reset value. Unknown: what the reserved bits read back; writing each way and reading a part would settle it.

## Reset values

Datasheet [public]: the command register is not initialised at power-up (so the SLEEP bit must be written), the pixel read mask must be initialised by the user, and the palette contents are not specified. The datasheet gives no power-up value for the address register, its hidden counter bits or the reserved command bits. Unknown: those values; a power-up read of a part before any write would settle them.

## Bring-up

Datasheet [public]: the command register and the pixel read mask must be written after power-up, and the SLEEP bit must be written 0. The datasheet gives no order for these writes; the order below is this page's own.

1. Start the pixel clock. Palette RAM access needs it (printed page 4-97).
2. Write the command register, which works only while the 475/471 pin is high: SLEEP clear, six or eight bit select, setup select, sync enables; bit 7 written 0 and bit 6 written 1, as the datasheet says.
3. Write the pixel read mask.
4. Load the palette and overlay.

After leaving sleep about one second passes before valid video appears (depends on the compensation capacitor). No Express software performs any of this ([is it on an Express board](#is-it-on-an-express-board)).

## Byte order

Eight-bit data bus, one byte per cycle, no multi-byte field; six-bit values sit in D5:0. The chip has no byte order. How a board connects the bus is a board matter.

## Error behaviour

Datasheet [public]: in six-bit mode D7:6 of every colour read are zero and D7:6 of a write are ignored; the upper four bits of an overlay address are ignored. SENSE* is a comparator output (monitor present or load check), not an error flag.

Inferred: an entry is written only on the blue cycle and an address write clears the colour counter, so an address write after one or two colour bytes discards them.

Unknown: the datasheet does not say what a data read does after a write-mode address (or a data write after a read-mode address), what a read or write of overlay address 0 does, what select 110 returns with the 475/471 pin low, or how a Bt477 entry written in one data width reads back in the other; a test of each on a part would settle them.

## Timing and ordering

Datasheet [public]: the MPU port is asynchronous to the pixel clock, but the pixel clock must be running for palette accesses (page 4-97). Transfers between the palette RAM and the RGB registers take place between MPU accesses, and the chip holds
the previous output colour during a transfer so the screen does not sparkle. The RAM powers up for each MPU read or write and shuts down when the access ends, so it is readable and writable in sleep while the clock runs (printed page 4-103). Sleep turns the DACs off only when a voltage reference, internal or external, is used; with an external current reference the board must switch that reference off itself (page 4-98). The datasheet also says to stop the pixel clock in sleep to cut power (page 4-103). Unknown: what an access does with the clock stopped; only a test on a part would settle it.

### AC characteristics

Datasheet [public], AC Characteristics (printed pages 4-116 and 4-117), for the 110 MHz grade unless noted. Cycle time by grade: 9, 12.5, 15.15, 20 and 28 ns for 110, 80, 66, 50 and 35 MHz.

- Pipeline delay: 4 clocks in every grade.
- RS0 to RS2 setup 3 ns and hold 3 ns. Pixel and control setup 3 ns and hold 3 ns.
- RD and WR high (the gap between accesses): at least six pixel clock periods, in every grade.
- Read: RD asserted to data valid 40 ns maximum; RD negated to data bus 3-stated 20 ns maximum; read data hold 5 ns minimum.
- Write: write data setup 10 ns, hold 3 ns.
- RD and WR low pulse 50 ns minimum.
- SENSE* output delay typically 1 µs.

## Revision differences

Datasheet [public]: Bt475 (six-bit DAC, 18-bit palette) against Bt477 (eight-bit DAC, 24-bit palette, six or eight bit MPU data selectable); speed grades 35 to 110 MHz; the 475/471 pin selects Bt471-compatible or full mode. In six-bit mode the Bt477's full-scale output current is about 1.5 percent lower than in eight-bit mode, because the two LSBs of each DAC are logical zero (printed page 4-97). No other part of this family is held here.

The 1991 databook prints an older revision of the datasheet (revision history ends at E; printed page 4-480) with slower MPU timing: RS0 to RS2 setup and hold 10 ns and write data hold 10 ns, against 3 ns for each in revision J. Its current-reference constants also differ (for example 3.170 against 3.013 for a Bt475 with sync and 7.5 IRE pedestal). Its history records that revision C limited command bit 5 to the time the command register is operational, and revision D made bit 6 a required one (all [public]).

## Pixel formats and arithmetic

Datasheet [public], established. The pixel is an eight-bit index P7:0 ANDed with the pixel read mask, plus four overlay bits; overlay value 0 uses the palette and 1 to 15 an overlay colour. Palette entries are 18 or 24 bits. The
blanking pedestal is 0 or 7.5 IRE. The Frame Buffer Interface section (printed page 4-98) says the SETUP pin is ANDed with the SETUP command bit; the command register description (page 4-102) says that bit is ANDed with the 475/471 pin and that the SETUP pin is disabled while the register operates. [registers.toml](registers.toml) follows the command register description. The 1991 databook revision carries both statements too. Unknown: whether the SETUP pin still affects the pedestal while the command register operates; a pedestal measurement on a part with the pin low and bit 5 set would settle it. Sync can be added to green only or to any of the three outputs by three command bits, and output levels follow RS-343A or the Personal System/2 level set (Tables 4 to 6).

Datasheet [public], pin descriptions: P0 to P7, OL0 to OL3, SYNC* and BLANK* are latched on the rising edge of CLOCK. BLANK* at zero drives the analog outputs to the blanking level and makes the pixel and overlay inputs ignored. SYNC* at zero switches off the 40 IRE sync current, does not override the other inputs, and should be asserted only in the blanking interval; it is tied to GND when no sync is wanted.

## Errata and driver workarounds

The datasheet states none, and no shipped software that was read drives the part. Configuration traps it names include the 475/471 pin (command register off when low), the reserved command bits 7 and 6, bit 1 must be 0 on a Bt475, SLEEP must be 0 for normal operation, the pixel read mask must be initialised, SETUP should not float, and SYNC* should be asserted only in the blanking interval (tied to GND when unused).

## Software expectations

None: no IRIX kernel object, PROM image, X server module or diagnostic read for this work touches the part. NetBSD's `grtwo.c` writes only the XMAP5 colour map and no RAMDAC. OpenBSD's `grtwo.c` programs the Bt457s; it also has a comment announcing Bt479 setup, but the code under it writes the XMAP5 colour map and accesses no Bt479 ([is it on an Express board](#is-it-on-an-express-board)).

## Board wiring

No Express video board in SGI's parts lists carries the part (established, [vendor-derived]), so there is no Express pin assignment, clock, reference or interrupt wiring to describe ([is it on an Express board](#is-it-on-an-express-board)).

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Datasheet facts](#datasheet-facts) |
| reset values | Unknown: power-up values of COMMAND, the address register, palette RAM and the pixel read mask (see [Reset values](#reset-values)); would be settled by a power-up read of a part before any write |
| bring-up sequence | [Bring-up](#bring-up) |
| interrupts | Not applicable: the part has no interrupt output (SENSE* is a comparator level) |
| DMA and descriptor formats | Not applicable: the part is a bus slave with no bus master |
| byte order | [Byte order](#byte-order) |
| error behaviour | [Error behaviour](#error-behaviour) |
| timing and ordering | [Timing and ordering](#timing-and-ordering) |
| revision differences | [Revision differences](#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](#software-expectations) |
| pixel formats and arithmetic | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| algorithms | [Pixel formats and arithmetic](#pixel-formats-and-arithmetic) |
| errata and driver workarounds | [Errata and driver workarounds](#errata-and-driver-workarounds) |
| board wiring | [Board wiring](#board-wiring) |

Checklist: complete

## Cold read

Last read at d0f12d810609 on 2026-12-28: 4 gaps fixed, 5 hardware-only, 0 model approximations listed below. No emulator model of the part exists: QEMU's GR2 page lists no register at `+0x6c060` or `+0x6c080`, so no model picks a value for any of these.

Hardware-only gaps:

- Power-up values of COMMAND, the address register and its colour counter, palette and overlay RAM and the pixel read mask.
- What the reserved COMMAND bits 7 and 6 read back.
- Whether the SETUP pin affects the pedestal while the command register operates.
- What a palette access does with the pixel clock stopped.
- The access cases the datasheet does not describe: data access against the address mode, overlay address 0, select 110 with the 475/471 pin low, and reading a Bt477 entry in the other data width.
