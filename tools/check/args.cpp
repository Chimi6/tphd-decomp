// Which argument registers each function of the original reads: its compiler does not pass what the callee ignores.
//   args <file with the text section> <its address, hex> <file with "address size" lines>   ->   "address mask"
// Bits 0-7 are r3-r10, bits 8-15 are f1-f8. Anything unknown counts as read.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>
typedef uint32_t u32; typedef uint64_t u64;
static std::vector<unsigned char> text; static u32 base;
static u32 rd(u32 a) { u32 o = a - base; return text[o] << 24 | text[o + 1] << 16 | text[o + 2] << 8 | text[o + 3]; }
struct Op { u64 use = 0, def = 0; };  // bit k: rk, bit 32 + k: fk
static u64 R(int k) { return 1ull << k; }
static u64 F(int k) { return 1ull << (32 + k); }
static u64 A(int k) { return k ? R(k) : 0; }
static const u64 ARGS = 0xFFull << 3 | 0xFFull << 33, BACK = 1ull << 3 | 1ull << 33;
static Op decode(u32 w) {
    int op = w >> 26, d = w >> 21 & 31, a = w >> 16 & 31, b = w >> 11 & 31, c = w >> 6 & 31, xo = w >> 1 & 0x3FF; Op o;
    switch (op) {
    case 7: case 8: case 12: case 13: o.use = R(a); o.def = R(d); break;
    case 10: case 11: o.use = R(a); break;
    case 14: case 15: o.use = A(a); o.def = R(d); break;
    case 20: o.use = R(d) | R(a); o.def = R(a); break;
    case 21: o.use = R(d); o.def = R(a); break;
    case 23: o.use = R(d) | R(b); o.def = R(a); break;
    case 24: case 25: case 26: case 27: case 28: case 29: o.use = d || (w & 0x3FFFFFF) ? R(d) : 0; o.def = R(a); if (w == 0x60000000) o = {}; break;
    case 32: case 33: case 34: case 35: case 40: case 41: case 42: case 43: o.use = A(a); o.def = R(d) | (op & 1 ? R(a) : 0); break;
    case 36: case 37: case 38: case 39: case 44: case 45: o.use = A(a) | R(d); break;
    case 46: o.use = A(a); for (int k = d; k < 32; k++) o.def |= R(k); break;
    case 47: o.use = A(a); for (int k = d; k < 32; k++) o.use |= R(k); break;
    case 48: case 49: case 50: case 51: case 56: case 57: o.use = A(a); o.def = F(d); break;
    case 52: case 53: case 54: case 55: case 60: case 61: o.use = A(a) | F(d); break;
    case 4: case 59: case 63:
        if (op == 4 && ((xo & 0x3F) == 6 || (xo & 0x3F) == 38)) { o.use = A(a) | R(b); if ((xo & 0x3F) == 6) o.def = F(d); else o.use |= F(d); break; }
        if (op == 4 && ((w >> 1 & 0x3F) == 7 || (w >> 1 & 0x3F) == 39)) { o.use = A(a) | R(b) | F(d); break; }
        o.use = F(a) | F(b) | F(c); if ((xo & 31) == 0) break; if (op == 63 && (xo == 38 || xo == 70 || xo == 134 || xo == 711)) break; o.def = F(d); break;
    case 31:
        switch (xo) {
        case 151: case 183: case 215: case 247: case 407: case 439: case 662: case 918: case 150: o.use = R(d) | A(a) | R(b); break;
        case 663: case 695: case 727: case 759: case 983: o.use = F(d) | A(a) | R(b); break;
        case 23: case 55: case 87: case 119: case 279: case 311: case 343: case 375: case 534: case 790: case 20: o.use = A(a) | R(b); o.def = R(d); break;
        case 535: case 567: case 599: case 631: o.use = A(a) | R(b); o.def = F(d); break;
        case 0: case 32: o.use = R(a) | R(b); break;
        case 28: case 60: case 444: case 412: case 316: case 476: case 124: case 284: case 24: case 536: case 792: o.use = R(d) | R(b); o.def = R(a); break;
        case 824: case 26: case 922: case 954: o.use = R(d); o.def = R(a); break;
        case 339: case 19: case 371: case 83: o.def = R(d); break;
        case 467: case 144: o.use = R(d); break;
        case 1014: case 54: case 86: case 278: case 246: case 982: case 470: o.use = A(a) | R(b); break;
        case 598: case 854: break;
        default: o.use = R(a) | R(b); if ((xo & 0x1FF) == 202 || (xo & 0x1FF) == 234 || (xo & 0x1FF) == 200 || (xo & 0x1FF) == 232 || (xo & 0x1FF) == 104) o.use = R(a);
            switch (xo & 0x1FF) { case 266: case 10: case 138: case 40: case 8: case 136: case 235: case 75: case 11: case 491: case 459: case 202: case 234: case 200: case 232: case 104: o.def = R(d); break; default: o.use |= R(d); } }
        break;
    case 16: case 17: case 18: case 19: break;
    default: o.use = ARGS; }
    return o;
}
int main(int argc, char** argv) {
    base = strtoul(argv[2], nullptr, 16); FILE* f = fopen(argv[1], "rb"); int ch; while ((ch = fgetc(f)) != EOF) text.push_back(ch); fclose(f);
    std::map<u32, u32> fn; f = fopen(argv[3], "r"); u32 a, z; while (fscanf(f, "%x %u", &a, &z) == 2) if (a >= base && a + z <= base + text.size()) fn[a] = z; fclose(f);
    std::map<u32, u64> in, writes; for (auto& p : fn) in[p.first] = writes[p.first] = 0;
    auto helper = [](u32 t) { return t >= 0x02C42EFC && t < 0x02C43288; };
    // what a function may write, through its calls too
    bool more = true;
    while (more) { more = false;
        for (auto [s, n] : fn) { u64 w = writes[s];
            for (u32 p = s; p < s + n; p += 4) { u32 i = rd(p); int op = i >> 26; if (op == 18) { u32 d = i & 0x3FFFFFC; if (d & 0x2000000) d -= 0x4000000; u32 t = i & 2 ? d : p + d; if (helper(t) || (t >= s && t < s + n)) continue; auto q = writes.find(t); w |= q == writes.end() ? ~0ull : q->second; } else if (op == 19 && (i >> 1 & 0x3FF) == 528) w |= i & 1 ? ~0ull : 0; else w |= decode(i).def; }
            if (w != writes[s]) { writes[s] = w; more = true; } } }
    more = true; int round = 0;
    while (more && round++ < 40) { more = false;
        for (auto [s, n] : fn) { u32 c = n / 4; std::vector<u64> live(c + 1, 0); live[c] = 0; bool again = true;
            while (again) { again = false;
                for (int k = c - 1; k >= 0; k--) { u32 p = s + 4 * k, i = rd(p); int op = i >> 26; u64 l = live[k + 1];
                    auto at = [&](u32 t) -> u64 { return t >= s && t < s + n ? live[(t - s) / 4] : 0; };
                    auto enter = [&](u32 t) -> u64 { auto q = in.find(t); return q == in.end() ? ARGS : q->second; };
                    if (op == 18) { u32 d = i & 0x3FFFFFC; if (d & 0x2000000) d -= 0x4000000; u32 t = i & 2 ? d : p + d;
                        if (helper(t)) { if (!(i & 1)) l = BACK; }
                        else if (i & 1) { auto q = writes.find(t); u64 w = q == writes.end() ? ~0ull : q->second; l = (l & ~(w & (BACK | R(4)))) | enter(t); }
                        else l = t >= s && t < s + n ? at(t) : enter(t) | BACK; }
                    else if (op == 16) { u32 d = i & 0xFFFC; if (d & 0x8000) d -= 0x10000; u32 t = p + d; l |= t >= s && t < s + n ? at(t) : ARGS; }
                    else if (op == 19 && (i >> 1 & 0x3FF) == 16) { l = (i >> 21 & 31) == 20 ? BACK : l | BACK; }
                    else if (op == 19 && (i >> 1 & 0x3FF) == 528) { l = i & 1 ? (l & ~(BACK | R(4))) | ARGS : ARGS; }
                    else if (op == 19) {}
                    else { Op o = decode(i); l = (l & ~o.def) | o.use; }
                    if (l != live[k]) { live[k] = l; again = true; } } }
            u64 v = (live[0] | in[s]) & ARGS; if (v != in[s]) { in[s] = v; more = true; } } }
    for (auto& p : in) printf("%08X %u\n", p.first, (u32)(p.second >> 3 & 0xFF) | (u32)(p.second >> 33 & 0xFF) << 8);
}
