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
`Gr2PositionCursor`, `Gr2SetCursorHotspot`, `Gr2SetMonitor`, `_Gr2CreateDummyDID`, the PROM text port, the X server cursor code. Added 2026-12-10: `gfx.o` and `rrm.o` contain no cursor symbol at all, and `gr2.o` refers to `Gr2PositionCursor` only through a data relocation at `0x50` of its board-operation table (the hotspot setter has one call), so the pointer y reaches the driver through a table entry and not a named call. The common-layer caller is found (2026-12-10): `GfxProto` in `gfx.o` (IP22 `0x175c`) handles two stream-message types by calling table slot `+0x18` (`0x17e8` to `0x17f4`; `Gr2PositionCursor` is the table's entry at `.data+0x88` in `gr2.o`, seventh from the start of the table at `.data+0x70`) with the board record, `x` from message word 1 and `y` from word 2. The messages are built by `positionCursor` and `positionCursorAll` in `shmiq.o` (`0x0`, `0x9c`) from two words of the shared-queue state at `+0x1c` and `+0x20`, which `copyEventData` fills from two signed half-words of each queued event (`lh` at `+8` and `+10`, `0x2dc` to `0x2f4`) and `shmiq_wput` from an ioctl (`0xa94`). No object on the path negates or offsets `y`; the same arithmetic is in the IP20 `gr2.a` (`Gr2PositionCursor` `0xa78` to `0xaa4`). So the pointer's y direction is whatever the producer of the queue's valuators uses, which is outside the kernel, and the formula `y + height - 1024` gives a sensible register value for a top-origin or a bottom-origin pointer only if the VC1's own y runs the opposite way; neither is read. Unknown: no object held decides it; the X server's input code that fills the queue (`Xsgi`, not traced) is the remaining route. Next: that code, and the line programs of the 768-line timing files once the encoding is known.

## 8. Which display IDs the X server gives double-buffered windows

The mechanism is settled: XMAP5 pixel modes 4 and 5 are the 12-bit double-buffered modes, a swap is one mode-word write per window at address `id * 4` applied at
retrace, and the VC1 line tables carry the id as `(x << 5) | id` ([xmap5](../devices/xmap5/README.md)). **The kernel takes display IDs from the request rather than allocating them** (inferred,
read 2026-12-10; the two indirect calls below are not resolved): `RRM_LoadDisplayMode` in `rrm.o` (IP20 boot set, sha256 `9cfafdd10870873454d4df20163c350a768c61f3e4a8ae2ad6223573cd2554b4`, `0x2d40` to `0x2eb4`, the whole function) takes the display ID from word 2 of the
request, refuses it when it is negative or not below the count at `+0x34` of the record that word 4 of its first argument points to (the board record, inferred), hands it to the board's load-mode entry with the mode word (indirect calls through record slots `+0x50` at `0x2dd4` and `+0x4c` at `0x2e9c`, targets not resolved),
and stores the request's flags word in a per-ID table at that record's `+0x38`. `rrmAllocPcxid` (`0x2fbc`) takes the first free slot of a board pointer table and stores its index at record `+0x38`, which by
its name is a rendering-context slot (inferred), not a display ID. So the choice of ID per window and per buffer is the X server's. Not traced: which of the 32 IDs a window of each visual receives, and whether
IDs are shared by windows of one visual. Routes tried: `expvc1ComputeDIDTable` (`gr2_ddx/asm/exp_vc1.s` line 396) and `expValidateSwapbuf` (`exp_window.s` line 2122)
located and not read in full (the decompiled `expvc1ComputeDIDTable` is about 1400 lines of unnamed fields); `expDrawCID` and `expNeedCID` (lines 7539 and 7630) are clip-id
routines. Next: read `expvc1ComputeDIDTable` and the callers that pass it the window record's field at `0x54` less 3.
