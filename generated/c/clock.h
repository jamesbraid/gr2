/* generated from devices/clock/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 c4a35f8b4dcf5d782d54295c095b07b10053637439161cdd9147297c09548438 */
/* Express board configuration ports and pixel clock control */
#ifndef GR2_CLK_GEN_H
#define GR2_CLK_GEN_H

#include <stdint.h>


/*
 * Read: board revision and, on revision 4 and up, the monitor code. Bits 3:0
 * read back inverted (board revision is the complement, zero means no board).
 * On revision 4 and up bits 7:4, not inverted, are the monitor code. Below
 * revision 4 bit 5 is read only by the diagnostic program, as two render
 * engines when set (software expectation [source]); bits 7:6 and 4 are not read
 * there. Write: pixel clock source below revision 4 (1 the 107.352 MHz crystal,
 * 2 the 132 MHz crystal, 4 the programmable clock [source]); 7 or 0x47 at
 * revision 4 and up. The read and write sides are different functions at one
 * address. [binary] A qtest can discriminate: a byte read returns the board
 * revision complemented in bits 3:0; a word read has the byte in the most
 * significant lane (NetBSD masks the low bits instead, see section 12 of
 * platforms/express/host-contract.md).
 */
/* port0: rw8, reset unknown */
#define GR2_CLK_PORT0_OFFSET                         0x6c000u /* established */
#define GR2_CLK_PORT0_MONITOR_CODE_REV4_SHIFT        4 /* established */
#define GR2_CLK_PORT0_MONITOR_CODE_REV4_MASK         0xfu
#define GR2_CLK_PORT0_MONITOR_CODE_REV4_INPLACE (GR2_CLK_PORT0_MONITOR_CODE_REV4_MASK << GR2_CLK_PORT0_MONITOR_CODE_REV4_SHIFT)
#define GR2_CLK_PORT0_BOARD_REV_N_SHIFT              0 /* established */
#define GR2_CLK_PORT0_BOARD_REV_N_MASK               0xfu
#define GR2_CLK_PORT0_BOARD_REV_N_INPLACE (GR2_CLK_PORT0_BOARD_REV_N_MASK << GR2_CLK_PORT0_BOARD_REV_N_SHIFT)

/*
 * Read below revision 4: bit 0 is monitor code bit 0; bit 1 is the Z DRAM type,
 * read only by the diagnostic program [source]; bits 3:2 both set mean no Z
 * buffer. Read at revision 4 and up: bits 1:0 backend revision as read (both
 * set fails the probe), bit 4 set means 24-bit colour (clear means 8), bit 5
 * set means Z buffer present. Write: configuration register. Below revision 4
 * bit 6 is the VC1 reset (0 holds it in reset, 1 releases it) per the IDE
 * diagnostics' own comment [source], so 0 then 0x40 (0x41 interlaced) is a VC1
 * reset pulse around the clock load; at revision 4 and up the driver writes 0
 * then 1 (5 interlaced) and the roles are inferred. [binary]
 */
/* port1: rw8, reset unknown */
#define GR2_CLK_PORT1_OFFSET                         0x6c004u /* established */
#define GR2_CLK_PORT1_Z_PRESENT_REV4_SHIFT           5 /* established */
#define GR2_CLK_PORT1_Z_PRESENT_REV4_MASK            0x1u
#define GR2_CLK_PORT1_Z_PRESENT_REV4_INPLACE (GR2_CLK_PORT1_Z_PRESENT_REV4_MASK << GR2_CLK_PORT1_Z_PRESENT_REV4_SHIFT)
#define GR2_CLK_PORT1_DEPTH24_REV4_SHIFT             4 /* established */
#define GR2_CLK_PORT1_DEPTH24_REV4_MASK              0x1u
#define GR2_CLK_PORT1_DEPTH24_REV4_INPLACE (GR2_CLK_PORT1_DEPTH24_REV4_MASK << GR2_CLK_PORT1_DEPTH24_REV4_SHIFT)
#define GR2_CLK_PORT1_NO_Z_REV3_SHIFT                2 /* established */
#define GR2_CLK_PORT1_NO_Z_REV3_MASK                 0x3u
#define GR2_CLK_PORT1_NO_Z_REV3_INPLACE (GR2_CLK_PORT1_NO_Z_REV3_MASK << GR2_CLK_PORT1_NO_Z_REV3_SHIFT)
#define GR2_CLK_PORT1_LOW2_SHIFT                     0 /* established */
#define GR2_CLK_PORT1_LOW2_MASK                      0x3u
#define GR2_CLK_PORT1_LOW2_INPLACE (GR2_CLK_PORT1_LOW2_MASK << GR2_CLK_PORT1_LOW2_SHIFT)

/*
 * Board revision below 4 only. Bits 3:2 read back inverted as the backend
 * revision (zero fails the probe); bits 1:0 are monitor code bits 2:1; bits 5:4
 * are the option video board revision, inverted. Not read at revision 4 and up.
 * [binary]
 */
/* port2: r8, reset unknown */
#define GR2_CLK_PORT2_OFFSET                         0x6c008u /* established */
#define GR2_CLK_PORT2_OPTION_REV_N_REV3_SHIFT        4 /* established */
#define GR2_CLK_PORT2_OPTION_REV_N_REV3_MASK         0x3u
#define GR2_CLK_PORT2_OPTION_REV_N_REV3_INPLACE (GR2_CLK_PORT2_OPTION_REV_N_REV3_MASK << GR2_CLK_PORT2_OPTION_REV_N_REV3_SHIFT)
#define GR2_CLK_PORT2_BACKEND_REV_N_SHIFT            2 /* established */
#define GR2_CLK_PORT2_BACKEND_REV_N_MASK             0x3u
#define GR2_CLK_PORT2_BACKEND_REV_N_INPLACE (GR2_CLK_PORT2_BACKEND_REV_N_MASK << GR2_CLK_PORT2_BACKEND_REV_N_SHIFT)
#define GR2_CLK_PORT2_MONITOR_CODE_HI_SHIFT          0 /* established */
#define GR2_CLK_PORT2_MONITOR_CODE_HI_MASK           0x3u
#define GR2_CLK_PORT2_MONITOR_CODE_HI_INPLACE (GR2_CLK_PORT2_MONITOR_CODE_HI_MASK << GR2_CLK_PORT2_MONITOR_CODE_HI_SHIFT)

/*
 * Board revision below 4 only: frame-buffer memory slot presence; a slot is
 * empty when both of its bits are set (slot A bits 1:0, slot B bits 3:2, slot C
 * bits 5:4). Colour depth is 24 with all three populated, 16 with A and B only,
 * otherwise 8. [binary] NetBSD multiplies the populated count by 8 instead
 * [public].
 */
/* port3: r8, reset unknown */
#define GR2_CLK_PORT3_OFFSET                         0x6c00cu /* established */
#define GR2_CLK_PORT3_SLOT_C_EMPTY_SHIFT             4 /* established */
#define GR2_CLK_PORT3_SLOT_C_EMPTY_MASK              0x3u
#define GR2_CLK_PORT3_SLOT_C_EMPTY_INPLACE (GR2_CLK_PORT3_SLOT_C_EMPTY_MASK << GR2_CLK_PORT3_SLOT_C_EMPTY_SHIFT)
#define GR2_CLK_PORT3_SLOT_B_EMPTY_SHIFT             2 /* established */
#define GR2_CLK_PORT3_SLOT_B_EMPTY_MASK              0x3u
#define GR2_CLK_PORT3_SLOT_B_EMPTY_INPLACE (GR2_CLK_PORT3_SLOT_B_EMPTY_MASK << GR2_CLK_PORT3_SLOT_B_EMPTY_SHIFT)
#define GR2_CLK_PORT3_SLOT_A_EMPTY_SHIFT             0 /* established */
#define GR2_CLK_PORT3_SLOT_A_EMPTY_MASK              0x3u
#define GR2_CLK_PORT3_SLOT_A_EMPTY_INPLACE (GR2_CLK_PORT3_SLOT_A_EMPTY_MASK << GR2_CLK_PORT3_SLOT_A_EMPTY_SHIFT)

/*
 * Pixel clock serial or command port. Board revision below 4: 17 command bytes,
 * each a clock register number in bits 7:4 and its value in bits 3:0
 * (inferred). Revision 4 and up: 56 single-bit writes (bit 0 is the data bit,
 * bit 1 set on the last). The chips are not named by any binary; fields and
 * formula in README.md. [binary] A qtest can discriminate: count the writes of
 * one clock load (17 or 56).
 */
/* data: w8, reset unknown */
#define GR2_CLK_DATA_OFFSET                          0x6c020u /* established */
#define GR2_CLK_DATA_LAST_SHIFT                      1 /* established */
#define GR2_CLK_DATA_LAST_MASK                       0x1u
#define GR2_CLK_DATA_LAST_INPLACE (GR2_CLK_DATA_LAST_MASK << GR2_CLK_DATA_LAST_SHIFT)
#define GR2_CLK_DATA_BIT_SHIFT                       0 /* established */
#define GR2_CLK_DATA_BIT_MASK                        0x1u
#define GR2_CLK_DATA_BIT_INPLACE (GR2_CLK_DATA_BIT_MASK << GR2_CLK_DATA_BIT_SHIFT)

/*
 * The port1 read-side fields at board revision 4 and up, which differ from the
 * fields the port entry lists for revisions below 4. [binary] Gr2Probe.
 */
/* word PORT1_READ_REV4: 8 bits */
#define GR2_CLK_PORT1_READ_REV4_WIDTH                8 /* established */
#define GR2_CLK_PORT1_READ_REV4_Z_PRESENT_SHIFT      5 /* established */
#define GR2_CLK_PORT1_READ_REV4_Z_PRESENT_MASK       0x1u
#define GR2_CLK_PORT1_READ_REV4_Z_PRESENT_INPLACE (GR2_CLK_PORT1_READ_REV4_Z_PRESENT_MASK << GR2_CLK_PORT1_READ_REV4_Z_PRESENT_SHIFT)
#define GR2_CLK_PORT1_READ_REV4_DEPTH24_SHIFT        4 /* established */
#define GR2_CLK_PORT1_READ_REV4_DEPTH24_MASK         0x1u
#define GR2_CLK_PORT1_READ_REV4_DEPTH24_INPLACE (GR2_CLK_PORT1_READ_REV4_DEPTH24_MASK << GR2_CLK_PORT1_READ_REV4_DEPTH24_SHIFT)
#define GR2_CLK_PORT1_READ_REV4_OPTION_REV_N_SHIFT   2 /* established */
#define GR2_CLK_PORT1_READ_REV4_OPTION_REV_N_MASK    0x3u
#define GR2_CLK_PORT1_READ_REV4_OPTION_REV_N_INPLACE (GR2_CLK_PORT1_READ_REV4_OPTION_REV_N_MASK << GR2_CLK_PORT1_READ_REV4_OPTION_REV_N_SHIFT)
#define GR2_CLK_PORT1_READ_REV4_BACKEND_REV_SHIFT    0 /* established */
#define GR2_CLK_PORT1_READ_REV4_BACKEND_REV_MASK     0x3u
#define GR2_CLK_PORT1_READ_REV4_BACKEND_REV_INPLACE (GR2_CLK_PORT1_READ_REV4_BACKEND_REV_MASK << GR2_CLK_PORT1_READ_REV4_BACKEND_REV_SHIFT)

/*
 * The port1 write-side configuration register below board revision 4, bit by
 * bit. The names and polarities are the IDE diagnostics' own comment on the
 * configuration register [source] (software expectation, not a hardware
 * measurement). Gr2StartClock and Gr2SetMonitor write only 0, 0x40 and 0x41;
 * Gr2AdjGenlock also writes 0x41 ORed with a 3-bit select in bits 3:1 [binary].
 * A separate word because the read side of the same port has other fields.
 */
/* word PORT1_WRITE_REV3: 8 bits */
#define GR2_CLK_PORT1_WRITE_REV3_WIDTH               8 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_SOFT_RESET_SHIFT    7 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_SOFT_RESET_MASK     0x1u
#define GR2_CLK_PORT1_WRITE_REV3_SOFT_RESET_INPLACE (GR2_CLK_PORT1_WRITE_REV3_SOFT_RESET_MASK << GR2_CLK_PORT1_WRITE_REV3_SOFT_RESET_SHIFT)
#define GR2_CLK_PORT1_WRITE_REV3_VC1_RUN_SHIFT       6 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_VC1_RUN_MASK        0x1u
#define GR2_CLK_PORT1_WRITE_REV3_VC1_RUN_INPLACE (GR2_CLK_PORT1_WRITE_REV3_VC1_RUN_MASK << GR2_CLK_PORT1_WRITE_REV3_VC1_RUN_SHIFT)
#define GR2_CLK_PORT1_WRITE_REV3_BACKEND_ABSENT_SHIFT 5 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_BACKEND_ABSENT_MASK 0x1u
#define GR2_CLK_PORT1_WRITE_REV3_BACKEND_ABSENT_INPLACE (GR2_CLK_PORT1_WRITE_REV3_BACKEND_ABSENT_MASK << GR2_CLK_PORT1_WRITE_REV3_BACKEND_ABSENT_SHIFT)
#define GR2_CLK_PORT1_WRITE_REV3_VIDEO_TX_OFF_SHIFT  4 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_VIDEO_TX_OFF_MASK   0x1u
#define GR2_CLK_PORT1_WRITE_REV3_VIDEO_TX_OFF_INPLACE (GR2_CLK_PORT1_WRITE_REV3_VIDEO_TX_OFF_MASK << GR2_CLK_PORT1_WRITE_REV3_VIDEO_TX_OFF_SHIFT)
#define GR2_CLK_PORT1_WRITE_REV3_SHIFTREG_SEL_SHIFT  1 /* unknown */
#define GR2_CLK_PORT1_WRITE_REV3_SHIFTREG_SEL_MASK   0x7u
#define GR2_CLK_PORT1_WRITE_REV3_SHIFTREG_SEL_INPLACE (GR2_CLK_PORT1_WRITE_REV3_SHIFTREG_SEL_MASK << GR2_CLK_PORT1_WRITE_REV3_SHIFTREG_SEL_SHIFT)
#define GR2_CLK_PORT1_WRITE_REV3_SGI_MONITOR_OFF_SHIFT 0 /* inferred */
#define GR2_CLK_PORT1_WRITE_REV3_SGI_MONITOR_OFF_MASK 0x1u
#define GR2_CLK_PORT1_WRITE_REV3_SGI_MONITOR_OFF_INPLACE (GR2_CLK_PORT1_WRITE_REV3_SGI_MONITOR_OFF_MASK << GR2_CLK_PORT1_WRITE_REV3_SGI_MONITOR_OFF_SHIFT)

#define GR2_CLK_BOARD_REV_SPLIT                      0x4u /* established */
#define GR2_CLK_COMMAND_BYTES_REV3                   0x11u /* established */
#define GR2_CLK_EXTRA_BYTE_REV3                      0xa5u /* established */
#define GR2_CLK_LOAD_REV3                            0x40u /* inferred */
#define GR2_CLK_SEL_60HZ                             0x1u /* inferred */
#define GR2_CLK_SEL_72HZ                             0x2u /* inferred */
#define GR2_CLK_SEL_OTHER                            0x4u /* inferred */
#define GR2_CLK_SEL_REV4                             0x7u /* established */
#define GR2_CLK_SERIAL_BYTES_REV4                    0x7u /* established */

#endif /* GR2_CLK_GEN_H */
