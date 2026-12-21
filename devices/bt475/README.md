# Bt475 and Bt477: datasheet only, no Express use found

The repository holds the Brooktree Bt475/Bt477 datasheet (`docs/Brooktree_Bt475_477.pdf`, revision J; the 1991 Brooktree product databook in the Library, `graphics/brooktree-1991-product-databook.pdf`, PDF pages 737 to 762, carries the same part). No shipped Indigo or Express binary reads
or writes such a part: the IP20 driver and both PROMs address only the three Bt457 windows ([bt457](../bt457/README.md)), and the
Indy XZ board schematic (`VB-3_Schematic.pdf`) shows three BT457 and no BT475. The Entry (LG1) board uses a separate colour map
documented in the newport repository's `devices/bt479`. A photograph of one Express video board (VB1, assembly 030-8093-002 revision D; Library `photos/bukosek-indigo/express/indigo_express_vb1_front.jpg`) shows no Bt475, Bt477 or Bt479 on it: the DAC sites hold three Bt457 chips and its back side carries only test points. So the status is **not fitted to that board**, and unknown for other revisions (VB1.1 is not photographed). None of this is needed to model the Express display path.

Also searched as: Bt475, Bt477, BT475, BT477, Brooktree RAMDAC, PS/2 power-down RAMDAC, triple DAC, Bt471-compatible, Bt479 (NetBSD's name for the
triple DAC at `+0x6c060` and `+0x6c080`; the Bt479 itself is a different part, see the newport repository).

Labels: **established**, **observed** (a held photograph), **software expectation** (what shipped software does), **inferred**, **approximation** (a simplification with its limit stated) and **unknown**. **[public]** is the datasheet; **[vendor-derived]** is a schematic of another board. Nothing was read on a board.

## Is it on an Express board

**Not on the one VB1 photographed (observed); other revisions unknown.** Routes tried: every IP20 driver object and both PROM images (no store to `+0x6c060` or `+0x6c080`, which NetBSD's map gives to a Bt479 pair), the IRIX source's
Express standalone code and diagnostics (only the Bt457 is named), a Library search of the NetBSD and OpenBSD GR2 sources (their `grtworeg.h` memory-map comment lists the Bt479 addresses; the search finds no other mention) and the Indy XZ schematic. The photograph named above (read 2026-12-13: five LSI XMAP5, three Bt457KPJ135, one Bt438KPJ, two crystal oscillators, two Motorola ECL parts, no other DAC) settles the VB1 revision D board only. A VB1.1 photograph or the Indigo back end schematics (not held) would settle the later board.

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
- One palette or overlay access is three byte cycles, red then green then blue; the entry is written on the blue cycle and the address then advances. A read copies the entry into the RGB registers and advances after the blue cycle. The address register
  has two hidden modulo-three counter bits, cleared by a write to the address register but not by a read. Palette addresses wrap 255 to 0; overlay addresses ignore the upper four bits (colours 1 to 15, address 0 reserved). A Bt475 or Bt477 with the 475/471 pin low
  behaves as a Bt471: six-bit data on D5:0, command register disabled; with it high the command register is available. In six-bit mode D7:6 read as zero.
- The Bt457's scheme is different (two selects C1 and C0 plus an in-chip control register address, one byte per colour chip): do not substitute one for the other.

## Command register

Datasheet [public], established ([registers.toml](registers.toml), `COMMAND`). Bit 0 SLEEP, bit 1 six or eight bit select (Bt477 only; the Bt475 must write 0), bits 2, 3 and 4 sync on red, green and blue, bit 5 SETUP (7.5 IRE pedestal), bit 6 reserved and written 1, bit 7 reserved and written 0. The register only operates while the 475/471 pin is high. The MPU may read or write it at any time; the datasheet gives no reset value and no read value for the reserved bits.

## Reset values

The datasheet says the command register is not initialised at power-up (so the SLEEP bit must be written) and the pixel read mask must be initialised by the user; the palette contents are not specified. A model of the part should give no reset values.

## Bring-up

Datasheet [public]: after power-up write the command register (SLEEP clear, six or eight bit select, setup select, sync enables; bit 7 is reserved and written 0, bit 6 reserved and written 1, as the datasheet says) and the pixel read mask,
then load palette and overlay. After leaving sleep about one second passes before valid video appears (depends on the compensation capacitor). No Express software performs any of this ([is it on an Express board](#is-it-on-an-express-board)).

## Byte order

Eight-bit data bus, one byte per cycle, no multi-byte field; six-bit values sit in D5:0. The chip has no byte order. How a board connects the bus is a board matter.

## Error behaviour

Datasheet [public]: in six-bit mode D7:6 of every colour read are zero and D7:6 of a write are ignored; the upper four bits of an overlay address are ignored. SENSE* is a comparator output (monitor present or load check), not an error flag.

## Timing and ordering

Datasheet [public]: the MPU port is asynchronous to the pixel clock, but the pixel clock must be running for palette accesses. Transfers between the palette RAM and the RGB registers take place between MPU accesses, and the chip holds
the previous output colour during a transfer so the screen does not sparkle. Sleep mode turns the DACs and RAM power off; the RAM stays readable and writable while the clock runs.

## Revision differences

Datasheet [public]: Bt475 (six-bit DAC, 18-bit palette) against Bt477 (eight-bit DAC, 24-bit palette, six or eight bit MPU data selectable); speed grades 35 to 110 MHz; the 475/471 pin selects Bt471-compatible or full mode. No other part of this family is held here.

## Pixel formats and arithmetic

Datasheet [public], established. The pixel is an eight-bit index P7:0 ANDed with the pixel read mask, plus four overlay bits; overlay value 0 uses the palette and 1 to 15 an overlay colour. Palette entries are 18 or 24 bits. The
blanking pedestal is 0 or 7.5 IRE (the datasheet's pin description says the SETUP pin is ANDed with the command bit; the command register description says the bit is ANDed with the 475/471 pin and that the SETUP pin is disabled while the register operates, which [registers.toml](registers.toml) follows), sync can be added to green only or to any of the three outputs by three command bits, and output levels follow RS-343A or the Personal System/2 level set (Tables 4 to 6).

## Errata and driver workarounds

The datasheet states none, and no shipped software that was read drives the part. The 475/471 pin and the two reserved command bits are the only configuration traps the datasheet names.

## Software expectations

None: no IRIX kernel object, PROM image, X server module or diagnostic read for this work touches the part, and the NetBSD and OpenBSD drivers show no use either ([is it on an Express board](#is-it-on-an-express-board)).

## Board wiring

Observed: not present on the VB1 revision D board in the held photograph, which carries three Bt457 as its DACs; a later VB1.1 board is not photographed and stays unknown ([is it on an Express board](#is-it-on-an-express-board)). No driver or PROM read for this work addresses a Bt475, Bt477 or Bt479 window.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Datasheet facts](#datasheet-facts) |
| reset values | [Reset values](#reset-values) |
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
