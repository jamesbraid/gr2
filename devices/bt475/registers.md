<!-- generated from devices/bt475/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 c69aca56d2ab12d6042e6586ff2fc4c6c949ef0db7824df179dbce401f4bd249 -->

# Brooktree Bt475 and Bt477 RAMDAC: datasheet port map only, no Express use found

The Bt475 and Bt477 triple RAMDACs are described in the published datasheet held in the repository but no shipped Indigo or Express binary reads or writes one, and none of the Indy schematics held (an Elan board and an XZ video board) names one. This page records only the datasheet's control-input truth table so that a later finding can be graded against it; it is not a statement that any Express board carries the part. Grades: established means stated by the published datasheet as a fact about the part; whether the part is on an Express board is unknown. Prose in devices/bt475/README.md.

Unit `bt475`, macro prefix `BT475`.
Default source: Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1.

Every item has a grade: established, observed, software expectation, inferred, approximation or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `COMMAND` | 8 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 |

### Word `COMMAND`

Command register (select 110), from the datasheet; operational only while the 475/471 (477/471) pin is high. Not initialised at power-up; the two reserved bits must be written 0 (bit 7) and 1 (bit 6).

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `reserved_zero` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] Reserved; write 0. |
| 6 | `reserved_one` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] Reserved; write 1. |
| 5 | `setup` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] 1 selects the 7.5 IRE blanking pedestal, 0 selects 0 IRE; ANDed with the 475/471 (477/471) pin, and the SETUP pin is disabled while this register is operating. |
| 4 | `blue_sync` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] 1 puts sync on the blue output. |
| 3 | `green_sync` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] 1 puts sync on the green output. |
| 2 | `red_sync` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] 1 puts sync on the red output. |
| 1 | `eight_bit` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] Bt477: 1 selects 8-bit, 0 6-bit MPU colour data. Bt475: must be 0. |
| 0 | `sleep` | established |  | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | [public] 1 turns the DACs and RAM power off; the RAM keeps its data and stays accessible while the pixel clock runs. About one second to valid video after clearing it. |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `SEL_ADDR_READ` | 0x3 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 011: address register, RAM read mode. [public] |
| `SEL_ADDR_WRITE` | 0x0 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | RS2 RS1 RS0 = 000: address register, RAM write mode. [public] datasheet Table 1. |
| `SEL_COMMAND` | 0x6 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 110: command register. [public] |
| `SEL_OVERLAY_DATA` | 0x5 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 101: overlay colour data. [public] |
| `SEL_OVERLAY_READ` | 0x7 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 111: address register, overlay read mode. [public] |
| `SEL_OVERLAY_WRITE` | 0x4 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 100: address register, overlay write mode. [public] |
| `SEL_PALETTE` | 0x1 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 001: colour palette RAM data. [public] |
| `SEL_READ_MASK` | 0x2 | established | Brooktree Bt475/Bt477 datasheet (docs/Brooktree_Bt475_477.pdf), Table 1 | 010: pixel read mask register. [public] |
