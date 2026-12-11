# Open questions: display back end

## 3. Pixel clock chip and protocol

Below revision 4 the part and the meaning of the 17 bytes and the `port0` selector (1, 2, 4) are unknown. At revision 4 and up the 56-bit word is only
inferred to be the ICS1562 of the Indy XZ video board. Routes tried: Library searches for ICS1562 (no hits), the VB3 schematic (names the part),
all `StartClock` and `SetMonitor` code. Next: the ICS1562 data sheet, schematic of the Indigo GR2 back end, board photographs.

## 4. Genlock

`Gr2AdjGenlock` and the `adjntsc.bin` and `adjpal.bin` files are not decoded: it reprograms the clock, loads SRAM and sets `sysctl` bit 6.
Next: read the function in full with the files.

## 5. What revision 4 and up means

The driver treats board revisions 4 and above with a different probe and a serial clock. Whether that is the later Express back end
that the Indy XZ and Indigo2 boards share is unknown (topology is not transferable). The IP22 kernel objects use the same clock
code and add two flat-panel byte sets ([ip22-startup.md](../platforms/express/ip22-startup.md#clock-and-timing-tables-per-monitor-code)).
Next: PROM 4.0.5G display path (the 4.0.5D PROM has no revision 4 clock table), the IP22 and IP24 PROMs' own start-up, a capture
that shows which board revision an Indy or Indigo2 reads.

## 6. What the flat-panel controller's I2C probe returns when no adapter is fitted

The IP22 start-up code stores 0x00, 0x55 and 0xaa through `+0x6c1e0` to the controller at `+0x6c1c0` and `+0x6c1c4` and reads 0x55 and 0xaa back; a failed probe leaves board record byte `+0x39` at zero ([ip22-startup.md](../platforms/express/ip22-startup.md)).
**Partly answered (software expectation).** The empty-board answer is not a bus error: `gr2_i2cProbe` (IP22 `gr2.a`, `0x110`) issues those byte stores and loads, a dummy load first, with no bus-error guard on every start of an Indy or Indigo2 with Express graphics, and a board with no adapter is the usual configuration (inferred); the kernel treats a failed probe as the normal path (it computes the board byte from the port bits instead). The read-back is also not both of 0x55 and 0xaa, or the probe would succeed. Still unknown: the value itself (all ones, zero or the last value written) and whether the first read returns data at all. Unknown: no shipped binary or published specification decides it. Routes tried: the IP22 kernel's probe and its callers, the PROM's copy of it, NetBSD `grtwo.c` (no panel code), the held GR4 and VB-3 schematics (the Indy board; no panel port drawn).
