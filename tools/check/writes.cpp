// What each function of the original can write that its caller may see: nothing, only memory at its arguments or at fixed
// addresses, or anything. Its compiler, and ours, may keep a value across a call that cannot have changed it.
//   writes <file with the text section> <its address, hex> <"address size" lines> <"address [k lo hi]..." lines: system functions>
//   -> "address [k lo hi]..." for those that do not write just anything. k 0-7: r3-r10 plus lo to hi, 9: the addresses lo to hi
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include <string>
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
typedef int64_t s64;
static const s64 FAR = 1ll << 40;  // an unknown distance
struct Val { char kind = 0; int k = 0; s64 lo = 0, hi = 0; bool operator==(const Val&) const = default; };  // 0 anything, 1 our stack, 2 argument k + lo..hi, 3 the number lo..hi
static Val both(const Val& a, const Val& b) { if (a == b) return a; if (a.kind != b.kind || a.k != b.k || a.kind == 3 || !a.kind) return {}; if (a.kind == 1) return a; return {2, a.k, -FAR, FAR}; }
static Val plus(Val v, s64 n) { if (v.kind > 1) { if (v.lo > -FAR) v.lo += n; if (v.hi < FAR) v.hi += n; if (v.kind == 3) v.lo = v.hi = (u32)v.lo; } return v; }
struct Effect { bool any = false; std::map<int, std::pair<s64, s64>> args; std::set<std::pair<s64, s64>> fixed; bool operator==(const Effect&) const = default;
    void add(const Val& v, s64 lo, s64 hi) {
        if (v.kind == 1 || any) return;
        lo = lo <= -FAR || (v.kind == 2 && v.lo <= -FAR) ? -FAR : v.lo + lo; hi = hi >= FAR || (v.kind == 2 && v.hi >= FAR) ? FAR : v.hi + hi;
        if (v.kind == 0 || (v.kind == 3 && (lo <= -FAR || hi >= FAR))) { *this = {}; any = true; return; }
        if (v.kind == 2) { auto [q, fresh] = args.try_emplace(v.k, lo, hi); if (!fresh) q->second = {std::min(q->second.first, lo), std::max(q->second.second, hi)}; if (q->second.second - q->second.first > 0x100000) q->second = {-FAR, FAR}; return; }
        fixed.insert({lo, hi}); if (fixed.size() > 40) { *this = {}; any = true; } } };
typedef std::vector<Val> State;
int main(int argc, char** argv) {
    base = strtoul(argv[2], nullptr, 16); FILE* f = fopen(argv[1], "rb"); int ch; while ((ch = fgetc(f)) != EOF) text.push_back(ch); fclose(f);
    std::map<u32, u32> fn; f = fopen(argv[3], "r"); u32 a, z; while (fscanf(f, "%x %u", &a, &z) == 2) if (a >= base && a + z <= base + text.size()) fn[a] = z; fclose(f);
    std::map<u32, Effect> eff, sys; for (auto& p : fn) eff[p.first] = {};
    f = fopen(argv[4], "r"); char line[400]; while (fgets(line, 400, f)) { std::istringstream s(line); u32 at; s >> std::hex >> at; Effect e; int k; s64 lo, hi; while (s >> std::dec >> k >> lo >> hi) e.args[k] = {lo, hi}; sys[at] = e; eff.erase(at); } fclose(f);
    auto of = [&](u32 t) -> Effect { if (auto q = sys.find(t); q != sys.end()) return q->second; if (auto q = eff.find(t); q != eff.end()) return q->second; Effect e; e.any = true; return e; };
    auto helper = [](u32 t) { return (t >= 0x02C42EFC && t < 0x02C43288) || (t >= 0x02C42DDC && t < 0x02C42E70); };
    bool more = true;
    while (more) { more = false;
        for (auto& [s0, n0] : fn) { const u32 s = s0, n = n0; if (!eff.count(s) || eff[s].any) continue; Effect e; const u32 c = n / 4; std::vector<State> in(c); std::vector<u32> todo{0};
            in[0].assign(32, {}); in[0][1] = {1}; for (int k = 0; k < 8; k++) in[0][3 + k] = {2, k, 0, 0};
            auto go = [&](u32 k, const State& v) { if (k >= c) return; if (in[k].empty()) { in[k] = v; todo.push_back(k); return; } bool same = true; for (int i = 0; i < 32; i++) { Val x = both(in[k][i], v[i]); if (!(x == in[k][i])) { in[k][i] = x; same = false; } } if (!same) todo.push_back(k); };
            while (!todo.empty() && !e.any) { u32 k = todo.back(); todo.pop_back(); State v = in[k]; u32 p = s + 4 * k, w = rd(p); int op = w >> 26, d = w >> 21 & 31, x = w >> 16 & 31, b = w >> 11 & 31, xo = w >> 1 & 0x3FF; s64 im = (int16_t)w;
                auto call = [&](u32 t, bool link) { if (helper(t)) return; Effect q = of(t); if (q.any) { e = {}; e.any = true; return; } for (auto& [arg, r] : q.args) e.add(v[3 + arg], r.first, r.second); for (auto& r : q.fixed) e.add({3, 0, 0, 0}, r.first, r.second); if (link) for (int i : {0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}) v[i] = {}; };
                auto unknown = [&] { e = {}; e.any = true; };
                if (op == 18) { u32 o = w & 0x3FFFFFC; if (o & 0x2000000) o -= 0x4000000; u32 t = w & 2 ? o : p + o; bool inside = t >= s && t < s + n;
                    if (w & 1) { if (inside && t != s) unknown(); else { call(t, true); go(k + 1, v); } } else if (inside) go((t - s) / 4, v); else call(t, false); continue; }
                if (op == 16) { u32 o = w & 0xFFFC; if (o & 0x8000) o -= 0x10000; u32 t = p + o; if (w & 1) unknown(); if (t >= s && t < s + n) go((t - s) / 4, v); else call(t, false); go(k + 1, v); continue; }
                if (op == 19) { if (xo == 16) { if (w & 1) unknown(); if (d != 20) go(k + 1, v); } else if (xo == 528) { if (w & 1 || k + 1 >= c || rd(p + 4) >> 26 != 18) unknown(); else for (u32 j = k + 1; j < c && rd(s + 4 * j) >> 26 == 18; j++) go(j, v); } else go(k + 1, v); continue; }
                if (op == 17) { unknown(); continue; }
                // what it writes
                auto at = [&](int r) { return r ? v[r] : Val{3}; };
                const int size[] = {4, 4, 1, 1, 0, 0, 0, 0, 2, 2}; bool update = false; Val to;
                if ((op >= 36 && op <= 39) || op == 44 || op == 45) { e.add(at(x), im, im + size[op - 36]); update = op & 1; to = plus(at(x), im); }
                else if (op == 47) e.add(at(x), im, im + 4 * (32 - d));
                else if (op >= 52 && op <= 55) { e.add(at(x), im, im + (op < 54 ? 4 : 8)); update = op & 1; to = plus(at(x), im); }
                else if (op == 60 || op == 61) { s64 q = (w & 0xFFF) - ((w & 0x800) << 1); e.add(at(x), q, q + 8); update = op & 1; to = plus(at(x), q); }
                else if ((op == 31 && (xo == 151 || xo == 183 || xo == 215 || xo == 247 || xo == 407 || xo == 439 || xo == 662 || xo == 918 || xo == 150 || xo == 663 || xo == 695 || xo == 727 || xo == 759 || xo == 983 || xo == 1014 || xo == 725 || xo == 661 || xo == 470)) || (op == 4 && ((xo & 0x3F) == 7 || (xo & 0x3F) == 39))) {
                    // base + index: the one of the two that is an address; a sum of an argument and a number may lie anywhere behind the argument
                    Val l = at(x), r = v[b]; if (x && l.kind == 3 && r.kind == 2) std::swap(l, r); if (!x) e.add(r, 0, 8); else if (l.kind == 1 || r.kind == 1) {} else if (l.kind == 2 && r.kind == 3) e.add(plus(l, (int32_t)(u32)r.lo), 0, 8); else if (l.kind == 2 && r.kind != 2) e.add(l, -FAR, FAR); else unknown();
                    update = xo == 183 || xo == 247 || xo == 439 || xo == 695 || xo == 759; to = l.kind == 1 ? l : Val{}; }
                // what the registers hold then
                State o = v; u64 def = decode(w).def; for (int i = 0; i < 32; i++) if (i != 1 && def >> i & 1) o[i] = {}; if (update && x != 1) o[x] = to;
                if (op == 14) o[d] = x ? plus(v[x], im) : Val{3, 0, (u32)im, (u32)im}; else if (op == 15) o[d] = x ? plus(v[x], im * 65536) : Val{3, 0, (u32)(im * 65536), (u32)(im * 65536)};
                else if (op == 24 && w != 0x60000000) o[x] = v[d].kind == 3 ? Val{3, 0, v[d].lo | (w & 0xFFFF), v[d].lo | (w & 0xFFFF)} : w & 0xFFFF ? Val{} : v[d];
                else if (op == 31 && xo == 444 && d == b) o[x] = v[d]; else if (op == 31 && (xo & 0x1FF) == 266) { Val l = v[x], r = v[b]; if (l.kind == 3 || (l.kind == 0 && r.kind)) std::swap(l, r); o[d] = l.kind == 1 ? l : l.kind == 2 && r.kind == 3 ? plus(l, (int32_t)(u32)r.lo) : l.kind == 2 && r.kind == 0 ? Val{2, l.k, -FAR, FAR} : Val{}; }
                if (d == 1 && (op == 14 || op == 31) ) o[1] = {1};
                go(k + 1, o); }
            if (!(e == eff[s])) { eff[s] = e; more = true; } } }
    auto put = [](u32 a, const Effect& e) { if (e.any) return; printf("%08X", a); for (auto& [k, r] : e.args) printf(" %d %lld %lld", k, (long long)std::max<s64>(r.first, -(1ll << 32)), (long long)std::min<s64>(r.second, 1ll << 32)); for (auto& r : e.fixed) printf(" 9 %lld %lld", (long long)r.first, (long long)r.second); printf("\n"); };
    for (auto& [a, e] : eff) put(a, e); for (auto& [a, e] : sys) put(a, e);
}
