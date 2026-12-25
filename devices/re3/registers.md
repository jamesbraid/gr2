<!-- generated from devices/re3/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 e6d8d442964e340bf1422990663c1f45d480391d3f9a6e48ffc779c73c026152 -->

# RE3 raster engine: host-visible register banks

Host window of the RE3 raster engine in the Express graphics slot. Only the three banks that a public driver comment names are listed; their contents are unknown. Provenance tags in item text: [public] published document or public driver, [binary] shipped binary, [vendor-derived] upstream headers (none used). See the unit README.

Unit `re3`, macro prefix `RE3`.
Default source: NetBSD sgimips public driver memory map comment.

Every item has a grade: established, software expectation, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Registers

| Register | Offset | Access | Width | Count | Space | Reset | Grade | Source |
|---|---|---|---|---|---|---|---|---|
| `revision_word` | 0x1ffe0 | r | 32 |  |  | unknown | established | gr2.o Gr2Start and gr2_earlyinit |
| `bank_27bit` | 0x6c200 | rw | 32 |  |  | unknown | unknown | NetBSD sgimips public driver memory map comment |
| `bank_24bit` | 0x6c280 | rw | 32 |  |  | unknown | unknown | NetBSD sgimips public driver memory map comment |
| `bank_32bit` | 0x6c600 | rw | 32 |  |  | unknown | unknown | NetBSD sgimips public driver memory map comment |

### Register `revision_word`

Not an RE3 register: a word of the GE7 shared RAM (the geometry page's shared_ram) that the full microcode writes with the RE3 revision, listed here because the revision is the RE3's. The host reads the low byte and copies it to the board record. [binary] Gr2Start, just before it stores 2 to the ready word, and gr2_earlyinit when the ready word already reads 1. gfxinfo decodes the low nibble 1 to 4 as RE3 revisions A to D, 5 as RE3.1 rev A, anything else unknown. The word is the microcode's output, so a model must have the microcode loaded (or return the revision itself) before the host reads it. Reset value unknown.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:4 | `upper` | unknown |  | gr2.o Gr2Start and gr2_earlyinit | Not decoded by gfxinfo; nothing shipped reads them separately. |
| 3:0 | `revision` | established |  | gr2.o Gr2Start and gr2_earlyinit |  |

### Register `bank_27bit`

First word of the bank [public] a public driver's memory map calls the 27-bit registers. Extent, register names and reset values unknown. No shipped program read (PROM, kernel driver, GL core, X driver, diagnostic program) accesses this bank [binary, negative search, inferred]. qtest: none can be written until a source gives the layout; the first test is that an access does not fault.

### Register `bank_24bit`

First word of the bank [public] a public driver's memory map calls the 24-bit registers. Extent, register names and reset values unknown; no shipped program read accesses it [binary, negative search, inferred]. qtest: as for the 27-bit bank.

### Register `bank_32bit`

First word of the bank [public] a public driver's memory map calls the 32-bit registers. Extent, register names and reset values unknown; no shipped program read accesses it [binary, negative search, inferred]. qtest: as for the 27-bit bank.
