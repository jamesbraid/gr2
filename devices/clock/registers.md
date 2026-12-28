<!-- generated from devices/clock/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 c4a35f8b4dcf5d782d54295c095b07b10053637439161cdd9147297c09548438 -->

# Express board configuration ports and pixel clock control

The first ports of the display back end form one byte-wide gate-array block that the Indigo boot PROM and kernel driver read to learn the board revision, backend revision, memory slots, Z buffer, colour depth and monitor code, and write to select and load the pixel clock. The read and write sides of a port share one address. Offsets are from the graphics window base (physical 0x1f000000 on the Indigo) and name the byte a big-endian CPU addresses: every port is one byte at the first byte of a 4-byte stride (the most significant lane of the word), and every shipped access is a byte load or store. Grades: established means read in full in the shipped driver or PROM, or stated by a published document; inferred means a reasoned reading; unknown means nothing shipped settles it. [binary] marks a software expectation from a shipped binary, [public] a published document or public driver. Nothing was read on a board. Prose in devices/clock/README.md.

Unit `clock`, macro prefix `GR2_CLK`.
Default source: Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G).

Every item has a grade: established, software expectation, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Registers

| Register | Offset | Access | Width | Count | Space | Reset | Grade | Source |
|---|---|---|---|---|---|---|---|---|
| `port0` | 0x6c000 | rw | 8 |  |  | unknown | established | gr2_init.o Gr2Probe 0x16c (byte load, bits 3:0 inverted, high nibble at revision 4 and up), Gr2StartClock 0x454; PROM 4.0.5D probe 0xbfc0e720 (same byte load) |
| `port1` | 0x6c004 | rw | 8 |  |  | unknown | established | gr2_init.o Gr2Probe 0x16c (reads), Gr2StartClock 0x454 and gr2.o Gr2SetMonitor 0x2860 (writes) |
| `port2` | 0x6c008 | r | 8 |  |  | unknown | established | gr2_init.o Gr2Probe 0x16c |
| `port3` | 0x6c00c | r | 8 |  |  | unknown | established | gr2_init.o Gr2Probe 0x16c |
| `data` | 0x6c020 | w | 8 |  |  | unknown | established | gr2_init.o Gr2StartClock 0x454; gr2.o Gr2SetMonitor 0x2860 and Gr2AdjGenlock 0x3050 |

### Register `port0`

Read: board revision and, on revision 4 and up, the monitor code. Bits 3:0 read back inverted (board revision is the complement, zero means no board). On revision 4 and up bits 7:4, not inverted, are the monitor code. Below revision 4 bit 5 is read only by the diagnostic program, as two render engines when set (software expectation [source]); bits 7:6 and 4 are not read there. Write: pixel clock source below revision 4 (1 the 107.352 MHz crystal, 2 the 132 MHz crystal, 4 the programmable clock [source]); 7 or 0x47 at revision 4 and up. The read and write sides are different functions at one address. [binary] A qtest can discriminate: a byte read returns the board revision complemented in bits 3:0; a word read has the byte in the most significant lane (NetBSD masks the low bits instead, see section 12 of platforms/express/host-contract.md).

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:4 | `monitor_code_rev4` | established |  | gr2_init.o Gr2Probe 0x16c (byte load, bits 3:0 inverted, high nibble at revision 4 and up), Gr2StartClock 0x454; PROM 4.0.5D probe 0xbfc0e720 (same byte load) |  |
| 3:0 | `board_rev_n` | established |  | gr2_init.o Gr2Probe 0x16c (byte load, bits 3:0 inverted, high nibble at revision 4 and up), Gr2StartClock 0x454; PROM 4.0.5D probe 0xbfc0e720 (same byte load) |  |

### Register `port1`

Read below revision 4: bit 0 is monitor code bit 0; bit 1 is the Z DRAM type, read only by the diagnostic program [source]; bits 3:2 both set mean no Z buffer. Read at revision 4 and up: bits 1:0 backend revision as read (both set fails the probe), bit 4 set means 24-bit colour (clear means 8), bit 5 set means Z buffer present. Write: configuration register. Below revision 4 bit 6 is the VC1 reset (0 holds it in reset, 1 releases it) per the IDE diagnostics' own comment [source], so 0 then 0x40 (0x41 interlaced) is a VC1 reset pulse around the clock load; at revision 4 and up the driver writes 0 then 1 (5 interlaced) and the roles are inferred. [binary]

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5 | `z_present_rev4` | established |  | gr2_init.o Gr2Probe 0x16c (reads), Gr2StartClock 0x454 and gr2.o Gr2SetMonitor 0x2860 (writes) |  |
| 4 | `depth24_rev4` | established |  | gr2_init.o Gr2Probe 0x16c (reads), Gr2StartClock 0x454 and gr2.o Gr2SetMonitor 0x2860 (writes) |  |
| 3:2 | `no_z_rev3` | established |  | gr2_init.o Gr2Probe 0x16c (reads), Gr2StartClock 0x454 and gr2.o Gr2SetMonitor 0x2860 (writes) |  |
| 1:0 | `low2` | established |  | gr2_init.o Gr2Probe 0x16c (reads), Gr2StartClock 0x454 and gr2.o Gr2SetMonitor 0x2860 (writes) |  |

### Register `port2`

Board revision below 4 only. Bits 3:2 read back inverted as the backend revision (zero fails the probe); bits 1:0 are monitor code bits 2:1; bits 5:4 are the option video board revision, inverted. Not read at revision 4 and up. [binary]

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5:4 | `option_rev_n_rev3` | established |  | gr2_init.o Gr2Probe 0x16c | Option video board revision, inverted: 3 on the wires means none fitted and the record byte is 0 (Gr2Probe). [binary] |
| 3:2 | `backend_rev_n` | established |  | gr2_init.o Gr2Probe 0x16c |  |
| 1:0 | `monitor_code_hi` | established |  | gr2_init.o Gr2Probe 0x16c |  |

### Register `port3`

Board revision below 4 only: frame-buffer memory slot presence; a slot is empty when both of its bits are set (slot A bits 1:0, slot B bits 3:2, slot C bits 5:4). Colour depth is 24 with all three populated, 16 with A and B only, otherwise 8. [binary] NetBSD multiplies the populated count by 8 instead [public].

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5:4 | `slot_c_empty` | established |  | gr2_init.o Gr2Probe 0x16c |  |
| 3:2 | `slot_b_empty` | established |  | gr2_init.o Gr2Probe 0x16c |  |
| 1:0 | `slot_a_empty` | established |  | gr2_init.o Gr2Probe 0x16c |  |

### Register `data`

Pixel clock serial or command port. Board revision below 4: 17 command bytes, each a clock register number in bits 7:4 and its value in bits 3:0 (inferred). Revision 4 and up: 56 single-bit writes (bit 0 is the data bit, bit 1 set on the last). The chips are not named by any binary; fields and formula in README.md. [binary] A qtest can discriminate: count the writes of one clock load (17 or 56).

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 1 | `last` | established |  | gr2_init.o Gr2StartClock 0x454; gr2.o Gr2SetMonitor 0x2860 and Gr2AdjGenlock 0x3050 |  |
| 0 | `bit` | established |  | gr2_init.o Gr2StartClock 0x454; gr2.o Gr2SetMonitor 0x2860 and Gr2AdjGenlock 0x3050 |  |

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `PORT1_READ_REV4` | 8 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) |
| `PORT1_WRITE_REV3` | 8 | inferred | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) |

### Word `PORT1_READ_REV4`

The port1 read-side fields at board revision 4 and up, which differ from the fields the port entry lists for revisions below 4. [binary] Gr2Probe.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 5 | `z_present` | established |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Set means a Z buffer is fitted. |
| 4 | `depth24` | established |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Set means 24-bit colour, clear 8. |
| 3:2 | `option_rev_n` | established |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Option video board revision, inverted: 3 on the wires means none fitted, 0 in the board record. |
| 1:0 | `backend_rev` | established |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Backend revision as read; both set fails the probe. |

### Word `PORT1_WRITE_REV3`

The port1 write-side configuration register below board revision 4, bit by bit. The names and polarities are the IDE diagnostics' own comment on the configuration register [source] (software expectation, not a hardware measurement). Gr2StartClock and Gr2SetMonitor write only 0, 0x40 and 0x41; Gr2AdjGenlock also writes 0x41 ORed with a 3-bit select in bits 3:1 [binary]. A separate word because the read side of the same port has other fields.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `soft_reset` | inferred |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | 1 is reset, 0 not in reset. The driver never sets it. |
| 6 | `vc1_run` | inferred |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | 0 holds the VC1 in reset, 1 releases it. The driver writes 0, loads the clock, then 0x40 (0x41 interlaced). The same shape at revision 4 and up (0 then 1) is inferred. |
| 5 | `backend_absent` | inferred |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | 0 means the expanded back end is installed, 1 not installed. The driver always writes 0. |
| 4 | `video_tx_off` | inferred |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | 0 means video transmit active, 1 inactive. The driver always writes 0. |
| 3:1 | `shiftreg_sel` | unknown |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | The diagnostics name the field shift-register select. Gr2AdjGenlock writes the low three bits of its request's first word here when that word is not negative [binary]; setmon passes -1, so it stays 0. What the field selects is unknown. |
| 0 | `sgi_monitor_off` | inferred |  | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | 0 means SGI monitor active, 1 inactive [source]. Gr2SetMonitor writes 1 exactly for an interlaced timing file (0x41; Gr2AdjGenlock sets it for any file), so an interlaced file declares the SGI-monitor mode off; that it selects a sync mode is inferred. |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `BOARD_REV_SPLIT` | 0x4 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Board revisions below 4 and 4 and above are decoded and clocked differently. [binary] Gr2Probe and Gr2StartClock both compare the board revision (inverted low nibble of port0) with 4. |
| `COMMAND_BYTES_REV3` | 0x11 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Board revision below 4: a clock load is 17 command bytes written one at a time to data. [binary] Gr2StartClock; the same table is in the 4.0.5D PROM. |
| `EXTRA_BYTE_REV3` | 0xa5 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Gr2SetMonitor and Gr2AdjGenlock write 0xa5 to data after loading new timing on board revisions below 4; the byte also sits at index 11 of the 17-byte table. Role: the diagnostics' genlock-off command byte (0xa5, README genlock section) [source]; what it does inside the clock is unknown. [binary] |
| `LOAD_REV3` | 0x40 | inferred | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Written to port1 after the 17 command bytes on board revisions below 4 (0x41 when the timing file is interlaced). Role inferred. [binary] Gr2StartClock, Gr2SetMonitor. |
| `SEL_60HZ` | 0x1 | inferred | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | The value written is established [binary]; the meaning is inferred. Written to port0 before the clock load on board revisions below 4, for every monitor code except 1 and 6: selects the 107.352 MHz crystal (the 60 Hz timing). Role: the IRIX PROM library names the 107.352 MHz crystal at this write [source]; the same 17 command bytes are loaded for the 60 Hz and 72 Hz files because they configure the separate programmable clock. [binary] Gr2StartClock. |
| `SEL_72HZ` | 0x2 | inferred | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | The value written is established [binary]; the meaning is inferred. Selector written to port0 for monitor code 1 on board revisions below 4; the 72 Hz timing file carries 2. Selects the 132 MHz crystal (so named) by the source comments [source: PROM library comment and the IDE diagnostics' clock-select help]; the oscillator on the one photographed VB1 is marked 130 MHz. [binary] Gr2StartClock. |
| `SEL_OTHER` | 0x4 | inferred | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | The value written is established [binary]; the meaning is inferred. Selector carried by the 30 Hz, 50 Hz, ccir, NTSC, PAL, presenter, rs343a and iris3k timing files (the 48 Hz and st492 files carry 1, 60 Hz 1, 72 Hz 2). Selects the programmable clock, which the IDE diagnostics' clock-select help calls the back end revision 1 programmable clock [source]. The 4.0.5D PROM also writes 4 when the backend revision byte is 1 [binary]. |
| `SEL_REV4` | 0x7 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Written to port0 before a 56-bit clock load on board revisions 4 and up. [binary] Gr2StartClock and Gr2SetMonitor. |
| `SERIAL_BYTES_REV4` | 0x7 | established | Indigo driver archive gr2.a: gr2_init.o Gr2Probe, Gr2StartClock; gr2.o Gr2SetMonitor, Gr2AdjGenlock; PROM 070-8116-004 (4.0.5D) and 070-8116-005 (4.0.5G) | Board revision 4 and up: a clock load is 7 bytes sent least significant bit first as 56 single-bit writes to data; the final bit also carries bit 1. [binary] Gr2StartClock and Gr2SetMonitor; the 4.0.5G PROM holds the two 7-byte tables, the 4.0.5D PROM does not. |
