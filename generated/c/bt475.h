/* generated from devices/bt475/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 7393a3aca6c7db38b813fcd17f97485c3cadb0a4b1c5e006f49c7c1e95824dab */
/* Brooktree Bt475 and Bt477 RAMDAC: datasheet port map only, no Express use
 * found */
#ifndef BT475_GEN_H
#define BT475_GEN_H

#include <stdint.h>


/* software expectation */
#define BT475_SEL_ADDR_READ                          0x3u
#define BT475_SEL_ADDR_WRITE                         0x0u /* established */
/* software expectation */
#define BT475_SEL_COMMAND                            0x6u
/* software expectation */
#define BT475_SEL_OVERLAY_DATA                       0x5u
/* software expectation */
#define BT475_SEL_OVERLAY_READ                       0x7u
/* software expectation */
#define BT475_SEL_OVERLAY_WRITE                      0x4u
/* software expectation */
#define BT475_SEL_PALETTE                            0x1u
/* software expectation */
#define BT475_SEL_READ_MASK                          0x2u

#endif /* BT475_GEN_H */
