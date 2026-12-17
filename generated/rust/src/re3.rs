// @generated from devices/re3/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 e6d8d442964e340bf1422990663c1f45d480391d3f9a6e48ffc779c73c026152
// RE3 raster engine: host-visible register banks
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

/// Not an RE3 register: a word of the GE7 shared RAM (the geometry page's shared_ram) that the full microcode writes with the RE3 revision, listed here b (established)
pub mod revision_word {
    pub const WIDTH: u32 = 32;
    pub const OFFSET: u64 = 0x1ffe0;
    pub mod upper { // bits 7:4, unknown
        pub const SHIFT: u32 = 4;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod revision { // bits 3:0, established
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0xf;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// First word of the bank [public] a public driver's memory map calls the 27-bit registers. Extent, register names and reset values unknown. No shipped p (unknown)
pub mod bank_27bit {
    pub const WIDTH: u32 = 32;
    pub const OFFSET: u64 = 0x6c200;
}
/// First word of the bank [public] a public driver's memory map calls the 24-bit registers. Extent, register names and reset values unknown; no shipped p (unknown)
pub mod bank_24bit {
    pub const WIDTH: u32 = 32;
    pub const OFFSET: u64 = 0x6c280;
}
/// First word of the bank [public] a public driver's memory map calls the 32-bit registers. Extent, register names and reset values unknown; no shipped p (unknown)
pub mod bank_32bit {
    pub const WIDTH: u32 = 32;
    pub const OFFSET: u64 = 0x6c600;
}
