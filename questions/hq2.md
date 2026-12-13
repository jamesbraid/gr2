# HQ2: open questions

Each entry: the question, the routes tried, the next route. Answered questions move into [devices/hq2](../devices/hq2/README.md) or
[host-contract](../platforms/express/host-contract.md) and are deleted here. Provenance tags as in [AGENTS.md](../AGENTS.md).

## 1. What do `ge_ctr`, `ge_ptr`, FIFO low water and `intr` do?

The diagnostic program prints status bits 19:16, 22:20 and 13 by name and offers a write to the interrupt bit register; no IRIX or PROM
code reads or writes them. Routes tried: `gr2.a`, both PROMs, `ide.IP20`, the GL core and X driver (all `+0x6a0xx` accesses listed by
pattern search). Next: the HQ2 microcode once its instruction set is decoded (questions/ge7.md 1).

## 2. Why does user space poll `+0x6c040` and store at `+0x6d000`?

The GL core's read-back and origin paths and nothing in the kernel use these; the X driver instead polls HQ2 status bit 0 and stores to
the HQ2 finish-3 port. The user mapping (`Gr2MapGfx`) maps the register page at `+0x6a000` and the VC1 page at `+0x6c040`, so the
offsets may be a different alias. Routes tried: GL core disassembly, kernel `Gr2MapGfx`. Next: decide whether `+0x6c040` reads reflect a
copy of the finish flag (VC1 page) by reading the n32 `__glExpFinish` callers; see also questions/re3.md 2.

## 3. Exact FIFO line condition and the timeouts

Whether the line asserts at count `>=` `fifo_full` or only above it, and whether `fifo_full_timeout`, `fifo_empty_timeout` or the
low-water bit gate a second condition. Routes tried: PROM and kernel flow control, ide field names, the handler's own compare (a
software expectation of `>=`; the threshold it writes, count plus one, suits either rule), and the IRIX source library and diagnostic
program (threshold names and values only). The same section's [FIFO rules](../platforms/express/host-contract.md#the-fifo-rules-a-driver-has-to-obey) add the GR4 schematic's `GRXDLY` and `FIFO.FULL` pins and the GIO delay rules: the chip can stall a write, and what it does at a full FIFO (stall, drop or both after a timeout) is unknown. Next: none from software; the model uses `>=`
([host contract section 1](../platforms/express/host-contract.md#what-raises-the-fifo-interrupt-and-how-it-clears)).

## 4. Which microcode routine sets which finish flag, and what 481 to 484, 496 save

Needs the HQ2 instruction set. The kernel's side of the operands is read ([host contract](../platforms/express/host-contract.md#what-the-context-operands-are)); what the board saves, and what the size classes change, is not. Next: decode the routines reached from slots 481 to 484 and 496 in `hq2.bin`.

## 5. Per-variant probe register values

No source lists port values per variant; the table in host-contract section 4 is inferred. Next: board photographs and schematics, GR2
variant strings in the 4.0.5G PROM.

## 6. Other microcode releases

**Partly answered.** The IRIX 5.3 and 6.2 discs are read and their `hq2.bin` and `ge7.bin` are identified by hash ([binaries](../references/binaries.md#irix-53-install-disc-round-9), [6.2](../references/binaries.md#irix-62-install-disc-round-10)). Still open: a comparison of those `hq2.bin` images and the 6.2 `ge7.bin` with the 6.5 images.

## 7. Which register is the hardware's HQ2 revision?

**Partly answered.** Software reads two fields and both are 0 on every Indigo; which of them is the hardware's revision is not settled ([host contract section 1](../platforms/express/host-contract.md#the-hq2-revision-prom-or-kernel)). The kernel's gfxinfo path reads `hq_gepc` bits 23:16 (0 = HQ2, 1 = HQ2.1), the PROMs and the diagnostic program read status bits 31:23, and
both give 0 on every Indigo ([host contract section 1](../platforms/express/host-contract.md#the-hq2-revision-prom-or-kernel)). Nothing
in the Indigo model depends on the answer. The IP22 kernel reads the same register and never branches on it ([ip22-startup.md](../platforms/express/ip22-startup.md#hq21-and-gio64)). Next: a board that reads HQ2.1, which the Indy and Indigo2 boards are.

## 8. What is the HQ2 FIFO drain rate?

Nothing shipped or published states it. Routes tried: the Elan technical report (clock rates only), the shipped `sys/gr2hw.h` (depth and watermark constants), the kernel's and the PROM's timeouts (software budgets), the IRIX diagnostic's delays (`time_delay`, `diag_finish`) and the HQ2 slot code (a few words to a few dozen per command). Next: cycle counts of the GE7 routines behind the common tokens (stepping the GE7 routines), which give a floor per command but not the HQ2 front end's own pacing. A model's drain rate is an approximation until then.

## 9. Does a present board bus-error on unmapped offsets inside its 4 MiB window?

No software read for this work touches the padding of the window or anything above `+0x6d000`; the only accesses to unnamed space are the engine probe's, which do not fault. Routes tried: the shipped `sys/gr2hw.h` layout (5.3, 6.2), the kernel archive, the PROM, the GL core, the X driver and the diagnostic's RAM tests (offsets listed), the IRIX source's graphics diagnostics. Next: the schematic's GIO address decode (`GR-4_Schematic.pdf`, HQ2 sheets) for the chip-select terms, and a captured bus error on a probe of such an offset if one is ever published.

## 10. What does the graphics reset keep, and does HQ2 refresh the GE7 microcode DRAM?

[Host contract section 11](../platforms/express/host-contract.md#11-across-a-little-endian-restart): the PROM's byte-order flip and its reset entry assert the MC graphics reset, and no shipped code shows what a reset leaves in the HQ2 and GE7 microstores, the shared RAM or the finish flags. The GR4 board schematic (sheets 7 to 10) shows HQ2 driving a DRAM microstore for the GE7s and a GE7 `REFRESH` pin on the stall net, so the `refresh` register is probably that interval (inferred). Routes tried: PROM 4.0.5D and 4.0.5G flip routines, MC specification sections 2.9 and 5.1, the PROM graphics library, `gr2.a`, GR4 schematic sheets 7 to 10. Next: the schematic of the Indigo's own Express board set (the part list names the same RAMs by count only; the Library's HP-1 schematic is the R3000 CPU base board), the MC's list of what a warm restart resets, a model of HQ2's reset state.

## 11. Does the GR2 board's byte-lane decode follow the CPU's byte order?

[Host contract section 12](../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus): word accesses carry the same value for both byte orders; byte and half-word ports (board configuration, clock, XMAP5, Bt457, VC1) depend on whether the board decodes the byte address and count or only the word, which no source states. Routes tried: GIO specification chapters 2 and 4, MC specification, shipped `sys/mc.h`, the Express code in the IRIX source (no little-endian variant). The VB-3 and GR-4 port sheets were read ([host contract](../platforms/express/host-contract.md#what-the-vb-3-and-gr-4-port-sheets-show)): an eight-bit board-side path behind the HQ2 and a bit-for-bit GIO connection to it, so the lane choice is inside the HQ2. The MC descriptor has no endian bit in the IRIX header or source. Next: the Indigo's own Express board set, the 5.3 and 6.2 `sys/gr2hw.h` for a `_MIPSEL` variant, the MC specification's DMA mode table.

## 12. When does finish flag 1 rise for slot 417?

The routine behind slot 417 ([pipeline.md](../platforms/express/pipeline.md#slot-417-the-console-images-pixel-transfer)) ends in two control `0x34` words (fields 2 and 4) and a stall, and the R3000 Indigo PROM polls status bit 2 after its PIC1 transfer. The microcode does not show which field sets flag 1, nor whether those words wait for the pixel words (so that bit 2 follows the DMA and not the routine): the path from the HQ2 DMA port to RE3 is not decoded. Routes tried: the HQ2 walk and GE7 step of the routine in the R3000 PROM, the kernel's built-in image and the IP20 4.0.5D console image (identical apart from constants-block indices and one branch target); the diagnostic's slot 9, 11 and 56 routines, which end in the same pair; the finish routine's field 8, which the host follows with a flag 2 poll. Next: decode the HQ2 op that raises each flag (entry 4). A board would settle it by reading the status word after the token and four words with the DMA never started; that needs the owner's approval and is not planned.

## Slot 354 stippled line: RE3 values, pass count and end-point format

Unknown (final): no shipped binary, published specification or capture decides it. Open: the values written to RE3 `0x20` to `0x22` and the two middle `0x6d` words, the pass count for a line, the RE3 format of the end points, and how several segments under one token become repeated starts. The first and last `0x6d` writes of a pass, `(pattern << 8) | 1` (inferred), are not in question. Routes tried: the slot tables; a model run of GE7 32002 and 32514 with the pointer and register rules; the same run on a patched copy with five guesses for the missing rules (none has a known answer); the X driver's FIFO stores; a scan of every shipped object for a store at `+0x40538`; a word-by-word read of GE7 32003 to 32066; the diagnostic GE7 image, which has no word with ALU function 44, 45 or 46. Why only a hardware measurement could settle it: the missing rules (the multiplier B select 2, the polarity of flag line `0x60`, the call semantics of cond 4, and the shift count of words 32016 and 32017) have no known answer in any shipped program, and the RE3 input format for one line is documented nowhere held; a capture of RE3's inputs for one line from a board would decide it. Routes not run: the Elan technical report after section 4.3. No hardware measurement is planned. A later run (2026-12-13) modelled functions 44 to 46 as shifts by the low five bits of the second operand, with the pointer and register rules on and unknown lines low: the sample line (pattern `0xffff`, end points (100, 20) and (200, 60), state 0 and 1023) wrote `0x20` = 0xf0 where x1 is 100, `0x21` = `0x179e`, a middle `0x6d` of `0xffffffa1`, and its loop did not end, so that reading is not supported and no value is claimed. Also searched: the public MAME driver tree (commit 5eb6e822, GitHub) has no RE3 or Express model, and the Library title search for an Elan technical report ("Elan", "Elan Graphics Technical Report", "Express graphics technical report") found no such report, so that route has nothing to read; no hardware measurement is planned.

## What are the reset values of state words `0x30` and `0x31`?

Slots 303, 301 and 354 add state word `0x30` to each x and subtract each y from `0x31`; only slot 334 and the X reset routine (GE7 32811, from registers through REGE, which the model does not handle) write them, and nothing shipped sends slot 334 ([pipeline.md](../platforms/express/pipeline.md#slots-303-and-354-operands-re3-writes-flags-and-senders)). The values the X driver relies on are probably 0 and 1023 (inferred). Slot 303 is settled as far as the model goes: `0x20` = `((state30 + x) XOR 0x800) << 11`, `0x21` = `0x22` = `((state31 - y) XOR 0x800) << 11`, from one model run with the pointer and register rules. Next: model REGE, then rerun GE7 32811.
