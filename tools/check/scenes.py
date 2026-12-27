"""Inputs that random numbers never form: a collision mesh made here, with an octree and queries next to its triangles.

scenes(NAME) gives a list of {address: word}; the engine starts most of a function's runs with one of them.
The first argument of a function lies at 60800000, the second at 60810000."""
import functools
import math
import random
import struct

THIS, QUERY = 0x60800000, 0x60810000
LOW = (-512.0, -256.0, -512.0)  # the corner of the mesh, which is 1024 long each way
CELL, SPLIT = 256, 128


def f2w(x):
    return struct.unpack(">I", struct.pack(">f", x))[0]


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def unit(a):
    n = math.sqrt(dot(a, a))
    return tuple(x / n for x in a)


def triangles(rnd):
    """hilly ground, a ceiling with its face down, walls that stand across each other and a slope"""
    out, n = [], 4
    for floor, bump, up in ((-60.0, 45.0, True), (190.0, 20.0, False)):
        h = [[floor + rnd.uniform(-bump, bump) for _ in range(n + 1)] for _ in range(n + 1)]
        at = lambda i, k: (LOW[0] + 1024 / n * i, h[i][k], LOW[2] + 1024 / n * k)
        for i in range(n):
            for k in range(n):
                for t in ((at(i, k), at(i, k + 1), at(i + 1, k)), (at(i + 1, k), at(i, k + 1), at(i + 1, k + 1))):
                    out.append(t if up else (t[0], t[2], t[1]))
    for _ in range(7):
        x, z, turn, w = rnd.uniform(-350, 350), rnd.uniform(-350, 350), rnd.uniform(0, 6.28), rnd.uniform(60, 220)
        a, b = (x, z), (x + math.cos(turn) * w, z + math.sin(turn) * w)
        lo, hi, lean = -120.0, rnd.uniform(40, 200), rnd.uniform(-30, 30)
        p = [(a[0], lo, a[1]), (b[0], lo, b[1]), (a[0] + lean, hi, a[1]), (b[0] + lean, hi, b[1])]
        for t in ((p[0], p[1], p[2]), (p[2], p[1], p[3])):
            out += [t, (t[0], t[2], t[1])]
    return [tuple(tuple(min(max(c, l + 1), l + 1023) for c, l in zip(p, LOW)) for p in t) for t in out]


@functools.lru_cache(None)
def mesh(seed):
    """words of a mesh in the game's format, and its triangles"""
    tris, pos, nrm, prisms = [], [], [], [(0.0, 0, 0, 0, 0, 0, 0)]
    rnd = random.Random(seed)
    for a, b, c in triangles(rnd):
        n = unit(cross(sub(b, a), sub(c, a)))
        out = lambda along, inside: (lambda e: tuple(-x for x in e) if dot(e, inside) > 0 else e)(unit(cross(n, along)))
        e1, e2, e3 = out(sub(c, a), sub(b, a)), out(sub(b, a), sub(c, a)), out(sub(c, b), sub(a, b))
        k = len(nrm)
        nrm += [n, e1, e2, e3]
        prisms.append((dot(sub(b, a), e3), len(pos), k, k + 1, k + 2, k + 3, rnd.randrange(12)))
        pos.append(a)
        tris.append((a, b, c, n))
    lists, tree = {}, bytearray()

    def inside(lo, size):
        r = []
        for i, t in enumerate(tris):
            if all(min(p[k] for p in t[:3]) - LOW[k] <= lo[k] + size + 24 and max(p[k] for p in t[:3]) - LOW[k] >= lo[k] - 24 for k in range(3)):
                r.append(i + 1)
        return tuple(r)

    side = 1024 // CELL
    root = [None] * side ** 3
    for i in range(side ** 3):
        lo = ((i % side) * CELL, (i // side % side) * CELL, (i // side // side) * CELL)
        got = inside(lo, CELL)
        root[i] = got if len(got) < 5 or rnd.random() < 0.3 else [inside(tuple(lo[k] + SPLIT * (j >> k & 1) for k in range(3)), SPLIT) for j in range(8)]
    # the root table, then the tables of the split cells, then the lists; a list starts after one unused number
    tables = [root] + [c for c in root if isinstance(c, list)]
    start, at = {}, 0
    for t in tables:
        start[id(t)] = at
        at += 4 * len(t)
    data = bytearray()
    for t in tables:
        for c in t:
            if isinstance(c, tuple) and c not in lists:
                lists[c] = at + len(data)
                data += struct.pack(f">{len(c) + 2}H", 0, *c, 0)
    for t in tables:
        for c in t:
            tree += struct.pack(">I", start[id(c)] if isinstance(c, list) else 0x80000000 | lists[c] - start[id(t)])
    tree += data
    blob, where = bytearray(0x38), []
    for part in (b"".join(struct.pack(">3f", *p) for p in pos), b"".join(struct.pack(">3f", *p) for p in nrm),
                 b"".join(struct.pack(">f6H", *p) for p in prisms), bytes(tree)):
        where.append(THIS + 0x4000 + len(blob))
        blob += part + bytes(-len(part) % 4)
    mask = ~1023 & 0xFFFFFFFF
    blob[:0x38] = struct.pack(">4I4f6I", *where, 24.0, *LOW, mask, mask, mask, 8, 2, 4)
    words = {THIS + 0x4000 + i: w for i, (w,) in zip(range(0, len(blob), 4), struct.iter_unpack(">I", blob))}
    words[THIS + 0x18] = THIS + 0x4000
    words[THIS + 0x1C] = THIS + 0x3000
    return words, tris


def near(rnd, tris, wall=None, far=40):
    """a point next to a triangle"""
    t = rnd.choice([t for t in tris if wall is None or (abs(t[3][1]) < 0.5) == wall])
    u, v = sorted((rnd.random(), rnd.random()))
    d = rnd.uniform(-far, far)
    return tuple(t[0][k] * u + t[1][k] * (v - u) + t[2][k] * (1 - v) + t[3][k] * d for k in range(3))


def put(words, at, *values):
    for i, v in enumerate(values):
        words[at + 4 * i] = f2w(v) if isinstance(v, float) else v


def query(rnd, name, w, tris):
    q = QUERY
    if "9LineCheck" in name:
        a, d = near(rnd, tris), [rnd.gauss(0, 1) for _ in range(3)]
        n, k = math.sqrt(dot(d, d)), rnd.choice((30, 200, 700, 1200))
        b = tuple(x + y / n * k for x, y in zip(a, d)) if rnd.random() < 0.6 else near(rnd, tris)
        a, b = (a, b) if rnd.random() < 0.5 else (b, a)
        put(w, q + 0x24, *a, *b)
        put(w, q + 0x40, *b)
        for i in range(5):
            w[q + 0x50 + i // 4 * 4] = rnd.choice((0, 0x01010101, 0x00000001, 0x00010000))
    elif "11GroundCross" in name:
        p = near(rnd, tris, False)
        put(w, q + 0x24, p[0], p[1] + rnd.choice((0.0, 30.0, 150.0)), p[2])
        put(w, q + 0x34, rnd.choice((-1e9, -1e9, p[1] - 20.0)), rnd.choice((0, 1, 2, 3)))
    elif "8ShdwDraw" in name or "8CaptPoly" in name:
        a, r = near(rnd, tris), rnd.choice((10.0, 60.0, 200.0))
        put(w, q + (0x14 if "Shdw" in name else 0x2C), *(x - r for x in a), *(x + r for x in a))
    elif "11WallCorrect" in name or "15WallCorrectSort" in name:
        p = near(rnd, tris, True)
        old = tuple(x + rnd.uniform(-20, 20) for x in p)
        n = rnd.choice((1, 1, 2))
        put(w, q + 0x2C, rnd.choice((0, 0, 0x400000)), q + 0x2000, q + 0x2010, q + 0x2020)
        put(w, q + 0x2000, *p, 0, *old, 0, 0.0, 0.0, 0.0)
        put(w, q + 0x60, p[0], p[1], p[2], 60.0, 200.0)
        put(w, q + 0x88, n, q + 0x3000)
        for i in range(n):
            r = rnd.choice((15.0, 35.0, 50.0))
            h = rnd.uniform(0, 80)
            put(w, q + 0x3000 + 0x40 * i + 0x10, rnd.choice((0, 0, 4)), p[0], p[2], r, p[1] + h)
            put(w, q + 0x3000 + 0x40 * i + 0x28, r * r, 0.0, h, r, p[1] + rnd.uniform(-30, 80))
    elif "7RoofChk" in name:
        p = near(rnd, tris, False)
        put(w, q + 0x3C, p[0], p[1] - rnd.choice((0.0, 40.0, 150.0)), p[2])
        put(w, q + 0x4C, rnd.choice((1e9, 1e9, p[1] + 60.0)))
    elif "9SplGrpChk" in name:
        p = near(rnd, tris, False)
        put(w, q + 0x3C, p[0], p[1] - 40.0, p[2], p[1] + rnd.choice((20.0, 100.0, 300.0)), rnd.choice((-1e9, p[1] - 50.0)))
    elif "6SphChk" in name:
        put(w, q + 0x3C, *near(rnd, tris), rnd.choice((15.0, 45.0, 120.0)))
    else:
        return False
    return True


@functools.lru_cache(None)
def scenes(name, count=60):
    if not name.startswith("_ZN8dBgWKCol"):
        return []
    out = []
    for i in range(count):
        words, tris = mesh(1000 + i % 6)
        words = dict(words)
        if not query(random.Random(f"{name} {i}"), name, words, tris):
            return []
        out.append(words)
    return out
