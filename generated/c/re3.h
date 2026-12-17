/* generated from devices/re3/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 e6d8d442964e340bf1422990663c1f45d480391d3f9a6e48ffc779c73c026152 */
/* RE3 raster engine: host-visible register banks */
#ifndef RE3_GEN_H
#define RE3_GEN_H

#include <stdint.h>


/*
 * Not an RE3 register: a word of the GE7 shared RAM (the geometry page's
 * shared_ram) that the full microcode writes with the RE3 revision, listed here
 * because the revision is the RE3's. The host reads the low byte and copies it
 * to the board record. [binary] Gr2Start, just before it stores 2 to the ready
 * word, and gr2_earlyinit when the ready word already reads 1. gfxinfo decodes
 * the low nibble 1 to 4 as RE3 revisions A to D, 5 as RE3.1 rev A, anything
 * else unknown. The word is the microcode's output, so a model must have the
 * microcode loaded (or return the revision itself) before the host reads it.
 * Reset value unknown.
 */
/* revision_word: r32, reset unknown */
#define RE3_REVISION_WORD_OFFSET                     0x1ffe0u /* established */
#define RE3_REVISION_WORD_UPPER_SHIFT                4 /* unknown */
#define RE3_REVISION_WORD_UPPER_MASK                 0xfu
#define RE3_REVISION_WORD_UPPER_INPLACE (RE3_REVISION_WORD_UPPER_MASK << RE3_REVISION_WORD_UPPER_SHIFT)
#define RE3_REVISION_WORD_REVISION_SHIFT             0 /* established */
#define RE3_REVISION_WORD_REVISION_MASK              0xfu
#define RE3_REVISION_WORD_REVISION_INPLACE (RE3_REVISION_WORD_REVISION_MASK << RE3_REVISION_WORD_REVISION_SHIFT)

/*
 * First word of the bank [public] a public driver's memory map calls the 27-bit
 * registers. Extent, register names and reset values unknown. No shipped
 * program read (PROM, kernel driver, GL core, X driver, diagnostic program)
 * accesses this bank [binary, negative search, inferred]. qtest: none can be
 * written until a source gives the layout; the first test is that an access
 * does not fault.
 */
/* bank_27bit: rw32, reset unknown; NetBSD sgimips public driver memory map
 * comment */
#define RE3_BANK_27BIT_OFFSET                        0x6c200u /* unknown */

/*
 * First word of the bank [public] a public driver's memory map calls the 24-bit
 * registers. Extent, register names and reset values unknown; no shipped
 * program read accesses it [binary, negative search, inferred]. qtest: as for
 * the 27-bit bank.
 */
/* bank_24bit: rw32, reset unknown; NetBSD sgimips public driver memory map
 * comment */
#define RE3_BANK_24BIT_OFFSET                        0x6c280u /* unknown */

/*
 * First word of the bank [public] a public driver's memory map calls the 32-bit
 * registers. Extent, register names and reset values unknown; no shipped
 * program read accesses it [binary, negative search, inferred]. qtest: as for
 * the 27-bit bank.
 */
/* bank_32bit: rw32, reset unknown; NetBSD sgimips public driver memory map
 * comment */
#define RE3_BANK_32BIT_OFFSET                        0x6c600u /* unknown */

#endif /* RE3_GEN_H */
