# Open questions: XMAP5

Each entry: the question, the routes tried, the next route. Answered questions move into the owning page and the entry is deleted.

## 1. Mode word: what the alternate-video, popup and overlay bits do

The field boundaries and codes are settled ([README](../devices/xmap5/README.md#mode-word)). Still unknown: what the chip does with the alternate-video
field (no word read sets it), what each of the four overlay-enable bits enables, the popup fields (the header's popup field at bits 8:7 overlaps the
underlay-enable bit), and whether the PROM's console colours at CLUT index 3073 and 3074 (page 12) are used by any mode word. Routes tried: the diagnostic
program's XMAP5 test and header, `expValidateMode` in `gr2.so`, `Gr2SetDisplayMode`, both PROMs. Next: the Elan TR sections on overlay and popup planes
not yet read, `expInstallOverlayMap` and `expInstallPupMap` (which write overlay and popup colours) read in full, and the 4.0.5G PROM's colour code.

## 2. The cursor colours' role

The three cursor colour entries at CLUT `0x1c01` to `0x1c03` are written by the X server (`0x1c01` foreground, `0x1c02` background as written by the server, 2026-12-10, see the VC1 page; which pixels use which entry stays inferred); that the XMAP uses exactly those as its cursor table is inferred (the XMAP9 specification's four-entry, zero-is-transparent cursor map has the same shape, [XMAP9 comparison](../devices/xmap5/README.md#the-xmap9-specification-compared)). The pointer-advance half of this question is answered in [devices/xmap5](../devices/xmap5/README.md#software-expectations). Next: `ide.IP20`'s XMAP test, for the table's role.

## 5. Chip count on XS, XS24 and XZ

**Partly answered.** Five is established for the Elan ([XMAP5 page](../devices/xmap5/README.md#what-it-is)); XS, XS24 and XZ are
inferred to carry five too. Still open: a count for those variants. The Indy XZ video board schematic draws five channels (A to E) of a part its sheets label XMAP7, a later part
than the XMAP5 of this board set. Next: board photographs in the Library cache for XMAP markings.
