"""Reader for the PowerPC object files clang writes (ELF32, big-endian)."""
import struct

SHT_RELA, SHT_NOBITS, SHT_SYMTAB = 4, 8, 2


class Obj:
    def __init__(self, path):
        raw = open(path, "rb").read()
        shoff, = struct.unpack_from(">I", raw, 0x20)
        ent, count, strndx = struct.unpack_from(">HHH", raw, 0x2E)
        heads = [struct.unpack_from(">10I", raw, shoff + i * ent) for i in range(count)]
        names = heads[strndx][4]

        def text(o):
            return raw[o:raw.index(b"\0", o)].decode("latin1")
        self.names = [text(names + h[0]) for h in heads]
        self.flags = [h[2] for h in heads]
        self.align = [max(1, h[8]) for h in heads]
        self.size = [h[5] for h in heads]
        self.data = [b"" if h[1] in (0, SHT_NOBITS) else raw[h[4]:h[4] + h[5]] for h in heads]
        self.symbols, self.relocs = [], {}  # (name, section, value, size, type, bind); section -> [(offset, type, sym, addend)]
        for i, h in enumerate(heads):
            if h[1] == SHT_SYMTAB:
                st = heads[h[6]][4]
                for o in range(h[4], h[4] + h[5], 16):
                    n, v, z, info, _, sec = struct.unpack_from(">IIIBBH", raw, o)
                    self.symbols.append((text(st + n), sec, v, z, info & 15, info >> 4))
            elif h[1] == SHT_RELA:
                self.relocs[h[7]] = [(o, t & 0xFF, t >> 8, a) for o, t, a in struct.iter_unpack(">IIi", self.data[i])]

    def functions(self):
        """in the order of the source: (name, section, value, size, bind)"""
        return sorted(((n, s, v, z, b) for n, s, v, z, t, b in self.symbols if t == 2 and 0 < s < 0xFF00 and z),
                      key=lambda f: (f[1], f[2]))
