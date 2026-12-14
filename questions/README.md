<!-- keep -->
# Open questions

One file per chip or area. Each entry: the question, the routes tried, the next route. When answered, move the answer into the owning page
and delete the entry.

- [hq2.md](hq2.md): command engine, finish flags, context switch, probe values.
- [ge7.md](ge7.md): engine distribution, header words, slots.
- [microcode.md](microcode.md): GE7 microword data path, RE3 output path, control flow, HQ2 ops.
- [re3.md](re3.md): raster engine registers, the `+0x6c040` poll, update tests per command word.
- [xmap5.md](xmap5.md): mode word, cursor colours, chip counts.
- [vc1-express.md](vc1-express.md): line programs, retrace enable, monitor codes.
- [dac.md](dac.md): Bt479 and Bt475, gamma.
- [display.md](display.md): board configuration port byte lane, Z detect, clock chip, genlock, revision 4.

Settled and removed: the layout of the HQ2 status word (see devices/hq2), the GE7 revision register (`+0x683f4`, see devices/ge7),
the XMAP5 window address, and the byte lane question, which is closed as unknown in [host contract section 12](../platforms/express/host-contract.md#12-a-little-endian-cpu-on-the-gio32-bus).

## Indigo2 Extreme and XZ

**Partly answered.** The engine counts for the XZ (two) and Elan (four) come from public gfxinfo and hinv reports ([host contract section 4](../platforms/express/host-contract.md#4-probe-answers-per-indigo-variant)). Which Express-family boards the Indigo2 carries, and with what chip counts, is still unknown: the IP20 driver handles eight geometry engines and
the GL core names `-Extreme`, but the IP22 kernel objects ([ip22-startup.md](../platforms/express/ip22-startup.md)) count engines with the
same probe and name no board. Next: a `gfxinfo` or `hinv` capture from an Indy or Indigo2 with Express graphics, and the Elan TR sections
not yet read.

## Pixel DMA: which path `Gr2PixelDma` takes (IP20 `gr2_dma.o`)

`Gr2PixelDma` branches to `Gr2MCPixDma` when a stack word at 0xb0(sp) is zero (0x1204). Three stores write that word (0x1098, 0x115c,
0x13f8). The 0x1098 store copies a value loaded from 0(sp) (0x1034); no store in the function writes that 0(sp) local, so its source is
unknown. Which store reaches the load at 0x1200 is untraced. The `mcgdma` semaphore has no definer in the shipped set (io.a, gr2.a,
os.a, kernel.o, lg1.a). Routes tried: the disassembly of `Gr2PixelDma` (`gr2_dma.o`), a search of every store to that frame, and the symbol
tables of the members of gr2.a, io.a, os.a, kernel.o, lg1.a and the other kernel objects. Next: find the caller of `Gr2PixelDma` in the kernel objects to see what its frame holds, or a shipped object
that defines `mcgdma` (the GL core or the MC library, not yet in the evidence).

## A pixel-port read before its words exist (2026-12-09)

- **What the Express board does when GIO reads the gedma port before the pixel words are written.** Unknown. [host-contract.md](../platforms/express/host-contract.md) gives the write stall (SLVDLY, about 25 us before the arbiter gives up) and says the shipped driver starts the board command before it reads, so the case does not arise in shipped software. Whether the board holds the read until data exists, returns garbage or refuses is not stated by any page here. A stall until data exists fits the bus protocol, but no page or binary establishes it. Routes tried: the host contract, the driver's start-up order and the pixel-DMA set-up in the IP20 PROM. Next route: the GIO and memory-controller specification sections on slave read wait states, cited by section, then a check against the PROM's first pixel read.
