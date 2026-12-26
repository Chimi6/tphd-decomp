"""Reader for the game's executable (orig/Zelda.rpx): sections, relocations, imports."""
import hashlib
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PATH = os.path.join(ROOT, "orig", "Zelda.rpx")
SHA256 = "28922198517578c9261ac0b0b04a586252033d3bbcf7980b79e37638775b12a9"  # USA, Rev 2

R_ADDR32, R_ADDR16_LO, R_ADDR16_HI, R_ADDR16_HA, R_REL24, R_REL14 = 1, 4, 5, 6, 10, 11
SHF_ZLIB = 0x08000000


class Section:
    def __init__(self, index, fields, data):
        (self.name_off, self.type, self.flags, self.addr, self.offset, self.file_size,
         self.link, self.info, self.align, self.entsize) = fields
        self.index = index
        self.data = data
        self.size = len(data) if data else self.file_size
        self.name = ""


class Rpx:
    def __init__(self, path=PATH, check=True):
        raw = open(path, "rb").read()
        if check and hashlib.sha256(raw).hexdigest() != SHA256:
            raise SystemExit(f"{path} is not Zelda.rpx of the USA disc, Rev 2")
        shoff, = struct.unpack_from(">I", raw, 0x20)
        entsize, count, strndx = struct.unpack_from(">HHH", raw, 0x2E)
        self.sections = []
        for i in range(count):
            f = struct.unpack_from(">10I", raw, shoff + i * entsize)
            data = b"" if f[1] in (0, 8) else raw[f[4]:f[4] + f[5]]
            if f[2] & SHF_ZLIB and data:
                size, = struct.unpack_from(">I", data)
                data = zlib.decompress(data[4:])
                assert len(data) == size
            self.sections.append(Section(i, f, data))
        names = self.sections[strndx].data
        for s in self.sections:
            s.name = names[s.name_off:names.index(b"\0", s.name_off)].decode()
        self.by_name = {s.name: s for s in self.sections}
        self.text = self.by_name[".text"]
        self._symbols()

    def _symbols(self):
        """symbol index -> (name, value, section index, type)"""
        t = self.by_name[".symtab"]
        st = self.sections[t.link].data
        self.symbols = []
        for o in range(0, len(t.data), 16):
            name, value, _size, info, _other, shndx = struct.unpack_from(">IIIBBH", t.data, o)
            self.symbols.append((st[name:st.index(b"\0", name)].decode("latin1"), value, shndx, info & 15))

    def relocations(self, section):
        """(address, type, target address, symbol index) of .rela<section>"""
        syms = self.symbols
        for off, info, addend in struct.iter_unpack(">IIi", self.by_name[".rela" + section].data):
            yield off, info & 0xFF, (syms[info >> 8][1] + addend) & 0xFFFFFFFF, info >> 8

    def imports(self):
        """name -> address of the 8-byte stub, for the system functions the code calls"""
        out, t = {}, self.text
        for at, kind, target, i in self.relocations(".text"):
            if target >= 0xC0000000 and kind == R_REL24 and self.symbols[i][0]:
                w, = struct.unpack_from(">I", t.data, at - t.addr)
                off = w & 0x03FFFFFC
                out[self.symbols[i][0]] = at + off - ((off & 0x02000000) << 1)
        return out

    def section_at(self, addr):
        for s in self.sections:
            if s.flags & 2 and s.addr <= addr < s.addr + s.size:
                return s
        return None

    def bytes_at(self, addr, n):
        s = self.section_at(addr)
        if s is None or not s.data:
            return None
        return s.data[addr - s.addr:addr - s.addr + n]
