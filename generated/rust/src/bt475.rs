// @generated from devices/bt475/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 7393a3aca6c7db38b813fcd17f97485c3cadb0a4b1c5e006f49c7c1e95824dab
// Brooktree Bt475 and Bt477 RAMDAC: datasheet port map only, no Express use found
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

pub const SEL_ADDR_READ: u32 = 0x3; // software expectation
pub const SEL_ADDR_WRITE: u32 = 0x0; // established
pub const SEL_COMMAND: u32 = 0x6; // software expectation
pub const SEL_OVERLAY_DATA: u32 = 0x5; // software expectation
pub const SEL_OVERLAY_READ: u32 = 0x7; // software expectation
pub const SEL_OVERLAY_WRITE: u32 = 0x4; // software expectation
pub const SEL_PALETTE: u32 = 0x1; // software expectation
pub const SEL_READ_MASK: u32 = 0x2; // software expectation
