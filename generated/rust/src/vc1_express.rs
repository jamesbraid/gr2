// @generated from devices/vc1-express/registers.toml by defs-gen - do not edit, change the source
// SPDX-License-Identifier: BSD-3-Clause
// defs-gen 5
// input sha256 743a658d7dbed19b4d50a93e98f682e0a0df63b9ec86b09d3b51c8b9c17e6cd6
// VC1 video timing, cursor and display-ID controller on the Express board
#![allow(dead_code)]
#![allow(clippy::doc_markdown)]
#![cfg_attr(rustfmt, rustfmt_skip)]

/// Internal register data port. Set the address pair to an internal register number, then write half-words; the address advances by two after each (curso (software expectation)
pub mod command {
    pub const WIDTH: u32 = 16;
    pub const OFFSET: u64 = 0x6c040;
}
/// Window to the VC1's display-ID mode registers: 32 even and 32 odd 16-bit entries (the IDE diagnostics call them DID mode registers and MODE_REG_n_E an (inferred)
pub mod xmapmode {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x6c044;
}
/// External SRAM data port. The SRAM is addressed by byte; each half-word transfer advances the address pair by two. Written from timing images and displ (software expectation)
pub mod sram {
    pub const WIDTH: u32 = 16;
    pub const OFFSET: u64 = 0x6c048;
}
/// Revision read: after addrhi = 0 and addrlo = 5, the low three bits are stored as the VC1 revision. gfxinfo decodes 1 as A and 2 as B and every capture (established)
pub mod testreg {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x6c04c;
    pub mod revision { // bits 2:0, software expectation
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x7;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
/// Low byte of the 16-bit address pair used by command and sram. Readable: the retrace shadow reads it back to save and restore the pair around interrupt (software expectation)
pub mod addrlo {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x6c050;
}
/// High byte of the address pair. Readable. [binary] (software expectation)
pub mod addrhi {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x6c054;
}
/// System control byte; readable (read-modify-write by the retrace handler and Gr2SetMonitor). Bit roles are NetBSD names [public] except as noted: 0 int (software expectation)
pub mod sysctl {
    pub const WIDTH: u32 = 8;
    pub const OFFSET: u64 = 0x6c058;
    pub mod video { // bits 7:7, unknown
        pub const SHIFT: u32 = 7;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod genlock { // bits 6:6, inferred
        pub const SHIFT: u32 = 6;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod cursor_display { // bits 5:5, software expectation
        pub const SHIFT: u32 = 5;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod cursor { // bits 4:4, inferred
        pub const SHIFT: u32 = 4;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod did { // bits 3:3, inferred
        pub const SHIFT: u32 = 3;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod core { // bits 2:2, inferred
        pub const SHIFT: u32 = 2;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod timing { // bits 1:1, unknown
        pub const SHIFT: u32 = 1;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
    pub mod interrupt { // bits 0:0, inferred
        pub const SHIFT: u32 = 0;
        pub const MASK: u32 = 0x1;
        pub const fn get(v: u32) -> u32 {
            (v >> SHIFT) & MASK
        }
        pub const fn set(v: u32, x: u32) -> u32 {
            (v & !(MASK << SHIFT)) | ((x & MASK) << SHIFT)
        }
    }
}
pub const CURSOR_X_THRESHOLD: u32 = 0x20; // software expectation
pub const REG_AUXVIDEO_MAP: u32 = 0x62; // inferred
pub const REG_BLACKOUT: u32 = 0x60; // software expectation
pub const REG_BLACKOUT_ODD: u32 = 0x61; // software expectation
pub const REG_CURSOR_BX: u32 = 0x27; // inferred
pub const REG_CURSOR_CC: u32 = 0x2e; // inferred
pub const REG_CURSOR_EP: u32 = 0x20; // software expectation
pub const REG_CURSOR_LY: u32 = 0x28; // inferred
pub const REG_CURSOR_MODE: u32 = 0x26; // inferred
pub const REG_CURSOR_RC: u32 = 0x30; // inferred
pub const REG_CURSOR_X: u32 = 0x22; // software expectation
pub const REG_CURSOR_Y: u32 = 0x24; // software expectation
pub const REG_CURSOR_YC: u32 = 0x2a; // inferred
pub const REG_DID_DIV: u32 = 0x44; // software expectation
pub const REG_DID_END: u32 = 0x42; // software expectation
pub const REG_DID_EP: u32 = 0x40; // software expectation
pub const REG_DID_LP: u32 = 0x46; // inferred
pub const REG_DID_LS_EP: u32 = 0x48; // inferred
pub const REG_DID_MOD: u32 = 0x45; // software expectation
pub const REG_DID_RC: u32 = 0x4c; // inferred
pub const REG_DID_WC: u32 = 0x4a; // inferred
pub const REG_REVISION: u32 = 0x5; // software expectation
pub const REG_VID_ENABLE: u32 = 0x14; // software expectation
pub const REG_VID_EP: u32 = 0x0; // software expectation
pub const REG_VID_FC: u32 = 0x10; // inferred
pub const REG_VID_LC: u32 = 0x2; // inferred
pub const REG_VID_LP: u32 = 0x9; // inferred
pub const REG_VID_LR: u32 = 0xd; // inferred
pub const REG_VID_LS_EP: u32 = 0xb; // inferred
pub const REG_VID_SC: u32 = 0x4; // inferred
pub const REG_VID_TSA: u32 = 0x6; // inferred
pub const REG_VID_TSB: u32 = 0x7; // inferred
pub const REG_VID_TSC: u32 = 0x8; // inferred
pub const SRAM_CURSOR_FRAME_TABLE: u32 = 0x900; // software expectation
pub const SRAM_CURSOR_GLYPH: u32 = 0xa00; // software expectation
pub const SRAM_CURSOR_LINE_LIST: u32 = 0x400; // software expectation
pub const SRAM_DID_FRAME_TABLE: u32 = 0xb00; // software expectation
pub const SRAM_DID_LINE_DEFAULT: u32 = 0x1400; // software expectation
pub const SRAM_FRAME_TABLE: u32 = 0x800; // software expectation
pub const SRAM_INTERLACED: u32 = 0x9f0; // software expectation
pub const SRAM_LINE_LIST: u32 = 0x0; // software expectation
pub const SRAM_SCREENWIDTH: u32 = 0x9f2; // software expectation
pub const SYSCTL_CURSOR_DISPLAY: u32 = 0x20; // software expectation
pub const SYSCTL_GENSYNC: u32 = 0x40; // inferred
pub const SYSCTL_LOAD: u32 = 0x3; // software expectation
pub const SYSCTL_VC1_DID: u32 = 0xc; // software expectation
