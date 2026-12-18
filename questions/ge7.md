# GE7: open questions

Each entry: the question, the routes tried, the next route. Answered questions move into [devices/ge7](../devices/ge7/README.md) and are
deleted here. Grades and provenance tags as in [AGENTS.md](../AGENTS.md).

## 1. What do the microword fields mean?

Partly answered: sequencer target, control and condition, and the input slot field are in [microcode.md](../platforms/express/microcode.md).
The rest (data path, RE3 output) is [microcode.md](microcode.md) items 1 and 2. The GR4 schematic sheets "GE7 Ucode & Shared RAM"
and "2GE7 ASIC" remain a route (poor text layer, manual read).

## 2. How does the HQ2 spread primitives over the engines?

The Technical Report says the command engine delegates one primitive to each engine; no binary read shows the policy. Routes tried:
`NUMGE` writes (count only); every GE slot access in the PROM, kernel driver and diagnostic program (all are probe, load or revision
reads, none selects an engine). Next: the HQ2 microcode routine reached from the vertex-attribute entries of `hq2.bin`, which holds the
engine counter if there is one (this is the HQ2 page's decode).

## 3. Header words the loader does not read

`ge7.bin` header words at `0x08` (`0xe0`) and `0x18` (`0xfd`, `0xeb` in the PROM image) and the half-word at record offset 2 (always 1).
The trailing record half-word is settled: a checksum (see [devices/ge7](../devices/ge7/README.md)). Routes tried: comparison of both images;
values against counts in the file (the `0x18` word matches the number of constants in use). Next: compare against a different `ge7.bin` build
(other IRIX releases have different microcode builds in the Library).

## 4. Slots 1 to 7 and the unprobed offsets of slot 0

**Partly answered.** The shipped probe stores to and loads from absent slots with no bus-error guard, so the drivers rely on no fault
(inferred; [host contract section 4](../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant)). Still open: does an absent slot read zero or echo a value? Do the load window and the revision read exist in each populated slot
or only slot 0 (the `+0x3f4` word itself exists per slot: the diagnostic's manufacturing-only RAM dump writes it for engines 0 to 7, see the GE7 page)? What are the offsets `+0x683f8` to `+0x683ff` and the storage between the probed offsets and the window? Routes
tried: every access to `+0x68000` to `+0x69fff` in the PROM, the kernel objects and the diagnostic program. The absent-slot answer needs a load from an unpopulated slot on a board with fewer engines (hardware); no shipped software depends on it. Next: the diagnostic
program's per-engine tests (`gr2_GeBusTest`, `gr2_GeFifoTest`, `gr2_GeSeqTest`, `gr2_FloatOpsTest`, `gr2_Ram12Test`, `gr2_ShramTest`,
`gr2_SeedRomTest`, `gr2_SqRomTest`) read in full: their names suggest the per-engine RAM, FIFO and ROMs they exercise.

## 5. Fog: the open points

[fog.md](../platforms/express/fog.md) traces the token, the stored words, the per-vertex block, the sign and source of the eye distance (the inverse projection row at state `0xb9` to `0xbc`) and the EXP and EXP2 scaling. Left open: a numeric stepping run of the projection routine (GE7 298 and the inverse at 1053) and of the product at 376 to 479, which needs the select 4, RAM2 destination, register source and pointer rules of [microcode.md](microcode.md) item 1 and the [calls and returns](../platforms/express/microcode.md#calls-and-returns) reading; the multiplier selects 4 and 7 at GE7 2759; the polarity of flag line `0x60` and what flag line `0x95` tests; why no point routine reads the fog words; and whether RE3's own fog stage can be driven. Routes tried: both GL core builds' `PassFog`, `EnableFog`, `PassMatrix` and `UpdateMatrixState`, a scan of every GE7 word that loads or stores the fog and matrix state addresses, the stepping model on GE7 2753, 3074 and 298. Next: extend the stepping model with the rules in microcode.md and run 298 on a test projection; or a board scene with linear fog.

## 6. HQ2 slots and GE7 routines with no documented role

Of the 426 first-level HQ2 slots and 236 GE7 routines in the 6.5 microcode, 266 slots and 111 routines still have no role
beyond their walk length and start. Of the slots, 86 end their walk without starting a routine and 86 share one of
24 routines with another undocumented slot. What is known for each is only the operand count, the GE7 start and the RE3
addresses the routine can write ([hq2-slot-table.md](../platforms/express/hq2-slot-table.md)). Why they stay open: no shipped
GL core, kernel object or X driver was found to send them, or the sender is listed without a role
([host-contract.md](../platforms/express/host-contract.md)), and the microword fields that would say what a routine does
are open ([microcode.md](microcode.md) section 1). A scan for stores at constant FIFO addresses does not settle that
nothing sends a slot: `__glExpRenderBitmap` in both 6.5 GL cores builds the slot number (396, 397 or 398) in a register, which
that scan missed, so a slot with no constant store is not shown unsent. Routes tried: constant-address stores in both GL
cores and the kernel objects, the X driver's token list, the PROM console routines, and a scan of both GL cores for a slot
number loaded as an immediate and shifted left two within twelve instructions (its two hits, in `__glim_SubdivPatchSGIX`, are not FIFO stores). Next: the same scan on IrisGL's `libgl.so` and the 5.3 and 6.2 X drivers, then read each
routine named in the table against the host's operand order once the microword fields are decoded.
