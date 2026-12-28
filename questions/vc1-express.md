# Open questions: VC1 on the Express board

## 1. Line-program state bits and the `ccir60.u` rate

The frame table and line-program layout are decoded ([VC1 page](../devices/vc1-express/README.md#frame-table-and-line-programs)). Open:
what each bit of the state bytes drives, and why `ccir60.u` works out to 54.5 Hz. Routes tried: parsing all 14 held files; the VC2
specification (different state words). Next: the LSI Logic VC1 data sheet (not held, searched `VC1`), or correlating states with pixel
positions across files.

## 3. Monitor code meaning

Which physical monitor each code 0 to 15 means. Partly answered by gfxinfo's own names for codes 0 to 7 (1 and 4 "19 inch", 2 and 5 "16 inch", 3 "20 inch", 6 "14 inch", 7 unknown; [host contract](../platforms/express/host-contract.md#monitor-codes-the-kernel-refusal-and-gfxinfos-names)); why two codes share a size, and codes 8 to 15, are open. Next: Owner's Guide and monitor cable documents, `ide.IP20`.

## 4. Missing timing files and 120 Hz stereo

The TR lists 1024 by 768 at 60, 72 and 30 Hz and 120 Hz stereo; the held `vof` directory has `iris3k`, `presenter` and `rs343a`
but no obvious 72 Hz 1024 by 768 or stereo file. Next: search other IRIX media sets for further `GR2/vof` files.

## 6. VC1 revision values and `testreg` semantics

The Indigo's part reads 2 by the gfxinfo decode and the captures. Revision 1 is known from the IDE diagnostics to lack SRAM read-back and to need the divide pair as one 16-bit write ([revision differences](../devices/vc1-express/README.md#revision-differences)). Open: whether other addresses return other test data, and what other revisions exist. Next: the LSI Logic VC1 data sheet (not held).

## 7. Which way the pointer y runs for a short mode

**Partly answered** as a reading (inferred) in the [VC1 page](../devices/vc1-express/README.md#cursor): `Gr2PositionCursor` adds `max(0, pointer y + height - 1024)` to the y register, which fits a pointer y counted from the top of a 1024-line space in which a short CRT picture occupies the bottom `height` lines, while a 768-line panel (monitor code `0x82`) is the top 768 rows and gets no correction. The pointer's y reaches the driver through `GfxProto` in `gfx.o` (table slot `+0x18`) from `positionCursor` and `positionCursorAll` in `shmiq.o`, built from two signed half-words of each queued event; no object on that path changes y. Open: the producer of those event values (the X server's input code, `Xsgi`, not traced) would confirm that the pointer space has the `1024 - height` offset for a CRT mode; and the IP22 PROM's RECTCOPY flips with 768 on a panel without the 256 that its text tokens get, so either the copy routine adds the offset (GE routine 201 not decoded for this) or the PROM's panel scroll is not in the same space. No shipped software reads the line programs for a short mode, so the picture's first scanned line stays tied to the timing file (question 1).

## 8. Which display IDs the X server gives double-buffered windows

Mechanism and the kernel's part are on the [VC1 page](../devices/vc1-express/README.md#display-ids). Open: which of the 32 IDs a window of each visual receives, and whether IDs are shared by windows of one visual. Routes tried: `expvc1ComputeDIDTable` (`gr2_ddx/asm/exp_vc1.s` line 396) and `expValidateSwapbuf` (`exp_window.s` line 2122) located and not read in full (the decompiled `expvc1ComputeDIDTable` is about 1400 lines of unnamed fields). Next: read `expvc1ComputeDIDTable` and the callers that pass it the window record's field at `0x54` less 3.
