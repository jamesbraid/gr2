"""elf-words.py FILE ADDR [N]: print N 32-bit words at a virtual address of a 32-bit big-endian ELF (jump tables, GOT slots, constants)."""
import struct, sys
class Elf:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        d = self.d
        shoff, = struct.unpack(">I", d[32:36]); shentsize, shnum = struct.unpack(">HH", d[46:50])
        self.secs = []
        for i in range(shnum):
            n, t, f, a, o, s = struct.unpack(">IIIIII", d[shoff+i*shentsize: shoff+i*shentsize+24])
            if a and t != 8: self.secs.append((a, o, s))
    def off(self, va):
        for a, o, s in self.secs:
            if a <= va < a + s: return o + va - a
        raise KeyError(hex(va))
    def u32(self, va): return struct.unpack(">I", self.d[self.off(va):self.off(va)+4])[0]
    def bytes(self, va, n): o = self.off(va); return self.d[o:o+n]
if __name__ == "__main__":
    e = Elf(sys.argv[1]); va = int(sys.argv[2], 0); n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    for i in range(n):
        v = e.u32(va + 4*i); print("%08x: %08x" % (va + 4*i, v), "(%d)" % struct.unpack(">i", struct.pack(">I", v))[0])
