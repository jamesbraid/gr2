/* generated from devices/xmap5/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 8b243bcb30babfc489b833c1fcc7413f04057b1b5f7dfd3aa15fe75b1ed4bdc7 */
/* XMAP5 multimode colour mapper (five per Express board) */
#ifndef XMAP5_GEN_H
#define XMAP5_GEN_H

#include <stdint.h>


/*
 * Miscellaneous register file, written through one port after the address pair
 * is set; the diagnostic sizes it at six bytes. Init writes 0, 0, 0, 14, 0
 * after address 0, so the port auto-increments (inferred from five writes to
 * one address). [source] The diagnostic program's XMAP5 test and its header
 * name the first three bytes the blackout red, green and blue, the byte at
 * address 3 a popup page value and the byte at address 4 a cursor value (its
 * colour test sets address 3 and writes those two in turn); the sixth byte is
 * unnamed. The init writes 14 at address 3 and 0 at address 4, while the
 * diagnostic uses 0 and 15. The shipped kernel and PROMs never read it; the
 * diagnostic reads all bytes back per chip, expecting byte 3 to keep 4 bits and
 * byte 4 to keep 5 bits and refusing a write past index 6, so the port is
 * readable and the sixth byte exists (index 5; a seventh is allowed by its
 * range check). [source] diagnostic XMAP test.
 */
/* misc: rw8, reset unknown */
#define XMAP5_MISC_OFFSET                            0x0u /* inferred */

/*
 * Mode table port. The target entry is chosen by addrlo (byte address 4 *
 * display ID, addrhi 0) before each write; init writes entry 0 and the retrace
 * and display-mode paths write one entry per call. The diagnostic program's
 * mode-table test assumes a write advances the address by 4 (its own comment
 * says to assume it); no shipped driver depends on it, since the driver sets
 * the address before every write, so the advance is a software expectation and
 * not shown by any shipped code. The diagnostic also reads the word back per
 * chip (it compares the read with the pattern written) and reads the port 64
 * times to carry the low address byte into the high byte, so the port is
 * readable and a read is expected to advance the address by 4 as well
 * (inferred; [source] diagnostic XMAP test). A qtest can discriminate: write
 * 0x82000000 at address 0 through the broadcast window and read it back from
 * each chip; write through the broadcast window and check all five chips were
 * updated.
 */
/* mode: rw32, reset unknown */
#define XMAP5_MODE_OFFSET                            0x4u /* established */

/*
 * Colour table data port. Entry n is selected by addrhi = (n >> 8) & 0x1f and
 * addrlo = n & 0xff; three byte writes (red, green, blue) store one entry, and
 * so does one 32-bit store from the X server (red, green, blue, then the next
 * entry's red; see the README), and the address then advances to the next entry
 * (the init clear writes 7936 entries from address 256 without resetting the
 * address). [binary] Writes while the status busy bit is set are avoided by the
 * callers. The diagnostic reads an entry back as three consecutive byte reads
 * and expects the bytes it wrote, so the port is readable with the same advance
 * ([source] diagnostic XMAP test; inferred for hardware). A qtest can
 * discriminate: set address 4096, write three bytes, set address 4096 again,
 * write three more and check entry 4097 was not touched.
 */
/* clut: rw8, reset unknown */
#define XMAP5_CLUT_OFFSET                            0x8u /* established */

/*
 * Named CRC by NetBSD. Never accessed by the Indigo driver or PROM. The
 * diagnostic can read it (its debug text calls it the crc register or revision)
 * and refuses writes (read only). What it returns is unknown. [source]
 * diagnostic XMAP test.
 */
/* crc: r8, reset unknown */
#define XMAP5_CRC_OFFSET                             0xcu /* unknown */

/*
 * Low address byte for the mode, colour table and misc ports. Readable: the
 * retrace handler reads chip 0's pair and writes it back through the broadcast
 * pair. A write through the broadcast window sets all five chips. [binary]
 */
/* addrlo: rw8, reset unknown */
#define XMAP5_ADDRLO_OFFSET                          0x10u /* established */

/*
 * High address byte (five bits used for the colour table). Same rules as
 * addrlo. [binary]
 */
/* addrhi: rw8, reset unknown */
#define XMAP5_ADDRHI_OFFSET                          0x14u /* established */

/*
 * Named byte count by NetBSD. Never accessed by shipped drivers; the diagnostic
 * can read it (printed in decimal) and refuses writes (read only). What it
 * counts is unknown. [source] diagnostic XMAP test.
 */
/* bytecount: r8, reset unknown */
#define XMAP5_BYTECOUNT_OFFSET                       0x18u /* unknown */

/*
 * Status of the write FIFO in front of the chip (name from NetBSD [public]).
 * Bit 0 set means busy: callers poll until it clears before mode, colour table
 * and DAC writes (Gr2BlankScreen, Gr2SetGammaRamp, the retrace swap; 10 ms
 * bound in the first). Bit 1 set means room for a burst: _Gr2XMAPInit3 waits up
 * to 10 ms for it to be set before each 256-entry block. An idle FIFO therefore
 * reads bit 1 set and bit 0 clear. The kernel's polls are established; what the
 * bits mean in hardware is a software expectation, so the field grades are
 * inferred. [source] The diagnostic prints Overflow when bit 2 is clear after a
 * burst, so bit 2 reads 1 when there is no overflow, and its names for bits 0
 * and 1 (empty, half full) fit active-low flags; an idle chip reads 0x06
 * (inferred), and 0x02 also passes every kernel poll. FIFO depth 512 entries
 * per the diagnostic header. The later flat-panel board's init also stores to
 * this offset in each chip window (values 12 to 15); that is a flat-panel-board
 * matter, not a fifostatus write, and what answers it is unknown. A qtest can
 * discriminate: read after reset has bit 0 clear and bits 1 and 2 set; during a
 * burst of colour writes bit 0 may be observed set.
 */
/* fifostatus: r8, reset unknown */
#define XMAP5_FIFOSTATUS_OFFSET                      0x1cu /* established */
#define XMAP5_FIFOSTATUS_NO_OVERFLOW_SHIFT           2 /* inferred */
#define XMAP5_FIFOSTATUS_NO_OVERFLOW_MASK            0x1u
#define XMAP5_FIFOSTATUS_NO_OVERFLOW_INPLACE (XMAP5_FIFOSTATUS_NO_OVERFLOW_MASK << XMAP5_FIFOSTATUS_NO_OVERFLOW_SHIFT)
#define XMAP5_FIFOSTATUS_ROOM_SHIFT                  1 /* inferred */
#define XMAP5_FIFOSTATUS_ROOM_MASK                   0x1u
#define XMAP5_FIFOSTATUS_ROOM_INPLACE (XMAP5_FIFOSTATUS_ROOM_MASK << XMAP5_FIFOSTATUS_ROOM_SHIFT)
#define XMAP5_FIFOSTATUS_BUSY_SHIFT                  0 /* inferred */
#define XMAP5_FIFOSTATUS_BUSY_MASK                   0x1u
#define XMAP5_FIFOSTATUS_BUSY_INPLACE (XMAP5_FIFOSTATUS_BUSY_MASK << XMAP5_FIFOSTATUS_BUSY_SHIFT)

/*
 * Mode table word, one per display ID, written through the mode port at byte
 * address 4 * ID. Field boundaries are [source] the IRIX diagnostic program's
 * XMAP5 test, which composes words from named fields (pixel mode, pixel page,
 * data format, alternate video, overlay and underlay enables, auxiliary page,
 * popup page, popup mode); they are cross-checked in [binary] by the boot word
 * 0x82000000 (page 16, eight-bit bank 0, colour index: the text port's colours
 * live at CLUT index 4096) and by the shipped X server, which builds words as
 * page << 27 | 0x800 | base, forces 0xf00000 when bit 8 is clear and sets or
 * clears bit 24 for the second buffer (disassembly of expValidateMode). The
 * role of each field is read from its name and how the diagnostic pairs values,
 * so the roles are inferred where a field says so.
 */
/* word MODE_WORD: 32 bits */
#define XMAP5_MODE_WORD_WIDTH                        32 /* established */
#define XMAP5_MODE_WORD_PIX_PAGE_SHIFT               27 /* established */
#define XMAP5_MODE_WORD_PIX_PAGE_MASK                0x1fu
#define XMAP5_MODE_WORD_PIX_PAGE_INPLACE (XMAP5_MODE_WORD_PIX_PAGE_MASK << XMAP5_MODE_WORD_PIX_PAGE_SHIFT)
#define XMAP5_MODE_WORD_PIX_MODE_SHIFT               24 /* established */
#define XMAP5_MODE_WORD_PIX_MODE_MASK                0x7u
#define XMAP5_MODE_WORD_PIX_MODE_INPLACE (XMAP5_MODE_WORD_PIX_MODE_MASK << XMAP5_MODE_WORD_PIX_MODE_SHIFT)
#define XMAP5_MODE_WORD_OVERLAY_ENABLE_SHIFT         20 /* established */
#define XMAP5_MODE_WORD_OVERLAY_ENABLE_MASK          0xfu
#define XMAP5_MODE_WORD_OVERLAY_ENABLE_INPLACE (XMAP5_MODE_WORD_OVERLAY_ENABLE_MASK << XMAP5_MODE_WORD_OVERLAY_ENABLE_SHIFT)
#define XMAP5_MODE_WORD_ALT_VIDEO_SHIFT              18 /* established */
#define XMAP5_MODE_WORD_ALT_VIDEO_MASK               0x3u
#define XMAP5_MODE_WORD_ALT_VIDEO_INPLACE (XMAP5_MODE_WORD_ALT_VIDEO_MASK << XMAP5_MODE_WORD_ALT_VIDEO_SHIFT)
#define XMAP5_MODE_WORD_PD_MODE_SHIFT                16 /* established */
#define XMAP5_MODE_WORD_PD_MODE_MASK                 0x3u
#define XMAP5_MODE_WORD_PD_MODE_INPLACE (XMAP5_MODE_WORD_PD_MODE_MASK << XMAP5_MODE_WORD_PD_MODE_SHIFT)
#define XMAP5_MODE_WORD_POPUP_FLAGS_SHIFT            14 /* inferred */
#define XMAP5_MODE_WORD_POPUP_FLAGS_MASK             0x3u
#define XMAP5_MODE_WORD_POPUP_FLAGS_INPLACE (XMAP5_MODE_WORD_POPUP_FLAGS_MASK << XMAP5_MODE_WORD_POPUP_FLAGS_SHIFT)
#define XMAP5_MODE_WORD_AUX_PAGE_SHIFT               9 /* established */
#define XMAP5_MODE_WORD_AUX_PAGE_MASK                0x1fu
#define XMAP5_MODE_WORD_AUX_PAGE_INPLACE (XMAP5_MODE_WORD_AUX_PAGE_MASK << XMAP5_MODE_WORD_AUX_PAGE_SHIFT)
#define XMAP5_MODE_WORD_UNDERLAY_ENABLE_SHIFT        8 /* established */
#define XMAP5_MODE_WORD_UNDERLAY_ENABLE_MASK         0x1u
#define XMAP5_MODE_WORD_UNDERLAY_ENABLE_INPLACE (XMAP5_MODE_WORD_UNDERLAY_ENABLE_MASK << XMAP5_MODE_WORD_UNDERLAY_ENABLE_SHIFT)
#define XMAP5_MODE_WORD_POPUP_MODE_SHIFT             5 /* inferred */
#define XMAP5_MODE_WORD_POPUP_MODE_MASK              0x3u
#define XMAP5_MODE_WORD_POPUP_MODE_INPLACE (XMAP5_MODE_WORD_POPUP_MODE_MASK << XMAP5_MODE_WORD_POPUP_MODE_SHIFT)
#define XMAP5_MODE_WORD_POPUP_PAGE_SHIFT             0 /* inferred */
#define XMAP5_MODE_WORD_POPUP_PAGE_MASK              0x1fu
#define XMAP5_MODE_WORD_POPUP_PAGE_INPLACE (XMAP5_MODE_WORD_POPUP_PAGE_MASK << XMAP5_MODE_WORD_POPUP_PAGE_SHIFT)

/* established */
#define XMAP5_BOOT_MODE_WORD_DID0                    0x82000000u
#define XMAP5_CHIP_COUNT                             0x5u /* established */
#define XMAP5_CLUT_ENTRIES                           0x2000u /* established */
#define XMAP5_MODE_ENTRIES                           0x20u /* established */
#define XMAP5_TEXTPORT_CLUT_BASE                     0x1000u /* established */
#define XMAP5_WINDOW_SIZE                            0x20u /* inferred */

#endif /* XMAP5_GEN_H */
