# Open questions: VC1 on the Express board

## 1. Line-program encoding and the frame table's line counts

The 237-half-word images and the frame table's records decode to a shape (header, `lines, address` pairs, `ff ff`) but the record counts
sum to 1105 (60 Hz) and 1101 (72 Hz) lines against a conventional 1066 or 1072, and the line-program words are not decoded. Routes tried:
byte dumps of every shipped file; Entry board tables (newport), which use a different shape. Next: the LSI Logic VC1 data sheet (not
held, searched `VC1`), `ide.IP20` video-timing diagnostics, the `*.u` names that look like annotated listings (`vof` files are
binary here).

## 3. Monitor code meaning

Which physical monitor each code 0 to 15 means. Partly answered by gfxinfo's own names for codes 0 to 7 (1 and 4 "19 inch", 2 and 5 "16 inch", 3 "20 inch", 6 "14 inch", 7 unknown; [host contract](../platforms/express/host-contract.md#monitor-codes-the-kernel-refusal-and-gfxinfos-names)); why two codes share a size, and codes 8 to 15, are open. Next: Owner's Guide and monitor cable documents, `ide.IP20`.

## 4. Missing timing files and 120 Hz stereo

The TR lists 1024 by 768 at 60, 72 and 30 Hz and 120 Hz stereo; the held `vof` directory has `iris3k`, `presenter` and `rs343a`
but no obvious 72 Hz 1024 by 768 or stereo file. Next: search other IRIX media sets for further `GR2/vof` files.

## 5. Cursor glyph encoding and colours

Kernel loads zeros; the PROM glyph (256 half-words at SRAM `0x200`) is not decoded. The X server's layout (two 32-word planes, foreground then
background) and its colours (`0x1c01` foreground, `0x1c02` background) were read 2026-12-10 and are on the VC1 page, "Cursor". Still open: which plane
the chip treats as code bit 0 and which pixel order the half-words take inside a row, and the PROM glyph's layout. Next: decode the PROM's cursor data
(a 32-by-32 console arrow would show the plane and row order if the PROM image is read with the X server's layout).

## 6. VC1 revision values and `testreg` semantics

The Indigo's part reads 2 by the gfxinfo decode and the captures; whether other addresses return other test data is unknown. Next: none
from software.

## 7. Where a short mode sits on the screen and which way cursor y runs

Modes below 1280 by 1024 (the 1024 by 768 and the interlaced and video files) have a different width and height, a display-ID table ending at
`0x1300`, and a cursor y term of `pointer y + height - 1024`, clamped at zero, that cannot be right for a pointer y counted from the top. Routes tried:
`Gr2PositionCursor`, `Gr2SetCursorHotspot`, `Gr2SetMonitor`, `_Gr2CreateDummyDID`, the PROM text port, the X server cursor code. Next: the
callers of `Gr2PositionCursor` in `gfx.o` and `rrm.o`, and the line programs of the 768-line timing files once the encoding is known.

## 8. Which display IDs the X server gives double-buffered windows

The mechanism is settled: XMAP5 pixel modes 4 and 5 are the 12-bit double-buffered modes, a swap is one mode-word write per window at address `id * 4` applied at
retrace, and the VC1 line tables carry the id as `(x << 5) | id` ([xmap5](../devices/xmap5/README.md)). Not traced: which of the 32 ids a window of each visual
receives, and whether ids are shared by windows of one visual. Routes tried (2026-12-10): located `expvc1ComputeDIDTable` (`gr2_ddx/asm/exp_vc1.s` line 396),
`expValidateSwapbuf` (`exp_window.s` line 2122) and `expInitiateBufferSwap` (line 6571); `expDrawCID` and `expNeedCID` (lines 7539 and 7630) are clip-id
routines, not the display-id allocator. None of these was read in full. Next: read `expvc1ComputeDIDTable` and the id allocation in `rrm.s`.
