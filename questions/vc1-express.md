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

## 7. Which way the pointer y runs for a short mode

**Partly answered** as a reading (inferred) in the [VC1 page](../devices/vc1-express/README.md#cursor): `Gr2PositionCursor` adds `max(0, pointer y + height - 1024)` to the y register, which fits a pointer y counted from the top of a 1024-line space in which a short CRT picture occupies the bottom `height` lines, while a 768-line panel (monitor code `0x82`) is the top 768 rows and gets no correction. The pointer's y reaches the driver through `GfxProto` in `gfx.o` (table slot `+0x18`) from `positionCursor` and `positionCursorAll` in `shmiq.o`, built from two signed half-words of each queued event; no object on that path changes y. Open: the producer of those event values (the X server's input code, `Xsgi`, not traced) would confirm that the pointer space has the `1024 - height` offset for a CRT mode; and the IP22 PROM's RECTCOPY flips with 768 on a panel without the 256 that its text tokens get, so either the copy routine adds the offset (GE routine 201 not decoded for this) or the PROM's panel scroll is not in the same space. No shipped software reads the line programs for a short mode, so the picture's first scanned line stays tied to the timing file (question 1).

## 8. Which display IDs the X server gives double-buffered windows

**Partly answered.** The mechanism is settled: XMAP5 pixel modes 4 and 5 are the 12-bit double-buffered modes, a swap is one mode-word write per window at address `id * 4` applied at
retrace, and the VC1 line tables carry the id as `(x << 5) | id` ([xmap5](../devices/xmap5/README.md)). **The kernel takes display IDs from the request rather than allocating them** (inferred,
read 2026-12-10; the two indirect calls below are not resolved): `RRM_LoadDisplayMode` in `rrm.o` (IP20 boot set, sha256 `9cfafdd10870873454d4df20163c350a768c61f3e4a8ae2ad6223573cd2554b4`, `0x2d40` to `0x2eb4`, the whole function) takes the display ID from word 2 of the
request, refuses it when it is negative or not below the count at `+0x34` of the record that word 4 of its first argument points to (the board record, inferred), hands it to the board's load-mode entry with the mode word (indirect calls through record slots `+0x50` at `0x2dd4` and `+0x4c` at `0x2e9c`, targets not resolved),
and stores the request's flags word in a per-ID table at that record's `+0x38`. `rrmAllocPcxid` (`0x2fbc`) takes the first free slot of a board pointer table and stores its index at record `+0x38`, which by
its name is a rendering-context slot (inferred), not a display ID. So the choice of ID per window and per buffer is the X server's. Not traced: which of the 32 IDs a window of each visual receives, and whether
IDs are shared by windows of one visual. Routes tried: `expvc1ComputeDIDTable` (`gr2_ddx/asm/exp_vc1.s` line 396) and `expValidateSwapbuf` (`exp_window.s` line 2122)
located and not read in full (the decompiled `expvc1ComputeDIDTable` is about 1400 lines of unnamed fields); `expDrawCID` and `expNeedCID` (lines 7539 and 7630) are clip-id
routines. Next: read `expvc1ComputeDIDTable` and the callers that pass it the window record's field at `0x54` less 3.
