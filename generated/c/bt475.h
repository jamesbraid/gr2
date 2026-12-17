/* generated from devices/bt475/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 d6b8e6fa28126630f8c695b0887a0ada76c014270f8f8870c95a8f02fc7ed23d */
/* Brooktree Bt475 and Bt477 RAMDAC: datasheet port map only, no Express use
 * found */
#ifndef BT475_GEN_H
#define BT475_GEN_H

#include <stdint.h>


/*
 * Command register (select 110), from the datasheet; operational only while the
 * 475/471 (477/471) pin is high. Not initialised at power-up; the two reserved
 * bits must be written 0 (bit 7) and 1 (bit 6).
 */
/* word COMMAND: 8 bits; Brooktree Bt475/Bt477 datasheet
 * (docs/Brooktree_Bt475_477.pdf), Table 1 */
#define BT475_COMMAND_WIDTH                          8 /* established */
#define BT475_COMMAND_RESERVED_ZERO_SHIFT            7 /* established */
#define BT475_COMMAND_RESERVED_ZERO_MASK             0x1u
#define BT475_COMMAND_RESERVED_ZERO_INPLACE (BT475_COMMAND_RESERVED_ZERO_MASK << BT475_COMMAND_RESERVED_ZERO_SHIFT)
#define BT475_COMMAND_RESERVED_ONE_SHIFT             6 /* established */
#define BT475_COMMAND_RESERVED_ONE_MASK              0x1u
#define BT475_COMMAND_RESERVED_ONE_INPLACE (BT475_COMMAND_RESERVED_ONE_MASK << BT475_COMMAND_RESERVED_ONE_SHIFT)
#define BT475_COMMAND_SETUP_SHIFT                    5 /* established */
#define BT475_COMMAND_SETUP_MASK                     0x1u
#define BT475_COMMAND_SETUP_INPLACE (BT475_COMMAND_SETUP_MASK << BT475_COMMAND_SETUP_SHIFT)
#define BT475_COMMAND_BLUE_SYNC_SHIFT                4 /* established */
#define BT475_COMMAND_BLUE_SYNC_MASK                 0x1u
#define BT475_COMMAND_BLUE_SYNC_INPLACE (BT475_COMMAND_BLUE_SYNC_MASK << BT475_COMMAND_BLUE_SYNC_SHIFT)
#define BT475_COMMAND_GREEN_SYNC_SHIFT               3 /* established */
#define BT475_COMMAND_GREEN_SYNC_MASK                0x1u
#define BT475_COMMAND_GREEN_SYNC_INPLACE (BT475_COMMAND_GREEN_SYNC_MASK << BT475_COMMAND_GREEN_SYNC_SHIFT)
#define BT475_COMMAND_RED_SYNC_SHIFT                 2 /* established */
#define BT475_COMMAND_RED_SYNC_MASK                  0x1u
#define BT475_COMMAND_RED_SYNC_INPLACE (BT475_COMMAND_RED_SYNC_MASK << BT475_COMMAND_RED_SYNC_SHIFT)
#define BT475_COMMAND_EIGHT_BIT_SHIFT                1 /* established */
#define BT475_COMMAND_EIGHT_BIT_MASK                 0x1u
#define BT475_COMMAND_EIGHT_BIT_INPLACE (BT475_COMMAND_EIGHT_BIT_MASK << BT475_COMMAND_EIGHT_BIT_SHIFT)
#define BT475_COMMAND_SLEEP_SHIFT                    0 /* established */
#define BT475_COMMAND_SLEEP_MASK                     0x1u
#define BT475_COMMAND_SLEEP_INPLACE (BT475_COMMAND_SLEEP_MASK << BT475_COMMAND_SLEEP_SHIFT)

#define BT475_SEL_ADDR_READ                          0x3u /* established */
#define BT475_SEL_ADDR_WRITE                         0x0u /* established */
#define BT475_SEL_COMMAND                            0x6u /* established */
#define BT475_SEL_OVERLAY_DATA                       0x5u /* established */
#define BT475_SEL_OVERLAY_READ                       0x7u /* established */
#define BT475_SEL_OVERLAY_WRITE                      0x4u /* established */
#define BT475_SEL_PALETTE                            0x1u /* established */
#define BT475_SEL_READ_MASK                          0x2u /* established */

#endif /* BT475_GEN_H */
