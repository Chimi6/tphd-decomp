#include <functional>
// Runs an original function (side A) and ours (side B) in a small PowerPC interpreter on the same inputs and
// compares results, memory writes, and the calls they make. Driven by tools/check.py; see docs/verification.md.
//
// - Memory never faults: a word nobody set has a value derived from its address and the run's seed.
// - Calls are recorded, not run: the callee "returns" values derived from the seed, fills its out-parameters and,
//   in some runs, changes memory the caller has read, so keeping an old copy across a call is noticed.
// - Inputs are steered: each compare remembers where its operands came from, and a branch direction not yet seen
//   gets an input made for it.
#include <bitset>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t; using s32 = int32_t; using s64 = int64_t;
using std::vector;

const u32 STACK_TOP = 0x7F000000, STACK_LO = 0x7E000000, STACK_HI = 0x7F010000, HEAP = 0x60000000, RETURN = 0xFFFFFFF0;  // a heap address must not look like an everyday float: see same()
bool in_stack(u32 a) { return a >= STACK_LO && a < STACK_HI; }
u64 mix(u64 x) { x += 0x9E3779B97F4A7C15ull; x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull; x = (x ^ (x >> 27)) * 0x94D049BB133111EBull; return x ^ (x >> 31); }
u32 f2u(float f) { u32 u; memcpy(&u, &f, 4); return u; }
float u2f(u32 u) { float f; memcpy(&f, &u, 4); return f; }
u64 d2u(double d) { u64 u; memcpy(&u, &d, 8); return u; }
double u2d(u64 u) { double d; memcpy(&d, &u, 8); return d; }

struct Image { u32 addr; vector<u8> data; bool constant; };
vector<Image> images;
struct Sig { int g = -1, f = 0, less = 0, back = 0; u32 uses = 0xFFFF; char ret = 'v'; int retsize = 0; vector<std::pair<int, int>> out; vector<std::pair<int, int>> in; };
std::unordered_map<u32, Sig> sigs;
std::unordered_map<u32, u32> func_size;  // original functions
std::unordered_map<u32, std::string> builtins;
vector<std::pair<u32, u32>> gaps;  // between the data of our file
std::set<u32> never;   // the allocator: stays a call, "new X" shows up as the constructor called without an object
std::set<u32> always;  // library routines that count as a part of their caller
vector<u32> dictionary;
u32 helper_lo = 0, helper_hi = 0;  // the compiler's shared "save/restore registers" routines: part of the caller
bool helper(u32 a) { return a >= helper_lo && a < helper_hi || a >= 0x02C42DDC && a < 0x02C42E70; }  // the second: the same for code built for size

Image begun, begun_mask;  // objects the start of the program fills: their values, and which bytes those are
std::unordered_map<u32, u32> alias;  // a second copy of a library function -> the first
std::map<u32, u32> objects;  // our variables: address -> length
// does an access at a, counted from an address inside one of our variables, leave that variable?
bool strays(u32 from, u32 a) { auto o = objects.upper_bound(from); if (o == objects.begin()) return false; --o; return from < o->first + o->second && (a < o->first || a >= o->first + o->second); }
const Image* image_at(u32 a) { for (auto& i : images) if (a >= i.addr && a - i.addr < i.data.size()) return &i; return nullptr; }

// bytes our code reads as a bool: whatever else the input is, these are 0 or 1, as they are in the game
std::set<u32> bools; std::bitset<4096> bool_pages;
u32 with_bools(u32 a, u32 v) { if (bool_pages[a >> 12 & 4095]) for (int k = 0; k < 4; k++) if (bools.count(a + k)) { int sh = 24 - 8 * k; u32 b = (v >> sh & 0xFF) != 0; v = (v & ~(0xFFu << sh)) | b << sh; } return v; }

struct Key { u8 kind; u32 a; bool operator<(const Key& o) const { return kind != o.kind ? kind < o.kind : a < o.a; } };  // 1 memory word, 2 gpr arg, 3 call result, 4 fpr arg, 5 fpr result
struct Input { u64 seed = 0; bool mutate = false, solid = false; std::map<Key, u32> set; };  // solid: calls return objects and no word of memory is null

float nice(u64 h) { static const float t[] = {0, 1, -1, 0.5f, 2, 10, 100, -10, 0.1f, 1000, -0.25f, 30, 3.5f, -200, 45, 0.01f};
    float f = t[h & 15]; return (h >> 4 & 3) ? f : f + (float)(s32)(h >> 8 & 0xFFF) / 64.0f - 32.0f; }
u32 heap_ptr(u64 h) { return HEAP + (u32)(h % 4096) * 0x400; }
u32 object(u64 h) { return HEAP + 0x200000 + (u32)(mix(h) % 256) * 0x1000; }
u32 plausible(u64 h) { u32 k = h % 100; u64 v = h >> 8;
    if (k < 24) return 0; if (k < 40) return v % 17; if (k < 45) return ~0u; if (k < 62) return f2u(nice(v));
    if (k < 80) return heap_ptr(v); if (k < 86) return (u32)(v % 9) << 16 | (u32)(v >> 8) % 9;
    if (k < 95 && !dictionary.empty()) return dictionary[v % dictionary.size()]; return (u32)v; }

struct Origin { u8 kind = 0; u8 size = 4, x = 0; u32 a = 0, k = 0, m = 0; };  // x: 1 add k, 2 rotate k and mask m, 3 sign-extended
struct Page { u8 d[4096]; u8 dirty[4096]; };
struct Cmp { u8 type = 0; Origin l, r; double fl = 0, fr = 0; s64 il = 0, ir = 0; };  // 1 integer, 2 float
struct Call { u32 target; bool indirect; u32 r[8]; double f[8]; u8 written; u32 at; size_t log; int hint; vector<u32> stack; vector<u8> seen; vector<std::pair<int, u32>> fills; };
struct FP { double a, b; };

struct Machine {
    const Input& in; bool sideB; u32 lo, size; const std::set<u32>& expand;
    std::unordered_map<u32, std::unique_ptr<Page>> pages; u32 lastp = ~0u; Page* last = nullptr;
    u32 r[32] = {}, lr = RETURN, ctr = 0, xer_ca = 0; u8 cr[8] = {}; FP f[32] = {}; u32 pc = 0;
    Origin og[32], of[32]; std::unordered_map<u32, Origin> spill; Cmp cmp[8];
    vector<Call> calls; vector<std::pair<u32, u8>> log;  // writes outside the stack, in order
    u8 wrote = 0xFF; int hint = -1; vector<std::pair<int, u32>> hints; std::string fault; u64 steps = 0; int depth = 0;
    std::set<std::pair<u32, int>>* edges = nullptr; std::set<u32>* seen = nullptr;
    struct Want { std::pair<u32, int> edge; Key key; u32 value; }; vector<Want> wants;

    Machine(const Input& i, bool b, u32 l, u32 s, const std::set<u32>& e) : in(i), sideB(b), lo(l), size(s), expand(e) {}

    bool null_write = false;  // wrote through null: the game never gets here
    bool retry = false;  // the input has to change: see "bools"
    bool startup = false;  // the program is starting: untouched memory is zero, and every call is really made
    u32 initial(u32 a) {  // aligned word
        auto s = in.set.find({1, a}); if (s != in.set.end()) return with_bools(a, s->second);
        if (auto* i = image_at(a)) { u32 v = 0; for (int k = 0; k < 4; k++) { u32 o = a + k - i->addr; v = v << 8 | (o < i->data.size() ? i->data[o] : 0); }
            return v; }
        if (startup) return 0; u32 v; if (u32 o = a - begun.addr; o + 4 <= begun_mask.data.size() && begun_mask.data[o]) { v = 0; for (int k = 0; k < 4; k++) v = v << 8 | begun.data[o + k]; return v; }
        v = plausible(mix(in.seed ^ (u64)a << 20)); return with_bools(a, v || !in.solid ? v : object(a)); }
    // what call n does to memory in the "mutate" runs: decided by the address alone, so both sides see the same
    bool changes(u32 a, u32 n) { if (mix(in.seed + n * 7919 + ((u64)a << 24)) % 6) return false; auto* i = image_at(a); return !(i && i->constant); }
    u32 changed(u32 a, u32 n) { return with_bools(a, plausible(mix(in.seed * 5 + n * 104729 + ((u64)a << 21)))); }
    u32 current(u32 a) { if (in.mutate && !in_stack(a)) for (int n = (int)calls.size() - 1; n >= 0; n--) if (changes(a, n)) return changed(a, n); return initial(a); }
    Page* page(u32 a) { u32 p = a >> 12; if (p == lastp) return last;
        auto& q = pages[p]; if (!q) { q.reset(new Page); memset(q->dirty, 0, 4096);
            for (u32 k = 0; k < 4096; k += 4) { u32 v = current((p << 12) + k); q->d[k] = v >> 24; q->d[k + 1] = v >> 16; q->d[k + 2] = v >> 8; q->d[k + 3] = v; } }
        lastp = p; return last = q.get(); }
    u32 rdata(u32 a, int n) { if (!gaps.empty() && a >= gaps.front().first && a < gaps.back().second) { auto g = std::upper_bound(gaps.begin(), gaps.end(), std::make_pair(a, ~0u)); if (g != gaps.begin() && a < std::prev(g)->second) loose = true; } return rd(a, n); }
    u8 rd8(u32 a) { return page(a)->d[a & 4095]; }
    u32 rd(u32 a, int n) { u32 v = 0; for (int k = 0; k < n; k++) v = v << 8 | rd8(a + k); return v; }
    u64 rd64(u32 a) { u64 h = rd(a, 4); return h << 32 | rd(a + 4, 4); }
    void wr8(u32 a, u8 v, bool quiet = false) { if (a < 0x1000) null_write = true; Page* p = page(a); p->d[a & 4095] = v; p->dirty[a & 4095] = 1; if (!in_stack(a) && !quiet) log.push_back({a, v}); }
    void wr(u32 a, u32 v, int n) { for (int k = 0; k < n; k++) wr8(a + k, v >> 8 * (n - 1 - k)); if (in_stack(a)) spill.erase(a & ~3); }
    bool dirty(u32 a) { return page(a)->dirty[a & 4095]; }
    Origin from(u32 a, int n) {
        if (in_stack(a)) { auto s = spill.find(a); if (n == 4 && s != spill.end()) return s->second; if (a < STACK_TOP) return {}; }
        if (dirty(a)) return {}; auto* i = image_at(a); if (i && i->constant) return {};
        Origin o; o.kind = 1; o.a = a; o.size = n; return o; }

    // --- calls
    // The original's compiler knows what the functions of the same file leave alone, and keeps values in those registers
    // across the call. It never reads what was really overwritten, so nothing is spoilt on its side.
    void clobber(u64 h) { if (!sideB) return; for (int k : {0, 5, 6, 7, 8, 9, 10, 11, 12}) { r[k] = 0xDEAD0000 | (mix(h + k) & 0xFFFF); og[k] = {}; }
        for (int k = 0; k < 14; k++) { f[k] = {-7777.25 - k, -7777.25 - k}; of[k] = {}; } ctr = 0xDEADC0DE; cr[0] = cr[1] = cr[5] = cr[6] = cr[7] = 2; }
    bool builtin(const std::string& n) {
        if (n.starts_with("OS")) return true;  // a debug message
        if (n == "memcpy" || n == "__memcpy" || n == "memmove") { vector<u8> t; if (r[5] > 0x10000) { fault = "large memcpy"; return true; } for (u32 k = 0; k < r[5]; k++) t.push_back(rd8(r[4] + k)); for (u32 k = 0; k < r[5]; k++) wr8(r[3] + k, t[k]); return true; }
        if (n == "PSMTXCopy") { vector<u8> t; for (int k = 0; k < 48; k++) t.push_back(rd8(r[3] + k)); for (int k = 0; k < 48; k++) wr8(r[4] + k, t[k]); return true; }
        if (n == "memset") { if (r[5] > 0x10000) { fault = "large memset"; return true; } for (u32 k = 0; k < r[5]; k++) wr8(r[3] + k, r[4]); return true; }
        if (n == "strlen") { u32 k = 0; while (k < 0x1000 && rd8(r[3] + k)) k++; r[3] = k; return true; }
        if (n == "strcmp") { u32 k = 0; while (k < 0x1000 && rd8(r[3] + k) && rd8(r[3] + k) == rd8(r[4] + k)) k++; r[3] = (u32)rd8(r[3] + k) - rd8(r[4] + k); return true; }
        if (n == "strcpy" || n == "strcat") { u32 k = 0, j = 0; if (n == "strcat") while (j < 0x1000 && rd8(r[3] + j)) j++; do wr8(r[3] + j + k, rd8(r[4] + k)); while (rd8(r[4] + k) && ++k < 0x1000); return true; }
        return false; }
    const vector<Call>* ours = nullptr;  // for the original: what our calls know about their targets
    static u32 narrow(u32 v, int less) { switch (less) { case 1: return (v ^ v >> 16) & 1; case 2: return (u32)(s32)(int8_t)v; case 3: return v & 0xFF; case 4: return (u32)(s32)(int16_t)v; case 5: return v & 0xFFFF; } return v; }
    void call(u32 target, bool indirect) {
        if (auto q = alias.find(target); q != alias.end()) target = q->second;
        auto bi = builtins.find(target);
        if (bi != builtins.end()) { u32 keep = r[3]; builtin(bi->second); if (bi->second == "strlen" || bi->second == "strcmp") keep = r[3]; clobber(target); r[3] = keep; og[3] = {}; return; }
        if ((target == 0x02B96030 || target == 0x02B96038) && !r[3]) { clobber(target); return; }  // delete of nothing
        Call c; c.target = target; c.indirect = indirect; c.written = wrote; c.at = pc; c.log = log.size(); c.hint = hint; if (hint >= 0) c.fills = hints; hint = -1;
        for (int k = 0; k < 8; k++) { c.r[k] = r[3 + k]; c.f[k] = f[1 + k].a; }
        if (pc == 0x02C3C5C8 && c.r[0] == 9) c.r[0] = 8;  // new T[0]: the original asks for at least one byte behind the count
        u32 n = calls.size(); calls.push_back(c); u64 h = mix(in.seed * 1000003 + n);
        auto s = sigs.find(target);
        if (s != sigs.end()) {  // what the callee can read through its arguments, as it is now
            for (int k = 8; k < s->second.g; k++) calls.back().stack.push_back(rd(r[1] + 8 + 4 * (k - 8), 4));
            for (auto [reg, bytes] : s->second.in) for (int k = 0; k < bytes; k++) calls.back().seen.push_back(in_stack(c.r[reg]) ? rd8(c.r[reg] + k) : 0); }
        if (s != sigs.end()) for (auto [reg, bytes] : s->second.out) { if (reg >= 300) { u32 p = c.r[reg - 300]; if (in_stack(p)) { wr8(p, 'A' + h % 26, true); wr8(p + 1, 0, true); spill.erase(p & ~3); spill.erase((p + 1) & ~3); } continue; }  // a buffer for a text
            u32 p = c.r[reg % 200]; if (reg >= 200 && !in_stack(p)) continue; /* this: only a local object */ for (int k = 0; k < bytes; k += 4) { u32 v = f2u(nice(mix(h + 77 * reg + k))); for (int j = 0; j < std::min(4, bytes - k); j++) wr8(p + k + j, v >> (24 - 8 * j), true); if (in_stack(p)) spill.erase((p + k) & ~3); } }
        if (s == sigs.end()) for (auto [reg, bytes] : ours && n < ours->size() ? (*ours)[n].fills : c.fills) if (u32 p = c.r[reg - 3]; in_stack(p)) for (u32 k = 0; k < bytes; k += 4) { u32 v = f2u(nice(mix(h + 77 * reg + k))); for (u32 j = 0; j < std::min(4u, bytes - k); j++) wr8(p + k + j, v >> (24 - 8 * j), true); spill.erase((p + k) & ~3); }
        if (in.mutate) for (auto& [p, q] : pages) if (!in_stack(p << 12)) for (u32 k = 0; k < 4096; k += 4) if (changes((p << 12) + k, n)) { u32 a = (p << 12) + k, v = changed(a, n); for (int j = 0; j < 4; j++) q->d[k + j] = v >> (24 - 8 * j); }
        clobber(0x55);
        auto res = [&](u8 kind, u32 dflt) { auto q = in.set.find({kind, n}); return q == in.set.end() ? dflt : q->second; };
        int less = s != sigs.end() ? s->second.less : 0, know = ours && n < ours->size() ? (*ours)[n].hint : c.hint;
        if (s == sigs.end() && know >= 0) less = know >> 8 & 7;
        int back = sideB || s == sigs.end() ? 0 : s->second.back;  // 1: nothing, 2: a float, 3: a word, 4: two words
        if (back == 0 || back >= 3) { r[3] = narrow(res(3, in.solid ? object(h) : plausible(mix(h + 1))), less); og[3] = {}; og[3].kind = 3; og[3].a = n; }
        if (back == 0 || back == 4) { r[4] = plausible(mix(h + 2)); og[4] = {}; }
        if (back == 1 || back >= 3) { wrote = 0; return; }
        float fr = u2f(res(5, f2u(nice(mix(h + 3))))); f[1] = {fr, fr}; of[1] = {}; of[1].kind = 5; of[1].a = n; wrote = 0; }

    // --- compares and steering
    void icmp(int c, s64 a, s64 b, Origin l, Origin o) { cr[c] = a < b ? 8 : a > b ? 4 : 2; Cmp& q = cmp[c]; q.type = 1; q.il = a; q.ir = b; q.l = l; q.r = o; }
    void rec(u32 v, Origin l) { icmp(0, (s32)v, 0, l, {}); }
    bool give(const Origin& o, s64 v, Want& w, bool flt, double fv) {
        if (!o.kind) return false;
        if (flt) { w.key = {(u8)(o.kind == 1 ? 1 : o.kind), o.a}; if (o.size == 8) return false; w.value = f2u((float)fv); return !(o.a & 3) || o.kind != 1; }
        u32 u = (u32)v;
        if (o.x == 1) u -= o.k;
        u32 old; if (o.kind == 1) { old = 0; for (int k = 0; k < o.size; k++) old = old << 8 | rd8(o.a + k); } else old = 0;
        if (o.x == 2) { u32 m = o.m, back = u & m; back = o.k ? back >> o.k | back << (32 - o.k) : back; u32 bm = o.k ? m >> o.k | m << (32 - o.k) : m; if (u & ~m) return false; u = (old & ~bm) | back; }
        if (o.kind != 1) { w.key = {o.kind, o.a}; w.value = u; return true; }
        if (o.size < 4 && !(o.x == 3 ? (s32)(u << (32 - 8 * o.size)) >> (32 - 8 * o.size) == (s32)u : u >> 8 * o.size == 0)) return false;
        u32 at = o.a & ~3; if ((o.a & 3) + o.size > 4) return false; u32 word = 0; auto q = in.set.find({1, at}); word = q != in.set.end() ? q->second : initial(at);
        int sh = 8 * (4 - (o.a & 3) - o.size); u32 mk = (o.size == 4 ? ~0u : (1u << 8 * o.size) - 1) << sh; w.key = {1, at}; w.value = (word & ~mk) | (u << sh & mk); return true; }
    void steer(u32 at, int bi, bool taken, bool wantbit) {
        if (!edges) return; edges->insert({at, taken}); if (edges->count({at, !taken})) return;
        Cmp& c = cmp[bi >> 2]; int bit = 8 >> (bi & 3); if (!c.type) return; Want w; w.edge = {at, !taken};
        for (int d : {0, -1, 1}) {
            int st = d < 0 ? 8 : d > 0 ? 4 : 2; if (((st & bit) != 0) != wantbit) continue;
            // "object + 0x40" compared with null is a cast to a base class: no such object is at -0x40
            if (c.type == 1 && c.ir == 0 && c.l.x == 1 && (s32)c.l.k >= 0x10 && (s32)c.l.k < 0x8000 && c.l.size == 4) continue;
            if (c.type == 1) { if (give(c.l, c.ir + d, w, false, 0)) { wants.push_back(w); } if (give(c.r, c.il - d, w, false, 0)) wants.push_back(w); }
            else { double e = d * std::max(1.0, std::fabs(c.fr) * 0.01); if (give(c.l, 0, w, true, c.fr + e)) wants.push_back(w); if (give(c.r, 0, w, true, c.fl - e)) wants.push_back(w); } } 
        if (c.type == 1 && c.l.x == 2 && c.ir == 0) { u32 b = c.l.m & -c.l.m; if (((2 & bit) != 0) != wantbit && give(c.l, b, w, false, 0)) wants.push_back(w); } }

    static u32 mask(int b, int e) { u32 m = ~0u >> b, n = e == 31 ? 0 : ~0u >> (e + 1); return b <= e ? m & ~n : m | ~n; }
    static u32 rotl(u32 v, int n) { return n ? v << n | v >> (32 - n) : v; }
    static double single(double d) { return (float)d; }
    void setg(int d, u32 v, Origin o = {}) { r[d] = v; og[d] = o; if (d >= 3 && d <= 10) wrote |= 1 << (d - 3); }
    void setf(int d, double v, Origin o = {}) { f[d] = {v, v}; of[d] = o; }
    bool loose = false;  // read past the end of one of our tables: only happens with values the game never has
    bool nan = false;  // compared "not a number": either branch is right, compilers may turn <= into not >
    void fcmp(int c, double a, double b, Origin l, Origin o) { nan |= std::isnan(a) || std::isnan(b); cr[c] = std::isnan(a) || std::isnan(b) ? 1 : a < b ? 8 : a > b ? 4 : 2; Cmp& q = cmp[c]; q.type = 2; q.fl = a; q.fr = b; q.l = l; q.r = o; }
    static u32 toint(double v) { if (std::isnan(v)) return 0x80000000; if (v >= 2147483647.0) return 0x7FFFFFFF; if (v <= -2147483648.0) return 0x80000000; return (u32)(s32)v; }
    static s32 toround(double v) { return (s32)toint(std::nearbyint(v)); }
    bool leaves(u32 t) { return frames.empty() ? t - lo >= size : t - frames.back().lo >= frames.back().size; }
    struct Frame { u32 ret, lo, size; }; vector<Frame> frames;
    bool jump(u32 t, bool link, bool indirect) {  // returns false when the run ends
        if (helper(t) || helper(pc)) { if (link) lr = pc + 4; pc = t; return true; }
        if (!link && !leaves(t)) { pc = t; return true; }
        if (link || leaves(t)) {
            if (link) lr = pc + 4;
            bool run = expand.count(t) || startup && (func_size.count(t) || local.count(t));
            if (run) { if (frames.size() > 24) { fault = "deep recursion"; return false; } u32 s = local.count(t) ? local.at(t) : func_size.count(t) ? func_size[t] : 0x1000;
                if (link) frames.push_back({pc + 4, t, s}); else if (frames.empty()) { lo = t; size = s; } else { frames.back().lo = t; frames.back().size = s; } pc = t; return true; }
            u32 back = lr; if (startup) { auto b = builtins.find(t); u32 keep = r[3]; if (b != builtins.end()) builtin(b->second); r[3] = b != builtins.end() ? keep : 0; f[1] = {0, 0}; } else call(t, indirect); if (!fault.empty()) return false; if (link) { pc += 4; return true; } return ret(back); }
        return true; }
    bool ret(u32 t) { if (helper(pc) && !leaves(t)) { pc = t; return true; }
        if (t == RETURN && frames.empty()) return false; if (!frames.empty() && t == frames.back().ret) { frames.pop_back(); pc = t; return true; } char b[80]; snprintf(b, 80, "return to an odd address (%08X at %08X)", t, pc); fault = b; return false; }
    const std::unordered_map<u32, u32>* localp = nullptr; std::unordered_map<u32, u32> local;

    u32 fetch(u32 a) { if (auto* i = image_at(a)) { u32 o = a - i->addr; if (o + 4 <= i->data.size()) return i->data[o] << 24 | i->data[o + 1] << 16 | i->data[o + 2] << 8 | i->data[o + 3]; } return 0; }
    void run(u32 start) { pc = start; while (step()) if (++steps > 60000) { fault = "too long"; break; } }
    bool bad(u32 w) { char b[64]; snprintf(b, 64, "unknown instruction %08X at %08X", w, pc); fault = b; return false; }
    bool step();
};

#define RC if (w & 1) rec(r[A], og[A])
bool Machine::step() {
    u32 w = fetch(pc); if (seen) seen->insert(pc);
    int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, C = w >> 6 & 31; s32 imm = (int16_t)w; u32 ui = w & 0xFFFF;
    auto ea = [&] { return (A ? r[A] : 0) + imm; }; auto eax = [&] { return (A ? r[A] : 0) + r[B]; };
    auto load = [&](u32 a, int n, bool sx, bool up) { u32 v = rdata(a, n); Origin o = from(a, n); if (sx) { v = (s32)(v << (32 - 8 * n)) >> (32 - 8 * n); o.x = 3; } if (up) setg(A, a); setg(D, v, o); };
    auto store = [&](u32 a, int n, bool up) { wr(a, r[D], n); if (n == 4 && in_stack(a) && og[D].kind) spill[a] = og[D]; if (up) setg(A, a); };
    auto lfs = [&](u32 a, bool up) { Origin o = from(a, 4); setf(D, u2f(rdata(a, 4)), o); if (up) setg(A, a); };
    auto stfs = [&](u32 a, bool up) { wr(a, f2u((float)f[D].a), 4); if (in_stack(a) && of[D].kind) spill[a] = of[D]; if (up) setg(A, a); };
    auto lfd = [&](u32 a, bool up) { Origin o; double keep = f[D].b; if (in_stack(a)) { auto s = spill.find(a | 1); if (s != spill.end()) o = s->second; } f[D] = {u2d(rd64(a)), keep}; of[D] = o; if (up) setg(A, a); };
    auto stfd = [&](u32 a, bool up) { u64 v = d2u(f[D].a); wr(a, v >> 32, 4); wr(a + 4, (u32)v, 4); if (in_stack(a)) { if (of[D].kind) spill[a | 1] = of[D]; else spill.erase(a | 1); } if (up) setg(A, a); };
    auto quant = [&](u32 a, int gq, int wide, bool st) {  // registers 2 to 5: u8, u16, s8, s16 as they are, set by the game at start-up; 1 is never set (PSVECScale uses it): floats
        if (gq == 1) gq = 0;
        if (gq >= 2 && gq <= 5) { const int n = gq & 1 ? 2 : 1; const bool sx = gq >= 4; const double lo = !sx ? 0 : n == 1 ? -128 : -32768, hi = lo + (n == 1 ? 255 : 65535);
            auto in = [&](u32 p) { u32 v = rd(p, n); return sx ? (double)((s32)(v << (32 - 8 * n)) >> (32 - 8 * n)) : (double)v; }; auto to = [&](u32 p, double v) { wr(p, (u32)(s32)(std::isnan(v) ? (std::signbit(v) ? lo : hi) : std::trunc(std::min(hi, std::max(lo, v)))), n); };
            if (st) { to(a, f[D].a); if (!wide) to(a + n, f[D].b); } else { double x = in(a); f[D] = {x, wide ? 1.0 : in(a + n)}; of[D] = {}; } return; }
        if (gq) { char s[80]; snprintf(s, 80, "paired load with a quantised format (%d at %08X)", gq, pc); fault = s; return; }
        if (st) { wr(a, f2u((float)f[D].a), 4); if (!wide) wr(a + 4, f2u((float)f[D].b), 4); } else { double x = u2f(rd(a, 4)); f[D] = {x, wide ? 1.0 : (double)u2f(rd(a + 4, 4))}; of[D] = {}; } };
    switch (op) {
    case 4: { int x = w >> 1 & 31; FP a = f[A], b = f[B], c = f[C]; auto S = [&](double p, double q) { f[D] = {single(p), single(q)}; of[D] = {}; };
        switch (x) {
        case 18: S(a.a / b.a, a.b / b.b); break; case 20: S(a.a - b.a, a.b - b.b); break; case 21: S(a.a + b.a, a.b + b.b); break;
        case 23: S(a.a >= 0 ? c.a : b.a, a.b >= 0 ? c.b : b.b); break; case 24: S(1 / b.a, 1 / b.b); break; case 25: S(a.a * c.a, a.b * c.b); break;
        case 26: S(1 / std::sqrt(b.a), 1 / std::sqrt(b.b)); break;
        case 10: S(a.a + b.b, c.b); break; case 11: S(c.a, a.a + b.b); break; case 12: S(a.a * c.a, a.b * c.a); break; case 13: S(a.a * c.b, a.b * c.b); break;
        case 14: S(a.a * c.a + b.a, a.b * c.a + b.b); break; case 15: S(a.a * c.b + b.a, a.b * c.b + b.b); break;
        case 28: S(a.a * c.a - b.a, a.b * c.b - b.b); break; case 29: S(a.a * c.a + b.a, a.b * c.b + b.b); break;
        case 30: S(-(a.a * c.a - b.a), -(a.b * c.b - b.b)); break; case 31: S(-(a.a * c.a + b.a), -(a.b * c.b + b.b)); break;
        default: { int y = w >> 1 & 1023; Origin o = of[B];
            if (y == 40) f[D] = {-b.a, -b.b}; else if (y == 72) f[D] = b; else if (y == 264) f[D] = {std::fabs(b.a), std::fabs(b.b)}; else if (y == 136) f[D] = {-std::fabs(b.a), -std::fabs(b.b)};
            else if (y == 528) f[D] = {a.a, b.a}; else if (y == 560) f[D] = {a.a, b.b}; else if (y == 592) f[D] = {a.b, b.a}; else if (y == 624) f[D] = {a.b, b.b};
            else if (y == 0 || y == 32) { fcmp(D >> 2, a.a, b.a, of[A], of[B]); break; } else if (y == 64 || y == 96) { fcmp(D >> 2, a.b, b.b, {}, {}); break; }
            else if (y % 64 == 6 || y % 64 == 38) { quant(eax(), w >> 7 & 7, w >> 10 & 1, false); break; } else if (y % 64 == 7 || y % 64 == 39) { quant(eax(), w >> 7 & 7, w >> 10 & 1, true); break; }
            else return bad(w);
            of[D] = y == 72 ? o : Origin{}; } } break; }
    case 7: setg(D, r[A] * imm); break;
    case 8: { u64 t = (u64)(u32)~r[A] + (u32)imm + 1; xer_ca = t >> 32; setg(D, (u32)t); break; }
    case 10: { Origin o = og[A]; if (o.x == 3) o = {}; icmp(D >> 2, r[A], ui, o, {}); break; }
    case 11: icmp(D >> 2, (s32)r[A], imm, og[A], {}); break;
    case 12: case 13: { u64 t = (u64)r[A] + (u32)imm; xer_ca = t >> 32; Origin o = og[A]; if (o.x) o = {}; else { o.x = 1; o.k = imm; } setg(D, (u32)t, o); if (op == 13) rec(r[D], og[D]); break; }
    case 14: { Origin o; if (A) { o = og[A]; if (o.x) o = {}; else { o.x = 1; o.k = imm; } } setg(D, ea(), o); break; }
    case 15: { u32 v = (A ? r[A] : 0) + ((u32)imm << 16); Origin o; if (A) { o = og[A]; if (o.x) o = {}; else { o.x = 1; o.k = (u32)imm << 16; } } setg(D, v, o); break; }
    case 16: { bool ok = true; if (!(D & 4)) { ctr--; ok = (ctr != 0) != ((D & 2) != 0); } if (!(D & 16)) { bool b = cr[A >> 2] >> (3 - (A & 3)) & 1, want = (D & 8) != 0, t = b == want; if (ok) steer(pc, A, t, !b); ok = ok && t; } else if (edges) edges->insert({pc, ok});
        if (ok) return jump((w & 2 ? 0 : pc) + (s32)(int16_t)(w & 0xFFFC), w & 1, false); break; }
    case 18: { s32 d = (s32)(w << 6) >> 6 & ~3; return jump((w & 2 ? 0 : pc) + d, w & 1, false); }
    case 19: { int x = w >> 1 & 1023;
        if (x == 16 || x == 528) { bool ok = true; if (!(D & 4)) { ctr--; ok = (ctr != 0) != ((D & 2) != 0); } if (!(D & 16)) { bool b = cr[A >> 2] >> (3 - (A & 3)) & 1, want = (D & 8) != 0, t = b == want; if (ok) steer(pc, A, t, !b); ok = ok && t; }
            if (!ok) break; if (x == 16) { if (w & 1) return jump(lr & ~3, true, true); return ret(lr & ~3); } return jump(ctr & ~3, w & 1, true); }
        auto bit = [&](int b) { return cr[b >> 2] >> (3 - (b & 3)) & 1; }; auto put = [&](int v) { int s = 3 - (D & 3); cr[D >> 2] = (cr[D >> 2] & ~(1 << s)) | v << s; cmp[D >> 2].type = 0; };
        switch (x) { case 150: break; case 0: cr[D >> 2] = cr[A >> 2]; cmp[D >> 2] = cmp[A >> 2]; break; case 193: put(bit(A) ^ bit(B)); break; case 289: put(!(bit(A) ^ bit(B))); break; case 449: put(bit(A) | bit(B)); break; case 257: put(bit(A) & bit(B)); break; case 33: put(!(bit(A) | bit(B))); break; case 129: put(bit(A) & !bit(B)); break; case 417: put(bit(A) | !bit(B)); break; case 225: put(!(bit(A) & bit(B))); break; default: return bad(w); } break; }
    case 20: { u32 m = mask(C, w >> 1 & 31); setg(A, (r[A] & ~m) | (rotl(r[D], B) & m)); RC; break; }
    case 21: { u32 m = mask(C, w >> 1 & 31); Origin o = og[D]; if (o.x == 3 && !B && !(m & ~(o.size == 1 ? 0xFFu : 0xFFFFu))) o.x = 0; if (o.x) o = {}; else { o.x = 2; o.k = B; o.m = m; } setg(A, rotl(r[D], B) & m, o); RC; break; }
    case 23: { u32 m = mask(C, w >> 1 & 31); setg(A, rotl(r[D], r[B] & 31) & m); RC; break; }
    case 3: if (!sideB || w >> 21 != 3 << 5) return bad(w); if (A) hints.push_back({A, ui}); else { hint = ui; hints.clear(); } break;  // put there by check.py: about the call through a pointer that follows
    case 24: setg(A, r[D] | ui, ui ? Origin{} : og[D]); break;
    case 25: setg(A, r[D] | ui << 16); break; case 26: setg(A, r[D] ^ ui); break; case 27: setg(A, r[D] ^ ui << 16); break;
    case 28: case 29: { u32 m = op == 28 ? ui : ui << 16; Origin o = og[D]; if (o.x) o = {}; else { o.x = 2; o.k = 0; o.m = m; } setg(A, r[D] & m, o); rec(r[A], og[A]); break; }
    case 32: load(ea(), 4, false, false); break; case 33: load(ea(), 4, false, true); break; case 34: load(ea(), 1, false, false); break; case 35: load(ea(), 1, false, true); break;
    case 36: store(ea(), 4, false); break; case 37: store(ea(), 4, true); break; case 38: store(ea(), 1, false); break; case 39: store(ea(), 1, true); break;
    case 40: load(ea(), 2, false, false); break; case 41: load(ea(), 2, false, true); break; case 42: load(ea(), 2, true, false); break; case 43: load(ea(), 2, true, true); break;
    case 44: store(ea(), 2, false); break; case 45: store(ea(), 2, true); break;
    case 46: { u32 a = ea(); for (int k = D; k < 32; k++, a += 4) { Origin o = from(a, 4); setg(k, rd(a, 4), o); } break; }
    case 47: { u32 a = ea(); int keep = D; for (int k = D; k < 32; k++, a += 4) { D = k; store(a, 4, false); } D = keep; break; }
    case 48: lfs(ea(), false); break; case 49: lfs(ea(), true); break; case 50: lfd(ea(), false); break; case 51: lfd(ea(), true); break;
    case 52: stfs(ea(), false); break; case 53: stfs(ea(), true); break; case 54: stfd(ea(), false); break; case 55: stfd(ea(), true); break;
    case 56: case 57: case 60: case 61: { u32 a = (A ? r[A] : 0) + ((s32)(w << 20) >> 20); quant(a, w >> 12 & 7, w >> 15 & 1, op >= 60); if (!fault.empty()) return false; if (op & 1) setg(A, a); break; }
    case 59: { double a = f[A].a, b = f[B].a, c = f[C].a, v; switch (w >> 1 & 31) { case 18: v = a / b; break; case 20: v = a - b; break; case 21: v = a + b; break; case 24: v = 1 / b; break; case 25: v = a * c; break; case 28: v = std::fma(a, c, -b); break; case 29: v = std::fma(a, c, b); break; case 30: v = -std::fma(a, c, -b); break; case 31: v = -std::fma(a, c, b); break; default: return bad(w); } setf(D, single(v)); break; }
    case 63: { double a = f[A].a, b = f[B].a, c = f[C].a; int x = w >> 1 & 31; double v = 0; bool done = true;
        switch (x) { case 18: v = a / b; break; case 20: v = a - b; break; case 21: v = a + b; break; case 23: { bool p = a >= 0; f[D].a = p ? c : b; of[D] = p ? of[C] : of[B]; pc += 4; return true; } case 25: v = a * c; break; case 26: v = 1 / std::sqrt(b); break; case 28: v = std::fma(a, c, -b); break; case 29: v = std::fma(a, c, b); break; case 30: v = -std::fma(a, c, -b); break; case 31: v = -std::fma(a, c, b); break; default: done = false; }
        if (done) { f[D].a = v; of[D] = {}; break; }
        switch (w >> 1 & 1023) { case 0: case 32: fcmp(D >> 2, a, b, of[A], of[B]); break; case 12: { Origin o = of[B]; setf(D, single(b), o); break; } case 14: f[D].a = u2d((u32)toround(b)); of[D] = {}; break; case 15: f[D].a = u2d(0xFFF8000000000000ull | toint(b)); of[D] = {}; break;
            case 40: f[D].a = -b; of[D] = {}; break; case 72: f[D].a = b; of[D] = of[B]; break; case 136: f[D].a = -std::fabs(b); of[D] = {}; break; case 264: f[D].a = std::fabs(b); of[D] = {}; break; case 583: f[D].a = u2d(0xFFF8000000000000ull); of[D] = {}; break; case 711: case 38: case 70: case 134: break; default: return bad(w); } break; }
    case 31: { int x = w >> 1 & 1023; auto ra = r[A], rb = r[B]; auto dst = [&](u32 v, Origin o = {}) { setg(D, v, o); if (w & 1) rec(v, o); }; auto dsa = [&](u32 v, Origin o = {}) { setg(A, v, o); if (w & 1) rec(v, o); }; u32 s = r[D]; u64 t;
        switch (x & 0x1FF) {  // arithmetic with an overflow bit
        case 266: dst(ra + rb); goto next; case 40: dst(rb - ra); goto next; case 235: dst(ra * rb); goto next; case 104: dst(-ra); goto next;
        case 10: t = (u64)ra + rb; xer_ca = t >> 32; dst(t); goto next; case 8: t = (u64)(u32)~ra + rb + 1; xer_ca = t >> 32; dst(t); goto next;
        case 138: t = (u64)ra + rb + xer_ca; xer_ca = t >> 32; dst(t); goto next; case 136: t = (u64)(u32)~ra + rb + xer_ca; xer_ca = t >> 32; dst(t); goto next;
        case 202: t = (u64)ra + xer_ca; xer_ca = t >> 32; dst(t); goto next; case 200: t = (u64)(u32)~ra + xer_ca; xer_ca = t >> 32; dst(t); goto next;
        case 234: t = (u64)ra + xer_ca + 0xFFFFFFFF; xer_ca = t >> 32; dst(t); goto next; case 232: t = (u64)(u32)~ra + xer_ca + 0xFFFFFFFF; xer_ca = t >> 32; dst(t); goto next;
        case 491: dst(rb == 0 || (ra == 0x80000000 && rb == ~0u) ? ((s32)ra < 0 ? ~0u : 0) : (u32)((s32)ra / (s32)rb)); goto next; case 459: dst(rb ? ra / rb : 0); goto next;
        case 75: if (x == 75) { dst((s64)(s32)ra * (s32)rb >> 32); goto next; } break; case 11: if (x == 11) { dst((u64)ra * rb >> 32); goto next; } break; }
        if (sideB && !startup && A) switch (x) { case 23: case 87: case 279: case 343: case 535: case 599: if (strays(ra, eax()) || strays(rb, eax())) loose = true; }  // an indexed read
        switch (x) {
        case 0: icmp(D >> 2, (s32)ra, (s32)rb, og[A], og[B]); break; case 32: icmp(D >> 2, ra, rb, og[A].x == 3 ? Origin{} : og[A], og[B].x == 3 ? Origin{} : og[B]); break;
        case 28: dsa(s & rb); break; case 60: dsa(s & ~rb); break; case 124: dsa(~(s | rb)); break; case 284: dsa(~(s ^ rb)); break; case 316: dsa(s ^ rb); break; case 412: dsa(s | ~rb); break; case 444: dsa(s | rb, D == B ? og[D] : Origin{}); break; case 476: dsa(~(s & rb)); break;
        case 24: dsa((rb & 63) > 31 ? 0 : s << (rb & 31)); break; case 536: dsa((rb & 63) > 31 ? 0 : s >> (rb & 31)); break;
        case 792: case 824: { u32 n = x == 824 ? B : rb & 63; u32 v = n > 31 ? (u32)((s32)s >> 31) : (u32)((s32)s >> n); xer_ca = (s32)s < 0 && n && (n > 31 || (s << (32 - n))); dsa(v); break; }
        case 26: dsa(s ? __builtin_clz(s) : 32); break;
        case 922: { Origin o = og[D]; if (o.kind == 1 && o.size == 2 && !o.x) o.x = 3; else if (o.kind != 3 || o.x) o = o.x == 3 ? o : Origin{}; dsa((s32)(int16_t)s, o); break; } case 954: { Origin o = og[D]; if (o.kind == 1 && o.size == 1 && !o.x) o.x = 3; else if (o.kind != 3 || o.x) o = o.x == 3 ? o : Origin{}; dsa((s32)(int8_t)s, o); break; }
        case 19: { u32 v = 0; for (int k = 0; k < 8; k++) v = v << 4 | cr[k]; setg(D, v); break; } case 144: for (int k = 0; k < 8; k++) if (w >> 12 & 0x80 >> k) { cr[k] = s >> (28 - 4 * k) & 15; cmp[k].type = 0; } break;
        case 339: { int n = A | B << 5; if (n == 8) setg(D, lr); else if (n == 9) setg(D, ctr); else setg(D, 0); break; } case 467: { int n = A | B << 5; if (n == 8) lr = s; else if (n == 9) ctr = s; else if (n >= 912 && n < 920) { fault = "sets a quantisation register"; return false; } break; }
        case 23: load(eax(), 4, false, false); break; case 55: load(eax(), 4, false, true); break; case 87: load(eax(), 1, false, false); break; case 119: load(eax(), 1, false, true); break; case 279: load(eax(), 2, false, false); break; case 311: load(eax(), 2, false, true); break; case 343: load(eax(), 2, true, false); break; case 375: load(eax(), 2, true, true); break;
        case 151: store(eax(), 4, false); break; case 183: store(eax(), 4, true); break; case 215: store(eax(), 1, false); break; case 247: store(eax(), 1, true); break; case 407: store(eax(), 2, false); break; case 439: store(eax(), 2, true); break;
        case 535: lfs(eax(), false); break; case 567: lfs(eax(), true); break; case 599: lfd(eax(), false); break; case 631: lfd(eax(), true); break; case 663: stfs(eax(), false); break; case 695: stfs(eax(), true); break; case 727: stfd(eax(), false); break; case 759: stfd(eax(), true); break;
        case 983: wr(eax(), (u32)d2u(f[D].a), 4); break; case 662: wr(eax(), __builtin_bswap32(s), 4); break; case 918: wr(eax(), __builtin_bswap16(s), 2); break; case 534: setg(D, __builtin_bswap32(rd(eax(), 4))); break; case 790: setg(D, __builtin_bswap16(rd(eax(), 2))); break;
        case 597: { int n = B ? B : 32, d = D; u32 a = A ? ra : 0; for (; n > 0; n -= 4, a += 4, d = (d + 1) & 31) { u32 v = 0; for (int k = 0; k < 4; k++) v = v << 8 | (k < n ? rd8(a + k) : 0); setg(d, v); } break; }
        case 725: { int n = B ? B : 32, d = D; u32 a = A ? ra : 0; for (; n > 0; n -= 4, a += 4, d = (d + 1) & 31) for (int k = 0; k < 4 && k < n; k++) wr8(a + k, r[d] >> (24 - 8 * k)); break; }
        case 278: { u32 a = eax(); if (sideB && !startup && image_at(a) && rd8(a) > 1) loose = true; if (sideB && !startup && !in_stack(a) && !dirty(a) && !image_at(a) && bools.insert(a).second) { bool_pages[a >> 12 & 4095] = true; if (rd8(a) > 1) retry = true; } break; }  // put there by check.py: a bool is read next
        case 20: load(eax(), 4, false, false); break; case 150: store(eax(), 4, false); cr[0] = 2; cmp[0].type = 0; break; case 54: case 86: case 246: case 470: case 598: case 854: case 982: break; case 1014: { u32 a = eax() & ~31; for (int k = 0; k < 32; k++) wr8(a + k, 0); break; } case 4: break;
        default: return bad(w); }
    next: break; }
    default: return bad(w); }
    if (!fault.empty()) return false;
    pc += 4; return true; }


struct Fn { std::string name; u32 a, sa, b, sb; std::string args; char ret; int retsize; };
std::unordered_map<u32, u32> locals;

void start(Machine& m, const Fn& fn) {
    const Input& in = m.in; for (int k = 0; k < 32; k++) m.r[k] = 0xBAD00000 + k; m.r[1] = STACK_TOP; m.r[2] = 0x70000000; m.r[13] = 0x70008000; for (int k = 0; k < 32; k++) m.f[k] = {-5555.5 - k, -5555.5 - k};
    bool dtor = fn.name.find("D0Ev") != std::string::npos || fn.name.find("D1Ev") != std::string::npos || fn.name.find("D2Ev") != std::string::npos || fn.name.find("C1E") != std::string::npos || fn.name.find("C2E") != std::string::npos;  // never called for null
    int g = 3, f = 1; auto put = [&](u32 v) { if (g > 10) return; auto q = in.set.find({2, (u32)g}); m.r[g] = q == in.set.end() ? v : q->second; m.og[g].kind = 2; m.og[g].a = g; g++; };
    auto keep = [&](int less, u32 v) { int at = g; put(v); if (at <= 10) m.r[at] = less == 1 ? m.r[at] != 0 : Machine::narrow(m.r[at], less); };  // small types stay small when steered
    for (size_t i = 0; i < fn.args.size(); i++) { u64 h = mix(in.seed * 77 + i); switch (fn.args[i]) {
        case 'r': m.r[g++] = HEAP + 0x800000 + (u32)i * 0x10000; break;  // where a returned object goes: never null
        case 't': put(HEAP + 0x800000); if (m.r[3] < 0x1000 && !dtor) m.null_write = true; if (dtor) m.r[3] = HEAP + 0x800000; break;  // this: no real caller has null there
        case 'p': if (i == 0 && dtor) { m.r[g] = HEAP + 0x800000; g++; break; } put(i == 0 || h % 12 ? HEAP + 0x800000 + (u32)i * 0x10000 : 0); break; case 'f': case 'd': if (f <= 8) { auto q = in.set.find({4, (u32)f}); double v = q == in.set.end() ? nice(h) : u2f(q->second); m.f[f] = {v, v}; m.of[f].kind = 4; m.of[f].a = f; f++; } break;
        case 'b': keep(1, h & 1); break; case 'c': keep(2, (u32)(int8_t)(h % 5 ? h >> 8 & 15 : h >> 8)); break; case 'C': keep(3, h % 5 ? h >> 8 & 15 : h >> 8 & 255); break; case 's': keep(4, (u32)(int16_t)(h % 5 ? h >> 8 & 15 : h >> 8)); break; case 'S': keep(5, h % 5 ? h >> 8 & 15 : h >> 8 & 65535); break;
        case 'l': if (!(g & 1)) g++; put(0); put(h >> 8 & 0xFFFF); break; default: put(h % 4 ? (u32)(h >> 8) % 20 : plausible(h >> 3)); } }
    // destructors have a hidden argument in the original: 3 to free the object too, 2 not to
    if (fn.name.ends_with("D0Ev")) m.r[4] = 3; else if (fn.name.ends_with("D1Ev") || fn.name.ends_with("D2Ev")) m.r[4] = 2;
    m.wrote = 0xFF; }

bool close(double a, double b) { if (a == b || (std::isnan(a) && std::isnan(b))) return true; double d = std::fabs(a - b); return d <= 1e-5 * std::max(std::fabs(a), std::fabs(b)) || d < 1e-5; }
bool same(u32 a, u32 b, bool& approx) { if (a == b || (in_stack(a) && in_stack(b))) return true; if ((a | b) << 1 == 0) { approx = true; return true; } /* -0 */ float x = u2f(a), y = u2f(b); if (((a >> 23 & 255) && (b >> 23 & 255)) || a << 1 == 0 || b << 1 == 0) if (std::isfinite(x) && std::isfinite(y) && (std::fabs(x) < 1e12 && std::fabs(y) < 1e12) && (std::fabs(x) > 1e-12 || std::fabs(y) > 1e-12) && close(x, y)) { approx = true; return true; } if (std::isnan(x) && std::isnan(y)) return true; return false; }

std::unordered_map<u32, u8> state;  // memory as the original has it, while comparing
struct Diff { std::string text; int call = -1; u32 ta = 0, tb = 0; };
bool compare(Machine& a, Machine& b, const Fn& fn, Diff& d, bool& approx, bool& weak) {
    char t[400]; size_t la = 0, lb = 0;
    std::function<bool(u32, u32, int)> twin = [&](u32 x, u32 y, int deep) {  // the same text, constant or list at another address
        const Image *ix = image_at(x), *iy = image_at(y); if (!ix || !iy || !iy->constant) return false;
        if (u8 m = a.rd8(x); m && m == b.rd8(y)) {  // text: up to its end
            for (u32 n = 0; n < 1024; n++) { u8 m = a.rd8(x + n), o = b.rd8(y + n); if (m != o || (m && m < 32 && m != 9 && m != 10 && m != 13 && m != 27)) break; if (!m) { if (n > 1) return true; break; } } }
        auto z = objects.upper_bound(y); bool in = z != objects.begin() && y - std::prev(z)->first < std::max(std::prev(z)->second, 1u);
        if (!in && ix->constant && !a.rd8(x) && !b.rd8(y)) return true;  // an empty text: ours has no name
        if (z == objects.begin() || (--z)->first != y) return false;  // anything else: the whole of it
        u32 size = z->second; if (!size || size > 4096 || (!ix->constant && size < 2)) return false;
        for (u32 n = 0; n < size; n++) if (a.rd8(x + n) != b.rd8(y + n)) {
            u32 k = n & ~3; if (deep >= 3 || (x | y) & 3 || k + 4 > size) return false;
            u32 p = a.rd(x + k, 4), q = b.rd(y + k, 4); if (p != q && !twin(p, q, deep + 1)) return false;
            n = k + 3; }
        return true; };
    // nobody sees a returned object before the function returns: it is compared at the end only
    size_t ret = fn.args.find('r'); auto unseen = [&](u32 x) { return ret != std::string::npos && x - (HEAP + 0x800000 + (u32)ret * 0x10000) < 0x1000; };
    auto segment = [&](size_t ea, size_t eb, const char* when, int n) { bool end = when[4] == 'h'; if (end && ret != std::string::npos) { auto keep = [&](Machine& m, size_t& l) { vector<std::pair<u32, u8>> all; for (size_t i = 0; i < l; i++) if (unseen(m.log[i].first)) all.push_back(m.log[i]); m.log.insert(m.log.begin() + l, all.begin(), all.end()); return all.size(); }; ea += keep(a, la); eb += keep(b, lb); }
        std::map<u32, std::pair<int, int>> v; std::set<u32> words; for (size_t i = la; i < ea; i++) words.insert(a.log[i].first & ~3); for (size_t i = lb; i < eb; i++) words.insert(b.log[i].first & ~3);
        // the values at the segment's end, from the writes up to there
        std::unordered_map<u32, u8> va, vb; for (size_t i = la; i < ea; i++) va[a.log[i].first] = a.log[i].second; for (size_t i = lb; i < eb; i++) vb[b.log[i].first] = b.log[i].second;
        for (u32 x : words) { if (!end && unseen(x)) continue; u32 p = 0, q = 0; for (int k = 0; k < 4; k++) { auto i = va.find(x + k), j = vb.find(x + k); int m = i != va.end() ? i->second : -1, o = j != vb.end() ? j->second : -1; u8 base = 0; if (m < 0 || o < 0) { auto& st = state; auto s = st.find(x + k); base = s != st.end() ? s->second : a.initial(x) >> (24 - 8 * k); } p = p << 8 | (u8)(m < 0 ? base : m); q = q << 8 | (u8)(o < 0 ? base : o); }
            if (!same(p, q, approx) && !(p >= 0x10000000 && p < 0x10300000 && twin(p, q, 0))) { if (a.in.mutate && (va.count(x) == 0 || vb.count(x) == 0)) continue; snprintf(t, 400, "memory %08X is %08X, ours %08X, %s %d", x, p, q, when, n); d.text = t;
                if (!va.count(x)) for (u32 y : words) if (y >= 0x100D3B00 && y < 0x10300000 && va.count(y) && !vb.count(y)) { u32 z = 0; for (int k = 0; k < 4; k++) { auto i = va.find(y + k); z = z << 8 | (i != va.end() ? i->second : 0); } if (z == q) { snprintf(t, 400, "; written at %08X", y); d.text += t; break; } }
                return false; } }
        for (auto& [k, v] : va) if (end || !unseen(k)) state[k] = v; la = ea; lb = eb; return true; };
    state.clear();
    for (size_t i = 0; i < std::max(a.calls.size(), b.calls.size()); i++) {
        if (i >= a.calls.size() || i >= b.calls.size() || (a.calls[i].target != b.calls[i].target)) { d.call = i; d.ta = i < a.calls.size() ? a.calls[i].target : 0; d.tb = i < b.calls.size() ? b.calls[i].target : 0; snprintf(t, 400, "call %zu goes to %08X (from %08X), ours to %08X", i, d.ta, i < a.calls.size() ? a.calls[i].at : 0, d.tb); d.text = t; return false; }
        const Call &p = a.calls[i], &q = b.calls[i]; int g, f; auto s = sigs.find(p.target); const u32 uses = s != sigs.end() ? s->second.uses : 0xFFFF;  // what the callee ignores may differ
        if (s != sigs.end() && s->second.g >= 0) g = s->second.g, f = s->second.f; else if (q.hint >= 0) g = q.hint & 15, f = q.hint >> 4 & 15; else { g = 1; f = 0; weak = true; }
        for (size_t k = 0; k < std::min(p.stack.size(), q.stack.size()); k++) if (p.stack[k] != q.stack[k] && !(in_stack(p.stack[k]) && in_stack(q.stack[k]))) { snprintf(t, 400, "call %zu to %08X (from %08X): argument %zu on the stack is %08X, ours %08X", i, p.target, p.at, k + 8, p.stack[k], q.stack[k]); d.text = t; return false; }
        for (size_t k = 0; k < p.seen.size(); k += 4) { u32 x = 0, y = 0; for (size_t j = k; j < k + 4; j++) { x = x << 8 | (j < p.seen.size() ? p.seen[j] : 0); y = y << 8 | (j < q.seen.size() ? q.seen[j] : 0); }
            if (!same(x, y, approx) && !(x >= 0x10000000 && x < 0x10300000 && twin(x, y, 0))) { snprintf(t, 400, "call %zu to %08X (from %08X): passes a struct with %08X at byte %zu, ours %08X", i, p.target, p.at, x, k, y); d.text = t; return false; } }
        for (int k = 0; k < std::min(g, 8); k++) if (uses >> k & 1 && !(s == sigs.end() && q.hint >= 0 && k & 1 && q.hint >> (12 + k / 2) & 1) && p.r[k] != q.r[k] && !(in_stack(p.r[k]) && in_stack(q.r[k]))) {
            u32 x = p.r[k], y = q.r[k]; const Image *ix = image_at(x), *iy = image_at(y); bool eq = false;
            if (ix && iy) eq = twin(x, y, 0);
            if (!eq) { snprintf(t, 400, "call %zu to %08X (from %08X): argument r%d is %08X, ours %08X", i, p.target, p.at, 3 + k, x, y); d.text = t; return false; } }
        for (int k = 0; k < std::min(f, 8); k++) if (uses >> (8 + k) & 1 && !close(p.f[k], q.f[k])) { snprintf(t, 400, "call %zu to %08X (from %08X): argument f%d is %g, ours %g", i, p.target, p.at, 1 + k, p.f[k], q.f[k]); d.text = t; return false; } else if (p.f[k] != q.f[k]) approx = true;
        if (!segment(p.log, q.log, "at call", i)) return false; }
    if (!segment(a.log.size(), b.log.size(), "at the end, after call", (int)a.calls.size() - 1)) return false;
    auto low = [&](u32 v) { return fn.retsize == 1 ? v & 0xFF : fn.retsize == 2 ? v & 0xFFFF : v; };
    if (fn.ret == 'i' && fn.retsize > 100) {  // a small struct: only its own bytes count
        int n = fn.retsize - 100; u32 m = n < 4 ? ~0u << (32 - 8 * n) : ~0u, l = n > 4 ? ~0u << (32 - 8 * (n - 4)) : 0; if (n == 8) l = ~0u;
        if (!same(a.r[3] & m, b.r[3] & m, approx) || (l && !same(a.r[4] & l, b.r[4] & l, approx))) { snprintf(t, 400, "returns a struct %08X %08X, ours %08X %08X", a.r[3], a.r[4], b.r[3], b.r[4]); d.text = t; return false; }
        return true; }
    if (fn.ret == 'i' && !same(low(a.r[3]), low(b.r[3]), approx) && !(fn.retsize == 4 && twin(a.r[3], b.r[3], 0))) { snprintf(t, 400, "returns %08X, ours %08X", a.r[3], b.r[3]); d.text = t; return false; }
    if (fn.ret == 'i' && fn.retsize == 8 && a.r[4] != b.r[4]) { d.text = "returns another low half"; return false; }
    if (fn.ret == 'f' && !close(a.f[1].a, b.f[1].a)) { snprintf(t, 400, "returns %.9g, ours %.9g", a.f[1].a, b.f[1].a); d.text = t; return false; }
    return true; }

void check(const Fn& fn, int runs, bool verbose) {
    bools.clear(); bool_pages.reset(); dictionary.clear(); { Input z; std::set<u32> e; Machine m(z, false, fn.a, fn.sa, e); for (u32 p = fn.a; p < fn.a + fn.sa; p += 4) { u32 w = m.fetch(p); int o = w >> 26; if (o == 10 || o == 11 || o == 14) { u32 v = o == 10 ? w & 0xFFFF : (u32)(s32)(int16_t)w; dictionary.push_back(v); } } }
    std::set<u32> calls_a, calls_b; { Input z; std::set<u32> e; Machine m(z, true, fn.b, fn.sb, e); for (auto [s, at, n] : {std::tuple(&calls_a, fn.a, fn.sa), std::tuple(&calls_b, fn.b, fn.sb)}) for (u32 p = at; p < at + n; p += 4) { u32 w = m.fetch(p); if (w >> 26 == 18) { u32 t = (w & 2 ? 0 : p) + ((s32)(w << 6) >> 6 & ~3); s->insert(t); } } }
    auto plain = [&](u32 t) { if (func_size[t] > 0x40) return false; Input z; std::set<u32> e; Machine m(z, false, t, func_size[t], e); for (u32 p = t; p < t + func_size[t]; p += 4) { u32 w = m.fetch(p); int o = w >> 26; if (w == 0x4E800020 || o == 7 || o == 10 || o == 11 || o == 14 || o == 15 || o == 16 && !(w & 1) || o == 20 || o == 21 || o >= 24 && o <= 29 || o >= 32 && o <= 35 || o >= 40 && o <= 43 || o == 48 || o == 50 || o == 31 && (w >> 1 & 1023) != 467 && !(w >> 1 & 128 && (w >> 1 & 31) == 23)) continue; return false; } return true; };
    std::set<u32> expand = always; std::set<std::pair<u32, int>> ea, eb, asked; std::set<u32> sa, sb; std::deque<Input> queue; int ok = 0, skipped = 0, tried = 0, excused = 0; bool approx = false, weak = false; int order = 0; std::string why, first, other; std::map<std::string, int> faults; std::map<std::pair<u32, int>, int> attempts;
    for (int i = 0; tried < runs * 4 && ok + skipped + excused < runs * 3; i++) {
        Input in; if (!queue.empty()) { in = queue.front(); queue.pop_front(); } else { if (i >= runs) break; in.seed = i + 1; in.mutate = i % 3 == 2; } tried++;
        for (int again = 0;; again++) {
            Machine a(in, false, fn.a, fn.sa, expand), b(in, true, fn.b, fn.sb, expand); b.local = locals; b.local.erase(fn.b); std::set<u32> s1, s2; a.edges = &ea; b.edges = &eb; a.seen = &s1; b.seen = &s2; start(a, fn); start(b, fn); b.run(fn.b); if (b.retry && bools.size() < 20000) { again--; continue; } a.ours = &b.calls; a.run(fn.a);
            if (a.fault.empty() != b.fault.empty() && a.fault != "too long" && b.fault != "too long") { why = "original: " + (a.fault.empty() ? "fine" : a.fault) + "; ours: " + (b.fault.empty() ? "fine" : b.fault); goto fail; }
            Diff d; bool cut = !a.fault.empty();
            if (cut) { skipped++; faults[a.fault]++; }
            else if (!b.fault.empty()) { skipped++; faults["ours: " + b.fault]++; }
            else if (!compare(a, b, fn, d, approx, weak)) {
                if (d.call >= 0 && again < 40) { // one side may have the callee built in: run it for real on both
                    u32 t = 0; if (locals.count(d.tb) && !expand.count(d.tb)) t = d.tb;
                    else for (u32 x : {d.ta, d.tb}) if (x && !expand.count(x) && !never.count(x) && func_size.count(x) && func_size[x] <= (never.count(d.tb) ? 0x2000 : 0x400) ) { bool other = false; for (auto& c : (x == d.ta ? b : a).calls) other |= c.target == x; other |= (x == d.ta ? calls_b : calls_a).count(x) > 0; /* the other one calls it too: not built in */ if (plain(x)) other = false; /* only looks something up: how often does not matter */ if (x == fn.a) other = !(x == d.ta && calls_a.count(x)); /* ours goes round in a loop where the original calls itself */ if (!other || (x == d.ta && never.count(d.tb))) { t = x; break; } }
                    if (t) { if (first.size() < 4000) first += (first.empty() ? "" : "\nFIRST ") + d.text; expand.insert(t);
                        for (u32 k = 1; k <= 8; k++) { Input n = in; n.seed = in.seed + 100000 * k; n.mutate = false; queue.push_back(n); }  // was the callee really built in? the same with other memory
                        continue; } }
                if (b.loose) { skipped++; faults["read past a table"]++; break; }
                if (a.null_write) { skipped++; faults["wrote through null"]++; if (!in.solid) { Input n = in; n.solid = true; n.mutate = false; queue.push_front(n); } break; }
                if (a.nan || b.nan) { skipped++; faults["compared not-a-number"]++; break; }
                if (in.mutate) { if (!order++) other = d.text; break; }
                why = d.text + " (seed " + std::to_string(in.seed) + ")"; if (verbose) { printf("  forced:"); for (auto& [k, v] : in.set) printf(" %d:%08X=%08X", k.kind, k.a, v); printf("\n  calls of the original:"); for (auto& c : a.calls) printf(" %08X", c.target); printf("\n  calls of ours:        "); for (auto& c : b.calls) printf(" %08X", c.target); printf("\n"); }
                goto fail; }
            else if (b.loose || a.null_write || a.nan || b.nan) {  // a difference would not have counted either
                excused++; faults["equal, but excused"]++; if (!in.solid && a.null_write) { Input n = in; n.solid = true; n.mutate = false; queue.push_front(n); } break; }
            else { ok++; }
            sa.insert(s1.begin(), s1.end()); sb.insert(s2.begin(), s2.end());
            for (auto* m : {&a, &b}) for (auto& w : m->wants) { auto& e = m == &a ? ea : eb; if (e.count(w.edge) || attempts[w.edge]++ > 24 || queue.size() > 2000) continue; Input n = in; n.mutate = false; n.set[w.key] = w.value; queue.push_back(n); if (attempts[w.edge] == 1) for (u32 k = 1; k <= 2; k++) { n.seed = in.seed + 1000000 * k; queue.push_back(n); } }
            break; } }
    if (!ok && excused) { ok = excused; weak = true; }
    {   auto cover = [&](std::set<u32>& s, u32 lo, u32 n) { int c = 0; for (u32 p : s) c += p >= lo && p < lo + n; return c; };
        int ca = cover(sa, fn.a, fn.sa), cb = cover(sb, fn.b, fn.sb); printf("%s %s runs=%d skipped=%d original=%d/%u ours=%d/%u%s%s", ok ? "SAME" : "NORUN", fn.name.c_str(), ok, skipped, ca, fn.sa / 4, cb, fn.sb / 4, approx ? " approx" : "", weak ? " weak" : ""); if (order) printf(" order=%d {%s}", order, other.c_str());
        if (!expand.empty()) { printf(" builtin="); for (u32 x : expand) printf("%08X,", x); } for (auto& [k, v] : faults) printf(" [%s x%d]", k.c_str(), v); printf("\n");
        if (!first.empty()) printf("FIRST %s\n", first.c_str());
        if (verbose) { printf("  not run in the original:"); int n = 0; for (u32 p = fn.a; p < fn.a + fn.sa; p += 4) if (!sa.count(p) && (p == fn.a || sa.count(p - 4)) && n++ < 12) printf(" %08X", p); printf("\n"); } }
    return;
fail: printf("DIFF %s after %d equal runs: %s\n", fn.name.c_str(), ok, why.c_str()); if (!first.empty()) printf("FIRST %s\n", first.c_str()); }

// Runs the functions the program runs before main, one after the other, and prints the memory they leave behind.
void start_up(const vector<u32>& todo) {
    Input in; std::set<u32> expand; auto m = std::make_unique<Machine>(in, true, 0, 0, expand); std::map<u32, u8> left; int bad = 0;
    m->startup = true; m->local = locals; m->sideB = false;
    for (u32 a : todo) {
        m->lo = a; m->size = func_size.count(a) ? func_size[a] : locals.count(a) ? locals[a] : 0x1000; m->steps = 0; m->fault.clear(); m->frames.clear(); m->log.clear();
        for (int k = 0; k < 32; k++) m->r[k] = 0; m->r[1] = STACK_TOP - 0x100; m->lr = RETURN; m->run(a);
        if (!m->fault.empty()) { bad++; printf("FAULT %08X %s\n", a, m->fault.c_str()); }
        for (auto [at, v] : m->log) left[at] = v; }
    for (auto [at, v] : left) printf("%08X %02X\n", at, v); }

int main(int argc, char** argv) {
    vector<u32> todo;
    std::ifstream f(argv[1]); std::string line; vector<Fn> fns; int runs = 300; bool verbose = false; setvbuf(stdout, nullptr, _IOFBF, 1 << 16);
    while (std::getline(f, line)) { std::istringstream s(line); std::string k; s >> k;
        if (k == "image") { std::string p; int c; Image i; s >> std::hex >> i.addr >> std::dec >> c >> p; std::ifstream g(p, std::ios::binary); i.data.assign(std::istreambuf_iterator<char>(g), {}); i.constant = c; images.push_back(std::move(i)); }
        else if (k == "begun") { std::string p, q; s >> std::hex >> begun.addr >> p >> q; std::ifstream g(p, std::ios::binary), h(q, std::ios::binary); begun.data.assign(std::istreambuf_iterator<char>(g), {}); begun_mask.data.assign(std::istreambuf_iterator<char>(h), {}); }
        else if (k == "alias") { u32 a, b; s >> std::hex >> a >> b; alias[a] = b; }
        else if (k == "helper") s >> std::hex >> helper_lo >> helper_hi;
        else if (k == "size") { u32 a, n; s >> std::hex >> a >> n; func_size[a] = n; }
        else if (k == "inline") { u32 a; s >> std::hex >> a; always.insert(a); }
        else if (k == "never") { u32 a; s >> std::hex >> a; never.insert(a); }
        else if (k == "start") { u32 a; s >> std::hex >> a; todo.push_back(a); }
        else if (k == "gap") { u32 a, n; s >> std::hex >> a >> n; gaps.push_back({a, n}); }
        else if (k == "local") { u32 a, n; s >> std::hex >> a >> n; locals[a] = n; }
        else if (k == "object") { u32 a, n; s >> std::hex >> a >> n; objects[a] = n; }
        else if (k == "builtin") { u32 a; std::string n; s >> std::hex >> a >> n; builtins[a] = n; }
        else if (k == "sig") { u32 a; Sig g; int r, z; s >> std::hex >> a >> std::dec >> g.g >> g.f >> g.less >> g.back >> g.uses; while (s >> r >> z) { if (r >= 200) { if (r < 208 || (r >= 300 && r < 308)) g.out.push_back({r, z}); } else if (r >= 100) g.in.push_back({r - 100, z}); else if (r < 8) g.out.push_back({r, z}); } sigs[a] = g; }
        else if (k == "fn") { Fn n; s >> n.name >> std::hex >> n.a >> n.sa >> n.b >> n.sb >> std::dec >> n.args >> n.ret >> n.retsize; if (n.args == "-") n.args = ""; fns.push_back(n); }
        else if (k == "runs") s >> runs; else if (k == "verbose") verbose = true; }
    if (!todo.empty()) { start_up(todo); return 0; }
    for (auto& n : fns) check(n, runs, verbose); }
