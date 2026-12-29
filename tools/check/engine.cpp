#include <bit>
#include <atomic>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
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
#include <array>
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
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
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
std::unordered_map<u32, u32> reads;  // for functions without a signature: the argument registers they read
bool wide = false;  // the second pass: also runs small functions for real that one side has built in and the other calls as well
struct Reach { int k; s64 lo, hi; };  // what a function can change: k 0-7: at the address in r3-r10 plus lo to hi, 9: from lo to hi
std::unordered_map<u32, vector<Reach>> writes;  // of the functions that do not change just anything, see writes.cpp
std::unordered_set<u32> keeps;  // functions that leave r3 as it is
std::unordered_set<u32> dtors;  // destructors of the original that our code calls
vector<std::pair<u32, u32>> gaps;  // between the data of our file
std::set<u32> never;   // the allocator: stays a call, "new X" shows up as the constructor called without an object
std::unordered_map<u32, u32> single;  // a part of a function: the only one that calls it, or refers to it at all
std::set<u32> always;  // library routines that count as a part of their caller
vector<u32> dictionary;
u32 helper_lo = 0, helper_hi = 0;  // the compiler's shared "save/restore registers" routines: part of the caller
bool helper(u32 a) { return a >= helper_lo && a < helper_hi || a >= 0x02C42DDC && a < 0x02C42E70; }  // the second: the same for code built for size

Image first;  // the original's data before the start of the program
std::unordered_map<u32, u8> plain; bool starting = false;  // a start-up function is checked; what our variables hold without one
Image begun, begun_mask;  // objects the start of the program fills: their values, and which bytes those are
std::unordered_map<u32, u32> alias;  // a second copy of a library function -> the first
std::map<u32, u32> objects;  // our variables: address -> length
std::map<u32, u32> fixed_parts;  // our code and constants: address -> length
// does an access at a, counted from an address inside one of our variables, leave that variable?
bool strays(u32 from, u32 a) { auto o = objects.upper_bound(from); if (o == objects.begin()) return false; --o; return from < o->first + o->second && (a < o->first || a >= o->first + o->second); }
bool lasting(u32 a, u32 n);  // a constant, whatever the function does
std::map<u32, vector<std::pair<u32, u32>>> frames;  // our function -> its local variables: how far below the caller's stack pointer, and how long
vector<u32> marks;  // every address in the original's data that its code or data names, in order
const Image* image_at(u32 a) { for (auto& i : images) if (a >= i.addr && a - i.addr < i.data.size()) return &i; return nullptr; }

bool lasting(u32 a, u32 n) { if (a < 0x03000000 || a >= 0x04000000) { auto* i = image_at(a); return i && i->constant && a - i->addr + n <= i->data.size(); } auto q = fixed_parts.upper_bound(a); return q != fixed_parts.begin() && (--q, a - q->first + n <= q->second); }

// bytes our code reads as a bool: whatever else the input is, these are 0 or 1, as they are in the game
std::set<u32> bools; std::bitset<4096> bool_pages; std::unordered_set<u32> floats, tables;  // floats: words read as such in calm runs; tables: where objects keep the pointer to their class table, and the entries of these that were used
u32 with_bools(u32 a, u32 v) { if (bool_pages[a >> 12 & 4095]) for (int k = 0; k < 4; k++) if (bools.count(a + k)) { int sh = 24 - 8 * k; u32 b = (v >> sh & 0xFF) != 0; v = (v & ~(0xFFu << sh)) | b << sh; } return v; }

struct Key { u8 kind; u32 a; bool operator<(const Key& o) const { return kind != o.kind ? kind < o.kind : a < o.a; } };  // 1 memory word, 2 gpr arg, 3 call result, 4 fpr arg, 5 fpr result, 6 what a call wrote
typedef std::unordered_map<u32, u32> Scene;  // tools/check/scenes.py: memory that random numbers never form
std::unordered_map<u32, vector<Scene>> scenes;  // by function
struct Input { u64 seed = 0; bool mutate = false, solid = false, still = false, calm = false; u8 answer = 0, filled = 0; u32 most = ~0u; int mended = 0; u32 salt = 0; std::map<Key, u32> set, ours; /* ours: what our side gets instead, its own address of the same thing */ std::set<u32> quiet; const Scene* scene = nullptr; std::map<std::pair<u32, u32>, u32> later; bool moves() const { return mutate || !later.empty(); } };  // later: what a call changes, by its number and the address
//  // answer: every call returns 1 or, if 2, 0, the first `most` calls only, the others 0; filled: the same for memory  // calm: what is read as a float is an everyday number  // quiet: calls that do not change memory in a run that is mutated  // solid: calls return objects and no word of memory is null

float nice(u64 h) { static const float t[] = {0, 1, -1, 0.5f, 2, 10, 100, -10, 0.1f, 1000, -0.25f, 30, 3.5f, -200, 45, 0.01f};
    float f = t[h & 15]; return (h >> 4 & 3) ? f : f + (float)(s32)(h >> 8 & 0xFFF) / 64.0f - 32.0f; }
u32 heap_ptr(u64 h) { return HEAP + (u32)(h % 4096) * 0x400; }
u32 object(u64 h) { return HEAP + 0x200000 + (u32)(mix(h) % 256) * 0x1000; }
u32 plausible(u64 h) { u32 k = h % 100; u64 v = h >> 8;
    if (k < 24) return 0; if (k < 40) return v % 17; if (k < 45) return ~0u; if (k < 62) return f2u(nice(v));
    if (k < 80) return heap_ptr(v); if (k < 86) return (u32)(v % 9) << 16 | (u32)(v >> 8) % 9;
    if (k < 95 && !dictionary.empty()) return dictionary[v % dictionary.size()]; return (u32)v; }

// Where a value came from and what was done to it, so that it can be worked out backwards which input gives a wanted value.
// kind and a: the input, see Key. when: how many calls there had been when it was read. integers: ((source * mul + k) rotated left by rot & m) + k2; floats: (source * fm + fa),
// squared if sq is set, * gm + ga. sra: shifted right by so much, keeping the sign, in place of the rotation. conv 1: a float made from an integer, 2: an integer made from a float.
struct Origin { bool own = false; u32 word = 0; /* own: the function wrote there itself, only a call after that can change it; the word it found */ u8 kind = 0, size = 4, rot = 0, conv = 0, sra = 0; bool sx = false, wrap = false, masked = false, zero = false, clz = false, flip = false, flt = false, sq = false; u32 a = 0, raw = 0, k = 0, m = ~0u, k2 = 0; s32 mul = 1; u8 bare = 0; u16 when = 0; double fm = 1, fa = 0, gm = 1, ga = 0;
    bool plain() const { return kind && kind != 8 && !conv && !flt && !masked && !zero && !clz && !flip && mul == 1 && !k && !k2; }
    bool whole() const { return kind && kind != 8 && !zero && !clz && !flip && (conv == 2 || !flt) && conv != 1; }  // an integer
    bool number() const { return kind && kind != 8 && (conv == 1 || (flt && !conv)); } };  // a float
std::unordered_map<u32, int> slots;  // arguments of small types that lie on the stack: the caller extended them
struct Page { u8 d[4096]; u8 dirty[4096]; u64 ready; };  // ready: which lines of 64 bytes are filled; dirty: 1 written, 2 (on the stack) by a function that still runs, and no callee can have changed it since
vector<std::unique_ptr<Page>> spare;  // used pages, for the next machine
struct Cmp { bool uns = false; u8 type = 0; u8 mean[4] = {8, 4, 2, 1}; Origin l, r; double fl = 0, fr = 0; s64 il = 0, ir = 0; };  // 1 integer, 2 float
struct Wrote { u32 first; u8 second; bool bare = false; u8 any = 0; };  // bare: a byte of a local object that was never set, for example between two members; any: bits that depend on a register that was never set
struct Shown { u8 arg; u16 at; u32 v; u8 known, unset; };  // a word of a local variable that the callee reads: argument, offset, value, which bytes are certain, which were never written
struct Call { u64 way = 0; u32 target; bool indirect; u32 r[8]; double f[8]; u8 written; u32 at; size_t log; int hint; vector<u32> stack; vector<u8> seen, bare; vector<std::pair<int, u32>> fills; vector<Shown> shown; };
struct FP { double a, b; };

u32 word_at(u32 a) { auto* i = image_at(a); const u32 o = i ? a - i->addr : 0; return i && o + 4 <= i->data.size() ? i->data[o] << 24 | i->data[o + 1] << 16 | i->data[o + 2] << 8 | i->data[o + 3] : 0; }

// What a function of the original reads through its arguments before it has written there itself: the part of a caller's
// local variable that is an input. Where the code cannot be followed, nothing counts as read, and everything as written;
// "all" says that this never happened, so that nothing else is read.
struct Peek {
    static const int MOST = 512; typedef std::bitset<MOST> Bytes;
    struct Of { Bytes reads, writes; bool all = true; }; typedef std::array<Of, 8> Args;
    struct Ref { int k = -1; bool exact = false; int at = 0; bool operator==(const Ref&) const = default; };  // argument k plus at; not exact: plus anything
    struct State { std::array<Ref, 32> r; std::map<int, Ref> kept; std::array<Bytes, 8> w; u8 gone = 0; };  // gone: arguments that a join has forgotten; kept: registers saved in the frame
    static Ref join(Ref a, Ref b) { if (a == b) return a; if (a.k >= 0 && b.k >= 0 && a.k != b.k) return {}; return {std::max(a.k, b.k), false, 0}; }
    static bool merge(State& a, const State& b) { bool more = false; for (int i = 0; i < 32; i++) { const Ref j = join(a.r[i], b.r[i]); if (j.k < 0) for (const Ref& q : {a.r[i], b.r[i]}) if (q.k >= 0 && i != 0 && i < 32) a.gone |= 1 << q.k; more |= !(j == a.r[i]); a.r[i] = j; }
        for (auto i = a.kept.begin(); i != a.kept.end();) { auto o = b.kept.find(i->first); if (o == b.kept.end() || !(o->second == i->second)) a.gone |= 1 << std::max(i->second.k, 0) | (o != b.kept.end() ? 1 << std::max(o->second.k, 0) : 0); if (o == b.kept.end() || !(o->second == i->second)) { i = a.kept.erase(i); more = true; } else ++i; }
        for (int k = 0; k < 8; k++) { const Bytes j = a.w[k] & b.w[k]; more |= j != a.w[k]; a.w[k] = j; } return more; }
    static const Args& of(u32 t, int depth) {
        static std::map<std::pair<u32, int>, Args> known; if (auto q = known.find({t, depth}); q != known.end()) return q->second;
        Args out; auto z = func_size.find(t); const u32 n = z == func_size.end() ? 0 : z->second;
        if (!n || n > 0x3000 || !depth) { for (auto& o : out) o.writes.set(), o.all = false; return known[{t, depth}] = out; }
        std::map<u32, State> at; std::set<u32> todo; State first; for (int k = 0; k < 8; k++) first.r[3 + k] = {k, true, 0}; at[t] = first; todo.insert(t); int left = 4000;
        auto walk = [&](u32 p, bool tell) { State s = at[p]; if (tell) for (int k = 0; k < 8; k++) if (s.gone >> k & 1) out[k].all = false;
            auto go = [&](u32 x) { if (tell || x < t || x >= t + n) return; auto q = at.find(x); if (q == at.end()) { at[x] = s; todo.insert(x); } else if (merge(q->second, s)) todo.insert(x); };
            auto all = [&](Ref r) { if (r.k >= 0) { s.w[r.k].set(); if (tell) out[r.k].writes.set(), out[r.k].all = false; } }; auto lost = [&](Ref r) { if (tell && r.k >= 0) out[r.k].all = false; };
            auto range = [&](Ref r, int off, int z, auto f) { for (int i = r.at + off; i < r.at + off + z; i++) if (i >= 0 && i < MOST) f(i); };
            auto read = [&](Ref r, int off, int z) { if (!r.exact || r.at + off < 0 || r.at + off + z > MOST) lost(r); if (tell && r.k >= 0 && r.exact) range(r, off, z, [&](int i) { if (!s.w[r.k][i]) out[r.k].reads.set(i); }); };
            auto write = [&](Ref r, int off, int z) { if (r.k >= 0 && !r.exact) all(r); else if (r.k >= 0) range(r, off, z, [&](int i) { s.w[r.k].set(i); if (tell) out[r.k].writes.set(i); }); };
            auto call = [&](u32 x) { if (auto q = alias.find(x); q != alias.end()) x = q->second; const Args* c = x ? &of(x, depth - 1) : nullptr; Ref back;
                for (int k = 0; k < 8; k++) { const Ref r = s.r[3 + k]; if (r.k < 0) continue; if (!k) back = {r.k, false, 0}; if (!c || !r.exact) { all(r); continue; }
                    const auto& o = (*c)[k]; if (!o.all) lost(r); if (o.reads.any()) for (int i = 0; i < MOST; i++) if (o.reads[i]) read(r, i, 1); if (o.writes.all()) all(r); else if (o.writes.any()) for (int i = 0; i < MOST; i++) if (o.writes[i]) write(r, i, 1); }
                for (int k : {0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}) s.r[k] = {}; s.r[3] = back; };
            for (; p < t + n; p += 4) { const u32 w = word_at(p); const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, x = w >> 1 & 1023, imm = (int16_t)w; const Ref a = A ? s.r[A] : Ref{};
                auto moved = [&](Ref r, int by) { if (r.exact && std::abs(r.at + by) < 0x4000) r.at += by; else r.exact = false, r.at = 0; return r; };
                if (op == 18) { const u32 to = (w & 2 ? 0 : p) + ((s32)(w << 6) >> 6 & ~3); if (helper(to)) { if (w & 1) continue; return; } if (w & 1) { call(to); continue; } if (to >= t && to < t + n) go(to); else call(to); return; }
                if (op == 16) { go(p + (int16_t)(w & 0xFFFC)); go(p + 4); return; }
                if (op == 19 && (x == 16 || x == 528)) { if (w & 1) { call(0); continue; } if (x == 528) for (Ref r : s.r) lost(r); if ((w >> 21 & 20) == 20) return; go(p + 4); return; }
                const bool up = op != 47 && op != 46 && op & 1;
                if (op >= 32 && op <= 57 || op == 60 || op == 61) {
                    if (op >= 56) { const int by = (s32)(w << 20) >> 20, q = w >> 12 & 7, z = w >> 15 & 1 ? 4 : 8; if (op < 60) { if (q < 2) read(a, by, z); else lost(a); } else write(a, by, z); if (up && A) s.r[A] = moved(a, by); continue; }
                    static const u8 size[] = {4, 4, 1, 1, 4, 4, 1, 1, 2, 2, 2, 2, 2, 2, 0, 0, 4, 4, 8, 8, 4, 4, 8, 8}; const int z = op == 46 || op == 47 ? 4 * (32 - D) : size[op - 32]; const bool st = op >= 36 && op <= 39 || op == 44 || op == 45 || op == 47 || op >= 52;
                    if (st) { if (op < 48) for (int k = D; k < (op == 47 ? 32 : D + 1); k++) if (s.r[k].k >= 0) { if (A == 1 && op == 36) s.kept[imm] = s.r[k]; else if (A != 1 || op != 47) all(s.r[k]); } if (A == 1 && op == 36 && s.r[D].k < 0) s.kept.erase(imm); write(a, imm, z); }
                    else { read(a, imm, z); if (op < 48) for (int k = D; k < (op == 46 ? 32 : D + 1); k++) s.r[k] = {}; if (op == 32 && A == 1) if (auto q = s.kept.find(imm); q != s.kept.end()) s.r[D] = q->second; }
                    if (up && A && A != 1) s.r[A] = moved(a, imm); continue; }
                if (op == 14) { s.r[D] = A ? moved(a, imm) : Ref{}; continue; }
                if (op == 4) { const int y = w >> 1 & 63; if (y == 7 || y == 39) all(a), all(s.r[B]); if (y == 6 || y == 38) lost(a), lost(s.r[B]); continue; }
                if (op == 31) { const Ref b = s.r[B];
                    if (x == 444) { s.r[A] = D == B ? s.r[D] : Ref{}; continue; } if (x == 0 || x == 32 || x == 467 || x == 144) continue;
                    if (x == 151 || x == 183 || x == 215 || x == 247 || x == 407 || x == 439 || x == 663 || x == 695 || x == 727 || x == 759 || x == 983 || x == 662 || x == 918 || x == 150 || x == 1014) { all(a); all(b); if (x < 440 || x == 662 || x == 918) all(s.r[D]); continue; }
                    if (x == 535 || x == 567 || x == 599 || x == 631) { lost(a); lost(b); continue; }
                    if ((x & 511) == 266) { Ref r = a.k >= 0 ? a : b; r.exact = false; r.at = 0; s.r[D] = r; continue; }
                    if (x == 339 || x == 19 || x == 371 || x == 23 || x == 87 || x == 279 || x == 343 || (x & 511) == 40 || (x & 511) == 8 || (x & 511) == 235 || (x & 511) == 104 || (x & 511) == 459 || (x & 511) == 491 || (x & 511) == 75 || (x & 511) == 11) { lost(a); lost(b); s.r[D] = {}; continue; }
                    lost(s.r[D]); lost(b); s.r[A] = {}; s.r[D] = {}; continue; }
                if (op == 7 || op == 8 || op == 12 || op == 13 || op == 15) lost(a), s.r[D] = {}; else if (op >= 20 && op < 30) lost(s.r[D]), s.r[A] = {};
            } };
        while (!todo.empty() && left--) { const u32 p = *todo.begin(); todo.erase(todo.begin()); walk(p, false); }
        if (!todo.empty()) { for (auto& o : out) o.writes.set(), o.all = false; return known[{t, depth}] = out; }
        vector<u32> from; for (auto& [p, s] : at) from.push_back(p); for (u32 p : from) walk(p, true);
        return known[{t, depth}] = out; }
};

struct Machine; bool leaves_r4(u32 t, Machine& m);  // a function of the original that calls nothing and has no instruction that changes r4: its callers may count on that
struct Machine {
    const Input& in; bool sideB; u32 lo, size; const std::set<u32>& expand;
    std::unordered_map<u32, std::unique_ptr<Page>> pages; u32 lastp = ~0u; Page* last = nullptr;
    u32 r[32] = {}, lr = RETURN, ctr = 0, xer_ca = 0; u8 cr[8] = {}; FP f[32] = {}; u32 pc = 0;
    Origin og[32], of[32]; std::unordered_map<u32, Origin> spill; std::unordered_map<u32, std::pair<Origin, int>> little; bool doubles = false;  // little: values of one or two bytes
    Cmp cmp[8];
    vector<Call> calls; vector<Wrote> log;  // writes outside the stack, in order
    u8 wrote = 0xFF; int hint = -1; vector<std::pair<int, u32>> hints; std::string fault; u64 steps = 0; int depth = 0;
    std::set<std::pair<u32, int>> *edges = nullptr, *fresh = nullptr; std::set<u32>* seen = nullptr; std::set<u32>* sane = nullptr; bool wild = false;  /* what ran before the first access to an address the game has no memory at */
    struct Event; vector<Event>* trail = nullptr;  // every branch of the run, when somebody asks for it
    struct Want { std::pair<u32, int> edge; Key key; u32 value; vector<std::pair<Key, u32>> more; u32 when = 0; bool own = false; }; vector<std::pair<u32, u32>> texts; Origin octr; vector<Want> mends;  // changes of the input that would let the game get through here: an object where a pointer was null, an end for an endless loop
    vector<Want> wants;

    Machine(const Input& i, bool b, u32 l, u32 s, const std::set<u32>& e) : in(i), sideB(b), lo(l), size(s), expand(e) {}

    std::pair<u32, u32> loaded[8] = {}; int loads = 0;  // the last pointers read: address and value
    std::map<u32, u32> feeds;  // call whose result is an argument of another one -> that one
    bool unset = false;  // compared a register that nothing has been put into: any way would be right
    u32 keptf = 0; u64 way = 0;  // the same for f14-f31; the way through the code: a number made from all jumps
    struct Walk { std::map<u32, int> limits; std::map<u32, u32> last; size_t hit = ~0ull; }; Walk* walk = nullptr;  // numbers read from memory that a loop counts to; where each store wrote last; the calls made before a store that went on from place to place wrote over such a number
    // Which address of the program a register was made from: 1 only its upper half, 2 the address itself, 3 something was added to it, 4 to the upper half
    struct Root { u32 at = 0; u8 state = 0; Origin by = {}; }; struct Touch { u32 at, a; size_t before; bool local; Origin by; };  // by: what was added  // before: the number of calls made until then
    struct Roots { std::array<Root, 32> r; vector<Touch> all; std::set<std::pair<u32, u32>> known; std::set<u32> named; /* addresses of data it has formed */ std::function<void(const Touch&)> told; }; Roots* bases = nullptr;
    void touch(u32 at, u32 a, const Origin& by = {}) { if (bases->all.size() < 20000 && bases->known.insert({at, a}).second) bases->all.push_back({at, a, calls.size(), in_stack(at), by}), bases->told(bases->all.back()); }
    void trace(u32 w);
    void limit(const Origin& o) { if (walk && o.kind == 1 && !in_stack(o.a)) { walk->limits[o.a] = o.size; walk->last.clear(); } }
    void walks(u32 a, u32 n) { if (walk) [[unlikely]] walked(a, n); }
    [[gnu::noinline]] void walked(u32 a, u32 n) { if (walk->hit != ~0ull) return; auto [q, first] = walk->last.try_emplace(pc, a); if (!first && q->second != a) for (auto [x, z] : walk->limits) if (a < x + z && x < a + n) walk->hit = calls.size(); q->second = a; }
    u32 kept = 0;  // r14-r31 that the function saved when it began, so they are its own: what start() left there is a local variable that has no value yet
    bool no_value(u32 v) const { return v >= 0xBAD0000E && v <= 0xBAD0001F && kept >> (v & 31) & 1; }
    static bool never_set(u32 v) { return v >= 0xBAD0000E && v <= 0xBAD0001F; }  // r14-r31 as start() leaves them
    size_t astray = ~0ull;  // the calls made before the first access to an address where the console has no memory: the game stops there
    bool null_write = false;  // wrote through null: the game never gets here
    bool stale = false;  // found class tables that calls may have changed in this run: once more
    bool retry = false;  // the input has to change: see "bools"
    bool startup = false;  // the program is starting: untouched memory is zero, and every call is really made
    static bool fixed(u32 a) { return a == 0x1012F4A8 || (a >= 0x1012E3EC && a < 0x1012E3FC); }  // variables that nobody changes: the size of the header of arrays, 0 and 1 of the matrix functions
    u32 initial(u32 a) {  // aligned word
        if (a == 0x1012F4A8) return 8;
        if (starting && a >= first.addr && a < 0x10300000) {  // nothing has been built yet: a variable of ours that has its value from the compiler, the original's data, or anything
            const u32 o = a - first.addr; const bool in_data = o + 4 <= first.data.size(); if (in_data || plain.count(a)) { u32 v = 0; for (u32 k = 0; k < 4; k++) { auto q = plain.find(a + k); v = v << 8 | (sideB && q != plain.end() ? q->second : in_data ? first.data[o + k] : 0); } return v; } }
        if (a >= STACK_TOP && !slots.empty()) if (auto s = slots.find(a); s != slots.end()) { auto q = in.set.find({1, a}); return narrow(q != in.set.end() ? q->second : plausible(mix(in.seed ^ (u64)a << 20)), s->second); }
        auto s = in.set.find({1, a}); if (s != in.set.end()) { if (sideB && !in.ours.empty()) if (auto q = in.ours.find({1, a}); q != in.ours.end()) return q->second; return with_bools(a, s->second); }
        if (in.scene) if (auto q = in.scene->find(a); q != in.scene->end()) return q->second;
        if (auto* i = image_at(a)) { u32 v = 0; for (int k = 0; k < 4; k++) { u32 o = a + k - i->addr; v = v << 8 | (o < i->data.size() ? i->data[o] : 0); }
            return v; }
        if (startup) return 0; u32 v; if (u32 o = a - begun.addr; !starting && o + 4 <= begun_mask.data.size() && begun_mask.data[o]) { v = 0; for (int k = 0; k < 4; k++) v = v << 8 | begun.data[o + k]; return v; }
        if (in.calm && floats.count(a)) { const u64 h = mix(in.seed ^ (u64)a << 20); const float f = nice(h); return f2u(f ? f : 1 + (h >> 40 & 15)); }
        if (in.filled) return in.filled & 1; v = plausible(mix(in.seed ^ (u64)a << 20)); return with_bools(a, v || !in.solid ? v : object(a)); }
    // what call n does to memory in the "mutate" runs: decided by the address alone, so both sides see the same
    vector<u32> own;  // objects given by value
    bool reached(u32 a, u32 n) { if (in.scene && a >= HEAP + 0x804000 && a < HEAP + 0x810000 && in.scene->count(a & ~3)) return false;  // the file of a mesh
        for (u32 o : own) if (a >= o && a < o + 0x1000) return false;
        const Call& c = calls[n]; auto w = writes.find(c.target); if (c.indirect || w == writes.end()) return true;
        for (auto& e : w->second) { const s64 at = e.k == 9 ? 0 : c.r[e.k]; if (a + 4 > at + e.lo && a < at + e.hi) return true; } return false; }
    bool changes(u32 a, u32 n) { if (fixed(a) || in.quiet.count(n) || mix(in.seed + n * 7919 + ((u64)a << 24)) % 6) return false; if (!tables.empty() && tables.count(a) || !reached(a, n)) return false; auto* i = image_at(a); return !(i && (i->constant || in.still)); }
    u32 changed(u32 a, u32 n) { return with_bools(a, plausible(mix(in.seed * 5 + n * 104729 + ((u64)a << 21)))); }
    u32 current(u32 a) { if (in.mutate && !in_stack(a)) for (int n = (int)calls.size() - 1; n >= 0; n--) if (changes(a, n)) return changed(a, n); return initial(a); }
    Page* page(u32 a) { u32 p = a >> 12; if (p != lastp) { auto& q = pages[p];
            if (!q) { if (spare.empty()) q.reset(new Page); else { q = std::move(spare.back()); spare.pop_back(); } memset(q->dirty, 0, 4096); q->ready = 0; if ((p < 0x100 || p >= 0xFFF00) && astray == ~0ull) astray = calls.size(); }
            lastp = p; last = q.get(); }
        const u32 line = a >> 6 & 63; if (!(last->ready >> line & 1)) { Page* q = last; q->ready |= 1ull << line; const u32 at = a & ~63; for (u32 k = 0; k < 64; k += 4) { u32 v = current(at + k), o = (at & 4095) + k; q->d[o] = v >> 24; q->d[o + 1] = v >> 16; q->d[o + 2] = v >> 8; q->d[o + 3] = v; } }
        return last; }
    ~Machine() { for (auto& [p, q] : pages) if (spare.size() < 4000) spare.push_back(std::move(q)); }
    bool unpaired = false;  // read a table of ours that has no known place in the original: calls change it in another way there
    static bool nameless(u32 a) { if (a < 0x03000000 || a >= 0x04000000) return false; return image_at(a); }
    u32 rdata(u32 a, int n) { if (nameless(a)) unpaired = true;  if (!gaps.empty() && a >= gaps.front().first && a < gaps.back().second) { auto g = std::upper_bound(gaps.begin(), gaps.end(), std::make_pair(a, ~0u)); if (g != gaps.begin() && a < std::prev(g)->second) loose = true; } return rd(a, n); }
    u8 rd8(u32 a) { return page(a)->d[a & 4095]; }
    u32 rd(u32 a, int n) { u32 v = 0; for (int k = 0; k < n; k++) v = v << 8 | rd8(a + k); return v; }
    u64 rd64(u32 a) { u64 h = rd(a, 4); return h << 32 | rd(a + 4, 4); }
    void forget(u32 a, u32 end, u8 keep) { while (a < end) { const u32 stop = std::min(end, (a | 4095) + 1); if (auto q = pages.find(a >> 12); q != pages.end() && q->second) for (u32 k = a & 4095; k < (a & 4095) + stop - a; k++) q->second->dirty[k] &= keep; a = stop; } }  // what is known about these bytes
    void wr8(u32 a, u8 v, bool quiet = false) { if (!little.empty()) { little.erase(a); little.erase(a & ~1); } if (!spill.empty()) { spill.erase(a & ~3); if (doubles) spill.erase((a & ~7) | 1); } if (a < 0x1000) null_write = true; Page* p = page(a); p->d[a & 4095] = v; p->dirty[a & 4095] = 3; if (!holes.empty()) holes.erase(a); if (!in_stack(a) && !quiet) log.push_back({a, v}); }
    std::unordered_set<u32> holes; vector<std::pair<u32, u32>> given;  // bytes copied from what was never set; locals a callee may have set
    bool hollow(u32 a) { if (holes.count(a)) return true; if (!in_stack(a) || a >= r[1] + 0x4000 || a < r[1] + 8 || dirty(a)) return false; for (auto [x, y] : given) if (a >= x && a < y) return false; return true; }
    u8 hollow(u32 a, int n) { if (!in_stack(a) && holes.empty()) return 0; u8 m = 0; for (int k = 0; k < n; k++) m = m << 1 | hollow(a + k); return m; }
    void punch(u32 a, int n, u8 m) { for (int k = 0; k < n; k++) if (m >> (n - 1 - k) & 1) { holes.insert(a + k); if (!in_stack(a + k)) for (size_t i = log.size(); i-- > 0 && i + 8 > log.size();) if (log[i].first == a + k) { log[i].bare = true; break; } } }
    void wr(u32 a, u32 v, int n) { for (int k = 0; k < n; k++) wr8(a + k, v >> 8 * (n - 1 - k)); }
    bool dirty(u32 a) { return page(a)->dirty[a & 4095]; }
    Origin from(u32 a, int n) {
        if (n == 4) { auto s = spill.find(a); if (s != spill.end()) return s->second; }
        else { if (auto s = little.find(a); s != little.end() && s->second.second == n) { u32 v = rd(a, n); return extend(s->second.first, v, v, n); }
            if (auto s = spill.find(a & ~3); s != spill.end() && s->second.plain() && s->second.size == 4 && (a & 3) + n <= 4) return bits(s->second, rd(a & ~3, 4), 8 * ((a & 3) + n) & 31, n == 1 ? 0xFF : 0xFFFF); }
        if (in_stack(a) && a < STACK_TOP) return {};
        if (dirty(a)) { if (!trail || calls.empty()) return {}; Origin o; o.own = true; o.word = rd(a & ~3, 4); o.kind = 1; o.a = a; o.size = n; o.raw = rd(a, n); o.when = std::min<size_t>(calls.size(), 65535); return o; } auto* i = image_at(a); if (i && i->constant) { Origin o; o.raw = a; return o; }  // a constant: kind 0, raw is where it lies
       
        Origin o; o.kind = 1; o.a = a; o.size = n; o.raw = rd(a, n); o.when = std::min<size_t>(calls.size(), 65535); return o; }

    // --- calls
    // The original's compiler knows what the functions of the same file leave alone, and keeps values in those registers
    // across the call. It never reads what was really overwritten, so nothing is spoilt on its side.
    void clobber(u64 h) { if (!sideB) return; for (int k : {0, 5, 6, 7, 8, 9, 10, 11, 12}) { r[k] = 0xDEAD0000 | (mix(h + k) & 0xFFFF); og[k] = {}; }
        for (int k = 0; k < 14; k++) { f[k] = {-7777.25 - k, -7777.25 - k}; of[k] = {}; } ctr = 0xDEADC0DE; cr[0] = cr[1] = cr[5] = cr[6] = cr[7] = 2; }
    bool builtin(const std::string& n) {
        if (n.starts_with("OS")) return true;  // a debug message
        if (int to = n == "PSMTXCopy" ? 4 : n == "memcpy" || n == "__memcpy" || n == "memmove" || n == "memset" || n.starts_with("strc") && n != "strcmp" && n != "strchr" || n == "strncpy" ? 3 : 0; to && r[to] < 0x1000 && (to == 4 || r[5])) mend(r[to], to);
        if (n == "memcpy" || n == "__memcpy" || n == "memmove") { vector<u8> t; if (r[5] > 0x10000) { fault = "large memcpy"; return true; } for (u32 k = 0; k < r[5]; k++) t.push_back(rd8(r[4] + k)); for (u32 k = 0; k < r[5]; k++) wr8(r[3] + k, t[k]); return true; }
        if (n == "PSMTXCopy") { vector<u8> t; for (int k = 0; k < 48; k++) t.push_back(rd8(r[3] + k)); for (int k = 0; k < 48; k++) wr8(r[4] + k, t[k]); return true; }
        if (n == "memset") { if (r[5] > 0x10000) { fault = "large memset"; return true; } for (u32 k = 0; k < r[5]; k++) wr8(r[3] + k, r[4]); return true; }
        if (n == "strlen") { u32 k = 0; while (k < 0x1000 && rd8(r[3] + k)) k++; r[3] = k; return true; }
        if (n == "strcmp") { u32 k = 0; while (k < 0x1000 && rd8(r[3] + k) && rd8(r[3] + k) == rd8(r[4] + k)) k++; r[3] = (u32)rd8(r[3] + k) - rd8(r[4] + k); return true; }
        if (n == "strchr") { u32 k = 0; u8 w = r[4]; while (k < 0x1000 && rd8(r[3] + k) && rd8(r[3] + k) != w) k++; r[3] = rd8(r[3] + k) == w ? r[3] + k : 0; return true; }
        if (n == "strrchr") { u32 k = 0, at = 0; const u8 w = r[4]; do if (rd8(r[3] + k) == w) at = r[3] + k; while (rd8(r[3] + k) && ++k < 0x1000); r[3] = at; return true; }
        if (n == "strncmp" || n == "memcmp") { u32 k = 0, d = 0; for (; k < r[5] && k < 0x10000 && !d; k++) { u8 x = rd8(r[3] + k); d = (u32)x - rd8(r[4] + k); if (!x && n == "strncmp") break; } r[3] = d; return true; }
        if (n == "strncpy") { bool end = false; if (r[5] > 0x10000) { fault = "large strncpy"; return true; } for (u32 k = 0; k < r[5]; k++) { u8 x = end ? 0 : rd8(r[4] + k); end |= !x; wr8(r[3] + k, x); } return true; }
        if (n == "strcpy" || n == "strcat") { u32 k = 0, j = 0; if (n == "strcat") while (j < 0x1000 && rd8(r[3] + j)) j++; do wr8(r[3] + j + k, rd8(r[4] + k)); while (rd8(r[4] + k) && ++k < 0x1000); return true; }
        return false; }
    static u32 fill_key(u32 n, u32 reg, u32 k) { return n << 18 | (reg & 511) << 9 | (k & 511); }
    u32 filled(u64 h, u32 n, u32 reg, u32 k) { auto q = in.set.find({6, fill_key(n, reg, k)}); return q != in.set.end() ? q->second : f2u(nice(mix(h + 77 * reg + k))); }
    static Origin fill_origin(u32 n, u32 reg, u32 k, u32 v) { Origin o; o.kind = 6; o.a = fill_key(n, reg, k); o.raw = v; return o; }
    const vector<Call>* ours = nullptr;  // for the original: what our calls know about their targets
    static u32 narrow(u32 v, int less) { switch (less) { case 1: return (v ^ v >> 16) & 1; case 2: return (u32)(s32)(int8_t)v; case 3: return v & 0xFF; case 4: return (u32)(s32)(int16_t)v; case 5: return v & 0xFFFF; } return v; }
    void call(u32 target, bool indirect) {
        if (auto q = alias.find(target); q != alias.end()) target = q->second;
        if (bases) [[unlikely]] { for (int k = 3; k < 11; k++) if (bases->r[k].state == 3) touch(bases->r[k].at, r[k], bases->r[k].by); for (int k : {0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}) bases->r[k] = {}; }
        auto bi = builtins.find(target);
        if (bi != builtins.end()) { u32 keep = r[3], t1 = r[3], t2 = r[4]; builtin(bi->second); bool cmp = bi->second == "strcmp"; if (cmp || bi->second == "strlen" || bi->second == "strchr" || bi->second == "strrchr" || bi->second == "strncmp" || bi->second == "memcmp") keep = r[3]; clobber(target); r[3] = keep; og[3] = {}; if (cmp) { og[3].kind = 8; og[3].a = texts.size(); texts.push_back({t1, t2}); } return; }
        if ((target == 0x02B96030 || target == 0x02B96038) && !r[3]) { clobber(target); return; }  // delete of nothing
        if (indirect && in.moves() && octr.kind == 1) for (auto [x, v] : loaded) if (v && octr.a - v < 0x1000 && (octr.a - v) % 8 == 4 && x - r[3] < 0x4000 && !in_stack(x)) for (u32 y : {x, octr.a}) if (tables.insert(y).second) stale = true;  // a virtual call: nothing changes the class of an object
        Call c; c.way = way; c.target = target; c.indirect = indirect; c.written = wrote; c.at = pc; c.log = log.size(); c.hint = hint; if (hint >= 0) c.fills = hints; hint = -1;
        for (int k = 0; k < 8; k++) { c.r[k] = r[3 + k]; c.f[k] = f[1 + k].a; }
        for (int k = 0; k < 8; k++) if (in_stack(c.r[k]) && c.r[k] >= r[1]) { auto w = writes.find(target); if (indirect || w == writes.end()) given.push_back({c.r[k], c.r[k] + 0x400}); else for (auto& e : w->second) if (e.k == k) given.push_back({c.r[k] + e.lo, c.r[k] + e.hi}); }
        for (int k = 0; k < 8; k++) if (in_stack(c.r[k]) && c.r[k] >= r[1] && c.r[k] < STACK_TOP && !startup) {  // a local variable: what the callee reads of it
            const u32 p = c.r[k]; const auto* e = indirect ? nullptr : &Peek::of(target, 3)[k];
            if (e && e->reads.any()) for (u32 j = 0; j < Peek::MOST && p + j < STACK_TOP; j += 4) { u8 m = 0, z = 0; for (u32 i = 0; i < 4; i++) { const u32 x = p + j + i; const u8 w = page(x)->dirty[x & 4095]; const bool hole = holes.count(x) > 0; m = m << 1 | (e->reads[j + i] && w & 2 && !hole); z = z << 1 | (e->reads[j + i] && (!w || hole)); } if (m | z) c.shown.push_back({(u8)k, (u16)j, rd(p + j, 4), m, z}); }
            const bool all = !e || e->writes.all(); if (all) forget(p, std::min(p + 0x400, STACK_TOP), 1); else if (e->writes.any()) for (u32 j = 0; j < Peek::MOST && p + j < STACK_TOP; j++) if (e->writes[j]) forget(p + j, p + j + 1, 1); }
        if (pc == 0x02C3C5C8 && c.r[0] == 9) c.r[0] = 8;  // new T[0]: the original asks for at least one byte behind the count
        Origin arg_origin[16]; for (int k = 0; k < 8; k++) { arg_origin[k] = og[3 + k]; arg_origin[8 + k] = of[1 + k]; }
        u32 n = calls.size(); calls.push_back(c); if (n > 500) steps += lengthy ? n / 5 : 100;  /* what a call costs grows with the number of calls before it */ u64 h = mix(in.seed * 1000003 + n);
        auto s = sigs.find(target);
        if (s != sigs.end()) {  // what the callee can read through its arguments, as it is now
            for (int k = 8; k < s->second.g; k++) calls.back().stack.push_back(rd(r[1] + 8 + 4 * (k - 8), 4));
            if (s->second.g <= 8) for (int k = 8; k < s->second.f; k++) {  // so do the floats after the eighth: the original's compiler makes them doubles there, ours does not
                if (c.at >= 0x03000000) { calls.back().stack.push_back(rd(r[1] + 8 + 4 * (k - 8), 4)); continue; }
                const u32 p = r[1] + 8 + 8 * (k - 8); const float v = (float)std::bit_cast<double>((u64)rd(p, 4) << 32 | rd(p + 4, 4)); calls.back().stack.push_back(std::bit_cast<u32>(v)); }
            for (auto [reg, bytes] : s->second.in) { const auto* e = !indirect && in_stack(c.r[reg]) ? &Peek::of(target, 3)[reg] : nullptr; for (int k = 0; k < bytes; k++) { calls.back().seen.push_back(in_stack(c.r[reg]) ? rd8(c.r[reg] + k) : 0); calls.back().bare.push_back(in_stack(c.r[reg]) && c.r[reg] + k < STACK_TOP && !dirty(c.r[reg] + k) || e && e->all && k < Peek::MOST && !e->reads[k]); /* never set, or never read by the callee */ } } }
        auto arg = [&](int i) { return i < 8 ? c.r[i] : rd(r[1] + 8 + 4 * (i - 8), 4); };  // more than eight: on the stack
        if (s != sigs.end()) for (auto [reg, bytes] : s->second.out) { if (reg >= 300) { u32 p = arg(reg - 300); if (in_stack(p)) { wr8(p, 'A' + h % 26, true); wr8(p + 1, 0, true); spill.erase(p & ~3); spill.erase((p + 1) & ~3); } continue; }  // a buffer for a text
            u32 p = arg(reg % 100); if ((reg >= 200 && !in_stack(p)) || p < 0x1000) continue; /* this: only a local object; null: the caller does not want it */ for (int k = 0; k < bytes; k += 4) { u32 v = filled(h, n, reg, k); for (int j = 0; j < std::min(4, bytes - k); j++) wr8(p + k + j, v >> (24 - 8 * j), true); if (bytes - k >= 4) spill[p + k] = fill_origin(n, reg, k, v); else if (const int z = bytes - k; z < 3) little[p + k] = {bits(fill_origin(n, reg, k, v), v, 8 * z, (1u << 8 * z) - 1), z}; } }
        auto told = [&](int reg) { if (s != sigs.end()) for (auto* l : {&s->second.out, &s->second.in}) for (auto& e : *l) if (e.first % 100 == reg) return true; return false; };  // the declaration says what is there
        for (auto [reg, bytes] : ours && n < ours->size() ? (*ours)[n].fills : c.fills) if (u32 p = c.r[reg - 3]; in_stack(p) && !told(reg - 3)) for (u32 k = 0; k < bytes; k += 4) { u32 v = filled(h, n, reg, k); for (u32 j = 0; j < std::min(4u, bytes - k); j++) wr8(p + k + j, v >> (24 - 8 * j), true); if (bytes - k >= 4) spill[p + k] = fill_origin(n, reg, k, v); }
        {   // g(p->x, f()): the language leaves open whether p->x is read before or after f
            auto feed = [&](const Origin& o) { u32 m = o.kind == 3 || o.kind == 5 ? o.a : o.kind == 6 ? o.a >> 18 : n; if (m < n) feeds.try_emplace(m, n); };
            const int gs = s != sigs.end() && s->second.g >= 0 ? s->second.g : 1, fs = s != sigs.end() && s->second.g >= 0 ? s->second.f : 0;
            for (int k = 0; k < std::min(gs, 8); k++) { feed(arg_origin[k]); if (in_stack(c.r[k])) for (u32 j = 0; j < 48; j += 4) if (auto q = spill.find(c.r[k] + j); q != spill.end()) feed(q->second); }
            for (int k = 0; k < std::min(fs, 8); k++) feed(arg_origin[8 + k]); }
        if (in.mutate) for (auto& [p, q] : pages) if (!in_stack(p << 12)) for (u32 k = 0; k < 4096; k += 4) if ((q->ready >> (k >> 6) & 1) && changes((p << 12) + k, n)) { u32 a = (p << 12) + k, v = changed(a, n); for (int j = 0; j < 4; j++) q->d[k + j] = v >> (24 - 8 * j); }
        for (auto& [k, v] : in.later) if (k.first == n && !in.quiet.count(n) && !tables.count(k.second) && reached(k.second, n)) { Page* q = page(k.second); for (int j = 0; j < 4; j++) q->d[(k.second & 4095) + j] = with_bools(k.second, v) >> (24 - 8 * j); }
        clobber(0x55);
        auto res = [&](u8 kind, u32 dflt) { auto q = in.set.find({kind, n}); return q == in.set.end() ? dflt : q->second; };
        int less = s != sigs.end() ? s->second.less : 0, know = ours && n < ours->size() ? (*ours)[n].hint : c.hint;
        if (s == sigs.end() && know >= 0) less = know >> 8 & 7;
        int back = sideB || s == sigs.end() ? 0 : s->second.back;  // 1: nothing, 2: a float, 3: a word, 4: two words, 5: the object of a constructor, 6: r3 as it was
        if (back == 0 || back >= 3) { r[3] = narrow(res(3, in.answer ? in.answer & 1 && n < in.most : in.solid ? object(h) : plausible(mix(h + 1))), less);
            if (target >= 0x02B95D94 && target <= 0x02B95DCC && r[3] && (r[3] < HEAP || r[3] >= 0x70000000 || r[3] & 3)) r[3] = object(h);  /* operator new: an object or null */ og[3] = {}; og[3].kind = 3; og[3].a = n; og[3].raw = r[3]; if (s != sigs.end() ? (s->second.back == 5 && c.r[0]) || s->second.back == 6 : keeps.count(target) > 0) { r[3] = c.r[0]; og[3] = {}; } }
        if (back == 0 || back == 4) { r[4] = plausible(mix(h + 2)); if (r[4] == 3) r[4] = 5;  /* not the "free it too" of a destructor */ og[4] = {}; }
        if (back == 1 || back >= 3) { wrote = 0; return; }
        float fr = u2f(res(5, f2u(nice(mix(h + 3))))); f[1] = {fr, fr}; of[1] = {}; of[1].kind = 5; of[1].a = n; of[1].flt = true; wrote = 0;
        if (sideB && pc < 0x03000000 && s != sigs.end() && s->second.back) {  // code of the original on our side called something that does not return this: not an argument of the next call
            if (s->second.back != 4 && !leaves_r4(target, *this)) r[4] = 0xDEAD0000 | (mix(h + 4) & 0xFFFF), og[4] = {}; if (s->second.back != 2) f[1] = {-7778.25, -7778.25}, of[1] = {}; } }

    // --- compares and steering
    void icmp(int c, s64 a, s64 b, Origin l, Origin o) { if (!sideB && (never_set((u32)a) || never_set((u32)b))) unset = true; cr[c] = a < b ? 8 : a > b ? 4 : 2; for (int k = 0; k < 4; k++) logic[4 * c + k].reset(); Cmp& q = cmp[c]; q = {}; if (trail && l.plain() && l.kind == 1 && l.size == 4 && !o.kind && image_at((u32)b)) places.push_back({key(l), (u32)b}); q.type = 1; q.il = a; q.ir = b; q.l = l; q.r = o; if (trail) { const u32 w = fetch(pc); q.uns = w >> 26 == 10 || w >> 26 == 31 && (w >> 1 & 1023) == 32; } }
    void rec(u32 v, Origin l) { icmp(0, (s32)v, 0, l, {}); }
    bool give(const Origin& o, s64 v, Want& w, bool flt, double fv, int side = 0) {  // side: the value may also lie further away in this direction
        if (!o.kind || o.kind == 8) return false;
        u32 u;
        if (flt) {
            if (!o.number()) return false;
            double t = (fv - o.ga) / o.gm; if (o.sq) { if (t < 0) return false; t = std::sqrt(t); } t = (t - o.fa) / o.fm; if (!std::isfinite(t)) return false;
            if (o.conv != 1) return put(o, f2u((float)t), w);
            if (o.fm < 0) side = -side; t = side > 0 ? std::ceil(t) : side < 0 ? std::floor(t) : std::round(t); if (std::fabs(t) > 4e9) return false; u = (u32)(s64)t; }
        else { if (o.conv == 1 || (o.flt && o.conv != 2)) return false; u = (u32)v; }
        if (o.zero) { if (u) u = 0; else u = o.masked ? (o.m & -o.m) + o.k2 : 1; }
        u -= o.k2;
        if (o.sra) { if ((u32)((s32)(u << o.sra) >> o.sra) != u) return false; u = u << o.sra | ((o.raw * (u32)o.mul + o.k) & ((1u << o.sra) - 1)); }
        else if (o.masked) { if (u & ~o.m) return false; auto rotr = [](u32 x, int n) { return n ? x >> n | x << (32 - n) : x; }; u32 bm = rotr(o.m, o.rot), old = o.raw * (u32)o.mul + o.k; u = (old & ~bm) | rotr(u, o.rot); }
        u -= o.k; if (o.mul == -1) u = -u; else if (o.mul != 1) { if (!o.mul || (s32)u % o.mul) return false; u = (u32)((s32)u / o.mul); }
        if (o.conv == 2) { double t = (((s32)u + ((s32)u > 0 ? 0.5 : (s32)u < 0 ? -0.5 : 0)) - o.ga) / o.gm; if (o.sq) { if (t < 0) return false; t = std::sqrt(t); } t = (t - o.fa) / o.fm; return std::isfinite(t) && put(o, f2u((float)t), w); }
        if (o.kind == 1 && o.size < 4) { int sh = 32 - 8 * o.size; if (o.wrap) u = u << sh >> sh; else if (!(o.sx ? (u32)((s32)(u << sh) >> sh) == u : u >> 8 * o.size == 0)) return false; }
        return put(o, u, w); }
    bool put(const Origin& o, u32 u, Want& w) {
        w.more.clear();
        if (o.kind != 1) { w.key = {o.kind, o.a}; w.value = u; return true; }
        u32 at = o.a & ~3; if ((o.a & 3) + o.size > 4) return false; auto q = in.set.find({1, at}); u32 word = o.own ? o.word : q != in.set.end() ? q->second : initial(at); w.own = o.own;
        int sh = 8 * (4 - (o.a & 3) - o.size); u32 mk = (o.size == 4 ? ~0u : (1u << 8 * o.size) - 1) << sh; w.key = {1, at}; w.when = o.when; w.value = (word & ~mk) | (u << sh & mk); if (o.size < 4) w.more = {{w.key, w.value}};  // not to be taken for an address of the program
        paired(o, u, w); return true; }
    vector<std::pair<Origin, Origin>> equal;  // pairs of the input this run needed to be equal: one is only changed together with the other
    void paired(const Origin& o, u32 u, Want& w) { for (auto& [x, y] : equal) for (auto [p, q] : {std::pair(&x, &y), std::pair(&y, &x)}) if (p->a == o.a && p->size == o.size && q->a != o.a) {
        const u32 at = q->a & ~3; if ((q->a & 3) + q->size > 4) continue; if (w.more.empty()) w.more = {{w.key, w.value}}; u32 word = 0; bool had = false; for (auto& [k, v] : w.more) if (k.a == at && k.kind == 1) { word = v; had = true; }
        if (!had) { auto s = in.set.find({1, at}); word = s != in.set.end() ? s->second : initial(at); } int sh = 8 * (4 - (q->a & 3) - q->size); u32 mk = (q->size == 4 ? ~0u : (1u << 8 * q->size) - 1) << sh; word = (word & ~mk) | (u << sh & mk);
        if (had) { for (auto& [k, v] : w.more) if (k.a == at && k.kind == 1) v = word; } else w.more.push_back({{1, at}, word}); return; } }
    // a text compared word by word in place: make the rest of it equal at once
    void compare_words(u32 a, u32 b, const Origin& p, const Origin& q) { if (!edges) return; for (auto [o, v] : {std::pair(&p, a), std::pair(&q, b)}) if (!o->kind && o->raw && !(o->raw & 3)) { if (!(v >> 24) || !(v >> 16 & 255) || !(v >> 8 & 255)) ragged.insert(pc); else if (!(v & 255)) at_end.insert(pc); } if (a == b && p.kind == 1 && q.kind == 1 && p.plain() && q.plain() && equal.size() < 64) equal.push_back({p, q}); if (p.kind) { if (!q.kind) compare_words(b, a, q, p); return; }
        if (!p.raw || !q.plain() || q.kind != 1 || q.size != 4 || (p.raw | q.a) & 3) return; std::pair<u32, int> id{pc, 1000 + (int)(p.raw & 0xFFFFFF)};
        std::pair<u32, int> rest{pc, id.second + 0x1000000}; bool same = false; for (int k = 24; k >= 0 && !same; k -= 8) { u8 x = a >> k, y = b >> k; if (x != y) break; same = !x; }
        if (a == b) fresh->insert(id); else if (same) fresh->insert(rest); bool again = a == b || edges->count(id);
        std::pair<u32, int> near{pc, id.second + 0x2000000}; if (a != b && !((a ^ b) >> 8) && (a >> 8 & 255) && (a >> 16 & 255) && a >> 24) fresh->insert(near); int way = !again ? 0 : !edges->count(rest) ? 1 : 2; if (way == 2 && edges->count(near)) return; int text = 0; for (int k = 0; k < 4; k++) { u8 x = a >> (24 - 8 * k); text += x >= 32 && x < 127; } if (text < 4 && (a & 0xFF)) return;
        Origin o; o.kind = 8; o.a = texts.size(); texts.push_back({p.raw, q.a}); Want w; w.edge = way == 2 ? near : way ? rest : id; same_text(o, w, way); if (way == 1 && !edges->count(near)) { w.edge = near; same_text(o, w, 2); } }
    static inline std::set<u32> at_end, ragged;  // where words of constant texts are compared: some had the end of the text as their last byte, or before it
    static inline std::set<u32> whole_words;  // where a text that fills its last word is compared: nothing can follow its end
    void same_text(const Origin& o, Want& w, int way = 0) {  // makes the text in memory equal to the constant one; 1: with something else behind its end, 2: but for the last letter of the first word
        auto [x, y] = texts[o.a]; for (auto [from, to] : {std::pair(x, y), std::pair(y, x)}) { auto* i = image_at(from); if (!i || !i->constant || image_at(to) || (in_stack(to) && to < STACK_TOP)) continue;
            u32 n = 0; while (n < 64 && rd8(from + n)) n++; bool free = true; std::map<u32, u32> words;
            u32 last = n; if (!way && !((from ^ to) & 3)) last = ((to + n) | 3) - to;  /* and what fills the last word: it is compared too */ if (((to + n) & 3) == 3) whole_words.insert(pc); if (way == 2) { if (n < 3) continue; last = 3; } if (way == 1) { last = (to + n) | 3; last -= to; if (last == n) continue; }
            for (u32 k = 0; k <= last; k++) { u32 at = (to + k) & ~3; free &= !dirty(to + k); if (!words.count(at)) words[at] = initial(at); int sh = 24 - 8 * ((to + k) & 3); words[at] = (words[at] & ~(0xFFu << sh)) | (k > n && way ? 0x5Au : (u32)rd8(from + k) ^ (way == 2 && k == 3)) << sh; }
            if (!free) continue; w.more.clear(); for (auto [at, v] : words) { w.key = {1, at}; w.value = v; w.more.push_back({w.key, v}); } wants.push_back(w); return; } }
    vector<Want> objects_for;  // the same for pointers to where no memory is
    void outside(u32 a, int A, int B) { if (a - 0x00100000 >= 0xFFE00000) [[unlikely]] wants_object(A, B); }
    [[gnu::noinline]] void wants_object(int A, int B) { if (objects_for.size() >= 16) return; if (!og[A].whole() && B) A = B; if (in_stack(r[A]) || !og[A].whole()) return; Want w; if (give(og[A], object(in.seed * 31 + og[A].a + og[A].kind), w, false, 0)) objects_for.push_back(w); }
    size_t nulls = 0;  // that many of the mends are pointers: a loop over a table can meet many of them, they are mended together
    void mend(u32 a, int A) { if (a < 0x1000 && mends.size() == nulls && nulls < 256 && !in_stack(r[A]) && og[A].whole()) { Want w; if (give(og[A], object(in.seed * 31 + og[A].a + og[A].kind), w, false, 0)) { mends.push_back(w); nulls++; } } }
    // a bit of the condition register made from others: true if any (or all) of these comparisons come out as wanted
    struct Part { Cmp c; u8 mean; bool want; }; struct Logic { bool any = false; vector<Part> parts; }; std::shared_ptr<Logic> logic[32];
    std::shared_ptr<Logic> told(int b, bool no) { std::shared_ptr<Logic> l; if (logic[b]) l = std::make_shared<Logic>(*logic[b]); else if (cmp[b >> 2].type && cmp[b >> 2].mean[b & 3]) { l = std::make_shared<Logic>(); l->parts.push_back({cmp[b >> 2], cmp[b >> 2].mean[b & 3], true}); } if (l && no) { l->any = !l->any; for (auto& p : l->parts) p.want = !p.want; } return l; }
    static std::shared_ptr<Logic> joined(std::shared_ptr<Logic> a, std::shared_ptr<Logic> b, bool any) { if (!a || !b) return {}; if ((a->parts.size() > 1 && a->any != any) || (b->parts.size() > 1 && b->any != any) || a->parts.size() + b->parts.size() > 8) return {}; a->any = any; a->parts.insert(a->parts.end(), b->parts.begin(), b->parts.end()); return a; }
    struct Event { u32 at; bool taken, wantbit; Cmp c; u8 mean; std::shared_ptr<Logic> logic; Origin l, r; };  // l, r: an input each side depends on somehow, where no way back is known
    static Origin root(const Origin& o) { Origin q; if (!o.kind || o.kind == 8) return q; q.kind = o.kind; q.size = o.size; q.a = o.a; q.when = o.when; q.own = o.own; q.word = o.word; q.raw = o.raw; q.flt = o.flt || o.conv == 2; return q; }
    Origin roots[64], sides[8][2]; std::unordered_map<u32, Origin> kept_roots;  // only in runs with a trail: for each register (r0-r31, f0-f31), comparison and word written the input its value depends on
    bool follow() {  // one step, and what its result depends on
        const u32 w = fetch(pc), was = pc; const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, C = w >> 6 & 31, x = w >> 1 & 1023; const size_t before = calls.size();
        auto g = [&](int k) { return og[k].kind && og[k].kind != 8 ? root(og[k]) : roots[k]; }; auto f = [&](int k) { return of[k].kind && of[k].kind != 8 ? root(of[k]) : roots[32 + k]; };
        auto either = [&](const Origin& a, const Origin& b) { return !a.kind ? b : !b.kind ? a : mix(in.seed * 5 + was + in.salt) & 1 ? a : b; };
        const bool idx = op == 31, load = op >= 32 && op <= 35 || op >= 40 && op <= 43 || op >= 48 && op <= 51 || idx && (x == 23 || x == 87 || x == 279 || x == 343 || x == 535 || x == 599 || x == 55 || x == 119 || x == 311 || x == 375), store = op >= 36 && op <= 39 || op == 44 || op == 45 || op >= 52 && op <= 55 || idx && (x == 151 || x == 215 || x == 407 || x == 663 || x == 727 || x == 983 || x == 183 || x == 247 || x == 439);
        if (load) { const u32 a = (A ? r[A] : 0) + (idx ? r[B] : (u32)(s32)(int16_t)w); const bool real = op >= 48 || idx && x >= 535; if (!step()) return false; auto q = kept_roots.find(a & ~3); roots[real * 32 + D] = q != kept_roots.end() ? q->second : idx ? either(g(B), g(A)) : Origin{}; return true; }
        if (store) { const bool real = op >= 52 || idx && (x == 663 || x == 727 || x == 983); const u32 a = (A ? r[A] : 0) + (idx ? r[B] : (u32)(s32)(int16_t)w); Origin o = real ? f(D) : g(D); if (o.kind) { kept_roots[a & ~3] = o; if (op == 54 || op == 55) kept_roots[(a & ~3) + 4] = o; } else kept_roots.erase(a & ~3); return step(); }
        Origin made; int to = -1, field = -1; Origin l, m;
        switch (op) { case 7: case 8: case 12: case 13: case 14: case 15: to = D; made = A || op < 14 ? g(A) : Origin{}; break; case 20: to = A; made = either(g(D), g(A)); break; case 21: case 24: case 25: case 26: case 27: case 28: case 29: to = A; made = g(D); break; case 23: to = A; made = either(g(D), g(B)); break;
            case 10: case 11: field = D >> 2; l = g(A); break;
            case 31: if (x == 0 || x == 32) { field = D >> 2; l = g(A); m = g(B); } else if (x == 339) { to = D; } else if (x == 824 || x == 26 || x == 922 || x == 954) { to = A; made = g(D); } else if (x == 24 || x == 536 || x == 792 || x == 28 || x == 60 || x == 124 || x == 284 || x == 316 || x == 412 || x == 444 || x == 476) { to = A; made = either(g(D), g(B)); } else if ((x & 511) == 104 || (x & 511) == 202 || (x & 511) == 200 || (x & 511) == 234 || (x & 511) == 232) { to = D; made = g(A); } else if ((x & 511) == 266 || (x & 511) == 40 || (x & 511) == 235 || (x & 511) == 10 || (x & 511) == 8 || (x & 511) == 138 || (x & 511) == 136 || (x & 511) == 491 || (x & 511) == 459 || (x & 511) == 75 || (x & 511) == 11) { to = D; made = either(g(A), g(B)); } break;
            case 59: case 63: { const int y = x & 31; if (op == 63 && (x == 0 || x == 32)) { field = D >> 2; l = f(A); m = f(B); } else if (y == 23 || y >= 28) { to = 32 + D; made = either(f(A), either(f(B), f(C))); } else if (y == 25) { to = 32 + D; made = either(f(A), f(C)); } else if (y == 18 || y == 20 || y == 21) { to = 32 + D; made = either(f(A), f(B)); } else if (x != 583 && x != 711 && x != 38 && x != 70 && x != 134) { to = 32 + D; made = f(B); } break; } }
        if ((op == 31 || op >= 20 && op < 30) && w & 1 || op == 13 || op == 28 || op == 29) { field = 0; l = made; }
        if (field >= 0) sides[field][0] = l, sides[field][1] = m; if (op == 19 && x != 16 && x != 528 && D >> 2 != A >> 2) for (int k : {0, 1}) sides[D >> 2][k] = sides[A >> 2][k];
        if (!step()) return false; if (to >= 0) roots[to] = made; if (calls.size() != before) { for (int k = 0; k < 13; k++) roots[k] = {}; for (int k = 32; k < 46; k++) roots[k] = {}; } return true; }
    static Key key(const Origin& o) { return {o.kind, o.kind == 1 ? o.a & ~3 : o.a}; }
    // what a value would be if the word of the input it came from were u; false if that cannot be told
    static bool value(const Origin& o, u32 u, s64& iv, double& fv) {
        if (!o.kind || o.kind == 8) return false;
        if (o.kind == 1 && o.size < 4) { if ((o.a & 3) + o.size > 4) return false; const int sh = 8 * o.size; u = u >> 8 * (4 - (o.a & 3) - o.size) & ((1u << sh) - 1); if (o.sx) u = (s32)(u << (32 - sh)) >> (32 - sh); }
        auto real = [&](double t) { t = t * o.fm + o.fa; if (o.sq) t *= t; return t * o.gm + o.ga; };
        if (o.flt && !o.conv) { fv = (float)real(u2f(u)); return !std::isnan(fv); }
        if (o.conv == 2) { const double t = real(u2f(u)); if (std::isnan(t)) return false; u = toint(t); }
        u = u * (u32)o.mul + o.k; if (o.wrap && o.size < 4) { const int sh = 32 - 8 * o.size; u = (s32)(u << sh) >> sh; }
        if (o.sra) u = (u32)((s32)u >> o.sra); else if (o.masked) u = rotl(u, o.rot) & o.m;
        if (o.clz) u = u ? __builtin_clz(u) : 32; if (o.zero) u = !u; u += o.k2;
        if (o.conv == 1) { fv = (float)((double)(s32)u * o.gm + o.ga); return true; }
        iv = u; return true; }
    // does the branch go the same way with another word there? 1 yes, 0 no, -1: it has nothing to do with it, or cannot be told
    int stays(const Event& e, const Key& k, u32 now, u32 then) const {
        auto is = [&](const Cmp& c, int mean, u32 w, bool& uses) -> int { s64 il = c.il, ir = c.ir; double fl = c.fl, fr = c.fr;
            auto side = [&](const Origin& o, s64& i, double& f) { const Key q = key(o); if (!o.kind || q.kind != k.kind || q.a != k.a) return true; uses = true; if (!value(o, w, i, f)) return false; if (c.type == 1 && !c.uns) i = (s32)i; return true; };
            if (!side(c.l, il, fl) || !side(c.r, ir, fr)) return -1; const int st = c.type == 1 ? il < ir ? 8 : il > ir ? 4 : 2 : fl < fr ? 8 : fl > fr ? 4 : 2; return (st & mean) != 0; };
        auto whole = [&](u32 w, bool& uses) -> int { if (!e.logic) return !e.c.type || !e.mean ? -1 : is(e.c, e.mean, w, uses);
            for (auto& p : e.logic->parts) { const int v = is(p.c, p.mean, w, uses); if (v < 0) return -1; if ((v == p.want) == e.logic->any) return e.logic->any; } return !e.logic->any; };
        bool uses = false; const int a = whole(now, uses); if (!uses && !e.logic || a < 0 || a == e.wantbit) return -1; const int b = whole(then, uses); return !uses || b < 0 ? -1 : a == b; }
    vector<std::pair<Key, u32>> places;  // inputs that were compared with an address of the program
    vector<Want> nans;  // everyday numbers where one that is none was compared
    void steer(u32 at, int bi, bool taken, bool wantbit) {
        if (!edges) return; if (trail && trail->size() < 6000) trail->push_back({at, taken, wantbit, cmp[bi >> 2], cmp[bi >> 2].mean[bi & 3], logic[bi], sides[bi >> 2][0], sides[bi >> 2][1]}); fresh->insert({at, taken}); const bool stuck = steps > 50000 && mends.empty(); auto& wants = stuck ? mends : this->wants;
        if (!stuck && !logic[bi]) beside(at, cmp[bi >> 2], cmp[bi >> 2].mean[bi & 3]);
        if (!stuck && edges->count({at, !taken})) return;
        Want w; w.edge = {at, !taken}; turn(cmp[bi >> 2], cmp[bi >> 2].mean[bi & 3], logic[bi], wantbit, w, wants); }
    // inputs that make a branch go the other way
    void turn(Cmp& c, int mean, const std::shared_ptr<Logic>& l, bool wantbit, const Want& w, vector<Want>& wants) {
        if (l) {
            auto is = [](const Part& p) { const int st = p.c.type == 1 ? p.c.il < p.c.ir ? 8 : p.c.il > p.c.ir ? 4 : 2 : p.c.fl < p.c.fr ? 8 : p.c.fl > p.c.fr ? 4 : 2; return ((st & p.mean) != 0) == p.want; };
            if (l->any == wantbit) { for (auto& p : l->parts) wish(p.c, p.mean, p.want == wantbit, w, wants); return; }  // one of them is enough
            Want sum = w; for (auto& p : l->parts) if (is(p) != wantbit) { vector<Want> q; wish(p.c, p.mean, p.want == wantbit, w, q); if (q.empty()) return; if (q[0].more.empty()) sum.more.push_back({q[0].key, q[0].value}); else sum.more.insert(sum.more.end(), q[0].more.begin(), q[0].more.end()); }
            if (!sum.more.empty()) { sum.key = sum.more[0].first; sum.value = sum.more[0].second; wants.push_back(sum); } return; }
        wish(c, mean, wantbit, w, wants); }
    // a number is compared with a constant: also the constant itself and the numbers next to it, or a test that is off by one goes unnoticed
    static constexpr int BESIDE = 0x3000000;
    void beside(u32 at, Cmp& c, int bit) {
        if (c.type != 1 || !bit || c.r.kind || !c.l.kind || c.l.kind == 8) return; const s64 d = c.il - c.ir; if (d >= -1 && d <= 1) fresh->insert({at, BESIDE + 1 + (int)d});
        if (!c.ir && c.l.size == 4 && !c.l.masked && (bit & 2) && !(bit & 12 && bit != 12)) return;  // most likely an address
        for (int k = -1; k <= 1; k++) if (!edges->count({at, BESIDE + 1 + k})) { Want w; w.edge = {at, BESIDE + 1 + k}; if (give(c.l, c.ir + k, w, false, 0)) wants.push_back(w); } }
    // inputs that make this comparison come out so that the bit is as wanted
    void wish(Cmp& c, int bit, bool wantbit, Want w, vector<Want>& wants) {
        if (!c.type || !bit) return;
        for (int d : {0, -1, 1}) {
            int st = d < 0 ? 8 : d > 0 ? 4 : 2; if (((st & bit) != 0) != wantbit) continue;
            // "object + 0x40" compared with null is a cast to a base class: no such object is at -0x40
            if (c.type == 1 && c.ir == 0 && !c.l.masked && c.l.mul == 1 && (s32)c.l.k >= 0x10 && (s32)c.l.k < 0x8000 && c.l.size == 4 && c.l.kind && !c.l.conv) continue;
            if (c.type == 1 && c.l.kind == 8) { if (!d && c.ir == 0) same_text(c.l, w); continue; }
            if (c.type == 1) { if (give(c.l, c.ir + d, w, false, 0)) { wants.push_back(w); } if (give(c.r, c.il - d, w, false, 0)) wants.push_back(w); }
            else { double e = d * std::max(1.0, std::fabs(c.fr) * 0.01), g = d * std::max(1.0, std::fabs(c.fl) * 0.01); if (give(c.l, 0, w, true, c.fr + e, d)) wants.push_back(w); if (give(c.r, 0, w, true, c.fl - g, -d)) wants.push_back(w); } }
        if (c.type == 1 && c.l.masked && !c.l.zero && c.ir == 0) { u32 b = c.l.m & -c.l.m; if (((2 & bit) != 0) != wantbit && give(c.l, b + c.l.k2, w, false, 0)) wants.push_back(w); } }
    void cases(u32 to) {  // a jump into a row of jumps
        if (!edges) return; fresh->insert({pc, (int)to}); if (!octr.whole()) return;
        for (u32 t = pc + 4, n = 0; n < 256 && fetch(t) >> 26 == 18 && !(fetch(t) & 1); t += 4, n++) if (!edges->count({pc, (int)t})) { Want w; w.edge = {pc, (int)t}; if (give(octr, t, w, false, 0)) wants.push_back(w); } }

    // --- what an instruction does to the way back
    static Origin plus(Origin o, u32 k) { if (!o.whole()) return {}; if (o.masked) o.k2 += k; else o.k += k; return o; }
    static Origin times(Origin o, s32 n) { if (!o.whole() || !n || o.masked || std::fabs((double)o.mul * n) > 1e9) return {}; o.mul *= n; o.k *= n; return o; }
    static Origin bits(Origin o, u32 v, int rot, u32 m) {  // v rotated left and masked
        if (o.clz) { if (rot != 27 || m != 0x07FFFFFF) return {}; o.clz = false; o.zero = true; return o; }
        if (!rot && !(v & ~m) && o.kind != 8) { if (o.sx && !o.masked && o.mul == 1 && !o.k && o.size < 4 && m == (o.size == 1 ? 0xFFu : 0xFFFFu)) o.sx = false; return o.conv == 1 ? Origin{} : o; }
        if (!o.whole() || o.masked) return {};
        if (rot && m == ~0u << rot) return times(o, 1 << std::min(rot, 30));
        if (o.sx && !rot && o.mul == 1 && !o.k && m == (o.size == 1 ? 0xFFu : 0xFFFFu)) { o.sx = false; return o; }
        o.masked = true; o.rot = rot; o.m = m; return o; }
    static Origin extend(Origin o, u32 v, u32 w, int n) { if (!o.whole()) return {}; if (o.kind == 1 && o.size == n && !o.masked && o.mul == 1 && !o.k) { o.sx = true; return o; } if (o.masked) return v == w ? o : Origin{}; o.wrap = true; return o; }
    static Origin invert(Origin o) { if (!o.whole() || o.masked) return {}; o.mul = -o.mul; o.k = ~o.k; return o; }
    static Origin negate(Origin o) { return plus(invert(o), 1); }
    static Origin whole(Origin o) { if (o.flt && !o.conv) { if (o.fm != 1 || o.fa != 0 || o.sq || o.gm != 1 || o.ga != 0) return {}; o.flt = false; } return o; }
    static Origin number(Origin o) { if (o.number()) return o; if (o.plain() && o.size == 4) { o.flt = true; return o; } return {}; }
    static Origin fl(Origin o, double m, double a) { if (!o.number() || !(m != 0) || !std::isfinite(m) || !std::isfinite(a)) return {}; if (o.sq || o.conv == 1) { o.gm *= m; o.ga = o.ga * m + a; } else { o.fm *= m; o.fa = o.fa * m + a; } return o; }
    Origin fprod(int A, int C) { if (of[A].kind && A == C) { Origin o = of[A]; if (o.sq || o.conv == 1) return {}; o.sq = true; return o; } return of[A].kind ? fl(of[A], f[C].a, 0) : fl(of[C], f[A].a, 0); }
    Origin farith(int x, int A, int B, int C) { double a = f[A].a, b = f[B].a, c = f[C].a; switch (x) {
        case 18: return fl(of[A], 1 / b, 0); case 20: return of[A].kind ? fl(of[A], 1, -b) : fl(of[B], -1, a); case 21: return of[A].kind ? fl(of[A], 1, b) : fl(of[B], 1, a); case 25: return fprod(A, C);
        case 28: case 29: case 30: case 31: { double s = x & 1 ? 1 : -1; Origin p = fprod(A, C); p = p.kind ? fl(p, 1, s * b) : fl(of[B], s, a * c); return x >= 30 ? fl(p, -1, 0) : p; } } return {}; }

    static u32 mask(int b, int e) { u32 m = ~0u >> b, n = e == 31 ? 0 : ~0u >> (e + 1); return b <= e ? m & ~n : m | ~n; }
    static u32 rotl(u32 v, int n) { return n ? v << n | v >> (32 - n) : v; }
    static double single(double d) { return (float)d; }
    void setg(int d, u32 v, Origin o = {}) { r[d] = v; og[d] = o; if (d >= 3 && d <= 10) wrote |= 1 << (d - 3); }
    void setf(int d, double v, Origin o = {}) { f[d] = {v, v}; of[d] = o; }
    void past(u32 a) { if (!startup && in_stack(a) && a >= r[1] && (a >= STACK_TOP || hollow(a))) loose = true; }  // an indexed read of a place on the stack that nobody has written: past the end of a local table
    bool loose = false;  // read past the end of one of our tables: only happens with values the game never has
    bool nan = false;  // compared "not a number": either branch is right, compilers may turn <= into not >
    void fcmp(int c, double a, double b, Origin l, Origin o) { if (trail && nans.size() < 64) for (auto [v, x] : {std::pair(a, &l), std::pair(b, &o)}) if (std::isnan(v) && x->kind && x->kind != 8) { Want w; if (put(*x, f2u(1.5f), w)) nans.push_back(w); } nan |= std::isnan(a) || std::isnan(b); cr[c] = std::isnan(a) || std::isnan(b) ? 1 : a < b ? 8 : a > b ? 4 : 2; for (int k = 0; k < 4; k++) logic[4 * c + k].reset(); Cmp& q = cmp[c]; q = {}; q.type = 2; q.fl = a; q.fr = b; q.l = l; q.r = o; }
    static u32 toint(double v) { if (std::isnan(v)) return 0x80000000; if (v >= 2147483647.0) return 0x7FFFFFFF; if (v <= -2147483648.0) return 0x80000000; return (u32)(s32)v; }
    static s32 toround(double v) { return (s32)toint(std::nearbyint(v)); }
    bool leaves(u32 t) { return frames.empty() ? t - lo >= size : t - frames.back().lo >= frames.back().size; }
    struct Frame { u32 ret, lo, size; }; vector<Frame> frames;
    bool jump(u32 t, bool link, bool indirect) { way = ((way ^ pc) * 0x100000001B3ull ^ t) * 0x100000001B3ull;  // returns false when the run ends
        if (t == 0x02C3C568 && link) { pc += 4; return true; }  // the panic of delete[] when the count in front of the array looks wrong, as in random memory
        if (helper(t) || helper(pc)) { if (link) lr = pc + 4; pc = t; return true; }
        if (!link && !leaves(t)) { pc = t; return true; }
        if (link || leaves(t)) {
            if (sideB && pc >= 0x03000000 && (r[4] != 3 || og[4].kind) && dtors.count(t)) r[4] = 2;  // of a base or a member: the hidden argument our compiler leaves out
            if (link) lr = pc + 4;
            const auto second = alias.find(t); bool run = expand.count(second != alias.end() ? second->second : t) || startup && (func_size.count(t) || local.count(t));
            if (run && sideB && t < 0x03000000) if (auto q = reads.find(t); q != reads.end()) for (int k = 0; k < 8; k++) {  // code of the original on our side: what cannot be an argument of it is a leftover of our code
                if (!(q->second >> k & 1) && !(k == 1 && leaves_r4(t, *this))) { r[3 + k] = 0xDEAD0000 | (mix(t + k) & 0xFFFF); og[3 + k] = {}; } if (!(q->second >> (8 + k) & 1)) { f[1 + k] = {-7778.25 - k, -7778.25 - k}; of[1 + k] = {}; } }
            if (run) { if (frames.size() > 24) { fault = "deep recursion"; return false; } u32 s = local.count(t) ? local.at(t) : func_size.count(t) ? func_size[t] : 0x1000;
                if (link) frames.push_back({pc + 4, t, s}); else if (frames.empty()) { lo = t; size = s; } else { frames.back().lo = t; frames.back().size = s; } pc = t; return true; }
            u32 back = lr; if (startup) { auto b = builtins.find(t); u32 keep = r[3]; if (b != builtins.end()) builtin(b->second); r[3] = b != builtins.end() ? keep : 0; f[1] = {0, 0}; } else call(t, indirect); if (!fault.empty()) return false; if (link) { pc += 4; return true; } return ret(back); }
        return true; }
    bool ret(u32 t) { if (helper(pc) && !leaves(t)) { pc = t; return true; }
        if (t == RETURN && frames.empty()) return false; if (!frames.empty() && t == frames.back().ret) { frames.pop_back(); pc = t; return true; } char b[80]; snprintf(b, 80, "return to an odd address (%08X at %08X)", t, pc); fault = b; return false; }
    const std::unordered_map<u32, u32>* localp = nullptr; std::unordered_map<u32, u32> local;

    u32 fetch(u32 a) { if (auto* i = image_at(a)) { u32 o = a - i->addr; if (o + 4 <= i->data.size()) return i->data[o] << 24 | i->data[o + 1] << 16 | i->data[o + 2] << 8 | i->data[o + 3]; } return 0; }
    bool longer = false, lengthy = false; void run(u32 start) { const u64 most = lengthy ? 2000000 : longer ? 300000 : 60000; pc = start; while (trail ? follow() : step()) if (++steps > most || lengthy && !(steps & 4095) && (pages.size() > 6000 || log.size() > 6000000)) { fault = "too long"; break; } }
    bool bad(u32 w) { char b[64]; snprintf(b, 64, "unknown instruction %08X at %08X", w, pc); fault = b; return false; }
    bool step();
};

// what the next instruction does to the registers made from an address of the program, and what it reads or writes through one with something added
void Machine::trace(u32 w) {
    const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, x = w >> 1 & 1023; const u32 imm = (u32)(s32)(int16_t)w; auto& q = bases->r;
    q[1] = {r[1], 1}; auto data = [&](const Root& o) { return o.state && (in_stack(o.at) || o.at >= 0x0FFF0000 && o.at < 0x10300000 || o.at >= 0x02FF0000 && o.at < 0x10000000); };
    auto add = [&](Root o, u32 k, bool same) -> Root { switch (o.state) { case 1: if (!in_stack(o.at)) bases->named.insert(o.at + k); return {o.at + k, 2}; case 2: if (same) return {o.at, 3}; return {o.at + k, 2}; case 4: return {o.at + k, 3, o.by}; } return o; };
    auto sum = [&](Root a, Root b) -> Root { const Root o = data(a) ? a : data(b) ? b : Root{}; return {o.at, (u8)(o.state == 1 ? 4 : o.state == 2 ? 3 : o.state), o.state > 2 ? o.by : og[data(a) ? B : A]}; };
    if (op >= 32 && op <= 57 || op == 60 || op == 61) {
        const u32 k = op >= 56 ? (u32)((s32)(w << 20) >> 20) : imm; if (A) if (const Root o = q[A]; o.state >= 3) touch(o.state == 4 ? o.at + k : o.at, r[A] + k, o.by);
        if (op == 46) for (int i = D; i < 32; i++) q[i] = {}; else if (op < 36 || op >= 40 && op < 44) q[D] = {};
        if (A && (op < 46 ? op & 1 : op >= 48 && op < 56 ? op & 1 : op == 57 || op == 61)) q[A] = add(q[A], k, true); return; }
    if (op == 15) { if (!A) q[D] = {imm << 16, 1}; else { const Root o = q[A]; q[D] = o.state == 1 ? Root{o.at + (imm << 16), 1} : o.state == 4 ? Root{o.at + (imm << 16), 4} : add(o, imm << 16, A == D); } return; }
    if (op == 14) { q[D] = A ? add(q[A], imm, A == D) : Root{}; return; }
    if (op == 24) { const Root o = q[D]; if (o.state == 1 && w & 0xFFFF) bases->named.insert(o.at | (w & 0xFFFF)); q[A] = !(w & 0xFFFF) ? o : o.state == 1 ? Root{o.at | (w & 0xFFFF), 2} : Root{}; return; }
    if (op == 7 || op == 8 || op == 12 || op == 13) { q[D] = {}; return; }
    if (op >= 20 && op <= 29) { q[A] = {}; return; }
    if (op != 31) return;
    if (x == 0 || x == 32 || x == 467 || x == 144 || x == 598 || x == 86 || x == 246 || x == 278 || x == 1014) return;
    const bool load = x == 23 || x == 55 || x == 87 || x == 119 || x == 279 || x == 311 || x == 343 || x == 375 || x == 20 || x == 790 || x == 534;
    if (load || x == 151 || x == 183 || x == 215 || x == 247 || x == 407 || x == 439 || x == 150 || x == 535 || x == 567 || x == 599 || x == 631 || x == 663 || x == 695 || x == 727 || x == 759 || x == 983) {
        const Root o = sum(A ? q[A] : Root{}, q[B]); if (o.state == 3) touch(o.at, (A ? r[A] : 0) + r[B], o.by);
        if (load) q[D] = {}; if (A && x & 32) q[A] = o; return; }
    if (x == 444 && D == B) { q[A] = q[D]; return; }
    switch (x & 511) { case 266: q[D] = sum(q[A], q[B]); return; case 40: case 235: case 104: case 10: case 8: case 138: case 136: case 202: case 200: case 234: case 232: case 491: case 459: case 75: case 11: q[D] = {}; return; }
    if (x == 19 || x == 339 || x == 371) q[D] = {}; else q[A] = {}; }

#define RC if (w & 1) rec(r[A], og[A])
bool Machine::step() {
    u32 w = fetch(pc); if (seen) seen->insert(pc); if (bases) [[unlikely]] trace(w);
    int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, C = w >> 6 & 31;
    if (sane && !wild) { sane->insert(pc); auto no = [](u32 a) { return a < 0x00100000 || a > 0xFFF00000; }; const int x = w >> 1 & 1023;
        if ((op >= 32 && op <= 57) || op == 60 || op == 61) wild = !A || no(r[A]); else if (op == 31 && !A && B && (x == 23 || x == 87 || x == 279 || x == 343)) wild = no(r[B]); }
    s32 imm = (int16_t)w; u32 ui = w & 0xFFFF;
    auto ea = [&] { return (A ? r[A] : 0) + imm; }; auto eax = [&] { return (A ? r[A] : 0) + r[B]; };
    auto load = [&](u32 a, int n, bool sx, bool up) { outside(a, A, op == 31 ? B : 0); u32 v = rdata(a, n); Origin o = whole(from(a, n)); o.bare = hollow(a, n); if (sx) { v = (s32)(v << (32 - 8 * n)) >> (32 - 8 * n); o.sx = true; } if (up) setg(A, a); setg(D, v, o); if (n == 4) loaded[loads++ & 7] = {a, v}; };
    auto store = [&](u32 a, int n, bool up) { mend(a, A); outside(a, A, op == 31 ? B : 0); walks(a, n); if (D >= 14 && r[D] == 0xBAD00000u + D && in_stack(a)) kept |= 1u << D; wr(a, r[D], n); if (og[D].bare) punch(a, n, og[D].bare); if (n == 4 && og[D].kind) spill[a] = og[D]; else if (n < 4 && og[D].whole() && !(og[D].masked && r[D] >> 8 * n)) little[a] = {og[D], n}; if (up) setg(A, a); };
    auto lfs = [&](u32 a, bool up) { outside(a, A, op == 31 ? B : 0); if (in.calm && !(a & 3) && !in_stack(a) && !dirty(a) && !image_at(a) && !floats.count(a)) { floats.insert(a); retry = true; } Origin o = number(from(a, 4)); setf(D, u2f(rdata(a, 4)), o); if (up) setg(A, a); };
    auto stfs = [&](u32 a, bool up) { mend(a, A); outside(a, A, op == 31 ? B : 0); walks(a, 4); wr(a, f2u((float)f[D].a), 4); if (of[D].number()) spill[a] = of[D]; if (up) setg(A, a); };
    auto lfd = [&](u32 a, bool up) { Origin o; double keep = f[D].b; if (in_stack(a)) { auto s = spill.find(a | 1); if (s != spill.end()) o = s->second; else if (s = spill.find(a + 4); s != spill.end() && rd(a, 4) == 0x43300000 && s->second.kind != 8 && !s->second.conv && !s->second.flt && !s->second.zero && !s->second.clz) { o = s->second; o.conv = 1; o.ga = o.flip ? 4503601774854144.0 : 4503599627370496.0; o.flip = false; } } f[D] = {u2d(rd64(a)), keep}; of[D] = o; if (up) setg(A, a); };
    auto stfd = [&](u32 a, bool up) { mend(a, A); if (D >= 14 && f[D].a == -5555.5 - D && in_stack(a)) keptf |= 1u << D; u64 v = d2u(f[D].a); wr(a, v >> 32, 4); wr(a + 4, (u32)v, 4); if (in_stack(a)) { if (of[D].conv == 2) spill[a + 4] = of[D]; else if (of[D].kind) { spill[a | 1] = of[D]; doubles = true; } } if (up) setg(A, a); };
    auto quant = [&](u32 a, int gq, int wide, bool st) {  // registers 2 to 5: u8, u16, s8, s16 as they are, set by the game at start-up; 1 is never set (PSVECScale uses it): floats
        if (gq == 1) gq = 0;
        if (gq >= 2 && gq <= 5) { const int n = gq & 1 ? 2 : 1; const bool sx = gq >= 4; const double lo = !sx ? 0 : n == 1 ? -128 : -32768, hi = lo + (n == 1 ? 255 : 65535);
            auto in = [&](u32 p) { u32 v = rd(p, n); return sx ? (double)((s32)(v << (32 - 8 * n)) >> (32 - 8 * n)) : (double)v; }; auto to = [&](u32 p, double v) { wr(p, (u32)(s32)(std::isnan(v) ? (std::signbit(v) ? lo : hi) : std::trunc(std::min(hi, std::max(lo, v)))), n); };
            if (st) { to(a, f[D].a); if (!wide) to(a + n, f[D].b); } else { double x = in(a); f[D] = {x, wide ? 1.0 : in(a + n)}; Origin o = whole(from(a, n)); o.sx = sx; if (o.kind) o.conv = 1; of[D] = o; } return; }
        if (gq) { char s[80]; snprintf(s, 80, "paired load with a quantised format (%d at %08X)", gq, pc); fault = s; return; }
        if (st) { mend(a, A); wr(a, f2u((float)f[D].a), 4); if (!wide) wr(a + 4, f2u((float)f[D].b), 4); } else { double x = u2f(rd(a, 4)); f[D] = {x, wide ? 1.0 : (double)u2f(rd(a + 4, 4))}; of[D] = number(from(a, 4)); } };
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
    case 7: setg(D, r[A] * imm, times(og[A], imm)); break;
    case 8: { u64 t = (u64)(u32)~r[A] + (u32)imm + 1; xer_ca = t >> 32; setg(D, (u32)t); break; }
    case 10: { Origin o = og[A]; if (o.sx && (s32)r[A] < 0) o = {}; icmp(D >> 2, r[A], ui, o, {}); break; }
    case 11: icmp(D >> 2, (s32)r[A], imm, og[A], {}); break;
    case 12: case 13: { u64 t = (u64)r[A] + (u32)imm; xer_ca = t >> 32; Origin o = plus(og[A], imm); setg(D, (u32)t, o); if (op == 13) rec(r[D], og[D]); break; }
    case 14: { Origin o; if (A) o = imm ? plus(og[A], imm) : og[A]; setg(D, ea(), o); break; }
    case 15: { u32 v = (A ? r[A] : 0) + ((u32)imm << 16); Origin o; if (A) o = plus(og[A], (u32)imm << 16); setg(D, v, o); break; }
    case 16: { bool ok = true; if (!(D & 4)) { ctr--; ok = (ctr != 0) != ((D & 2) != 0); } if (!(D & 16)) { bool b = cr[A >> 2] >> (3 - (A & 3)) & 1, want = (D & 8) != 0, t = b == want; if (ok) steer(pc, A, t, !b); ok = ok && t; } else if (edges) edges->insert({pc, ok});
        if (ok) return jump((w & 2 ? 0 : pc) + (s32)(int16_t)(w & 0xFFFC), w & 1, false); break; }
    case 18: { s32 d = (s32)(w << 6) >> 6 & ~3; return jump((w & 2 ? 0 : pc) + d, w & 1, false); }
    case 19: { int x = w >> 1 & 1023;
        if (x == 16 || x == 528) { bool ok = true; if (!(D & 4)) { ctr--; ok = (ctr != 0) != ((D & 2) != 0); } if (!(D & 16)) { bool b = cr[A >> 2] >> (3 - (A & 3)) & 1, want = (D & 8) != 0, t = b == want; if (ok) steer(pc, A, t, !b); ok = ok && t; }
            if (!ok) break; if (x == 16) { if (w & 1) return jump(lr & ~3, true, true); return ret(lr & ~3); } if (!(w & 1) && !leaves(ctr & ~3)) cases(ctr & ~3); return jump(ctr & ~3, w & 1, true); }
        std::shared_ptr<Logic> made; if (edges) switch (x) { case 449: made = joined(told(A, false), told(B, false), true); break; case 33: made = joined(told(A, true), told(B, true), false); break; case 257: made = joined(told(A, false), told(B, false), false); break; case 129: made = joined(told(A, false), told(B, true), false); break; case 417: made = joined(told(A, false), told(B, true), true); break; case 225: made = joined(told(A, true), told(B, true), true); break; }
        auto bit = [&](int b) { return cr[b >> 2] >> (3 - (b & 3)) & 1; }; auto put = [&](int v) { int s = 3 - (D & 3); cr[D >> 2] = (cr[D >> 2] & ~(1 << s)) | v << s; Cmp& q = cmp[D >> 2]; const u8 l = q.mean[A & 3], o = q.mean[B & 3]; q.mean[D & 3] = A >> 2 == D >> 2 && B >> 2 == D >> 2 && l && o ? x == 449 ? l | o : x == 33 ? 15 & ~(l | o) : 0 : 0; logic[D] = q.mean[D & 3] ? nullptr : made; };
        switch (x) { case 150: break; case 0: cr[D >> 2] = cr[A >> 2]; cmp[D >> 2] = cmp[A >> 2]; for (int k = 0; k < 4; k++) logic[(D & 28) + k] = logic[(A & 28) + k]; break; case 193: put(bit(A) ^ bit(B)); break; case 289: put(!(bit(A) ^ bit(B))); break; case 449: put(bit(A) | bit(B)); break; case 257: put(bit(A) & bit(B)); break; case 33: put(!(bit(A) | bit(B))); break; case 129: put(bit(A) & !bit(B)); break; case 417: put(bit(A) | !bit(B)); break; case 225: put(!(bit(A) & bit(B))); break; default: return bad(w); } break; }
    case 20: { u32 m = mask(C, w >> 1 & 31); setg(A, (r[A] & ~m) | (rotl(r[D], B) & m)); RC; break; }
    case 21: { u32 m = mask(C, w >> 1 & 31); setg(A, rotl(r[D], B) & m, bits(og[D], r[D], B, m)); RC; break; }
    case 23: { u32 m = mask(C, w >> 1 & 31); setg(A, rotl(r[D], r[B] & 31) & m); RC; break; }
    case 3: if (!sideB || w >> 21 != 3 << 5) return bad(w); if (A) hints.push_back({A, ui}); else { hint = ui; hints.clear(); } break;  // put there by check.py: about the call through a pointer that follows
    case 24: setg(A, r[D] | ui, ui ? Origin{} : og[D]); break;
    case 25: setg(A, r[D] | ui << 16); break; case 26: { Origin o = og[D]; if (ui != 1) o = {}; else if (o.zero) { o.zero = false; if (o.masked && (o.m & (o.m - 1))) o = {}; } else if (o.whole() && r[D] < 2) o.zero = true; else o = {}; setg(A, r[D] ^ ui, o); break; } case 27: { Origin o = og[D]; if (ui == 0x8000 && o.kind && o.kind != 8 && !o.conv && !o.flt) o.flip ^= 1; else o = {}; setg(A, r[D] ^ ui << 16, o); break; }
    case 28: case 29: { u32 m = op == 28 ? ui : ui << 16; Origin o = og[D]; if (!o.whole() || (o.masked && (r[D] & ~m))) o = {}; else if (!o.masked) { o.masked = true; o.rot = 0; o.m = m; } setg(A, r[D] & m, o); rec(r[A], og[A]); break; }
    case 32: load(ea(), 4, false, false); break; case 33: load(ea(), 4, false, true); break; case 34: load(ea(), 1, false, false); break; case 35: load(ea(), 1, false, true); break;
    case 36: store(ea(), 4, false); break; case 37: if (A == 1 && imm < 0) forget(r[1] + imm, r[1], 0); store(ea(), 4, true); break; case 38: store(ea(), 1, false); break; case 39: store(ea(), 1, true); break;
    case 40: load(ea(), 2, false, false); break; case 41: load(ea(), 2, false, true); break; case 42: load(ea(), 2, true, false); break; case 43: load(ea(), 2, true, true); break;
    case 44: store(ea(), 2, false); break; case 45: store(ea(), 2, true); break;
    case 46: { u32 a = ea(); for (int k = D; k < 32; k++, a += 4) { Origin o = from(a, 4); setg(k, rd(a, 4), o); } break; }
    case 47: { u32 a = ea(); int keep = D; for (int k = D; k < 32; k++, a += 4) { D = k; store(a, 4, false); } D = keep; break; }
    case 48: lfs(ea(), false); break; case 49: lfs(ea(), true); break; case 50: lfd(ea(), false); break; case 51: lfd(ea(), true); break;
    case 52: stfs(ea(), false); break; case 53: stfs(ea(), true); break; case 54: stfd(ea(), false); break; case 55: stfd(ea(), true); break;
    case 56: case 57: case 60: case 61: { u32 a = (A ? r[A] : 0) + ((s32)(w << 20) >> 20); quant(a, w >> 12 & 7, w >> 15 & 1, op >= 60); if (!fault.empty()) return false; if (op & 1) setg(A, a); break; }
    case 59: { double a = f[A].a, b = f[B].a, c = f[C].a, v; switch (w >> 1 & 31) { case 18: v = a / b; break; case 20: v = a - b; break; case 21: v = a + b; break; case 24: v = 1 / b; break; case 25: v = a * c; break; case 28: v = std::fma(a, c, -b); break; case 29: v = std::fma(a, c, b); break; case 30: v = -std::fma(a, c, -b); break; case 31: v = -std::fma(a, c, b); break; default: return bad(w); } setf(D, single(v), farith(w >> 1 & 31, A, B, C)); break; }
    case 63: { double a = f[A].a, b = f[B].a, c = f[C].a; int x = w >> 1 & 31; double v = 0; bool done = true;
        switch (x) { case 18: v = a / b; break; case 20: v = a - b; break; case 21: v = a + b; break; case 23: { bool p = a >= 0; f[D].a = p ? c : b; of[D] = p ? of[C] : of[B]; pc += 4; return true; } case 25: v = a * c; break; case 26: v = 1 / std::sqrt(b); break; case 28: v = std::fma(a, c, -b); break; case 29: v = std::fma(a, c, b); break; case 30: v = -std::fma(a, c, -b); break; case 31: v = -std::fma(a, c, b); break; default: done = false; }
        if (done) { Origin o = farith(x, A, B, C); f[D].a = v; of[D] = o; break; }
        switch (w >> 1 & 1023) { case 0: case 32: fcmp(D >> 2, a, b, of[A], of[B]); break; case 12: { Origin o = of[B]; setf(D, single(b), o); break; } case 14: f[D].a = u2d((u32)toround(b)); of[D] = {}; break; case 15: { Origin o = of[B]; f[D].a = u2d(0xFFF8000000000000ull | toint(b)); if (o.number() && !o.conv) o.conv = 2; else o = {}; of[D] = o; break; }
            case 40: f[D].a = -b; of[D] = fl(of[B], -1, 0); break; case 72: f[D].a = b; of[D] = of[B]; break; case 136: f[D].a = -std::fabs(b); of[D] = fl(of[B], b < 0 ? 1 : -1, 0); break; case 264: f[D].a = std::fabs(b); of[D] = fl(of[B], b < 0 ? -1 : 1, 0); break; case 583: f[D].a = u2d(0xFFF8000000000000ull); of[D] = {}; break; case 711: case 38: case 70: case 134: break; default: return bad(w); } break; }
    case 31: { int x = w >> 1 & 1023; auto ra = r[A], rb = r[B]; auto dst = [&](u32 v, Origin o = {}) { setg(D, v, o); if (w & 1) rec(v, o); }; auto dsa = [&](u32 v, Origin o = {}) { setg(A, v, o); if (w & 1) rec(v, o); }; u32 s = r[D]; u64 t;
        switch (x & 0x1FF) {  // arithmetic with an overflow bit
        case 266: dst(ra + rb, og[A].whole() ? plus(og[A], rb) : plus(og[B], ra)); goto next; case 40: dst(rb - ra, og[B].whole() ? plus(og[B], -ra) : plus(negate(og[A]), rb)); goto next; case 235: dst(ra * rb, og[A].whole() ? times(og[A], rb) : times(og[B], ra)); goto next; case 104: dst(-ra, negate(og[A])); goto next;
        case 10: t = (u64)ra + rb; xer_ca = t >> 32; dst(t, og[A].whole() ? plus(og[A], rb) : plus(og[B], ra)); goto next; case 8: t = (u64)(u32)~ra + rb + 1; xer_ca = t >> 32; dst(t, og[B].whole() ? plus(og[B], -ra) : plus(negate(og[A]), rb)); goto next;
        case 138: t = (u64)ra + rb + xer_ca; xer_ca = t >> 32; dst(t); goto next; case 136: { Origin o; if ((ra == rb - 1 || ra == -rb) && og[B].whole()) o = og[B]; /* "is it not 0" */ t = (u64)(u32)~ra + rb + xer_ca; xer_ca = t >> 32; dst(t, t & 0xFFFFFFFE ? Origin{} : o); goto next; }
        case 202: t = (u64)ra + xer_ca; xer_ca = t >> 32; dst(t); goto next; case 200: t = (u64)(u32)~ra + xer_ca; xer_ca = t >> 32; dst(t); goto next;
        case 234: t = (u64)ra + xer_ca + 0xFFFFFFFF; xer_ca = t >> 32; dst(t); goto next; case 232: t = (u64)(u32)~ra + xer_ca + 0xFFFFFFFF; xer_ca = t >> 32; dst(t); goto next;
        case 491: dst(rb == 0 || (ra == 0x80000000 && rb == ~0u) ? ((s32)ra < 0 ? ~0u : 0) : (u32)((s32)ra / (s32)rb)); goto next; case 459: dst(rb ? ra / rb : 0); goto next;
        case 75: if (x == 75) { dst((s64)(s32)ra * (s32)rb >> 32); goto next; } break; case 11: if (x == 11) { dst((u64)ra * rb >> 32); goto next; } break; }
        if (A) switch (x) { case 23: case 87: case 279: case 343: case 535: case 599: past(eax()); }
        if (sideB && !startup && A) switch (x) { case 23: case 87: case 279: case 343: case 535: case 599: if (strays(ra, eax()) || strays(rb, eax())) loose = true; }  // an indexed read
        switch (x) {
        case 0: if (walk) for (int k : {A, B}) if (!walk->limits.count(og[k].a)) limit(og[k]); compare_words(ra, rb, og[A], og[B]); icmp(D >> 2, (s32)ra, (s32)rb, og[A], og[B]); break; case 32: compare_words(ra, rb, og[A], og[B]); icmp(D >> 2, ra, rb, og[A].sx && (s32)ra < 0 ? Origin{} : og[A], og[B].sx && (s32)rb < 0 ? Origin{} : og[B]); break;
        case 28: { Origin o = og[D].whole() && !og[D].masked ? og[D] : Origin{}; u32 m = rb; if (!o.kind && og[B].whole() && !og[B].masked) { o = og[B]; m = s; } if (o.kind) { o.masked = true; o.rot = 0; o.m = m; } dsa(s & rb, o); break; } case 60: dsa(s & ~rb); break; case 124: dsa(~(s | rb)); break; case 284: dsa(~(s ^ rb)); break; case 316: { Origin o; if (!rb) o = og[D]; else if (rb == ~0u) o = invert(og[D]); else if (!s) o = og[B]; else if (s == ~0u) o = invert(og[B]); else if (og[D].whole() && s == rb) o = plus(og[D], -rb); dsa(s ^ rb, o); break; } case 412: dsa(s | ~rb); break; case 444: dsa(s | rb, D == B || !rb ? og[D] : !s ? og[B] : Origin{}); break; case 476: dsa(~(s & rb)); break;
        case 24: dsa((rb & 63) > 31 ? 0 : s << (rb & 31)); break; case 536: dsa((rb & 63) > 31 ? 0 : s >> (rb & 31)); break;
        case 792: case 824: { u32 n = x == 824 ? B : rb & 63; u32 v = n > 31 ? (u32)((s32)s >> 31) : (u32)((s32)s >> n); xer_ca = (s32)s < 0 && n && (n > 31 || (s << (32 - n))); Origin o = og[D]; if (n && n < 31 && o.whole() && !o.masked) { o.masked = true; o.sra = n; } else o = {}; dsa(v, o); break; }
        case 26: { Origin o = og[D]; if (o.whole() || o.zero) { if (o.zero) o = {}; else o.clz = true; } else o = {}; dsa(s ? __builtin_clz(s) : 32, o); break; }
        case 922: dsa((s32)(int16_t)s, extend(og[D], s, (s32)(int16_t)s, 2)); break; case 954: dsa((s32)(int8_t)s, extend(og[D], s, (s32)(int8_t)s, 1)); break;
        case 19: { u32 v = 0; for (int k = 0; k < 8; k++) v = v << 4 | cr[k]; setg(D, v); break; } case 144: for (int k = 0; k < 8; k++) if (w >> 12 & 0x80 >> k) { cr[k] = s >> (28 - 4 * k) & 15; cmp[k].type = 0; for (int j = 0; j < 4; j++) logic[4 * k + j].reset(); } break;
        case 339: { int n = A | B << 5; if (n == 8) setg(D, lr); else if (n == 9) setg(D, ctr); else setg(D, 0); break; } case 467: { int n = A | B << 5; if (n == 8) lr = s; else if (n == 9) { ctr = s; octr = og[D]; limit(octr); } else if (n >= 912 && n < 920) { fault = "sets a quantisation register"; return false; } break; }
        case 23: load(eax(), 4, false, false); break; case 55: load(eax(), 4, false, true); break; case 87: load(eax(), 1, false, false); break; case 119: load(eax(), 1, false, true); break; case 279: load(eax(), 2, false, false); break; case 311: load(eax(), 2, false, true); break; case 343: load(eax(), 2, true, false); break; case 375: load(eax(), 2, true, true); break;
        case 151: store(eax(), 4, false); break; case 183: store(eax(), 4, true); break; case 215: store(eax(), 1, false); break; case 247: store(eax(), 1, true); break; case 407: store(eax(), 2, false); break; case 439: store(eax(), 2, true); break;
        case 535: lfs(eax(), false); break; case 567: lfs(eax(), true); break; case 599: lfd(eax(), false); break; case 631: lfd(eax(), true); break; case 663: stfs(eax(), false); break; case 695: stfs(eax(), true); break; case 727: stfd(eax(), false); break; case 759: stfd(eax(), true); break;
        case 983: wr(eax(), (u32)d2u(f[D].a), 4); if (of[D].conv == 2) spill[eax()] = of[D]; break; case 662: wr(eax(), __builtin_bswap32(s), 4); break; case 918: wr(eax(), __builtin_bswap16(s), 2); break; case 534: setg(D, __builtin_bswap32(rd(eax(), 4))); break; case 790: setg(D, __builtin_bswap16(rd(eax(), 2))); break;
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
    // more than eight floats: the rest lies on the stack, as doubles for the original and as floats for ours, so that whatever comes there lies at other places on the two sides
    int floats_in = 0; for (char c : fn.args) floats_in += c == 'f' || c == 'd'; const bool crowded = floats_in > 8;
    auto lay = [&](u32 a, u32 v, Origin o) { for (int k = 0; k < 4; k++) m.wr8(a + k, v >> (24 - 8 * k), true); m.spill[a] = o; };
    int g = 3, f = 1, at_stack = 0; slots.clear(); auto put = [&](u32 v) { if (g > 10 && crowded) { const u32 id = 100 + g++; auto q = in.set.find({2, id}); if (q != in.set.end()) v = q->second; Origin o; o.kind = 2; o.a = id; o.raw = v; lay(STACK_TOP + 8 + at_stack, v, o); at_stack += 4; return; } if (g > 10) { at_stack += 4; return; } auto q = in.set.find({2, (u32)g}); m.r[g] = q == in.set.end() ? v : q->second; m.og[g].kind = 2; m.og[g].a = g; m.og[g].raw = m.r[g]; g++; };
    auto keep = [&](int less, u32 v) { int at = g; if (crowded) v = Machine::narrow(v, less); put(v); if (at > 10 && !crowded) slots[STACK_TOP + 4 + at_stack] = less; if (at <= 10) m.r[at] = less == 1 ? m.r[at] != 0 : Machine::narrow(m.r[at], less); };  // small types stay small when steered
    for (size_t i = 0; i < fn.args.size(); i++) { u64 h = mix(in.seed * 77 + i); switch (fn.args[i]) {
        case 'r': m.r[g++] = HEAP + 0x800000 + (u32)i * 0x10000; break;  // where a returned object goes: never null
        case 'y': m.own.push_back(HEAP + 0x800000 + (u32)i * 0x10000); m.r[g++] = m.own.back(); break;  // an object given by value: a copy nobody else knows
        case 't': put(HEAP + 0x800000); if (m.r[3] < 0x1000 && !dtor) m.null_write = true; if (dtor) m.r[3] = HEAP + 0x800000; break;  // this: no real caller has null there
        case 'p': if (i == 0 && dtor) { m.r[g] = HEAP + 0x800000; g++; break; } put(i == 0 || h % 12 ? HEAP + 0x800000 + (u32)i * 0x10000 : 0); break; case 'f': case 'd': if (f <= 8) { auto q = in.set.find({4, (u32)f}); double v = q == in.set.end() ? nice(h) : u2f(q->second); m.f[f] = {v, v}; m.of[f].kind = 4; m.of[f].flt = true; m.of[f].a = f; f++; }
            else { const bool wide = fn.args[i] == 'd' || !m.sideB; auto q = in.set.find({4, (u32)f}); const double v = q == in.set.end() ? nice(h) : u2f(q->second); Origin o; o.kind = 4; o.flt = true; o.a = f++; if (wide) at_stack = (at_stack + 7) & ~7; const u32 a = STACK_TOP + 8 + at_stack;
                if (wide) { const u64 w = std::bit_cast<u64>(v); lay(a, w >> 32, {}); lay(a + 4, (u32)w, {}); m.spill[a | 1] = o; m.doubles = true; at_stack += 8; } else { lay(a, f2u((float)v), o); at_stack += 4; } } break;
        case 'b': keep(1, h & 1); break; case 'c': keep(2, (u32)(int8_t)(h % 5 ? h >> 8 & 15 : h >> 8)); break; case 'C': keep(3, h % 5 ? h >> 8 & 15 : h >> 8 & 255); break; case 's': keep(4, (u32)(int16_t)(h % 5 ? h >> 8 & 15 : h >> 8)); break; case 'S': keep(5, h % 5 ? h >> 8 & 15 : h >> 8 & 65535); break;
        case 'l': if (!(g & 1)) g++; if (g > 10) at_stack = (at_stack + 7) & ~7; put(0); put(h >> 8 & 0xFFFF); break; default: put(h % 4 ? (u32)(h >> 8) % 20 : plausible(h >> 3)); } }
    // destructors have a hidden argument in the original: 3 to free the object too, 2 not to
    if (fn.name.ends_with("D0Ev")) m.r[4] = 3; else if (fn.name.ends_with("D1Ev") || fn.name.ends_with("D2Ev")) m.r[4] = 2;
    m.wrote = 0xFF; }

bool close(double a, double b) { if (a == b || (std::isnan(a) && std::isnan(b))) return true; double d = std::fabs(a - b); return d <= 1e-5 * std::max(std::fabs(a), std::fabs(b)) || d < 1e-5; }
bool same(u32 a, u32 b, bool& approx) { if (a == b || (in_stack(a) && in_stack(b))) return true; if ((a | b) << 1 == 0) { approx = true; return true; } /* -0 */ float x = u2f(a), y = u2f(b); if (((a >> 23 & 255) && (b >> 23 & 255)) || a << 1 == 0 || b << 1 == 0) if (std::isfinite(x) && std::isfinite(y) && (std::fabs(x) < 1e12 && std::fabs(y) < 1e12) && (std::fabs(x) > 1e-12 || std::fabs(y) > 1e-12) && close(x, y)) { approx = true; return true; } if (std::isnan(x) && std::isnan(y)) return true; return false; }

std::unordered_map<u32, u8> state;  // memory as the original has it, while comparing
// The original keeps a copy of some class tables (and of the inline functions in them) for each source file. Two are the same if they are
// for the same type - the word that identifies it is one for the whole program, and the names are equal - and as long as each other, entry by entry equal.
bool same_code(u32 a, u32 b, int deep = 0) { if (a == b) return true; const auto x = func_size.find(a), y = func_size.find(b); if (x == func_size.end() || y == func_size.end() || x->second != y->second || deep > 4) return false;
    std::map<int, u32> high; for (u32 k = 0; k < x->second; k += 4) { const u32 v = word_at(a + k), w = word_at(b + k); if (v == w && v >> 26 != 18) continue; if ((v ^ w) >> 26) return false; const int op = v >> 26;
        if (op == 18) { if ((v ^ w) & 3) return false; auto to = [&](u32 at, u32 i) { return (i & 2 ? 0 : at) + ((s32)(i << 6) >> 6 & ~3); }; const u32 p = to(a + k, v), q = to(b + k, w); if (p - a == q - b && p - a < x->second) continue; if (!same_code(p, q, deep + 1)) return false; }
        else if ((op >= 12 && op <= 15 || op == 24 || op >= 32 && op < 56) && v >> 16 == w >> 16) continue;  // an address: another copy of the same table
        else return false; } return true; }
bool same_table(u32 x, u32 y) { static std::map<std::pair<u32, u32>, bool> known; if ((x | y) & 3 || std::min(x, y) < 0x10000000 || std::max(x, y) >= 0x100D3B00) return false; if (auto q = known.find({x, y}); q != known.end()) return q->second; bool& out = known[{x, y}]; out = false;
    const u32 p = word_at(x + 4), q = word_at(y + 4); if (word_at(x) != word_at(y) || !p || !q || word_at(p) != 0x100D1258 || word_at(q) != 0x100D1258 || word_at(p + 8) < 0x1012E000 || word_at(p + 8) != word_at(q + 8)) return false;
    for (u32 n = word_at(p + 4), m = word_at(q + 4), k = 0;; k += 4) { const u32 v = word_at(n + k); if (!n || !m || v != word_at(m + k) || k > 400) return false; if ((v - 0x01010101) & ~v & 0x80808080) break; }
    for (u32 k = 8; k < 0x800; k += 8) { const u32 f = word_at(x + k + 4), g = word_at(y + k + 4); const bool c = func_size.count(f), d = func_size.count(g); if (c != d) return false; if (!c) return out = k > 8; if (word_at(x + k) != word_at(y + k) || !same_code(f, g)) return false; }
    return false; }

struct Diff { std::string text; int call = -1; u32 ta = 0, tb = 0; };
std::set<std::string> reasons, doubts;  // for a weak proof, shown with WEAK=1
bool compare(Machine& a, Machine& b, const Fn& fn, Diff& d, bool& approx, bool& weak, size_t upto = ~0ull) {  // upto: only what comes before this call
    char t[400]; size_t la = 0, lb = 0;
    std::function<bool(u32, u32, int)> twin = [&](u32 x, u32 y, int deep) {  // the same text, constant or list at another address
        const Image *ix = image_at(x), *iy = image_at(y); if (!ix || !iy || !iy->constant) return false; if (same_table(x, y)) return true;
        if (u8 m = a.rd8(x); m && m == b.rd8(y)) {  // text: up to its end
            for (u32 n = 0; n < 1024; n++) { u8 m = a.rd8(x + n), o = b.rd8(y + n); if (m != o || (m && m < 32 && m != 9 && m != 10 && m != 13 && m != 27)) break; if (!m) { if (n > 1 || (n && ix->constant)) return true; break; } } }
        auto z = objects.upper_bound(y); bool in = z != objects.begin() && y - std::prev(z)->first < std::max(std::prev(z)->second, 1u);
        if (!in && ix->constant && y < 0x10000000 && !a.rd8(x) && !b.rd8(y)) return true;  // an empty text: ours has no name
        if (z == objects.begin() || (--z)->first != y) return false;  // anything else: the whole of it
        u32 size = z->second; if (!size || size > 4096 || (!ix->constant && size < 2)) return false;
        for (u32 n = 0; n < size; n++) if (a.rd8(x + n) != b.rd8(y + n)) {
            u32 k = n & ~3; if (deep >= 3 || (x | y) & 3 || k + 4 > size) return false;
            u32 p = a.rd(x + k, 4), q = b.rd(y + k, 4); if (p != q && !twin(p, q, deep + 1)) return false;
            n = k + 3; }
        return true; };
    // nobody sees a returned object before the function returns: it is compared at the end only
    size_t ret = fn.args.find('r'); auto unseen = [&](u32 x) { return ret != std::string::npos && x - (HEAP + 0x800000 + (u32)ret * 0x10000) < 0x1000; };
    auto segment = [&](size_t ea, size_t eb, const char* when, int n) { bool end = when[4] == 'h'; if (end && ret != std::string::npos) { auto keep = [&](Machine& m, size_t& l) { vector<Wrote> all; for (size_t i = 0; i < l; i++) if (unseen(m.log[i].first)) all.push_back(m.log[i]); m.log.insert(m.log.begin() + l, all.begin(), all.end()); return all.size(); }; ea += keep(a, la); eb += keep(b, lb); }
        std::map<u32, std::pair<int, int>> v; std::set<u32> words; for (size_t i = la; i < ea; i++) words.insert(a.log[i].first & ~3); for (size_t i = lb; i < eb; i++) words.insert(b.log[i].first & ~3);
        // the values at the segment's end, from the writes up to there
        std::unordered_map<u32, u8> va, vb; std::unordered_map<u32, u8> bare; for (size_t i = la; i < ea; i++) { va[a.log[i].first] = a.log[i].second; if (const u8 z = a.log[i].bare ? 0xFF : a.log[i].any) bare[a.log[i].first] = z; else if (!bare.empty()) bare.erase(a.log[i].first); } for (size_t i = lb; i < eb; i++) vb[b.log[i].first] = b.log[i].second;
        for (u32 x : words) { if (!end && unseen(x)) continue; u32 p = 0, q = 0; for (int k = 0; k < 4; k++) { auto i = va.find(x + k), j = vb.find(x + k); int m = i != va.end() ? i->second : -1, o = j != vb.end() ? j->second : -1; u8 base = 0; if (m < 0 || o < 0) { auto& st = state; auto s = st.find(x + k); base = s != st.end() ? s->second : (m < 0 ? a : b).initial(x) >> (24 - 8 * k); } if (auto z = bare.find(x + k); z != bare.end()) m = (m < 0 ? base : m) & ~z->second, o = (o < 0 ? base : o) & ~z->second;  /* the original never set it */ p = p << 8 | (u8)(m < 0 ? base : m); q = q << 8 | (u8)(o < 0 ? base : o); }
            auto count_of = [&](std::unordered_map<u32, u8>& v) { u32 z = 0; for (int k = 4; k < 8; k++) { auto i = v.find(x + k); if (i == v.end()) return 0u; z = z << 8 | i->second; } return z; };
            if (p == 1 && !q && count_of(va) == ~0u && count_of(vb) == ~0u) continue;  // new T[0]: the original notes a size of 1
            bool part = false; if (p != q) for (int k = 0; k < 4; k++) part |= !va.count(x + k) && !vb.count(x + k);  // a byte or a half word was written: no float, whatever the rest looks like
            if (p != q && (part || !same(p, q, approx)) && !(!part && p >= 0x10000000 && p < 0x10300000 && twin(p, q, 0))) { if (a.in.mutate && (va.count(x) == 0 || vb.count(x) == 0)) continue; snprintf(t, 400, "memory %08X is %08X, ours %08X, %s %d", x, p, q, when, n); d.text = t;
                if (!va.count(x)) for (u32 y : words) if (y >= 0x100D3B00 && y < 0x10300000 && va.count(y) && !vb.count(y)) { u32 z = 0; for (int k = 0; k < 4; k++) { auto i = va.find(y + k); z = z << 8 | (i != va.end() ? i->second : 0); } if (z == q) { snprintf(t, 400, "; written at %08X", y); d.text += t; break; } }
                return false; } }
        for (auto& [k, v] : va) if (end || !unseen(k)) state[k] = v; la = ea; lb = eb; return true; };
    state.clear();
    for (size_t i = 0; i < std::max(a.calls.size(), b.calls.size()); i++) {
        if (i >= upto) return true; if (i >= a.calls.size() || i >= b.calls.size() || (a.calls[i].target != b.calls[i].target)) { d.call = i; d.ta = i < a.calls.size() ? a.calls[i].target : 0; d.tb = i < b.calls.size() ? b.calls[i].target : 0; snprintf(t, 400, "call %zu goes to %08X (from %08X), ours to %08X", i, d.ta, i < a.calls.size() ? a.calls[i].at : 0, d.tb); d.text = t; return false; }
        const Call &p = a.calls[i], &q = b.calls[i]; int g, f; auto s = sigs.find(p.target); const auto rd = reads.find(p.target); const u32 uses = s != sigs.end() ? s->second.uses : rd != reads.end() ? rd->second : 0xFFFF;  // what the callee ignores may differ
        auto vague = [&](int reg, u32 x, u32 y) {  // a difference that may be none: 3 to 10 r3 to r10, 101 to 108 f1 to f8, 0 nothing is known about the callee
            char u[200]; snprintf(u, 200, "call to %08X (from %08X, ours %08X) reg %d %08X, ours %08X%s", p.target, p.at, q.at, reg, x, y, p.indirect ? " pointer" : ""); if (doubts.size() < 60) doubts.insert(u); weak = true; };
        if (s != sigs.end() && s->second.g >= 0) g = s->second.g, f = s->second.f; else if (q.hint >= 0) g = q.hint & 15, f = q.hint >> 4 & 15; else if (rd != reads.end() || p.at == q.at) {  // no declaration, but its code says which registers it reads
            g = 1; f = 0; const bool shared = p.at == q.at;  // the same code of the original calls on both sides: a register our call spoilt is a leftover, not an argument
            for (int k = 1; k < 8; k++) if (uses >> k & 1 && p.r[k] != q.r[k] && !(k == 1 && dtors.count(p.target) && !((p.r[1] ^ q.r[1]) & 1)) /* a destructor frees the object or not */ && !(shared && q.r[k] >> 16 == 0xDEAD) && p.r[k] != 0xBAD00003 + k /* never set by the original */ && !(in_stack(p.r[k]) && in_stack(q.r[k])) && !(image_at(p.r[k]) && image_at(q.r[k]) && twin(p.r[k], q.r[k], 0))) vague(3 + k, p.r[k], q.r[k]);
            for (int k = 0; k < 8; k++) if (uses >> (8 + k) & 1 && !close(p.f[k], q.f[k]) && !(shared && q.f[k] == -7778.25 - k) && p.f[k] != -5556.5 - k) vague(101 + k, (u32)(int)p.f[k], (u32)(int)q.f[k]); }
        else { g = 1; f = 0; vague(0, 0, 0); }
        for (size_t k = 0; k < std::min(p.stack.size(), q.stack.size()); k++) if (p.stack[k] != q.stack[k] && !(in_stack(p.stack[k]) && in_stack(q.stack[k])) && !(s->second.g <= 8 && same(p.stack[k], q.stack[k], approx))) { snprintf(t, 400, "call %zu to %08X (from %08X): argument %zu on the stack is %08X, ours %08X", i, p.target, p.at, k + 8, p.stack[k], q.stack[k]); d.text = t; return false; }
        for (size_t k = 0; k < p.seen.size(); k += 4) { u32 x = 0, y = 0; for (size_t j = k; j < k + 4; j++) { const bool any = j < p.bare.size() && p.bare[j];  /* the original passes what it never set */ x = x << 8 | (j < p.seen.size() && !any ? p.seen[j] : 0); y = y << 8 | (j < q.seen.size() && !any ? q.seen[j] : 0); }
            if ((x & ~31u) == 0xBAD00000) continue;  // a register as start() left it: the original never set this part
            if (!same(x, y, approx) && !(x >= 0x10000000 && x < 0x10300000 && twin(x, y, 0))) { snprintf(t, 400, "call %zu to %08X (from %08X): passes a struct with %08X at byte %zu, ours %08X", i, p.target, p.at, x, k, y); d.text = t; return false; } }
        for (size_t k = 0, j = 0; k < p.shown.size(); k++) { const Shown& x = p.shown[k]; while (j < q.shown.size() && std::pair(q.shown[j].arg, q.shown[j].at) < std::pair(x.arg, x.at)) j++; if (j == q.shown.size()) break; const Shown& y = q.shown[j]; if (y.arg != x.arg || y.at != x.at) continue;
            u32 m = 0; for (int i = 0; i < 4; i++) if (x.known & y.known & 8 >> i) m |= 0xFF000000u >> 8 * i; if ((x.v & ~31u) == 0xBAD00000) continue;
            if (x.known == 15 && y.unset == 15) { snprintf(t, 400, "call %zu to %08X (from %08X): reads %08X at byte %u of the local variable in r%d, ours never set it", i, p.target, p.at, x.v, x.at, 3 + x.arg); d.text = t; return false; }
            if ((m != ~0u ? (x.v & m) == (y.v & m) : same(x.v, y.v, approx)) || (x.v >= 0x10000000 && x.v < 0x10300000 && twin(x.v, y.v, 0))) continue;
            snprintf(t, 400, "call %zu to %08X (from %08X): reads %08X at byte %u of the local variable in r%d, ours %08X", i, p.target, p.at, x.v & m, x.at, 3 + x.arg, y.v & m); d.text = t; return false; }
        for (int k = 0; k < std::min(g, 8); k++) if (uses >> k & 1 && !(s == sigs.end() && q.hint >= 0 && k & 1 && q.hint >> (12 + k / 2) & 1) && p.r[k] != q.r[k] && !(in_stack(p.r[k]) && in_stack(q.r[k]))) {
            u32 x = p.r[k], y = q.r[k]; const Image *ix = image_at(x), *iy = image_at(y); bool eq = false;
            if (ix && iy) eq = twin(x, y, 0);
            if (a.no_value(x) && !iy) eq = true;  // a variable the original has not set: anything goes, but an address of ours is no accident
            if (!eq) { snprintf(t, 400, "call %zu to %08X (from %08X): argument r%d is %08X, ours %08X", i, p.target, p.at, 3 + k, x, y); d.text = t; return false; } }
        for (int k = 0; k < std::min(f, 8); k++) if (uses >> (8 + k) & 1 && !close(p.f[k], q.f[k])) { snprintf(t, 400, "call %zu to %08X (from %08X): argument f%d is %g, ours %g", i, p.target, p.at, 1 + k, p.f[k], q.f[k]); d.text = t; return false; } else if (p.f[k] != q.f[k]) approx = true;
        if (!segment(p.log, q.log, "at call", i)) return false; }
    if (upto != ~0ull) return true;
    if (!segment(a.log.size(), b.log.size(), "at the end, after call", (int)a.calls.size() - 1)) return false;
    // the original leaves without setting its result: a number that is still the pointer in the first argument, or a register nothing was put into
    if (fn.ret == 'i' && fn.retsize <= 4 && (a.no_value(a.r[3]) || (!fn.args.empty() && (fn.args[0] == 't' || fn.args[0] == 'p') && a.og[3].kind == 2 && a.og[3].a == 3 && a.og[3].plain() && a.og[3].raw == a.r[3] && a.r[3] >= HEAP))) return true;
    if (fn.ret == 'f' && a.f[1].a == -5556.5) return true;
    auto low = [&](u32 v) { return fn.retsize == 1 ? v & 0xFF : fn.retsize == 2 ? v & 0xFFFF : v; };
    if (fn.ret == 'i' && fn.retsize > 100) {  // a small struct: only its own bytes count
        int n = fn.retsize - 100; u32 m = n < 4 ? ~0u << (32 - 8 * n) : ~0u, l = n > 4 ? ~0u << (32 - 8 * (n - 4)) : 0; if (n == 8) l = ~0u;
        for (int k = 0; k < 4; k++) { if (a.og[3].bare >> k & 1) m &= ~(0xFFu << 8 * k); if (a.og[4].bare >> k & 1) l &= ~(0xFFu << 8 * k); }  // the original never set them
        if (!same(a.r[3] & m, b.r[3] & m, approx) || (l && !same(a.r[4] & l, b.r[4] & l, approx))) { snprintf(t, 400, "returns a struct %08X %08X, ours %08X %08X", a.r[3], a.r[4], b.r[3], b.r[4]); d.text = t; return false; }
        return true; }
    if ((fn.ret == 'i' || fn.ret == 'p') && !same(low(a.r[3]), low(b.r[3]), approx) && !(fn.retsize == 4 && twin(a.r[3], b.r[3], 0))) { snprintf(t, 400, "returns %08X, ours %08X", a.r[3], b.r[3]); d.text = t; return false; }
    if (fn.ret == 'i' && fn.retsize == 8 && a.r[4] != b.r[4]) { d.text = "returns another low half"; return false; }
    if (fn.ret == 'f' && !close(a.f[1].a, b.f[1].a)) { snprintf(t, 400, "returns %.9g, ours %.9g", a.f[1].a, b.f[1].a); d.text = t; return false; }
    return true; }

// The original's compiler keeps a variable that has no value yet in one of the registers r14-r31 and f14-f31 that the function has saved: what it
// reads there is what its caller left. So the original runs again with other numbers in the saved registers. What changes in its calls, its writes and
// its result depends on them, and says nothing about ours: ours gets the same there, all the rest is compared. If the way through the code changes, only
// what comes before is compared (upto). Returns whether anything depends on them.
bool undefined(Machine& a, Machine& b, const Fn& fn, size_t& upto, std::map<std::string, int>& notes) {
    upto = ~0ull; if (!(a.kept | a.keptf)) return false; bool any = false; const u32 kept = a.kept; std::set<std::string> here; const int N = 4;
    auto left = [](int j, u32 k) { return j == 0 ? 0 : j == 1 ? ~0u : (u32)mix(j * 1000 + k); };
    struct Run { vector<Call> calls; vector<Wrote> log; u32 r[2]; double f; u64 way; std::string fault; } runs[N];
    for (int j = 0; j < N; j++) { Machine c(a.in, false, fn.a, fn.sa, a.expand); c.ours = &b.calls; start(c, fn);
        for (u32 k = 14; k < 32; k++) { if (kept >> k & 1) c.r[k] = left(j, k); if (a.keptf >> k & 1) { const double v = j == 0 ? 0 : j == 1 ? 1000.5 + k : j == 2 ? -0.0371 * k : 3.0e7 + 64 * k; c.f[k] = {v, v}; } }
        c.run(fn.a); runs[j] = {std::move(c.calls), std::move(c.log), {c.r[3], c.r[4]}, c.f[1].a, c.way, c.fault}; }
    // the bits that say nothing: if some bits of a register went into the value as they are, only these, otherwise all
    auto free = [&](u32 v, std::array<u32, N> w, u32 all) { u32 m = 0; for (u32 x : w) m |= v ^ x; if (!m) return 0u; any = true; if (m != (w[0] ^ w[1])) return all;
        for (u32 k = 14; k < 32; k++) if (kept >> k & 1) for (int n = 0; n < 32; n++) for (u32 no : {0u, ~0u}) if (!((w[2] ^ std::rotl(left(2, k), n) ^ no) & m) && !((w[3] ^ std::rotl(left(3, k), n) ^ no) & m)) return m;
        return all; };
    auto word = [&](u32 v, auto get) { return free(v, {get(runs[0]), get(runs[1]), get(runs[2]), get(runs[3])}, ~0u); };
    auto byte = [&](u8 v, auto get) { return free(v, {get(runs[0]), get(runs[1]), get(runs[2]), get(runs[3])}, 0xFF); };
    auto number = [&](double v, auto get) { bool z = false; for (auto& c : runs) z |= d2u(v) != d2u(get(c)); any |= z; return z; };
    size_t la = 0, n = 0; auto writes = [&](size_t end, auto to) { for (auto& c : runs) if (to(c) != end) return false; for (size_t i = la; i < end; i++) for (auto& c : runs) if (a.log[i].first != c.log[i].first) return false;
        for (; la < end; la++) a.log[la].any = byte(a.log[la].second, [&](Run& c) { return (u32)c.log[la].second; }); return true; };
    for (; n < a.calls.size(); n++) { Call& p = a.calls[n]; bool same = true;
        for (auto& c : runs) same = same && n < c.calls.size() && c.calls[n].way == p.way && c.calls[n].target == p.target && c.calls[n].stack.size() == p.stack.size() && c.calls[n].seen.size() == p.seen.size() && c.calls[n].shown.size() == p.shown.size();
        if (!same || !writes(p.log, [&](Run& c) { return c.calls[n].log; })) break;
        Call* o = n < b.calls.size() ? &b.calls[n] : nullptr; auto note = [&](char kind, int k) { char t[60]; snprintf(t, 60, "%c%d at %08X", kind, k, p.at); here.insert(t); };
        for (int k = 0; k < 8; k++) { if (const u32 m = word(p.r[k], [&](Run& c) { return c.calls[n].r[k]; }); m && o) { if ((o->r[k] ^ p.r[k]) & m) note('r', 3 + k); o->r[k] = o->r[k] & ~m | p.r[k] & m; }
            if (number(p.f[k], [&](Run& c) { return c.calls[n].f[k]; }) && o) { if (o->f[k] != p.f[k]) note('f', 1 + k); o->f[k] = p.f[k]; } }
        for (size_t k = 0; k < p.stack.size(); k++) if (const u32 m = word(p.stack[k], [&](Run& c) { return c.calls[n].stack[k]; }); m && o && k < o->stack.size()) o->stack[k] = o->stack[k] & ~m | p.stack[k] & m;
        for (size_t k = 0; k < std::min(p.seen.size(), p.bare.size()); k++) if (byte(p.seen[k], [&](Run& c) { return (u32)c.calls[n].seen[k]; }) == 0xFF) p.bare[k] = true;
        for (size_t k = 0; k < p.shown.size(); k++) for (int i = 0; i < 4; i++) if (byte(p.shown[k].v >> (24 - 8 * i), [&](Run& c) { return c.calls[n].shown[k].v >> (24 - 8 * i) & 0xFF; }) == 0xFF) p.shown[k].known &= ~(8 >> i); }
    bool same = n == a.calls.size(); for (auto& c : runs) same = same && c.calls.size() == n && c.way == a.way && c.fault == a.fault;
    if (!same || !writes(a.log.size(), [](Run& c) { return c.log.size(); })) { any = true; upto = n; }
    else { for (int k : {0, 1}) { const u32 m = word(a.r[3 + k], [&](Run& c) { return c.r[k]; }); b.r[3 + k] = b.r[3 + k] & ~m | a.r[3 + k] & m; } if (number(a.f[1].a, [](Run& c) { return c.f; })) b.f[1] = a.f[1]; }
    for (auto& x : here) notes[x]++; return any; }

// A made-up number of elements can be larger than the array. If a loop of the original, on its way through the array, writes over the very number it counts
// to, no real input does that: only what comes before the loop is compared (upto).
size_t overrun(Machine& a, Machine& b, const Fn& fn) { Machine::Walk w; Machine c(a.in, false, fn.a, fn.sa, a.expand); c.walk = &w; c.ours = &b.calls; start(c, fn); c.run(fn.a); return w.hit; }

// the variable of ours an address lies in; a constant without a name has a section of its own
std::pair<u32, u32> part_of(u32 a) { for (auto* all : {&objects, &fixed_parts}) if (auto o = all->upper_bound(a); o != all->begin() && a - (--o)->first < o->second) return *o; return {0, 0}; }

// An index that is made up can lead past the end of a table. What lies there is another variable, and a table of ours lies elsewhere. How long the table is, our
// object file says; the original's ends where its program names the next address. If both sides go past the end of the same table to the same place, only
// what comes before that is compared (upto). A test that only one side makes, or another index, shows as before; so does a table of ours that is too short, for
// the original then reads something in front of the next address it names.
// The same for a table among the local variables. Its place in the original's frame is not known, only that it holds the same as ours. A place outside of the original's
// whole frame is outside of the table, however long that is, and so is one behind the next variable whose address the original makes. For others, the first 16 bytes that the original has written behind the table show that it is
// no longer than ours: ours has to have written each of these words too, as often as the original has. Of a longer table they would be the next element, which ours lacks.
// Our compiler keeps a table that never changes among the constants, so then the other constants that ours has named by that time count too.
// nearer: the same inputs with an index that stays inside, the first, the last and one between.
size_t beyond_table(Machine& a, Machine& b, const Fn& fn, vector<Input>* nearer = nullptr) {
    struct Past { u32 at, size, by; bool local; vector<std::pair<u32, bool>> holds; std::map<u32, int> others; }; vector<Past> past; std::set<std::pair<u32, u32>> seen; size_t hit = ~0ull;
    const auto frame = frames.find(fn.b); Machine::Roots ra, rb; Machine c(b.in, true, fn.b, fn.sb, b.expand), d(a.in, false, fn.a, fn.sa, a.expand);
    auto written = [](Machine& m, u32 x) { return m.dirty(x) || m.dirty(x + 1) || m.dirty(x + 2) || m.dirty(x + 3); };
    // what the function has on its stack but for one variable: how often each word is there; all addresses of the stack are one
    auto count = [&](Machine& m, u32 at, u32 size) { std::map<u32, int> n; for (u32 x = STACK_TOP - 0x4000; x < STACK_TOP; x += 4) if (x - at >= size) if (auto q = m.pages.find(x >> 12); q != m.pages.end() && q->second && written(m, x)) { const u32 v = m.rd(x, 4); n[in_stack(v) ? STACK_TOP : v]++; } return n; };
    rb.told = [&](const Machine::Touch& t) {
        if (past.size() >= 64) return; Past p; p.local = t.local;
        if (t.local) { if (frame == frames.end()) return; auto o = std::find_if(frame->second.begin(), frame->second.end(), [&](auto& o) { return t.at - (STACK_TOP - o.first) < o.second; }); if (o == frame->second.end() || o->second < 8 || o->second > 4096 || o->first & 3) return; p.at = STACK_TOP - o->first; p.size = o->second; }
        else if (auto o = part_of(t.at); o.second) p.at = o.first, p.size = o.second; else return;
        p.by = t.a - p.at; if (p.by < p.size || !seen.insert({p.at, p.by}).second) return;
        if (t.local || lasting(p.at, p.size) && p.size >= 8 && p.size <= 4096) { for (u32 k = 0; k + 4 <= p.size; k += 4) p.holds.push_back({c.rd(p.at + k, 4), !t.local || written(c, p.at + k)}); p.others = count(c, p.at, p.size); }
        if (!t.local) { std::set<u32> all; for (u32 x : rb.named) if (auto o = part_of(x); o.second && o.first != p.at && o.second <= 4096 && all.insert(o.first).second) for (u32 k = 0; k + 4 <= o.second; k += 4) { const u32 v = c.rd(o.first + k, 4); p.others[v]++; } }
        past.push_back(std::move(p)); };
    c.local = b.local; c.bases = &rb; start(c, fn); c.run(fn.b); if (past.empty()) return hit;
    auto alike = [&](u32 x, u32 y) { return x == y || in_stack(x) && in_stack(y) || (image_at(x) || func_size.count(x)) && (image_at(y) || locals.count(y) || func_size.count(y)); };
    // the next address of a local variable that the original's code makes, seen from the end of this one: something else starts there
    vector<u32> made; for (u32 x = fn.a; x < fn.a + fn.sa; x += 4) if (const u32 w = d.fetch(x); w >> 26 == 14 && (w >> 16 & 31) == 1) made.push_back((u32)(s32)(int16_t)w);
    auto apart = [&](u32 at, u32 size, u32 a) { u32 next = STACK_TOP; for (u32 x : made) if (const u32 y = d.r[1] + x; y >= at + size) next = std::min(next, y); return a >= next || a < at && std::count(made.begin(), made.end(), at - d.r[1]); };
    auto within = [&](const Machine::Touch& t, u32 size) { if (!nearer || !t.by.whole()) return; const u32 step = std::max(std::abs(t.by.mul), 1); if (step > size) return; const u32 n = size / step;
        for (u32 i : std::set<u32>{0, n - 1, (u32)(mix(a.in.seed) % n)}) { Machine::Want w; w.edge = {0, 0}; if (!d.give(t.by, i * step, w, false, 0)) continue; Input z = a.in; z.mutate = false; if (w.more.empty()) z.set[w.key] = w.value; else for (auto& [k, v] : w.more) z.set[k] = v; nearer->push_back(z); } };
    ra.told = [&](const Machine::Touch& t) {
        if (hit == ~0ull) for (auto& p : past) { const u32 at = t.a - p.by; if (p.local && !t.local || t.at - at >= p.size) continue; bool good = true;
            if (t.local) { if (p.holds.empty() || d.pc - fn.a >= fn.sa) continue; if (at & 3 || at < d.r[1] || at + p.size > STACK_TOP) continue; int set = 0; for (u32 k = 0; k < p.holds.size() && good; k++) if (written(d, at + 4 * k) && p.holds[k].second) { set++; good = alike(d.rd(at + 4 * k, 4), p.holds[k].first); } if (!good || set < 2) continue; if (t.a < d.r[1] || t.a >= STACK_TOP || apart(at, p.size, t.a)) { hit = t.before; within(t, p.size); return; }
                const bool above = t.a >= at && t.a < at + 0x80000000; const u32 lo = above ? at + p.size : std::max({t.a & ~3, d.r[1] + 8, at - 16}), hi = above ? std::min({(t.a & ~3) + 4, STACK_TOP, at + p.size + 16}) : at; std::set<u32> here; for (u32 x = lo; x < hi; x += 4) if (written(d, x)) if (const u32 v = d.rd(x, 4); !Machine::never_set(v)) here.insert(in_stack(v) ? STACK_TOP : v);
                auto all = count(d, at, p.size); for (u32 v : here) if (all[v] > p.others[v]) good = false; }
            else { if (!std::binary_search(marks.begin(), marks.end(), at)) continue; auto next = std::lower_bound(marks.begin(), marks.end(), at + p.size); if (next == marks.end() || t.a >= at && t.a < *next) continue;
                if (at != p.at) { good = lasting(at, p.size) && lasting(p.at, p.size) && !((at | p.at) & 3); for (u32 k = 0; k < p.size && good; k += 4) good = k + 4 <= p.size ? alike(word_at(at + k), word_at(p.at + k)) : d.rd(at + k, p.size - k) == d.rd(p.at + k, p.size - k); } }
            if (good) { hit = t.before; within(t, p.size); return; } } };
    d.bases = &ra; d.ours = &c.calls; start(d, fn); d.run(fn.a); return hit; }

// Which instructions of a function can never run, whatever the input is: a data flow over its code, see docs/verification.md.
// For each register it keeps the range its value can be in and a name for that value. Two registers with the same name hold
// the same value, and what a branch says about a value holds for all of them until the value is made anew.
struct Flow {
    static constexpr s64 WORD = s64(1) << 32, HALF = s64(1) << 31;
    struct Range {
        s64 lo = -(HALF), hi = (HALF) - 1, ulo = 0, uhi = (WORD - 1); u32 may = ~0u;  // as a signed and as an unsigned number; the bits that can be 1
        bool operator==(const Range&) const = default;
        bool empty() const { return lo > hi || ulo > uhi; }
        static Range of(u32 v) { return Range{(s32)v, (s32)v, v, v, v}; }
        static Range upto(u32 a, u32 b) { Range r; r.ulo = a; r.uhi = b; return r.tidy(); }
        static Range between(s64 a, s64 b) { Range r; if (a < r.lo || b > r.hi) return r; r.lo = a; r.hi = b; return r.tidy(); }
        Range& tidy() {
            for (int k = 0; k < 2 && !empty(); k++) {
                uhi = std::min(uhi, (s64)may);
                if (lo >= 0) { ulo = std::max(ulo, lo); uhi = std::min(uhi, hi); } else if (hi < 0) { ulo = std::max(ulo, lo + (WORD)); uhi = std::min(uhi, hi + (WORD)); }
                if (uhi < HALF) { lo = std::max(lo, ulo); hi = std::min(hi, uhi); } else if (ulo >= HALF) { lo = std::max(lo, ulo - (WORD)); hi = std::min(hi, uhi - (WORD)); }
                }
            if (!empty() && uhi < (WORD - 1)) { u32 m = uhi; m |= m >> 1; m |= m >> 2; m |= m >> 4; m |= m >> 8; m |= m >> 16; may &= m; }
            return *this; }
        Range meet(const Range& o) const { Range r{std::max(lo, o.lo), std::min(hi, o.hi), std::max(ulo, o.ulo), std::min(uhi, o.uhi), may & o.may}; return r.tidy(); }
        Range join(const Range& o) const { return Range{std::min(lo, o.lo), std::max(hi, o.hi), std::min(ulo, o.ulo), std::max(uhi, o.uhi), may | o.may}; }
        bool one() const { return ulo == uhi; }
        Range nonzero() const { Range r = *this; if (!r.ulo) r.ulo = 1; if (!r.lo) r.lo = 1; if (!r.hi) r.hi = -1; return r.tidy(); } };
    struct Reg { u32 id = 0; Range r; bool operator==(const Reg&) const = default; };  // id 0: a value without a name
    struct Field { u8 kind = 0, can = 15; u8 mean[4] = {8, 4, 2, 1}; Reg a, b; bool operator==(const Field&) const = default; };  // 1 signed, 2 unsigned, 3 float; can: the outcomes that are possible (8 less, 4 greater, 2 equal, 1 not a number)
    struct Held { int size = 0; Reg v; bool operator==(const Held&) const = default; };  // what was last written to or read from a place; FLOAT is added to the size of a float
    struct State { bool there = false; Range ctr; std::map<std::pair<u32, u32>, Held> held;  /* by the name of an address and the distance from it: a write next to the same address leaves the others as they are, any other write ends it */ Reg g[32]; u32 f[32] = {}, mem = 0; Field c[8]; std::map<u32, Range> facts; std::map<u32, u8> order; std::map<u32, std::pair<double, double>> floats;  /* the range of a float */ bool operator==(const State&) const = default; };
    static constexpr int FLOAT = 32; enum { DEF = 1, JOIN, ENTRY, NUMBER, OPERATION, LOAD, FIXED, COMPARE };
    typedef std::array<u32, 5> Shape;
    std::map<Shape, u32> names; vector<Shape> shapes{{}}; vector<vector<u32>> parts{{}};  // parts: the definitions a name rests on

    const Machine& m; u32 lo, n; vector<u32> code; std::map<u64, State> at; std::set<u32> heads; std::map<u64, int> visits; bool lost = false; u32 marked = 0;  /* where our code is about to read a bool */ std::set<u32> reached;
    const std::set<u32>& expand; bool ours;

    u32 name(Shape s, std::initializer_list<u32> from = {}) {
        for (u32 x : from) if (!x) return 0;
        auto [q, fresh] = names.try_emplace(s, shapes.size()); if (!fresh) return q->second;
        vector<u32> p; if (s[0] <= ENTRY) p.push_back(q->second);
        for (u32 x : from) p.insert(p.end(), parts[x].begin(), parts[x].end());
        std::sort(p.begin(), p.end()); p.erase(std::unique(p.begin(), p.end()), p.end());
        if (p.size() > 8) { q->second = 0; return 0; }
        shapes.push_back(s); parts.push_back(p); { u64 b = 0; for (u32 x : p) b |= 1ull << (x * 0x9E3779B1u >> 26); bits.push_back(b); } return q->second; }
    u32 number(u32 v) { return name({NUMBER, v}); }
    vector<u64> bits{0};  // which definitions a name may rest on, as a quick test
    bool rests(u32 id, u32 on) const { return id && (bits[id] & bits[on]) && std::binary_search(parts[id].begin(), parts[id].end(), on); }
    // the value called `on` is about to be made anew: what still holds the old one loses its name
    void forget(State& s, u32 on) {
        effort += 100 + s.facts.size() + s.order.size() + s.floats.size() + s.held.size();
        for (int k = 0; k < 32; k++) { if (rests(s.g[k].id, on)) s.g[k].id = 0; if (rests(s.f[k], on)) s.f[k] = 0; }
        if (rests(s.mem, on)) s.mem = 0;
        std::erase_if(s.held, [&](auto& q) { return rests(q.first.first, on); }); for (auto& [k, h] : s.held) if (rests(h.v.id, on)) h.v.id = 0;
        for (auto& c : s.c) { if (rests(c.a.id, on)) c.a.id = 0; if (rests(c.b.id, on)) c.b.id = 0; }
        std::erase_if(s.facts, [&](auto& q) { return rests(q.first, on); }); std::erase_if(s.order, [&](auto& q) { return rests(q.first, on); }); std::erase_if(s.floats, [&](auto& q) { return rests(q.first, on); }); }
    u32 make(State& s, u32 pc, u32 reg) { const u32 id = name({DEF, pc, reg}); forget(s, id); return id; }
    void set(State& s, int d, Range r, u32 id, u32 pc) {
        if (r.empty()) r = {}; if (r.one()) id = number(r.ulo); else if (!id) id = make(s, pc, d);
        if (auto q = s.facts.find(id); q != s.facts.end()) if (Range x = r.meet(q->second); !x.empty()) r = x;
        s.g[d] = {id, r}; }
    void setf(State& s, int d, u32 id, u32 pc) { s.f[d] = id ? id : make(s, pc, 32 + d); }
    void learn(State& s, u32 id, const Range& r) {
        if (!id || shapes[id][0] == NUMBER) return; auto [q, fresh] = s.facts.try_emplace(id, r); if (!fresh) if (Range x = q->second.meet(r); !x.empty()) q->second = x;
        for (auto& [k, h] : s.held) if (h.v.id == id) if (Range x = h.v.r.meet(r); !x.empty()) h.v.r = x;
        for (auto& g : s.g) if (g.id == id) if (Range x = g.r.meet(r); !x.empty()) g.r = x;
        for (auto& c : s.c) for (Reg* g : {&c.a, &c.b}) if (g->id == id) if (Range x = g->r.meet(r); !x.empty()) g->r = x;
        // and what it was made from
        const Shape h = shapes[id]; if ((h[0] & 255) != OPERATION) return; const int k = h[0] >> 8;
        if (k == 1) { const s64 by = (s32)h[2]; Range b; if (r.lo - by >= b.lo && r.hi - by <= b.hi) learn(s, h[1], Range::between(r.lo - by, r.hi - by)); }
        else if (k == 2 && r.ulo > 0) learn(s, h[1], Range{}.nonzero());
        else if (k == 2 && !r.uhi) { Range b; b.may = ~Machine::rotl(h[3], (32 - h[2]) & 31); learn(s, h[1], b.tidy()); }
        else if ((k == 15 || k == 16) && r.meet(Range::of(0)).empty()) learn(s, h[1], Range{}.nonzero());
        else if (k == 9) { const Shape &sign = shapes[h[1]], &turned = shapes[h[2]]; if (sign[0] == (OPERATION | 17 << 8) && sign[2] == 31 && turned[0] == (OPERATION | 14 << 8) && ((turned[1] == sign[1] && turned[2] == h[1]) || (turned[2] == sign[1] && turned[1] == h[1]))) {  // |x|
                if (r.lo > 0) learn(s, sign[1], Range{}.nonzero()); if (r.lo >= 0 && r.hi < HALF - 1) learn(s, sign[1], Range::between(-r.hi, r.hi)); } } }
    // an address the function reads or writes through lies where the game has memory
    bool stops = false;  // it does so through null: the game never gets here
    void address(State& s, int reg) { if (!reg) { stops = true; return; } { Range r = s.g[reg].r.meet(Range::upto(0x00100000, 0xFFF00000)); if (r.empty()) stops = true; else { learn(s, s.g[reg].id, r); s.g[reg].r = r; } } }

    static u8 turned(u8 o) { return (o & 3) | (o & 8) >> 1 | (o & 4) << 1; }
    std::pair<double, double> value(const State& s, u32 id) const {
        if (auto q = s.floats.find(id); q != s.floats.end()) return q->second;
        if (id && shapes[id][0] == FIXED) { const u32 a = shapes[id][1], z = shapes[id][2]; auto word = [&](u32 p) { return const_cast<Machine&>(m).fetch(p); }; const double v = z == 8 ? u2d((u64)word(a) << 32 | word(a + 4)) : z == 4 ? u2f(word(a)) : NAN; if (!std::isnan(v)) return {v, v}; }
        return worked_out(s, id, 0); }
    // The range of a float from those of what it was made from. Ends that were worked out are moved outwards by more than any rounding.
    std::pair<double, double> worked_out(const State& s, u32 id, int deep) const {
        const std::pair<double, double> any{-INFINITY, INFINITY}; const Shape h = shapes[id]; if (!id || (h[0] & 255) != OPERATION || h[0] >> 8 < 64 || deep > 5) return any;
        auto of = [&](u32 x) { if (auto q = s.floats.find(x); q != s.floats.end()) return q->second; return shapes[x][0] == FIXED ? value(s, x) : worked_out(s, x, deep + 1); };
        auto out = [&](double lo, double hi) { if (std::isnan(lo) || std::isnan(hi)) return any; if (std::fabs(lo) > 3e38) lo = lo < 0 ? -INFINITY : 3e38; if (std::fabs(hi) > 3e38) hi = hi > 0 ? INFINITY : -3e38; return std::pair(lo == 0 ? lo : lo - std::fabs(lo) * 1e-6 - 1e-40, hi == 0 ? hi : hi + std::fabs(hi) * 1e-6 + 1e-40); };
        auto turned = [](std::pair<double, double> a) { return std::pair(-a.second, -a.first); };
        auto product = [&](u32 x, u32 y) { const auto a = of(x), b = of(y); double q[4] = {a.first * b.first, a.first * b.second, a.second * b.first, a.second * b.second}; for (double& v : q) if (std::isnan(v)) return x == y ? std::pair(0.0, (double)INFINITY) : any;
            double lo = *std::min_element(q, q + 4), hi = *std::max_element(q, q + 4); if (x == y) lo = std::max(lo, 0.0); return out(lo, hi); };
        if (h[0] >> 8 == 65) { const auto a = of(h[2]); switch (h[1]) { case 12: return out(a.first, a.second); case 40: return turned(a);
                case 264: case 136: { const double most = std::max(std::fabs(a.first), std::fabs(a.second)); std::pair<double, double> z{a.first > 0 ? a.first : a.second < 0 ? -a.second : 0, most}; return h[1] == 264 ? z : turned(z); } } return any; }
        const u32 A = h[2], B = h[3], C = h[4]; auto sum = [&](std::pair<double, double> a, std::pair<double, double> b) { return out(a.first + b.first, a.second + b.second); };
        switch (h[1] >> 1 & 31) { case 21: return sum(of(A), of(B)); case 20: return sum(of(A), turned(of(B))); case 25: return product(A, C);
            case 28: return sum(product(A, C), turned(of(B))); case 29: return sum(product(A, C), of(B)); case 30: return turned(sum(product(A, C), turned(of(B)))); case 31: return turned(sum(product(A, C), of(B)));
            case 23: {  // A >= 0 ? C : B, where A is often the difference of the two
                auto yes = of(C), no = of(B); const Shape& d = shapes[A]; if ((d[0] & 255) == OPERATION && d[0] >> 8 == 64 && (d[1] >> 1 & 31) == 20) { const auto p = of(d[2]), q = of(d[3]);  // p >= q, or p < q
                    if (C == d[2]) yes.first = std::max(yes.first, q.first); if (C == d[3]) yes.second = std::min(yes.second, p.second); if (B == d[2]) no.second = std::min(no.second, q.second); if (B == d[3]) no.first = std::max(no.first, p.first); }
                if (yes.first > yes.second) return no; if (no.first > no.second) return yes; return {std::min(yes.first, no.first), std::max(yes.second, no.second)}; } }
        return any; }
    static u8 outcomes(int kind, const Range& a, const Range& b) { const s64 al = kind == 1 ? a.lo : a.ulo, ah = kind == 1 ? a.hi : a.uhi, bl = kind == 1 ? b.lo : b.ulo, bh = kind == 1 ? b.hi : b.uhi;
        return (al < bh ? 8 : 0) | (ah > bl ? 4 : 0) | (al <= bh && bl <= ah && !a.meet(b).empty() ? 2 : 0); }
    Range from_facts(const State& s, u32 id) const { for (auto& g : s.g) if (g.id == id) return g.r; auto q = s.facts.find(id); return q != s.facts.end() ? q->second : Range{}; }
    void compare(State& s, int c, int kind, Reg a, Reg b) {
        Field& f = s.c[c]; f = {}; f.kind = kind; f.a = a; f.b = b; if (kind == 3) { auto [al, ah] = value(s, a.id); auto [bl, bh] = value(s, b.id); f.can = (al < bh ? 8 : 0) | (ah > bl ? 4 : 0) | (al <= bh && bl <= ah ? 2 : 0); } else f.can = outcomes(kind, a.r, b.r);  // runs that compare "not a number" do not count
        if (a.id && a.id == b.id) f.can &= 3;
        // two places at known distances from the same address: no object goes round the end of the memory
        if ((kind == 2 || kind == 1) && a.id && b.id && a.id != b.id) { auto split = [&](u32 id) { const Shape& h = shapes[id]; return h[0] == (OPERATION | 1 << 8) ? std::pair(h[1], (s32)h[2]) : std::pair(id, 0); }; const auto x = split(a.id), y = split(b.id);
            if (x.first == y.first && x.second != y.second) { f.can &= 13; if (Range base = from_facts(s, x.first); kind == 2 && base.ulo >= 0x00100000 && base.uhi <= 0xFFF00000 && std::abs(x.second) < 0x100000 && std::abs(y.second) < 0x100000) f.can &= x.second < y.second ? 8 : 4; } }
        if (kind < 3) if (auto q = s.order.find(name({COMPARE, (u32)(3 - kind), a.id, b.id}, {a.id, b.id})); q != s.order.end() && q->first) f.can &= q->second == 2 ? 2 : q->second & 2 ? 15 : 13;  // equal is equal, signed or not
        for (int turn : {0, 1}) if (auto q = s.order.find(name({COMPARE, (u32)kind, turn ? b.id : a.id, turn ? a.id : b.id}, {turn ? b.id : a.id, turn ? a.id : b.id})); q != s.order.end() && q->first) f.can &= turn ? turned(q->second) : q->second; }
    static Range below(const Range& a, const Range& b, int kind, u8 can) {  // what a can be when comparing it with b gives one of these
        Range r = a; const bool eq = can & 2;
        if (!(can & 4)) { if (kind == 1) r.hi = std::min(r.hi, b.hi - !eq); else r.uhi = std::min(r.uhi, b.uhi - !eq); }
        if (!(can & 8)) { if (kind == 1) r.lo = std::max(r.lo, b.lo + !eq); else r.ulo = std::max(r.ulo, b.ulo + !eq); }
        if (r.empty()) return r;
        if ((can & 15) == 2) return r.meet(b);
        if (!eq && b.one()) { if (b.ulo == 0) return r.nonzero(); if (r.lo == b.lo) r.lo++; if (r.hi == b.lo) r.hi--; if (r.ulo == b.ulo) r.ulo++; if (r.uhi == b.ulo) r.uhi--; }
        return r.tidy(); }
    // Two texts are compared word by word, and where the words differ letter by letter. If every constant text ends with the last
    // byte of a word, a difference is found before the texts end: x and y are such words, on a way where they are not equal.
    bool texts(const State& s, u32 x, u32 y) { for (int turn : {0, 1}) for (u32 kind : {1, 2}) if (auto q = s.order.find(name({COMPARE, kind, turn ? y : x, turn ? x : y}, {turn ? y : x, turn ? x : y})); q != s.order.end() && q->first && !(q->second & 2)) return words.count({std::min(x, y), std::max(x, y)}) && words[{std::min(x, y), std::max(x, y)}]; return false; }
    std::map<std::pair<u32, u32>, bool> words;
    u32 letter(u32 id, u32 rot) const { const Shape& h = shapes[id]; return id && h[0] == (OPERATION | 2 << 8) && h[2] == rot && h[3] == 0xFF ? h[1] : 0; }
    // the branch at pc goes this way: false if it cannot
    bool narrow(State& s, int bit, bool one) {
        Field& f = s.c[bit >> 2]; const u8 mean = f.mean[bit & 3]; if (!f.kind || !mean) return true;
        const u8 can = f.can & (one ? mean : ~mean); if (!can) return false; f.can = can; if (f.kind == 3) { note(s, f, can); auto [al, ah] = value(s, f.a.id); auto [bl, bh] = value(s, f.b.id);
            if (f.a.id && shapes[f.a.id][0] != FIXED && (can == 8 || can == 4 || can == 2 || can == 10 || can == 6)) s.floats[f.a.id] = {can & 8 ? al : std::max(al, bl), can & 4 ? ah : std::min(ah, bh)};
            if (f.b.id && shapes[f.b.id][0] != FIXED && (can == 8 || can == 4 || can == 2 || can == 10 || can == 6)) s.floats[f.b.id] = {can & 4 ? bl : std::max(al, bl), can & 8 ? bh : std::min(ah, bh)};
            return true; }
        if (can == 2 && f.b.r.one() && !f.b.r.ulo) for (u32 rot : {8, 16, 24}) if (const u32 x = letter(f.a.id, rot)) for (auto& [id, r] : s.facts) if (!r.uhi && shapes[id][0] == (OPERATION | 9 << 8)) { const u32 p = letter(shapes[id][1], rot), q = letter(shapes[id][2], rot); if (p && q && (p == x || q == x) && texts(s, p, q)) return false; }
        const Range a = below(f.a.r, f.b.r, f.kind, can), b = below(f.b.r, f.a.r, f.kind, turned(can)); if (a.empty() || b.empty()) return false;
        const Field was = f; note(s, was, can); f.a.r = a; f.b.r = b; learn(s, was.a.id, a); learn(s, was.b.id, b); return true; }
    void note(State& s, const Field& f, u8 can) { if (u32 id = name({COMPARE, f.kind, f.a.id, f.b.id}, {f.a.id, f.b.id})) { auto [q, fresh] = s.order.try_emplace(id, can); if (!fresh) q->second &= can; } }

    // The second flow keeps a state for each round of a loop: ways on which the counters hold different known numbers do not meet, up to ROUNDS of them.
    // A counter that has had more than most() values at a place no longer keeps ways apart there.
    bool split; vector<int> counters; std::map<vector<u32>, u32> rounds; std::map<u32, std::set<u32>> rounds_at; std::map<std::pair<u32, int>, std::set<u32>> values_at; size_t ROUNDS;
    // The memory of all states together, roughly. A flow that needs more is given up: several checks run at the same time.
    size_t room = 0; static constexpr size_t ROOM = 100000000; static size_t size_of(const State& s) { return sizeof(State) + 100 * (s.facts.size() + s.order.size() + s.floats.size() + s.held.size()); }
    u64 effort = 0; u64 effort_most() const { return ROUNDS > 1000 ? 40000000 : 400000000; }  // about one and two seconds: longer loops are only followed in small functions
    size_t most() const { return ROUNDS > 1000 ? 140 : 62; }
    u64 place(u32 pc, const State& s) { if (!split) return (u64)pc << 32; vector<u32> v; for (int k : counters) { Range r = k == 32 ? s.ctr : s.g[k].r; u32 base = 0;
            if (k < 32 && !r.one() && s.g[k].id) if (const Shape& h = shapes[s.g[k].id]; h[0] == (OPERATION | 1 << 8)) { base = h[1]; r = Range::of(h[2]); }  // so far from another address
            v.push_back(base); bool one = r.one(); if (one) { auto& had = values_at[{pc, k}]; if (!had.count((u32)r.ulo)) { if (had.size() >= most()) one = false; else had.insert((u32)r.ulo); } } v.push_back(one); v.push_back(one ? (u32)r.ulo : 0); }
        const u32 id = rounds.try_emplace(v, rounds.size() + 1).first->second; auto& had = rounds_at[pc]; if (!had.count(id)) { if (had.size() >= ROUNDS) return (u64)pc << 32; had.insert(id); } return (u64)pc << 32 | id; }
    std::set<s64> limits;  // the numbers the code compares with: a range that grows with every round stops there first
    s64 above(s64 v, s64 most) const { auto q = limits.lower_bound(v); return q == limits.end() || *q > most ? most : *q; }
    s64 under(s64 v, s64 least) const { auto q = limits.upper_bound(v); return q == limits.begin() || *--q < least ? least : *q; }
    void grow(Range& r, const Range& was, int visits) const { const Range all; const bool step = visits < 30;
        if (r.lo != was.lo) r.lo = was.lo >= 0 && r.lo >= 0 ? 0 : step ? under(r.lo, all.lo) : all.lo; if (r.hi != was.hi) r.hi = step ? above(r.hi, all.hi) : all.hi; if (r.ulo != was.ulo) r.ulo = 0; if (r.uhi != was.uhi) r.uhi = step ? above(r.uhi, all.uhi) : all.uhi; if (r.may != was.may) r.may = ~0u; }

    void enter(u32 pc, const State& from, u32 at_end) {  // control can get from here to pc
        next[at_end].insert(pc); if (pc < lo || pc >= lo + n || lost) return; const u64 here = place(pc, from); effort += size_of(from) / 4;
        if (!at.count(here)) { room += size_of(from); if (room + 200 * shapes.size() > ROOM) { lost = true; return; } }
        State& to = at[here];
        if (!to.there && split) { to = from; to.there = true; for (int k = 0; k < 65; k++) { auto id = [&]() -> u32& { return k < 32 ? to.g[k].id : k < 64 ? to.f[k - 32] : to.mem; }; const u32 own = name({JOIN, pc, (u32)k}); if (id() == own || id() && !rests(id(), own)) continue; forget(to, own); id() = own; }
            todo.insert(here); return; }
        if (!to.there) { to = from; to.there = true; for (int k = 0; k < 65; k++) { u32& id = k < 32 ? to.g[k].id : k < 64 ? to.f[k - 32] : to.mem; const u32 own = name({JOIN, pc, (u32)k}); if (id != own && rests(id, own)) id = 0; if (!id) id = own; }
            todo.insert(here); return; }
        State s = from, t = to, old = to, came = from; auto id = [](State& x, int k) -> u32& { return k < 32 ? x.g[k].id : k < 64 ? x.f[k - 32] : x.mem; };
        for (bool more = true; more;) { more = false; for (int k = 0; k < 65; k++) { u32 &a = id(t, k), &b = id(s, k); const u32 own = name({JOIN, pc, (u32)k}); if (a == b && a) continue; if (a != own) { if (split) forget(t, own); a = own; more = true; } if (b != own) { forget(s, own); b = own; more = true; } } }
        const int times = ++visits[here]; const bool wide = times > 6;
        // what was known about two values, or a float, on both ways is known about the new name too
        vector<std::tuple<u32, u8, u8>> both; for (auto& [key, can] : to.order) { const Shape h = shapes[key]; for (int i = 0; i < 64; i++) if (id(old, i) == h[2]) for (int j = 0; j < 64; j++) if (id(old, j) == h[3]) {
            const u32 x = id(came, i), y = id(came, j); auto q = came.order.find(name({COMPARE, h[1], x, y}, {x, y})); if (q == came.order.end() || !q->first) continue;
            const u32 a = id(t, i), b = id(t, j); if (const u32 made = name({COMPARE, h[1], a, b}, {a, b})) { both.push_back({made, can, q->second}); auto pair = [](u32 p, u32 q) { return std::pair(std::min(p, q), std::max(p, q)); }; auto u = words.find(pair(h[2], h[3])), v = words.find(pair(x, y)); if (u != words.end() && v != words.end()) { auto [w, fresh] = words.try_emplace(pair(a, b), u->second && v->second); if (w->second && !(u->second && v->second)) { w->second = false; lost |= !fresh; } } } } }
        for (auto [key, x, y] : both) { t.order.try_emplace(key, x); s.order.try_emplace(key, y); }
        for (int k = 32; k < 64; k++) if (id(t, k) != id(old, k) || id(s, k) != id(came, k)) { const auto x = value(old, id(old, k)), y = value(came, id(came, k)); if (std::min(x.first, y.first) > -INFINITY || std::max(x.second, y.second) < INFINITY) { t.floats[id(t, k)] = x; s.floats[id(t, k)] = y; } }
        for (int k = 0; k < 32; k++) { const Range was = t.g[k].r; Range& r = t.g[k].r; r = was.join(s.g[k].r); if (wide) grow(r, was, times); }
        { const Range was = t.ctr; t.ctr = was.join(s.ctr); if (wide) grow(t.ctr, was, times); }
        for (int k = 0; k < 8; k++) { Field &a = t.c[k], &b = s.c[k]; if (a.kind != b.kind || memcmp(a.mean, b.mean, 4)) { a = {}; continue; } a.can |= b.can; for (auto [x, y] : {std::pair(&a.a, &b.a), std::pair(&a.b, &b.b)}) { if (x->id != y->id) x->id = 0; const Range was = x->r; x->r = was.join(y->r); if (wide && !(x->r == was)) x->r = {}; } }
        std::erase_if(t.held, [&](auto& q) { auto o = s.held.find(q.first); if (o == s.held.end() || o->second.size != q.second.size) return true; Reg &a = q.second.v, &b = o->second.v; const Range was = a.r; if (a.id != b.id) a.id = 0; a.r = was.join(b.r); return wide && !(a.r == was) || !a.id && a.r == Range{}; });
        std::erase_if(t.facts, [&](auto& q) { auto o = s.facts.find(q.first); if (o == s.facts.end()) return true; Range r = q.second.join(o->second); if (wide && !(r == q.second)) return true; q.second = r; return false; });
        std::erase_if(t.order, [&](auto& q) { auto o = s.order.find(q.first); if (o == s.order.end()) return true; q.second |= o->second; return q.second == 15; });
        std::erase_if(t.floats, [&](auto& q) { auto o = s.floats.find(q.first); if (o == s.floats.end()) return true; const auto was = q.second; q.second = {std::min(was.first, o->second.first), std::max(was.second, o->second.second)}; return wide && was != q.second; });
        if (!(t == to)) { to = std::move(t); todo.insert(here); } }
    std::set<u64> todo; std::set<u32> nowhere, passed; std::map<u32, std::set<u32>> next;  // where control can go from the end of a block

    static u32 changed(u32 i) {  // the registers an instruction changes, for those step() below does not follow one by one
        const int op = i >> 26, D = i >> 21 & 31, A = i >> 16 & 31; const u32 d = 1u << D, a = 1u << A;
        if (op == 46) return ~0u << D; if (op == 7 || op == 8 || (op >= 12 && op < 16) || op == 32 || op == 34 || op == 40 || op == 42) return d; if (op == 33 || op == 35 || op == 41 || op == 43) return d | a;
        if (op >= 20 && op < 30) return a; if (op == 37 || op == 39 || op == 45 || op == 49 || op == 51 || op == 53 || op == 55 || op == 57 || op == 61) return a;
        if (op == 31) { const int x = i >> 1 & 1023; if (x == 597) { u32 c = 0; const int bytes = i >> 11 & 31 ? i >> 11 & 31 : 32; for (int k = 0; k < (bytes + 3) / 4; k++) c |= 1u << (D + k & 31); return c; } if (x == 533) return ~0u; if (x == 0 || x == 32 || x == 144 || x == 467 || x == 278) return 0;
            switch (x & 511) { case 491: case 459: case 75: case 11: case 138: case 136: case 202: case 200: case 234: case 232: return d; } switch (x) { case 339: case 19: case 371: case 20: case 534: case 790: return d; case 124: case 60: case 284: case 412: case 476: case 24: case 536: case 792: return a; } return d | a; } if (op == 4) return a; return 0; }
    void anew(State& s, u32 regs, u32 pc) { for (int k = 0; k < 32; k++) if (regs >> k & 1) set(s, k, {}, 0, pc); }

    u32 arithmetic(const State& s, u32 w) {  // the name of a sum, product or choice of floats
        const int y = w >> 1 & 31; const u32 none = number(0), A = s.f[w >> 16 & 31], B = y == 25 ? none : s.f[w >> 11 & 31], C = y == 25 || y == 23 || y >= 28 ? s.f[w >> 6 & 31] : none; return name({OPERATION | 64 << 8, w & 0xFC00003F, A, B, C}, {A, B, C}); }
    void step(State& s, u32 pc) {
        const u32 w = code[(pc - lo) / 4]; const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, B = w >> 11 & 31, x = w >> 1 & 1023; const s32 imm = (int16_t)w; const u32 ui = w & 0xFFFF;
        const Reg none{number(0), Range::of(0)}, a = s.g[A], b = s.g[B], d = s.g[D]; const Reg a0 = A ? a : none;
        auto zero = [&](int reg) { compare(s, 0, 1, s.g[reg], none); };
        auto oper = [&](u32 k, u32 p, u32 q = 0, u32 r = 0) { return name({OPERATION | k << 8, p, q, r}, {p}); };
        auto oper2 = [&](u32 k, u32 p, u32 q) { return name({OPERATION | k << 8, p, q}, {p, q}); };
        auto plus = [&](const Reg& p, const Reg& q) { Range r; Range u; if (p.r.lo + q.r.lo >= r.lo && p.r.hi + q.r.hi <= r.hi) r = Range::between(p.r.lo + q.r.lo, p.r.hi + q.r.hi);
            if (p.r.uhi + q.r.uhi <= (WORD - 1)) u = Range::upto(p.r.ulo + q.r.ulo, p.r.uhi + q.r.uhi); else if (q.r.one() && q.r.lo < 0 && p.r.ulo + q.r.lo >= 0) u = Range::upto(p.r.ulo + q.r.lo, p.r.uhi + q.r.lo); Range z = r.meet(u); return z.empty() ? Range{} : z; };
        auto minus = [&](const Reg& p, const Reg& q) { Range r = Range::between(p.r.lo - q.r.hi, p.r.hi - q.r.lo); if (p.r.ulo >= q.r.uhi) { Range z = r.meet(Range::upto(p.r.ulo - q.r.uhi, p.r.uhi - q.r.ulo)); if (!z.empty()) r = z; } return r; };
        auto add = [&](const Reg& p, u32 k) { Reg q{number(k), Range::of(k)}; u32 base = p.id, more = k; if (base && shapes[base][0] == (OPERATION | 1 << 8)) { more += shapes[base][2]; base = shapes[base][1]; } const Range r = plus(p, q); return Reg{r.one() ? number(r.ulo) : !more ? base : oper(1, base, more), r}; };
        auto rotate = [&](const Reg& p, int rot, int mb, int me) { const u32 mask = Machine::mask(mb, me); Range r; r.may = Machine::rotl(p.r.may, rot) & mask;
            if (p.r.one()) return Reg{0, Range::of(Machine::rotl(p.r.ulo, rot) & mask)};
            if (!rot && !(p.r.may & ~mask)) return p;
            if (me == 31 && rot && mb >= 32 - rot) { const Range q = Range::upto(p.r.ulo >> (32 - rot), p.r.uhi >> (32 - rot)); if (q.uhi <= mask) r = r.meet(q); }
            else if (!mb && me == 31 - rot && p.r.uhi << rot <= (WORD - 1)) r = r.meet(Range::upto(p.r.ulo << rot, p.r.uhi << rot));
            r.tidy(); return Reg{oper(2, p.id, rot, mask), r}; };
        auto put = [&](int to, const Reg& v) { set(s, to, v.r, v.id, pc); };
        auto read = [&](const Reg& where, int size, bool sx) {  // the name of what is read
            if (where.r.one()) if (lasting(where.r.ulo, size)) return name({FIXED, (u32)where.r.ulo, (u32)size, sx});
            return name({LOAD, where.id, s.mem, (u32)size, sx}, {where.id, s.mem}); };
        auto spot = [&](const Reg& p) { if (p.r.one()) return std::pair(number(0), (u32)p.r.ulo); if (p.id && shapes[p.id][0] == (OPERATION | 1 << 8)) return std::pair(shapes[p.id][1], shapes[p.id][2]); return std::pair(p.id, 0u); };
        auto byte = [&](const Reg& where) { return marked && where.id == marked ? 1 : 255; };
        auto loaded = [&](const Reg& where, int size, bool sx) { const u32 id = read(where, size, sx);
            if (auto q = s.held.find(spot(where)); q != s.held.end() && q->second.size == size && (!sx || q->second.v.r.uhi < 32768)) return q->second.v;
            if (id && shapes[id][0] == FIXED) { u32 v = 0; const u32 p = where.r.ulo; for (int k = 0; k < size; k++) v = v << 8 | (const_cast<Machine&>(m).fetch((p + k) & ~3) >> (24 - 8 * ((p + k) & 3)) & 0xFF); return Reg{0, Range::of(sx && size == 2 ? (u32)(s32)(int16_t)v : v)}; }
            return Reg{id, size == 4 ? Range{} : sx ? Range::between(-32768, 32767) : Range::upto(0, size == 1 ? byte(where) : 65535)}; };
        auto written = [&] { s.mem = make(s, pc, 64); s.held.clear(); marked = 0; };
        auto single = [&](u32 id) { const Shape& h = shapes[id]; const bool is = h[0] == (OPERATION | 64 << 8) && h[1] >> 26 == 59 || h[0] == LOAD && h[3] == 4 || h[0] == FIXED && h[2] == 4 || h[0] == (OPERATION | 65 << 8) && h[1] == 12; return is ? id : name({OPERATION | 65 << 8, 12, id}, {id}); };  // as it is in memory
        auto stored = [&](const Reg& where, int size, const Reg* v, u32 real = 0) { const auto at = spot(where); auto keep = std::move(s.held); written(); if (!at.first) return;  // (the name of the memory is made anew: what rests on it is gone from s.held only if it is put back)
            for (auto& [k, h] : keep) if (k.first == at.first && (s32)(k.second - at.second) >= size || k.first == at.first && (s32)(at.second - k.second) >= (h.size & 31)) { const u32 on = s.mem; if (rests(k.first, on)) continue; if (rests(h.v.id, on)) h.v.id = 0; s.held[k] = h; }
            if (v && !rests(at.first, s.mem)) { Reg x = size == 4 ? *v : rotate(*v, 0, 32 - 8 * size, 31); if (rests(x.id, s.mem)) x.id = 0; s.held[at] = {size, x}; }
            if (real && !rests(at.first, s.mem) && !rests(real, s.mem)) s.held[at] = {FLOAT + 4, Reg{real, {}}}; };
        if (op == 31 && x == 278) { marked = ours && !A ? b.id : 0; return; }
        switch (op) {
        case 7: { Range r; const s64 p = a.r.lo * imm, q = a.r.hi * imm; r = Range::between(std::min(p, q), std::max(p, q)); put(D, {oper(3, a.id, imm), r}); return; }
        case 8: put(D, {oper(4, a.id, imm), minus({0, Range::of(imm)}, a)}); return;
        case 10: compare(s, D >> 2, 2, a, {number(ui), Range::of(ui)}); return;
        case 11: compare(s, D >> 2, 1, a, {number(imm), Range::of(imm)}); return;
        case 12: case 13: put(D, add(a, imm)); if (op == 13) zero(D); return;
        case 14: case 15: put(D, add(a0, op == 14 ? imm : ui << 16)); return;
        case 21: put(A, rotate(d, B, w >> 6 & 31, w >> 1 & 31)); if (w & 1) zero(A); return;
        case 24: case 25: { const u32 k = op == 24 ? ui : ui << 16; Range r; r.may = d.r.may | k; r.ulo = std::max(d.r.ulo, (s64)k); r.tidy(); put(A, !k ? d : d.r.one() ? Reg{0, Range::of(d.r.ulo | k)} : Reg{oper(5, d.id, k), r}); return; }
        case 26: case 27: { const u32 k = op == 26 ? ui : ui << 16; Range r; r.may = d.r.may | k; r.tidy(); put(A, d.r.one() ? Reg{0, Range::of(d.r.ulo ^ k)} : Reg{oper(6, d.id, k), r}); return; }
        case 28: case 29: { const u32 k = op == 28 ? ui : ui << 16; Range r; r.may = d.r.may & k; r.tidy(); put(A, d.r.one() ? Reg{0, Range::of(d.r.ulo & k)} : !(d.r.may & ~k) ? d : Reg{oper(2, d.id, 0, k), r}); zero(A); return; }
        case 32: case 33: case 34: case 35: case 40: case 41: case 42: case 43: { address(s, A); const Reg where = add(A ? s.g[A] : none, imm); const int size = op < 34 ? 4 : op < 36 ? 1 : 2; const bool sx = op >= 42; if (op & 1) put(A, where);
            const auto at = spot(where); put(D, loaded(where, size, sx)); if (!sx && s.g[D].id && at.first && !rests(at.first, s.g[D].id)) s.held.try_emplace(at, Held{size, s.g[D]}); return; }
        case 48: case 49: case 50: case 51: { address(s, A); const Reg where = add(A ? s.g[A] : none, imm); if (op & 1) put(A, where);
            const auto at = spot(where); if (op < 50) if (auto q = s.held.find(at); q != s.held.end() && q->second.size == FLOAT + 4 && q->second.v.id) { s.f[D] = q->second.v.id; return; }
            setf(s, D, read(where, op < 50 ? 4 : 8, true), pc); if (op < 50 && s.f[D] && at.first && !rests(at.first, s.f[D])) s.held.try_emplace(at, Held{FLOAT + 4, Reg{s.f[D], {}}}); return; }
        case 36: case 37: case 38: case 39: case 44: case 45: case 47: case 52: case 53: case 54: case 55: { address(s, A); const int size = op == 38 || op == 39 ? 1 : op == 44 || op == 45 ? 2 : op == 54 || op == 55 ? 8 : 4; if (op == 47) written(); else stored(add(A ? s.g[A] : none, imm), size, op < 47 ? &d : nullptr, op == 52 || op == 53 ? single(s.f[D]) : 0); if (op & 1 && op != 47) put(A, add(s.g[A], imm)); return; }
        case 46: { address(s, A); anew(s, ~0u << D, pc); return; }
        case 56: case 57: address(s, A); setf(s, D, 0, pc); if (op == 57) anew(s, 1u << A, pc); return;
        case 60: case 61: address(s, A); written(); if (op == 61) anew(s, 1u << A, pc); return;
        case 4: written(); setf(s, D, 0, pc); if (x == 0 || x == 32 || x == 64 || x == 96) s.c[D >> 2] = {}; else anew(s, 1u << A, pc); return;
        case 59: setf(s, D, arithmetic(s, w), pc); return;
        case 63: if (x == 0 || x == 32) { compare(s, D >> 2, 3, {s.f[A], {}}, {s.f[B], {}}); return; } if (x == 72) { s.f[D] = s.f[B]; return; } if (x == 711 || x == 134) return; if (const int y = x & 31; y == 18 || y == 20 || y == 21 || y == 23 || y == 25 || y >= 28) { setf(s, D, arithmetic(s, w), pc); return; } setf(s, D, x == 12 || x == 40 || x == 264 || x == 136 ? name({OPERATION | 65 << 8, (u32)x, s.f[B]}, {s.f[B]}) : 0, pc); return;
        case 19: if (x == 150) return; if (x == 0) { s.c[D >> 2] = s.c[A >> 2]; return; } if (x == 16 || x == 528) return;
            { Field& f = s.c[D >> 2]; const u8 l = f.mean[A & 3], o = f.mean[B & 3]; const bool own = A >> 2 == D >> 2 && B >> 2 == D >> 2 && f.kind && l && o; u8 v = !own ? 0 : x == 449 ? l | o : x == 33 ? 15 & ~(l | o) : 0; f.mean[D & 3] = v; } return;
        case 20: anew(s, 1u << A, pc); if (w & 1) zero(A); return;
        case 23: put(A, {oper2(7, d.id, b.id), {}}); if (w & 1) zero(A); return;
        case 31: { const bool rc = w & 1; auto dst = [&](const Reg& v) { put(D, v); if (rc) zero(D); }; auto dsa = [&](const Reg& v) { put(A, v); if (rc) zero(A); };
            auto last = [&](u32 p, u32 q) {  // the difference of the last letters of two words whose others are equal
                const u32 one = letter(p, 0), two = letter(q, 0); if (!one || !two || !texts(s, one, two)) return false;
                for (u32 rot : {8, 16, 24}) { bool equal = false; for (auto& [id, r] : s.facts) if (!r.uhi && shapes[id][0] == (OPERATION | 9 << 8) && letter(shapes[id][1], rot) == one && letter(shapes[id][2], rot) == two) equal = true; if (!equal) return false; }
                return true; };
            auto indexed = [&] { return Reg{A ? oper2(8, std::min(a.id, b.id), std::max(a.id, b.id)) : b.id, plus(a0, b)}; };
            switch (x) {
            case 0: case 32: compare(s, D >> 2, x ? 2 : 1, a, b); if (a.id && b.id) { auto [q, fresh] = words.try_emplace({std::min(a.id, b.id), std::max(a.id, b.id)}, true); if (q->second && !(Machine::at_end.count(pc) && !Machine::ragged.count(pc))) { q->second = false; lost |= !fresh; } } return;
            case 266: case 10: dst(b.r.one() ? add(a, b.r.ulo) : a.r.one() ? add(b, a.r.ulo) : Reg{a.id && b.id ? oper2(8, std::min(a.id, b.id), std::max(a.id, b.id)) : 0, plus(a, b)}); return;
            case 40: case 8: dst(a.r.one() ? add(b, -(u32)a.r.ulo) : Reg{a.id == b.id && a.id ? number(0) : oper2(9, a.id, b.id), a.id == b.id && a.id ? Range::of(0) : last(a.id, b.id) ? minus(b, a).nonzero() : minus(b, a)}); return;
            case 104: dst({oper(10, a.id), minus(none, a)}); return;
            case 235: { Range r; s64 q[4] = {a.r.lo * b.r.lo, a.r.lo * b.r.hi, a.r.hi * b.r.lo, a.r.hi * b.r.hi}; r = Range::between(*std::min_element(q, q + 4), *std::max_element(q, q + 4)); dst({oper2(11, a.id, b.id), r}); return; }
            case 444: if (D == B) { dsa(d); return; } { Range r; r.may = d.r.may | b.r.may; r.ulo = std::max(d.r.ulo, b.r.ulo); r.tidy(); dsa({oper2(12, d.id, b.id), r}); return; }
            case 28: { Range r; r.may = d.r.may & b.r.may; r.tidy(); dsa({oper2(13, d.id, b.id), r}); return; }
            case 316: { Range r; r.may = d.r.may | b.r.may; r.tidy(); dsa({oper2(14, d.id, b.id), r}); return; }
            case 922: dsa(d.r.lo >= -32768 && d.r.hi <= 32767 ? d : Reg{oper(15, d.id), Range::between(-32768, 32767)}); return; case 954: dsa(d.r.lo >= -128 && d.r.hi <= 127 ? d : Reg{oper(16, d.id), Range::between(-128, 127)}); return;
            case 824: dsa({oper(17, d.id, B), Range::between(d.r.lo >> B, d.r.hi >> B)}); return; case 26: dsa({oper(18, d.id), Range::upto(d.r.uhi ? __builtin_clz((u32)d.r.uhi) : 32, d.r.ulo ? __builtin_clz((u32)d.r.ulo) : 32)}); return;
            case 23: case 55: case 87: case 119: case 279: case 311: case 343: case 375: { const Reg where = indexed(); const int size = x < 64 ? 4 : x < 128 ? 1 : 2; const bool sx = x >= 343; if (!A && B) address(s, B); if (x & 32) put(A, where);
                put(D, loaded(where, size, sx)); return; }
            case 535: case 567: case 599: case 631: { const Reg where = indexed(); if (x & 32) put(A, where); setf(s, D, read(where, x < 599 ? 4 : 8, true), pc); return; }
            case 151: case 183: case 215: case 247: case 407: case 439: case 663: case 695: case 727: case 759: case 983: case 662: case 918: case 725: case 1014: written(); if (x & 32 && x != 1014) put(A, indexed()); return;
            case 150: written(); s.c[0] = {}; return; case 144: for (int k = 0; k < 8; k++) if (w >> 12 & 0x80 >> k) s.c[k] = {}; return;
            case 467: if ((w >> 11 & 0x3FF) == 0x120) s.ctr = d.r; return; case 54: case 86: case 246: case 470: case 598: case 854: case 982: case 4: return;
            default: anew(s, changed(w), pc); if (rc) { s.c[0] = {}; } return; } }
        default: anew(s, changed(w), pc); return; } }

    static u32 helper_changes(u32 t, const Machine& m) { u32 c = 0; for (int k = 0; k < 80; k++, t += 4) { const u32 i = const_cast<Machine&>(m).fetch(t); if (i == 0x4E800020) return c; if ((i & 0xFC000001) == 0x48000000) { t += ((s32)(i << 6) >> 6 & ~3) - 4; continue; } c |= changed(i); } return ~0u; }
    void call(State& s, u32 pc, u32 target) {  // 0: through a pointer
        marked = 0; s.ctr = {};
        if (target && helper(target)) { anew(s, helper_changes(target, m), pc); for (int k = 0; k < 32; k++) setf(s, k, 0, pc); s.mem = make(s, pc, 64); s.held.clear(); return; }
        const Reg first = s.g[3]; anew(s, 0x1FF9, pc); for (int k = 0; k < 14; k++) setf(s, k, 0, pc); s.mem = make(s, pc, 64); s.held.clear(); for (int k : {0, 1, 5, 6, 7}) s.c[k] = {};
        if (auto q = alias.find(target); q != alias.end()) target = q->second; if (!target || expand.count(target) || builtins.count(target)) return;
        auto q = sigs.find(target); if (q == sigs.end()) return;
        if (q->second.back == 5 && first.r.ulo > 0) { s.g[3].r = first.r; return; }  // a constructor returns its object
        if (q->second.back != 0 && q->second.back != 3) return;
        const Range r = small(q->second.less); s.g[3].r = r; }
    static Range small(int less) { switch (less) { case 1: return Range::upto(0, 1); case 2: return Range::between(-128, 127); case 3: return Range::upto(0, 255); case 4: return Range::between(-32768, 32767); case 5: return Range::upto(0, 65535); } return {}; }

    void block(u64 where) {
        u32 pc = where >> 32; State s = at[where]; marked = 0;
        for (;; pc += 4) {
            if (pc >= lo + n) return; reached.insert(pc); const u32 w = code[(pc - lo) / 4]; const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31, x = w >> 1 & 1023;
            if (op == 18) { const u32 t = (w & 2 ? 0 : pc) + ((s32)(w << 6) >> 6 & ~3); if (t < lo || t >= lo + n) give(t, s); if (w & 1) call(s, pc, t); else { enter(t, s, pc); return; } }
            else if (op == 16 || (op == 19 && (x == 16 || x == 528))) {
                const bool always = D & 16, counts = !(D & 4); State go; bool can = true, on = true;
                if (counts) { Range& c = s.ctr; if (c.one()) c = Range::of((u32)c.ulo - 1); else c = c.ulo ? Range::upto(c.ulo - 1, c.uhi - 1) : Range{}; }
                go = s; if (counts) { const bool none = s.ctr.ulo == 0, more = s.ctr.uhi > 0; can = D & 2 ? none : more; on = !always || (D & 2 ? more : none); go.ctr = D & 2 ? Range::of(0) : s.ctr.nonzero(); }
                if (!always && can) can = narrow(go, A, D & 8);
                if (can) { if (w & 1) { call(go, pc, op == 16 ? (w & 2 ? 0 : pc) + (int16_t)(w & 0xFFFC) : 0); enter(pc + 4, go, pc); } else if (op == 16) enter((w & 2 ? 0 : pc) + (int16_t)(w & 0xFFFC), go, pc);
                    else if (x == 528) { u32 t = pc + 4; while (t < lo + n && code[(t - lo) / 4] >> 26 == 18 && !(code[(t - lo) / 4] & 1)) { enter(t, go, pc); t += 4; } if (t == pc + 4) lost = true; } }
                if (always && !counts || !on) return; if (counts && always) s.ctr = D & 2 ? s.ctr.nonzero() : Range::of(0);
                if (!always && !counts && !narrow(s, A, !(D & 8))) return; }
            else { stops = false; step(s, pc); if (stops) { nowhere.insert(pc); return; } if (split) passed.insert(pc); else nowhere.erase(pc); }  // a later round knows less: it may get past here
            if (heads.count(pc + 4)) { enter(pc + 4, s, pc); return; } if (op == 16) next[pc].insert(pc + 4); } }

    // What the arguments of a part can be: the ranges at all calls of it, for a part that is called from this function only
    struct Given { bool any = false; std::array<Range, 8> r; std::array<std::pair<double, double>, 8> f; }; std::map<u32, Given> gave;
    void give(u32 t, State& s) { auto q = single.find(t); if (q == single.end() || q->second != lo) return; Given& g = gave[t];
        for (int k = 0; k < 8; k++) { const auto v = value(s, s.f[k + 1]); g.r[k] = g.any ? g.r[k].join(s.g[k + 3].r) : s.g[k + 3].r; g.f[k] = g.any ? std::pair(std::min(g.f[k].first, v.first), std::max(g.f[k].second, v.second)) : v; }
        g.any = true; }

    // args: as for start(); empty for a part of a function, about which only `from` is known, if anything
    Flow(const Machine& m, u32 lo, u32 n, const std::set<u32>& expand, bool ours, const std::string& args, bool object, const Given* from, u32 flag = 0, size_t rounds = 0) : m(m), lo(lo), n(n), expand(expand), ours(ours), split(rounds > 0), ROUNDS(rounds) {
        for (u32 p = lo; p < lo + n; p += 4) { const u32 w = const_cast<Machine&>(m).fetch(p); code.push_back(w); if (w >> 26 == 18 && !(w & 1)) heads.insert((w & 2 ? 0 : p) + ((s32)(w << 6) >> 6 & ~3)); if (w >> 26 == 16) heads.insert((w & 2 ? 0 : p) + (int16_t)(w & 0xFFFC)); if ((w & 0xFC0007FF) == 0x4C000420) for (u32 q = p + 4; q < lo + n && const_cast<Machine&>(m).fetch(q) >> 26 == 18; q += 4) heads.insert(q); }
        {   u32 up = 0, from[32] = {}, given = 0, asked = 0; bool counts = false;  // counters: r = r + 1, also by way of other registers and with the number cut to a byte or half word on the way
            for (u32 w : code) { const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31; const int x = w >> 1 & 1023; if ((op == 12 || op == 13 || op == 14) && A && std::abs((int16_t)w) <= 64) from[D] |= 1u << A; if (op == 31 && (x == 922 || x == 954 || x == 444 && D == (int)(w >> 11 & 31)) || op == 21 && !(w >> 11 & 31) && (w >> 1 & 31) == 31) from[A] |= 1u << D; if (op == 16 && !(D & 4)) counts = true; if (op == 14 && !A) given |= 1u << D; if (op == 10 || op == 11) asked |= 1u << A;
                if (op == 10 || op == 11) for (int k = -1; k <= 1; k++) limits.insert((op == 10 ? (s64)(w & 0xFFFF) : (s64)(int16_t)w) + k); }
            for (int k = 0; k < 32; k++) for (int d = 0; d < 32; d++) if (from[d] >> k & 1) from[d] |= from[k]; for (int k = 0; k < 32; k++) if (k != 1 && from[k] >> k & 1) up |= 1u << k; up |= given & asked;  // and what is set to a number in one place and compared with one in another
            for (int k = 0; k < 32; k++) if (up >> k & 1) counters.push_back(k); if (counts) counters.push_back(32); if (counters.empty()) this->split = false; }
        State s; s.there = true; for (u32 k = 0; k < 32; k++) { s.g[k].id = name({ENTRY, k}); s.f[k] = name({ENTRY, 32 + k}); } s.mem = name({ENTRY, 64});
        s.g[1].r = Range::upto(0x00100000, 0xFFF00000); int g = 3;
        for (char c : args) { if (c == 'f' || c == 'd') continue; if (c == 'l') { g += !(g & 1); g += 2; continue; } if (g > 10) break; if (c == 'r' || c == 'y' || c == 't') s.g[g].r = Range::upto(0x00100000, 0xFFF00000); else if (auto k = std::string("bcCsS").find(c); k != std::string::npos) s.g[g].r = small(k + 1); g++; }
        if (object) s.g[3].r = Range::upto(0x00100000, 0xFFF00000);
        if (from && from->any) for (int k = 0; k < 8; k++) { if (s.g[k + 3].r = from->r[k]; from->r[k].one()) s.g[k + 3].id = number(from->r[k].ulo); if (from->f[k].first > -INFINITY || from->f[k].second < INFINITY) s.floats[s.f[k + 1]] = from->f[k]; }
        if (flag) s.g[4] = {number(flag), Range::of(flag)};  // the hidden argument of a destructor
        for (auto& g : s.g) if (g.id && !(g.r == Range{})) s.facts[g.id] = g.r;
        at[(u64)lo << 32] = s; todo.insert((u64)lo << 32); heads.insert(lo);
        for (int k = 0; !todo.empty() && !lost; k++) { if (k > 40000 || this->split && effort > effort_most()) lost = true; const u64 where = *todo.begin(); todo.erase(todo.begin()); block(where); }
        at.clear(); if (lost) { reached.clear(); nowhere.clear(); gave.clear(); return; }
        for (u32 p : passed) nowhere.erase(p);
        // what can only end in a read or write through null is no way of the game either
        for (bool more = !nowhere.empty(); more;) { more = false; for (u32 p = lo + n - 4; p >= lo; p -= 4) { if (!reached.count(p) || nowhere.count(p)) continue; const u32 w = code[(p - lo) / 4]; const int op = w >> 26; bool dead = true;
                if (auto q = next.find(p); q != next.end()) { for (u32 t : q->second) dead &= nowhere.count(t) > 0; if (op == 19) dead = false; } else dead = op != 18 && op != 16 && op != 19 && nowhere.count(p + 4);
                if (dead) { nowhere.insert(p); more = true; } } }
        for (u32 p : nowhere) reached.erase(p); }
};

bool leaves_r4(u32 t, Machine& m) {
    static std::unordered_map<u32, bool> known; auto [q, fresh] = known.try_emplace(t, false); if (!fresh) return q->second; auto z = func_size.find(t); if (z == func_size.end() || z->second > 0x100 || t >= 0x03000000) return false;
    for (u32 p = t; p < t + z->second; p += 4) { const u32 w = m.fetch(p); const int op = w >> 26; if ((op == 16 || op == 18 || op == 19) && w & 1 || op == 17 || op == 19 && (w >> 1 & 1023) == 528) return false;
        if (op == 18 || op == 16) { const u32 to = p + (op == 18 ? (s32)(w << 6) >> 6 & ~3 : (s32)(int16_t)(w & 0xFFFC)); if (to < t || to >= t + z->second) return false; } if (Flow::changed(w) >> 4 & 1) return false; }
    return q->second = true; }

void check(const Fn& fn, int runs, bool verbose) {
    starting = fn.name.starts_with("_GLOBAL__");
    bools.clear(); bool_pages.reset(); floats.clear(); tables.clear(); dictionary.clear(); { Input z; std::set<u32> e; Machine m(z, false, fn.a, fn.sa, e); for (u32 p = fn.a; p < fn.a + fn.sa; p += 4) { u32 w = m.fetch(p); int o = w >> 26; if (o == 10 || o == 11 || o == 14) { u32 v = o == 10 ? w & 0xFFFF : (u32)(s32)(int16_t)w; dictionary.push_back(v); } } }
    std::set<u32> calls_a, calls_b; { Input z; std::set<u32> e; Machine m(z, true, fn.b, fn.sb, e); for (auto [s, at, n] : {std::tuple(&calls_a, fn.a, fn.sa), std::tuple(&calls_b, fn.b, fn.sb)}) for (u32 p = at; p < at + n; p += 4) { u32 w = m.fetch(p); if (w >> 26 == 18) { u32 t = (w & 2 ? 0 : p) + ((s32)(w << 6) >> 6 & ~3); s->insert(t); } } }
    auto plain = [&](u32 t) { if (func_size[t] > 0x40) return false; Input z; std::set<u32> e; Machine m(z, false, t, func_size[t], e); for (u32 p = t; p < t + func_size[t]; p += 4) { u32 w = m.fetch(p); int o = w >> 26; if (w == 0x4E800020 || o == 7 || o == 10 || o == 11 || o == 14 || o == 15 || o == 16 && !(w & 1) || o == 20 || o == 21 || o >= 24 && o <= 29 || o >= 32 && o <= 35 || o >= 40 && o <= 43 || o == 48 || o == 50 || o == 31 && (w >> 1 & 1023) != 467 && !(w >> 1 & 128 && (w >> 1 & 31) == 23)) continue; return false; } return true; };
    std::set<u32> expand = always; std::set<std::pair<u32, int>> ea, eb; std::set<u32> sa, sb, sane, whole; std::deque<Input> queue, mended, lengths;  // sane, whole: for FLOW, what ran in runs that had read and written only where the game has memory, until then or to the end
   
    typedef std::pair<int, std::pair<u32, int>> Goal; std::map<Goal, std::deque<Input>> goals; std::map<Goal, int> tries, again_at; std::map<Goal, std::deque<Input>> near, moved; std::map<Goal, int> moves; const int TRIES = 40;  // inputs made to reach a branch that never ran, by branch
    reasons.clear();
    int inner = 0, past_table = 0;  // inputs made with an index inside its table; runs that went past the end of one
    int aimed = 0, seeds = 0, calmed = 0, lengthy = 0, uniform = 0; auto goals_met = [&] { for (auto* e : {&ea, &eb}) for (auto [at, way] : *e) if ((way == 0 || way == 1) && !e->count({at, !way})) return false; return true; }; u64 work = 0, mending = 0, prolonged = 0; const u64 WORK = 1000000ull * std::min(runs, 300);  /* about 2 seconds for 200 runs */ u64 gained = 0, extra = 0; size_t have_run = 0, before_uniform = 0; auto working = [&] { return work < WORK && work - gained < WORK / 5 + extra; }; int ok = 0, skipped = 0, tried = 0, excused = 0; bool approx = false, weak = false, vague = false; int order = 0; std::string why, first, other; std::map<std::string, int> faults; std::map<Goal, int> attempts;
    std::set<u32> named; { Input z; std::set<u32> e; Machine m(z, true, fn.b, fn.sb, e); u32 high[32] = {}; for (u32 p = fn.b; p < fn.b + fn.sb; p += 4) { const u32 w = m.fetch(p); const int op = w >> 26, D = w >> 21 & 31, A = w >> 16 & 31; if ((op == 12 || op == 13 || op == 14) && high[A]) named.insert(high[A] + (int16_t)w); if (op == 24 && high[D]) named.insert(high[D] | (w & 0xFFFF)); if (op == 15 && !A) high[D] = w << 16; else if (op != 16 && op != 11 && op != 10 && op < 36) high[D] = 0; } }
    std::map<u32, u32> twins;  // the address of a text or table in the original -> in ours
    auto foreign = [&](u32 v) { if (v >= 0x02000000 && v < 0x03000000 && !func_size.count(v)) return false;  /* a number such as the id of a sound: only the start of a function is an address there */ return image_at(v) && (!named.count(v) || v >= 0x03000000 && v < 0x04000000); };  // an address of the program that our code does not use: it may have another one for the same thing
    bool late = false;  /* the second flow costs time: only when the hunts have found nothing for a while, and at the end */ struct Found { bool lost; std::set<u32> reached, nowhere; std::map<u32, Flow::Given> gave; bool second = false; }; std::map<u32, std::pair<std::unique_ptr<Found>, size_t>> flows;  // the data flows made so far, and with how many callees built in
    // jumps that never ran do nothing by themselves, and a constructor built in for a member first asks whether its address is null, to allocate it: "object + offset" never is
    const bool object = [&] { for (auto k : {"C1E", "C2E", "D0Ev", "D1Ev", "D2Ev"}) if (fn.name.find(k) != std::string::npos) return true; return false; }();  // as in start()
    std::map<std::string, int> unsettled; std::set<u32> outside; std::set<std::pair<u32, int>> outer; int strayed = 0, clean = 0;  // instructions and branches seen only in runs in which the original read where no memory is; such runs with a difference; equal runs without
    vector<Wrote> shape, shape_b;  // where the original passes what it never set and ours something else; the writes as they were before the comparison
    const auto flag_of = [&](u32 lo) -> u32 { return lo != fn.a ? 0 : fn.name.ends_with("D0Ev") ? 3 : fn.name.ends_with("D1Ev") || fn.name.ends_with("D2Ev") ? 2 : 0; };
    // the first data flow of a function or of a part of it; `from`: what its only caller passes to a part
    std::function<Found&(Machine&, u32, u32)> flow_of; auto from = [&](Machine& m, u32 lo) -> const Flow::Given* { auto q = single.find(lo); if (q == single.end() || lo == fn.a || q->second != fn.a && !expand.count(q->second) || q->second == lo) return nullptr;
        for (u32 p = lo; p < lo + func_size[lo]; p += 4) if (u32 w = m.fetch(p); w >> 26 == 18 && (w & 1) && (w & 2 ? 0 : p) + ((s32)(w << 6) >> 6 & ~3) == lo) return nullptr;  // it calls itself
        const Found& f = flow_of(m, q->second, func_size[q->second]); if (f.lost) return nullptr; auto g = f.gave.find(lo); return g == f.gave.end() ? nullptr : &g->second; };
    flow_of = [&](Machine& m, u32 lo, u32 n) -> Found& { auto& known = flows[lo]; if (known.second != expand.size() || !known.first) { const bool own = lo == fn.a || lo == fn.b; const Flow::Given* g = from(m, lo); Flow made(m, lo, n, expand, lo >= 0x03000000, own ? fn.args : "", own && object, g, flag_of(lo));
            known = {std::make_unique<Found>(Found{made.lost, made.reached, made.nowhere, made.gave}), expand.size()}; } return *known.first; };
    auto idle = [&](std::set<u32>& s, u32 lo, u32 n) { std::set<u32> c; Input z; std::set<u32> e, joins; Machine m(z, true, lo, n, e);
        for (u32 p = lo; p < lo + n; p += 4) { u32 i = m.fetch(p); if (i >> 26 == 18 && !(i & 3)) joins.insert(p + ((s32)(i << 6) >> 6)); if (i >> 26 == 16 && !(i & 3)) joins.insert(p + (int16_t)i); }
        auto block = [&](u32 p) { u32 q = p; while (q < lo + n && !s.count(q) && (q == p || !joins.count(q))) { c.insert(q); bool end = (m.fetch(q) & 0xFC000001) == 0x48000000; q += 4; if (end) break; } return q; };
        auto used = [&](u32 p, int reg) {  // was the register at p used as an address on every way that leads there?
            for (int k = 0; k < 40 && p > lo && !joins.count(p); k++) { p -= 4; u32 i = m.fetch(p); int op = i >> 26, D = i >> 21 & 31, A = i >> 16 & 31; if (op >= 32 && op < 56 && A == reg) return true;
                if (op == 31 && (i >> 1 & 0x3FF) == 444 && A == reg && D == (int)(i >> 11 & 31)) { reg = D; continue; }
                if (op == 18 && reg < 13) return false; if ((op < 32 && op != 18 && op != 16 && op != 11 && op != 10 && (D == reg || A == reg)) || (op >= 32 && op < 36 && D == reg) || (op >= 40 && op < 44 && D == reg) || op == 46) return false; }
            return false; };
        // the registers an instruction changes; those it uses as an address
        auto changes = [](u32 i) -> u32 { int op = i >> 26, D = i >> 21 & 31, A = i >> 16 & 31; const u32 d = 1u << D, a = 1u << A;
            if ((op == 18 || op == 16 || op == 19) && i & 1) return 0x1FF9; if (op == 7 || op == 8 || (op >= 12 && op < 16) || (op >= 32 && op < 36) || (op >= 40 && op < 44)) return d;
            if (op >= 20 && op < 30) return a; if (op == 46) return ~0u << D; if (op == 31) { int x = i >> 1 & 0x3FF; return x == 0 || x == 32 ? 0 : x == 444 ? a : a | d; } return 0; };
        auto address = [](u32 i) -> u32 { int op = i >> 26, A = i >> 16 & 31; return ((op >= 32 && op < 58) || op == 60 || op == 61) && A ? 1u << A : 0; };
        vector<u32> known; bool table = false;  // before each instruction: the registers that were used as an address on every way there, and not changed since
        auto sure = [&](u32 p, int reg) {
            if (known.empty()) { const u32 k = n / 4; known.assign(k, ~0u); known[0] = 0; vector<bool> led(k); led[0] = true;
                for (int first = 1, more = 1; more; first = 0) { more = 0; for (u32 j = 0; j < k; j++) { const u32 at = lo + 4 * j, i = m.fetch(at); const int op = i >> 26; table |= (i & 0xFC0007FF) == 0x4C000420;
                        u32 out = known[j] | address(i); const int D = i >> 21 & 31, A = i >> 16 & 31; const bool copy = (op == 31 && (i >> 1 & 0x3FF) == 444 && D == (int)(i >> 11 & 31) && out >> D & 1) || (op == 14 && A && (int16_t)i >= 0 && out >> A & 1); out &= ~changes(i); if (copy) out |= 1u << (op == 14 ? D : A);
                        auto to = [&](u32 x) { if (x < lo || x >= lo + n) return; u32& y = known[(x - lo) / 4]; led[(x - lo) / 4] = true; if (y & ~out) { y &= out; more = 1; } };
                        if (op == 18 && !(i & 1)) { to(at + ((s32)(i << 6) >> 6 & ~3)); continue; } if (op == 16 && !(i & 1)) to(at + (int16_t)(i & 0xFFFC)); if (op == 19 && !(i & 1) && (i >> 21 & 20) == 20 && ((i >> 1 & 0x3FF) == 16 || (i >> 1 & 0x3FF) == 528)) continue; to(at + 4); }
                    if (first) for (u32 j = 0; j < k; j++) if (!led[j] && known[j]) known[j] = 0, more = 1; } }
            return !table && (known[(p - lo) / 4] >> reg & 1); };
        auto differs = [&](u32 p, int reg) {  // is the register at p equal to another one that is not zero?
            int other = -1; for (int k = 0; k < 14 && p > lo && !joins.count(p); k++) { p -= 4; u32 i = m.fetch(p), next = m.fetch(p + 4) & 0xFFFF0000; int op = i >> 26, D = i >> 21 & 31, A = i >> 16 & 31, B = i >> 11 & 31;
                if (other < 0 && op == 31 && (i & 0x7FE) == 64 && D == 0 && next == 0x40820000 && (A == reg || B == reg)) { other = A == reg ? B : A; continue; }
                if (other >= 0 && op == 11 && !(i & 0xFFFF) && A == other) { for (u32 q = p + 4; q < p + 20; q += 4) if (m.fetch(q) >> 26 == 16) return (m.fetch(q) & 0xFFFF0000) == 0x41820000; return false; }
                if (op == 18 || (other >= 0 ? D == other : D == reg) && ((op >= 32 && op < 36) || (op >= 40 && op < 44))) return false; }
            return false; };
        auto member = [&](u32 p, int reg) {  // is the register at p an address plus an offset, one of the first arguments (a constructor's object, the place of the result) or something that was not null just before?
            for (int k = 0; k < 60 && p > lo; k++) { p -= 4; if (!s.count(p)) continue; u32 i = m.fetch(p); int op = i >> 26, D = i >> 21 & 31, A = i >> 16 & 31, B = i >> 11 & 31;
                if ((op == 14 || op == 13) && D == reg) return A != 0 && (int16_t)i > 0;
                if (op == 31 && (i >> 1 & 0x3FF) == 444 && A == reg) { if (D != B) return false; if (i & 1 && (m.fetch(p + 4) & 0xFFFF0000) == 0x41820000) return true; reg = D; continue; }
                if ((op >= 32 && op < 48 && D == reg) || (op == 46 && D <= reg) || ((op == 31 || (op >= 20 && op < 30) || op == 12 || op == 15 || op == 7 || op == 8) && (D == reg || A == reg)) || (op == 18 && reg < 13) || op == 16 && i & 1) { if (op == 31 && ((i >> 1 & 0x3FF) == 0 || (i >> 1 & 0x3FF) == 32)) continue; return false; } }
            return p == lo && (reg == 3 || reg == 4); };
        // what no input can reach
        bool all = true; for (u32 p = lo; p < lo + n && all; p += 4) all = s.count(p) > 0;
        if (!all || getenv("FLOW")) { const bool own = lo == fn.a || lo == fn.b; const u32 flag = flag_of(lo); const Flow::Given* given = from(m, lo); Found& f = flow_of(m, lo, n);
            if (!f.second && (late || getenv("FLOW"))) { f.second = true; bool open = f.lost; for (u32 p = lo; p < lo + n && !open; p += 4) open = !s.count(p) && f.reached.count(p);
                for (size_t rounds : {500, 2000}) if (open || getenv("FLOW")) { Flow each(m, lo, n, expand, lo >= 0x03000000, own ? fn.args : "", own && object, given, flag, rounds); if (!each.split) break; if (!each.lost) { if (f.lost) { f.lost = false; f.reached = each.reached; f.nowhere = each.nowhere; } else { std::erase_if(f.reached, [&](u32 p) { return !each.reached.count(p); }); f.nowhere.insert(each.nowhere.begin(), each.nowhere.end()); } }
                    open = f.lost; for (u32 p = lo; p < lo + n && !open; p += 4) open = !s.count(p) && f.reached.count(p); } } const Found& flow = f; if (!flow.lost) for (u32 p = lo; p < lo + n; p += 4) if (!flow.reached.count(p) && !s.count(p)) c.insert(p);
            if (getenv("FLOW")) {  // the cross-check
                int never = 0, ran = 0; for (u32 p = lo; p < lo + n; p += 4) { ran += sane.count(p); if (flow.lost || flow.reached.count(p)) continue; never++;
                    if (flow.nowhere.count(p) ? whole.count(p) : sane.count(p)) fprintf(stderr, "FLOW %08X ran in %s\n", p, fn.name.c_str()); else if (s.count(p)) fprintf(stderr, "WILD %08X ran in %s\n", p, fn.name.c_str()); }
                fprintf(stderr, "%s %08X %u %d %d %s\n", flow.lost ? "LOST" : "FLOWN", lo, n / 4, ran, never, fn.name.c_str()); } }
        for (u32 p = lo; p < lo + n; p += 4) { if (s.count(p) || c.count(p)) continue; u32 i = m.fetch(p); if ((i & 0xFC000003) == 0x48000000 || (i >> 26 == 16 && !(i & 3) && !(i >> 21 & 4 ^ 4) && p > lo && m.fetch(p - 4) >> 26 == 16)) { c.insert(p); continue; }
            // "if (x > 32767)" for a halfword
            if (p >= lo + 12 && s.count(p - 4) && (i & 0xFC1FFFFF) == 0x38007FFF && (m.fetch(p - 4) & 0xFFFF0000) == 0x40810000) { bool half = false; for (int k = 2; k < 4; k++) half |= (m.fetch(p - 4 * k) & 0xFFE0FFFF) == 0x2C007FFF; if (half) { c.insert(p); continue; } }
            // a null test of what was used as an address before, or of what equals something that is not zero
            if (p >= lo + 12 && s.count(p - 4) && (m.fetch(p - 4) & 0xFFFF0000) == 0x40820000) { bool dead = false; for (u32 q = p - 8; q > p - 20 && q >= lo; q -= 4) { u32 x = m.fetch(q); if (x >> 26 == 16) break; if ((x & 0xFFE0FFFF) == 0x2C000000 || (x & 0xFFE0FFFF) == 0x28000000) { dead = used(q, x >> 16 & 31) || sure(q, x >> 16 & 31) || differs(q, x >> 16 & 31); break; } if ((x & 0xFC0007FF) == 0x7C000379 && (x >> 21 & 31) == (x >> 11 & 31)) { dead = used(q, x >> 21 & 31) || sure(q, x >> 21 & 31); break; } }
                if (dead) { p = block(p) - 4; continue; } }
            // two texts whose words differ but whose letters are equal: not when the constant one fills its last word
            if (p >= lo + 60 && s.count(p - 4) && (m.fetch(p - 4) & 0xFFFF0000) == 0x40820000 && (m.fetch(p - 8) & 0xFFE0FFFF) == 0x2C000000 && (m.fetch(p - 12) & 0xFC0007FF) == 0x7C000050) { bool whole = false; for (int k = 20; k < 40; k++) whole |= Machine::whole_words.count(p - 4 * k) > 0;
                if (whole) { while (p < lo + n && !s.count(p)) { c.insert(p); p += 4; } p -= 4; continue; } }
            // the same where only one "jump if zero" leads here
            if (p > lo && (m.fetch(p - 4) & 0xFC000003) == 0x48000000) { u32 from = 0; int ways = 0; for (u32 q = lo; q < lo + n; q += 4) { u32 x = m.fetch(q); if ((x >> 26 == 16 && !(x & 3) && q + (int16_t)x == p) || (x >> 26 == 18 && !(x & 3) && q + ((s32)(x << 6) >> 6) == p)) { ways++; from = q; } }
                if (ways == 1 && s.count(from) && (m.fetch(from) & 0xFFFF0000) == 0x41820000) { bool dead = false; for (u32 q = from - 4; q >= lo && q + 20 > from; q -= 4) { u32 x = m.fetch(q); if (x >> 26 == 16 || x >> 26 == 18) break; if ((x & 0xFFE0FFFF) != 0x2C000000 && (x & 0xFFE0FFFF) != 0x28000000) continue;
                        const u32 reg = x >> 16 & 31; u32 kept = 0; for (u32 y = q; y < from; y += 4) kept |= changes(m.fetch(y)); dead = used(q, reg) || sure(q, reg) || (sure(from, reg) && !(kept >> reg & 1)); bool letters = false; for (int k = 1; k < 8 && !dead; k++) letters |= q >= lo + 4 * k && (m.fetch(q - 4 * k) & 0xFC0007FE) == 0x7C000050 && (m.fetch(q - 4 * k) >> 21 & 31) == reg; if (letters) for (int k = 20; k < 46; k++) dead |= Machine::whole_words.count(from - 4 * k) > 0; break; }
                    if (dead) { p = block(p) - 4; continue; } } }
            // the end of a destructor, "if (flags & 1) delete this", belongs to the deleting one
            if (p >= lo + 12 && s.count(p - 4) && (m.fetch(p - 4) & 0xFFFF0000) == 0x41820000 && (fn.name.ends_with("D1Ev") || fn.name.ends_with("D2Ev"))) { bool flag = false; for (int k = 2; k < 5; k++) { u32 x = m.fetch(p - 4 * k); flag |= x >> 26 == 21 && (x & 0xFFFF) == 0x07FF; }
                u32 q = p; while (q < p + 12 && q < lo + n && !s.count(q) && (m.fetch(q) & 0xFC000003) != 0x48000001) q += 4;
                if (flag && q < p + 12 && !s.count(q) && (m.fetch(q) & 0xFC000003) == 0x48000001) { for (; p < q; p += 4) c.insert(p); c.insert(q); continue; } }
            if (p < lo + 8 || !s.count(p - 4) || (m.fetch(p - 4) & 0xFFFF0000) != 0x40820000 || (i & 0xFFFF0000) != 0x38600000) continue;
            u32 call = m.fetch(p + 4); if ((call & 0xFC000003) != 0x48000001 || p + 4 + ((s32)(call << 6) >> 6 & ~3) != 0x02B95D94) continue;
            int reg = -1; for (u32 q = p - 8; q >= lo && q > p - 32; q -= 4) { u32 x = m.fetch(q); int op = x >> 26; if (op == 11 && x & 0x8000) { reg = 32; break; } if (op == 11 && !(x & 0xFFFF)) { reg = x >> 16 & 31; } else if (op == 13) reg = x >> 21 & 31; else if (op == 31 && x & 1 && (x >> 1 & 0x3FF) == 444) reg = x >> 16 & 31; else continue;
                if (!member(op == 11 ? q : q + 4, reg)) reg = -1; break; }
            if (reg < 0) continue;
            while (p < lo + n && !s.count(p)) { c.insert(p); bool end = (m.fetch(p) & 0xFFFF0000) == 0x41820000; p += 4; if (end) break; } p -= 4; }
        if (getenv("FLOW") && lo == fn.b) for (u32 p : c) fprintf(stderr, "DEAD %X %s\n", p - lo, fn.name.c_str());
        return c; };
    // The way to a branch that never ran: a run that came near it is followed branch by branch. The last one after which the goal could
    // not be reached any more is turned by a change of the input that leaves the needed ones before it as they are, and so on.
    struct Hunt { Goal goal; Input in; std::map<std::pair<u32, Key>, vector<std::pair<u32, double>>> tried; std::map<Key, u32> fixed; int depth = 0, same = 0, mends = 0; size_t rounds = 0; int same_most = 6; u32 last = 0; u64 dice = 0; bool plain = false, longer = false; }; std::optional<Hunt> hunt, onward;
    std::map<Goal, int> hunted; std::map<Goal, std::pair<int, double>> nearest;  // how near the nearest run came: branches between, then the difference of the two sides
    u64 hunting = 0; std::deque<Input> echoes; size_t looked = ~size_t(0); vector<Goal> open; const u64 HUNTING = runs < 100 ? 0 : WORK / 2;  // not in the short runs that only learn addresses
    const int HUNTS = 30;
    std::map<std::pair<int, u32>, vector<int>> ways; const int FAR = 1 << 20;  // how many branches lie between an instruction and the goal
    auto leads = [&](int side, u32 to) -> const vector<int>& { auto& w = ways[{side, to}]; if (!w.empty()) return w; const u32 lo = side ? fn.b : fn.a, n = (side ? fn.sb : fn.sa) / 4; w.assign(n, FAR); Input z; Machine m(z, true, lo, 4 * n, expand);
        vector<vector<u32>> from(n); auto edge = [&](u32 p, u32 t) { if (t - lo < 4 * n) from[(t - lo) / 4].push_back(p); };
        for (u32 p = 0; p < n; p++) { const u32 at = lo + 4 * p, i = m.fetch(at); const int op = i >> 26; if (op == 18 && !(i & 1)) { edge(p, at + ((s32)(i << 6) >> 6 & ~3)); continue; } if (op == 16 && !(i & 1)) edge(p, at + (int16_t)(i & 0xFFFC));
            if (op == 19 && !(i & 1) && (i >> 1 & 1023) == 528) for (u32 t = at + 4; m.fetch(t) >> 26 == 18 && !(m.fetch(t) & 1) && t - at < 1024; t += 4) edge(p, t);
            if (op == 19 && !(i & 1) && (i >> 21 & 20) == 20 && ((i >> 1 & 1023) == 16 || (i >> 1 & 1023) == 528)) continue; edge(p, at + 4); }
        std::deque<u32> todo{(to - lo) / 4}; w[todo[0]] = 0; while (!todo.empty()) { const u32 p = todo.front(); todo.pop_front(); for (u32 q : from[p]) { const int op = m.fetch(lo + 4 * q) >> 26, far = w[p] + (op == 16 || op == 19); if (far < w[q]) { w[q] = far; if (far == w[p]) todo.push_front(q); else todo.push_back(q); } } } return w; };
    auto beyond = [&](int side, u32 at, bool taken) { Input z; Machine m(z, true, 0, 0, expand); return taken ? at + (int16_t)(m.fetch(at) & 0xFFFC) : at + 4; };
    auto pursue = [&] {
        if (hunting >= HUNTING) return false; if (onward) { hunt = onward; onward.reset(); return true; }
        if (!late && HUNTING && hunting > HUNTING / 6) { late = true; looked = ~size_t(0); }
        if (looked != sa.size() + sb.size()) { looked = sa.size() + sb.size(); open.clear(); for (int s : {0, 1}) { auto& ran = s ? sb : sa; const u32 lo = s ? fn.b : fn.a, n = s ? fn.sb : fn.sa; auto c = idle(ran, lo, n);
            for (auto [at, way] : s ? eb : ea) if ((way == 0 || way == 1) && at - lo < n && !(s ? eb : ea).count({at, !way})) { Input z; if (Machine(z, true, lo, n, expand).fetch(at) >> 26 != 16) continue; const u32 t = beyond(s, at, !way); if (t - lo < n && !ran.count(t) && !c.count(t)) open.push_back({s, {at, !way}}); } } }
        const Goal* best = nullptr; for (auto& g : open) if (int k = hunted[g]; k < HUNTS && (!best || k < hunted[*best]) && !near[g].empty() && !(g.first ? eb : ea).count(g.second)) best = &g; if (!best) return false;
        const int k = hunted[*best]++; auto& q = near[*best]; Hunt h; h.goal = *best; h.in = q[(q.size() - 1 + k) % q.size()]; if (k % 4 == 3) h.in.seed += 30000000ull * k; if (k % 3) h.in.mutate = false; h.in.salt = k; h.dice = mix(best->second.first * 64ull + k); h.plain = k % 2; h.longer = k % 8 > 5; hunt = h; return true; };
    // The inputs that wait can each change thousands of words. When they get too many, about 100 MB, a branch gets no second one until others are used up.
    const size_t STORE = 1500000; size_t stored = 0, refused = 0; auto weight = [](const Input& i) { return i.set.size() + i.ours.size() + i.later.size() + 8; };
    auto crowded = [&] { if (stored < STORE) return false; if (refused++ % 256 == 0) { stored = 0; for (auto* all : {&goals, &near, &moved}) for (auto& [g, q] : *all) for (auto& i : q) stored += weight(i); for (auto* q : {&queue, &mended, &echoes}) for (auto& i : *q) stored += weight(i); } return stored >= STORE; };
    // after a run: what to change next
    auto rd_text = [&](u32 p) { std::string t; auto* i = image_at(p); for (u32 o = i ? p - i->addr : 0; i && o < i->data.size() && i->data[o] && t.size() < 200; o++) t += i->data[o]; return t; };
    auto follow = [&](Machine& a, Machine& b, const vector<Machine::Event>& trail, bool there) {
        for (auto& [k, x] : a.places) for (auto& [q, y] : b.places) if (!(k < q) && !(q < k) && x != y && !twins.count(x)) { bool text = rd_text(x).size() > 1 && rd_text(x) == rd_text(y); if (text || same_table(x, y)) twins[x] = y; }
        onward.reset(); if (hunt->depth >= 40) return; Hunt h = *hunt; h.depth++; h.in.salt++; Machine& m = h.goal.first ? b : a; const u32 lo = h.goal.first ? fn.b : fn.a, n = h.goal.first ? fn.sb : fn.sa; h.dice = mix(h.dice + 1);
        auto force = [&](const Machine::Want& w) { auto one = [&](Key k, u32 v) { if (auto q = h.fixed.find(k); q != h.fixed.end() && q->second != v) return false; h.in.set[k] = v; h.fixed[k] = v; return true; }; if (w.more.empty()) return one(w.key, w.value); for (auto& [k, v] : w.more) if (auto q = h.fixed.find(k); q != h.fixed.end() && q->second != v) return false; for (auto& [k, v] : w.more) one(k, v); return true; };
        auto heal = [&] {  // the run does not count, or ended early
            if (++h.mends > 12) return; bool done = false; if (a.nan || b.nan) { for (auto* x : {&a, &b}) for (auto& w : x->nans) done |= !h.in.set.count(w.key) && force(w); if (!done && !h.in.calm) h.in.calm = done = true; }
            if (!done) for (auto* x : {&a, &b}) if (!done) { size_t k = 0; for (auto& w : x->mends) if (!k++ || k <= x->nulls) done |= force(w); if (h.mends % 2 == 0 && x->mends.size() > x->nulls) done |= force(x->mends[x->nulls + h.dice % (x->mends.size() - x->nulls)]); }
            if (!done && a.null_write && !h.in.solid) h.in.solid = done = true; if (done) onward = h; };
        if (there) { if (!a.fault.empty() || !b.fault.empty() || a.nan || b.nan || a.null_write) heal(); return; }
        const u32 to = h.goal.second.first; auto& can = leads(h.goal.first, to); auto far = [&](u32 at, bool taken) { const u32 t = beyond(0, at, taken); return t - lo < n ? can[(t - lo) / 4] : FAR; };
        vector<int> hits, close; int best = FAR; for (int i = 0; i < (int)trail.size(); i++) { auto& e = trail[i]; if (e.at - lo >= n) continue; if (e.at == to) { hits.push_back(i); continue; } const int there = far(e.at, !e.taken); if (there >= FAR || there >= far(e.at, e.taken)) continue; if (there < best) best = there, close.clear(); if (there == best) close.push_back(i); }
        if (h.plain && hits.empty()) for (int i = (int)trail.size() - 1; i >= 0; i--) if (auto& e = trail[i]; e.at - lo < n && far(e.at, e.taken) >= FAR && far(e.at, !e.taken) < FAR) { close = {i}; break; }  // where the goal was lost for good
        auto gap = [&](const Machine::Event& e) { if (e.logic || !e.c.type) return 1e30; const double d = e.c.type == 1 ? (double)(e.c.il - e.c.ir) : e.c.fl - e.c.fr; return std::isnan(d) ? 1e30 : std::fabs(d); };
        auto& line = hits.empty() ? close : hits; const bool early = !a.fault.empty() || !b.fault.empty(); if (line.empty() || early && hits.empty() && h.dice >> 40 & 1) { heal(); return; }
        int least = line[0]; for (int i : line) if (gap(trail[i]) < gap(trail[least])) least = i;
        {   std::pair<int, double> now{hits.empty() ? 1 + best : 0, gap(trail[least])}; auto f = nearest.find(h.goal); if (!early && (f == nearest.end() || now < f->second)) { nearest[h.goal] = now; auto& q = near[h.goal]; q.push_back(hunt->in); if (q.size() > 8) q.pop_front(); } }
        const int first = h.dice % 4 < 2 ? line.back() : h.dice % 4 == 2 ? line[(h.dice >> 8) % line.size()] : least; vector<int> todo{first};
        const bool counted = [&] { auto& e = trail[first]; return !e.l.kind && !e.r.kind && !e.c.l.kind && !e.c.r.kind && !e.logic; }();  // it depends on no input, only on how often a loop went round
        if (hits.size() > h.rounds) { h.rounds = hits.size(); if (counted) h.same = 0; }
        if (trail[first].at == h.last) { if (++h.same > h.same_most) return; } else h.same = 0, h.last = trail[first].at;
        {   std::set<u32> had{trail[first].at}; vector<int> before; for (int j = first - 1; j >= 0 && before.size() < 24; j--) if (had.insert(trail[j].at).second && (trail[j].at - lo >= n || far(trail[j].at, !trail[j].taken) < FAR)) before.push_back(j);  // a detour, rather by one of the last branches, also one in a function that was called
            for (int k = 1; k < 9 && !before.empty(); k++) { const u64 d = mix(h.dice + k); if (k & 1) { const int j = (d >> 24) % first; if (trail[j].at - lo < n && far(trail[j].at, !trail[j].taken) < FAR) todo.push_back(j); } else todo.push_back(before[(d & 0xFFFF) % before.size() * ((d >> 16 & 0xFF) + 1) / 256]); } }
        if (h.same > 2 && !h.in.calm && trail[first].c.type == 2 && gap(trail[first]) > 1e20) { h.in.calm = true; onward = h; return; }  // numbers without measure: everyday ones instead
        if (!hits.empty() && first == hits.back() && (counted || h.dice >> 32 & 1)) {  // the branch before the goal went round once more, and the goal was lost later: there it has to go on
            int lost = -1; for (int i = first + 1; i < (int)trail.size(); i++) if (auto& e = trail[i]; e.at - lo < n && e.at != to && far(e.at, !e.taken) < far(e.at, e.taken) && (lost < 0 || far(e.at, e.taken) >= FAR)) lost = i; if (lost >= 0) todo.insert(todo.begin(), lost); }
        else if (h.same % 3 == 2) std::rotate(todo.begin(), todo.begin() + 1, todo.end());
        auto word = [&](const Origin& o) { const Key k = Machine::key(o); if (!o.own && k.kind == 1 && o.when) { const u32* seen = nullptr; for (auto& [x, v] : h.in.later) if (x.second == k.a && x.first < o.when) seen = &v; if (seen) return *seen; }  /* what a call before has put there */ auto q = h.in.set.find(k); return o.own ? o.word : q != h.in.set.end() ? q->second : k.kind == 1 ? m.initial(k.a) : o.raw; };
        auto needed = [&](int i, const Key& k, bool strict) { vector<const Machine::Event*> need; for (int j = 0; j < i && need.size() < 60; j++) { auto& p = trail[j]; if (p.at - lo >= n) continue; const int here = far(p.at, p.taken), there = far(p.at, !p.taken); if (here >= FAR || there <= here || !strict && there < FAR) continue;
                auto uses = [&](const Origin& o) { const Key x = Machine::key(o); return o.kind && x.kind == k.kind && x.a == k.a; }; bool u = uses(p.c.l) || uses(p.c.r); if (p.logic) for (auto& x : p.logic->parts) u |= uses(x.c.l) || uses(x.c.r); if (u) need.push_back(&p); } return need; };
        auto change = [&](int when, u32 at, u32 v) {  // a call changes it, the last one before that can write there
            if (in_stack(at) || image_at(at) && image_at(at)->constant || h.in.later.size() > 7) return false; for (int c = std::min<int>(when, m.calls.size()) - 1, k = 0; c >= 0 && k < 12; c--, k++) if (m.reached(at, c)) { if (auto q = h.in.later.find({(u32)c, at}); q != h.in.later.end() && q->second == v) continue; h.in.later[{(u32)c, at}] = v; return true; } return false; };
        auto set = [&](const Key& k, int when, bool own, u32 v) { if (own) return change(when, k.a, v); auto l = h.in.later.end(); if (when) for (auto x = h.in.later.begin(); x != h.in.later.end(); ++x) if (x->first.second == k.a && (int)x->first.first < when) l = x; u32& now = l != h.in.later.end() ? l->second : h.in.set.try_emplace(k, ~v).first->second; if (now == v) return k.kind == 1 && when && change(when, k.a, v); now = v; return true; };
        auto single = [](const Machine::Want& w) { return w.more.empty() ? w.value : w.more[0].second; }; auto alike = [](const Key& x, const Key& y) { return x.kind == y.kind && x.a == y.a; };
        auto exact = [&](int i) { auto e = trail[i]; vector<Machine::Want> all; Machine::Want w0; m.turn(e.c, e.mean, e.logic, e.wantbit, w0, all); if (all.empty()) return false;
            std::rotate(all.begin(), all.begin() + (h.dice >> 16) % all.size(), all.end());
            for (auto& w : all) { if (w.more.size() > 1) { if (!w.own && force(w)) return true; continue; }
                const Key k = w.key; const u32 v0 = single(w); if (w.more.empty() && foreign(v0)) { for (auto [x, y] : twins) if ((x == v0 || y == v0) && k.kind == 1 && !h.in.ours.count(k)) { h.in.set[k] = x; h.in.ours[k] = y; h.fixed[k] = x; return true; } continue; }  // an address of the program: another one on the other side
                if (w.own) { if (change(w.when, k.a, v0)) return true; continue; } if (h.fixed.count(k)) continue;
                const u32 now = word(alike(Machine::key(e.c.l), k) ? e.c.l : e.c.r); vector<u32> values{v0}; for (auto& x : all) if (x.more.size() < 2 && alike(x.key, k)) values.push_back(single(x)); const size_t own = values.size();
                for (bool strict : {true, false}) { auto need = needed(i, k, strict); values.resize(own); for (auto* p : need) for (bool bit : {false, true}) { auto x = *p; vector<Machine::Want> more; m.turn(x.c, x.mean, x.logic, bit, w0, more); for (auto& y : more) if (y.more.size() < 2 && alike(y.key, k) && values.size() < 200 && !foreign(single(y))) values.push_back(single(y)); }
                    for (u32 v : values) { if (v != v0 && m.stays(e, k, now, v) != 0) continue; bool all_stay = true; for (auto* p : need) if (m.stays(*p, k, now, v) == 0) { all_stay = false; break; } if (all_stay && set(k, w.when, false, v)) return true; } }
                if (w.when && k.kind == 1 && change(w.when, k.a, v0)) return true; }  // looked at before, and needed as it was: a call in between changes it
            return false; };
        // no way back is known, only an input the value depends on: try numbers, and go where the difference gets smaller
        auto search = [&](int i) { auto& e = trail[i]; Origin o = h.dice >> 20 & 1 ? e.l : e.r; if (!o.kind) o = e.l.kind ? e.l : e.r; if (!o.kind) return false; const Key k = Machine::key(o); if (h.fixed.count(k)) return false;
            const u32 now = word(o); s64 iv = 0; double x = 0; if (!Machine::value(o, now, iv, x)) x = 1; else if (!o.flt) x = (s32)iv; auto& had = h.tried[{e.at, k}]; const double d = e.logic || !e.c.type ? 0 : e.c.type == 1 ? (double)(e.c.il - e.c.ir) : e.c.fl - e.c.fr; if (std::isfinite(d)) had.push_back({f2u((float)x), d}); h.same_most = 14;
            auto need = needed(i, k, false); for (int t = 0; t < 8; t++) { const u64 c = mix(h.dice + 77 + t); double y; const std::pair<u32, double>*lo = nullptr, *hi = nullptr; for (auto& q : had) { if (q.second < 0 && (!lo || q.second > lo->second)) lo = &q; if (q.second > 0 && (!hi || q.second < hi->second)) hi = &q; }
                if (t < 2 && lo && hi && c % 4) y = ((double)u2f(lo->first) + u2f(hi->first)) / 2; else if (t < 2 && had.size() > 1 && c % 4 && had.back().second != had[had.size() - 2].second && had.back().first != had[had.size() - 2].first) { auto &p = had[had.size() - 2], &q = had.back(); const double x0 = u2f(p.first), x1 = u2f(q.first); y = x1 - 1.1 * q.second * (x1 - x0) / (q.second - p.second); }
                else if (o.flt) switch (c >> 8 & 7) { case 0: y = -x; break; case 1: y = x * 2; break; case 2: y = x / 2; break; case 3: y = x + 1; break; case 4: y = x * 10; break; case 5: y = 0; break; default: y = nice(c >> 16); }
                else switch (c >> 8 & 7) { case 0: y = x + 1; break; case 1: y = x - 1; break; case 2: y = (c >> 16) % 8; break; case 3: y = (c >> 16) & 0xFF; break; case 4: y = (c >> 16) & 0xFFFF; break; case 5: y = -x; break; case 6: y = x * 2; break; default: y = dictionary.empty() ? 0 : (s32)dictionary[(c >> 16) % dictionary.size()]; }
                if (!std::isfinite(y) || std::fabs(y) > 2e9) continue; u32 u = o.flt ? f2u((float)y) : (u32)(s64)std::nearbyint(y); if (o.kind == 1 && o.size < 4) u &= (1u << 8 * o.size) - 1; Machine::Want w; if (!m.put(o, u, w)) return false; const u32 v = single(w); if (v == now || w.more.size() > 1 || w.more.empty() && foreign(v)) continue;
                bool all_stay = true; for (auto* p : need) if (m.stays(*p, k, now, v) == 0) { all_stay = false; break; } if (all_stay && set(k, o.when, o.own, v)) return true; }
            return false; };
        for (int i : todo) if (exact(i) || search(i)) { onward = h; return; } };
    for (int i = 0;; i++) {
        Input in; bool have = false, drawn = false; Goal goal{-1, {}};
        const bool more = tried < runs * 4;  // of the runs that are not aimed at a branch
        auto random = [&] { if (!have && more && seeds < runs) { in = {}; in.seed = ++seeds; in.mutate = seeds % 3 == 0; if (auto q = scenes.find(fn.a); q != scenes.end() && seeds % 4) in.scene = &q->second[seeds % q->second.size()]; have = true; tried++; } };
        auto queued = [&] { if (!have && more && !queue.empty()) { in = queue.front(); queue.pop_front(); have = true; tried++; } };
        if (!mended.empty() && working()) { in = mended.front(); mended.pop_front(); have = true; aimed++; } else if (i % 4 == 0) random(); else if (i % 4 == 1) queued();
        if (!have && working()) { auto best = goals.end(); int n = TRIES; for (auto q = goals.begin(); q != goals.end();) { if (q->second.empty() || (q->first.first ? eb : ea).count(q->first.second)) { q = goals.erase(q); continue; } if (tries[q->first] < n) { n = tries[q->first]; best = q; } ++q; }
            if (best != goals.end()) { goal = best->first; in = best->second.front(); best->second.pop_front(); tries[goal]++; have = true; aimed++; } }
        random(); queued();
        hunt.reset(); if (!have && !echoes.empty()) { in = echoes.front(); echoes.pop_front(); have = true; aimed++; }  // what a hunt reached is seen with other memory too
        if (!have && pursue()) { in = hunt->in; goal = hunt->goal; have = true; aimed++; }
        if (!have && working()) {  // nothing left to aim with: the inputs that came near a missing branch, with other memory
            for (auto q = near.begin(); q != near.end() && !have;) { if (q->second.empty() || (q->first.first ? eb : ea).count(q->first.second) || again_at[q->first] >= 24) { q = near.erase(q); continue; }
                int& n = again_at[q->first]; in = q->second[n % q->second.size()]; in.mutate = false; in.seed += 10000000ull * ++n; have = true; aimed++; }
            }
        if (!have && uniform < 12 && !goals_met()) {  // then what counts how often something is so: calls that all return the same, memory full of the same
            if (!uniform) before_uniform = have_run; in = {}; in.seed = 77 + uniform; in.answer = 1 + uniform % 2; in.filled = uniform / 2 % 3; uniform++; have = true; aimed++; if (!extra) extra = WORK / 50; }
        if (!have && uniform && uniform <= 12) {  // did that lead on? then the counts next to the constants the function compares with, too
            uniform = 13; std::set<u32> near_to; if (have_run > before_uniform) for (u32 p = fn.a; p < fn.a + fn.sa; p += 4) { const u32 w = Machine(in, false, fn.a, fn.sa, expand).fetch(p); if ((w >> 26 == 10 || w >> 26 == 11) && (w & 0xFFFF) > 1 && (w & 0xFFFF) < 400 && near_to.size() < 6) near_to.insert(w & 0xFFFF); }
            for (u32 v : near_to) for (u32 k = v - 2; k < v + 5; k++) { Input l; l.seed = 90 + k; l.answer = 1; l.most = k; mended.push_back(l); }
            if (!mended.empty()) { in = mended.front(); mended.pop_front(); have = true; aimed++; extra = std::max(extra, WORK / 10); } }
        if (!have && !moved.empty()) {  // then those that need a call to change something
            extra = std::max(extra, WORK * 2 / 5);
            if (working()) { auto best = moved.end(); int n = 24; for (auto q = moved.begin(); q != moved.end();) { if (q->second.empty() || (q->first.first ? eb : ea).count(q->first.second)) { q = moved.erase(q); continue; } if (moves[q->first] < n) { n = moves[q->first]; best = q; } ++q; }
                if (best != moved.end()) { goal = best->first; in = best->second.front(); best->second.pop_front(); moves[goal]++; have = true; aimed++; } } }
        if (!have && !lengths.empty()) { in = lengths.front(); lengths.pop_front(); have = drawn = true; aimed++; }  // last, so that they take nothing from the others
        if (!have) break;
        for (int again = 0, stale = 0;; again++) {
            Machine a(in, false, fn.a, fn.sa, expand), b(in, true, fn.b, fn.sb, expand); b.local = locals; b.local.erase(fn.b); a.lengthy = b.lengthy = drawn; std::set<u32> s1, s2; std::set<std::pair<u32, int>> f1, f2; a.edges = &ea; b.edges = &eb; a.fresh = &f1; b.fresh = &f2; a.seen = &s1; b.seen = &s2; static const bool flow = getenv("FLOW"); std::set<u32> t1, t2; if (flow) a.sane = &t1, b.sane = &t2; vector<Machine::Event> trail, aside; if (hunt) { a.trail = &trail, b.trail = &aside; if (goal.first) std::swap(a.trail, b.trail); a.longer = b.longer = hunt->longer; } start(a, fn); start(b, fn); b.run(fn.b); if (b.retry && bools.size() + floats.size() < 20000) { again--; continue; } a.ours = &b.calls; a.run(fn.a); if (a.retry && floats.size() < 20000) { again--; continue; } { u64 n = a.steps + b.steps + 10000 + 200 * (a.pages.size() + b.pages.size()); if (drawn) { prolonged += n; n = 10000; if (prolonged > WORK / 16) { skipped++; faults["too long"]++; break; } } /* only a few of them */ if (hunt) hunting += n; else work += n; if (in.mended) mending += n; if (hunt) follow(a, b, trail, (goal.first ? f2 : f1).count(goal.second) > 0); }
            // the original itself loses its return address: the input made it write past a table on its stack, which no real one does
            if (b.fault.empty() && a.fault.starts_with("return to an odd address")) { skipped++; faults["the original overwrote its return address"]++; break; }
            Diff d; bool cut = !a.fault.empty(), parted = false, past = false;
            // the original had read where the console has no memory, and all was equal until then: the game would have stopped
            auto stray = [&] { if (a.astray == ~0ull) return false; if (!shape.empty()) { a.log = shape; b.log = shape_b; } Diff x; bool near = false, v = false; return compare(a, b, fn, x, near, v, a.astray); };
            auto wandered = [&] { vector<Input> z; const size_t n = beyond_table(a, b, fn, inner < 200 ? &z : nullptr); if (n == ~0ull) return false; if (!shape.empty()) { a.log = shape; b.log = shape_b; } Diff x; bool near = false, v = false; if (!compare(a, b, fn, x, near, v, n)) return false; for (auto& i : z) mended.push_back(i), inner++; past_table++; return true; };
            auto leave = [&] { if (!strayed++) { for (u32 p : outside) sa.erase(p), sb.erase(p); for (auto e : outer) ea.erase(e), eb.erase(e); } };  // from now on only runs without such a read show that code was compared
            auto settled = [&] {  // equal but for what the original makes of registers it has not set?
                if (!shape.empty()) { a.log = shape; b.log = shape_b; } size_t upto; const bool any = undefined(a, b, fn, upto, unsettled); if (const size_t n = overrun(a, b, fn); n < upto) { upto = n; past = true; } if (!any && !past) return false;
                vague = false; doubts.clear(); d = {}; const bool eq = compare(a, b, fn, d, approx, vague, upto); parted = eq && upto != ~0ull; return eq && !parted; };
            // a run that got somewhere new but compared "not a number" on the way does not count: once more with everyday numbers
            auto anything = [&] { bool fresh = false; for (u32 p : s1) if (!sa.count(p)) { fresh = true; break; } if (!fresh) for (u32 p : s2) if (!sb.count(p)) { fresh = true; break; } return fresh; };
            auto soothe = [&] { if (in.calm || calmed >= 60 || !anything()) return; Input n = in; n.calm = true; n.mutate = false; mended.push_back(n); calmed++; };
            auto repair = [&](bool solid) { for (auto* m : {&a, &b}) if (!m->mends.empty() && in.mended < 40 && mending < WORK / 2) { Input n = in; n.mutate = false; n.mended++; size_t k = 0; for (auto& w : m->mends) if (!k++ || k <= m->nulls) { if (w.more.empty()) n.set.insert_or_assign(w.key, w.value); else for (auto& [q, v] : w.more) n.set[q] = v; } mended.push_front(n); return; }
                if (solid && !in.solid) { Input n = in; n.solid = true; n.mutate = false; queue.push_front(n); } };
            auto inside = [&] { if (a.objects_for.empty() || in.mended >= 40 || mending >= WORK / 2) { repair(true); return; } Input n = in; n.mutate = false; n.mended++; for (auto& w : a.objects_for) if (w.more.empty()) n.set.insert_or_assign(w.key, w.value); else for (auto& [q, v] : w.more) n.set[q] = v; mended.push_front(n); };  // the same with objects where the original read outside the memory
            if (a.fault.empty() != b.fault.empty() && a.fault != "too long" && b.fault != "too long") { size_t upto; std::map<std::string, int> none; Diff x; bool v = false; if (undefined(a, b, fn, upto, none) && upto != ~0ull && compare(a, b, fn, x, approx, v, upto)) { skipped++; faults["the way depends on a register the original never set"]++; break; } if (stray()) { leave(); skipped++; faults["the original read where the console has no memory"]++; inside(); break; } if (wandered()) { skipped++; faults["both went past the end of a table"]++; goto aim; } why = "original: " + (a.fault.empty() ? "fine" : a.fault) + "; ours: " + (b.fault.empty() ? "fine" : b.fault); goto fail; }
            // it got somewhere new, but was cut off: the same run once more with time for long loops
            if ((a.fault == "too long" || b.fault == "too long") && (a.fault.empty() || a.fault == "too long") && (b.fault.empty() || b.fault == "too long")) { if (drawn) lengthy += 4; else if (lengths.size() + lengthy < 8 && (anything() || in.filled)) { lengthy++; lengths.push_back(in); } }
            if ((a.fault == "too long" || b.fault == "too long") && !drawn) repair(false);
            if (cut) { skipped++; faults[a.fault]++; }
            else if (!b.fault.empty()) { skipped++; faults["ours: " + b.fault]++; }
            else if (vague = false, doubts.clear(), fn.args.find('r') != std::string::npos && (shape = a.log, shape_b = b.log, true), !compare(a, b, fn, d, approx, vague) && !settled()) {
                if (parted) { skipped++; faults[past ? "a loop of the original wrote over the number it counts to" : "the way depends on a register the original never set"]++; goto aim; }
                if (in.moves() && (a.stale || b.stale) && stale < 12) { stale++; again--; continue; }
                if (in.moves()) {  // the calls whose results go straight into the arguments of the next one: what they change may be read before or after
                    std::set<u32> q; for (auto i = a.feeds.rbegin(); i != a.feeds.rend(); ++i) { bool all = true; for (u32 k = i->first + 1; k < i->second && all; k++) all = q.count(k) > 0; if (all) q.insert(i->first); }
                    q.insert(in.quiet.begin(), in.quiet.end()); if (q.size() > in.quiet.size() && again < 40) { in.quiet = q; continue; } }
                if (in.mutate && !in.still && again < 40) { bool u = b.unpaired; for (auto& c : b.calls) for (u32 x : c.r) u |= Machine::nameless(x); if (u) { in.still = true; continue; } }
                if (d.call >= 0 && again < 40) { // one side may have the callee built in: run it for real on both
                    u32 t = 0; if (locals.count(d.tb) && !expand.count(d.tb)) t = d.tb;
                    else for (u32 x : {d.ta, d.tb}) if (x && !expand.count(x) && !never.count(x) && func_size.count(x) && func_size[x] <= (never.count(d.tb) ? 0x2000 : 0x400) ) { bool other = false; for (auto& c : (x == d.ta ? b : a).calls) other |= c.target == x; other |= (x == d.ta ? calls_b : calls_a).count(x) > 0; /* the other one calls it too: not built in */ if (plain(x)) other = false; /* only looks something up: how often does not matter */ if (wide && x == d.ta && func_size[x] <= 0x200) other = false; /* built in here, called there: its code runs on both sides either way */ if (x == fn.a) other = !(x == d.ta && calls_a.count(x)); /* ours goes round in a loop where the original calls itself */ if (!other || (x == d.ta && never.count(d.tb))) { t = x; break; } }
                    if (t) { if (first.size() < 4000) first += (first.empty() ? "" : "\nFIRST ") + d.text; expand.insert(t);
                        for (u32 k = 1; k <= 8; k++) { Input n = in; n.seed = in.seed + 100000 * k; n.mutate = false; queue.push_back(n); }  // was the callee really built in? the same with other memory
                        continue; } }
                if (a.loose || b.loose) { skipped++; faults["read past a table"]++; break; }
                if (a.null_write) { skipped++; faults["wrote through null"]++; repair(true); break; }
                if (a.unset) { skipped++; faults["compared an unset register"]++; goto aim; }  // from here on other ways can still be found
                if (a.nan || b.nan) { skipped++; faults["compared not-a-number"]++; soothe(); break; }
                if (stray()) { leave(); skipped++; faults["the original read where the console has no memory"]++; inside(); goto aim; }
                if (wandered()) { skipped++; faults["both went past the end of a table"]++; goto aim; }
                if (in.moves()) { if (!order++) other = d.text; break; }
                why = d.text + " (seed " + std::to_string(in.seed) + ")"; if (verbose) { printf("  forced:"); for (auto& [k, v] : in.set) printf(" %d:%08X=%08X", k.kind, k.a, v); printf("\n  calls of the original:"); for (auto& c : a.calls) printf(" %08X", c.target); printf("\n  calls of ours:        "); for (auto& c : b.calls) printf(" %08X", c.target); printf("\n"); }
                goto fail; }
            else if (a.loose || b.loose || a.null_write || a.unset || a.nan || b.nan) {  // a difference would not have counted either
                excused++; faults[a.null_write ? in.solid ? "equal, but wrote through null in spite of objects" : "equal, but wrote through null" : a.unset ? "equal, but compared an unset register" : a.loose || b.loose ? "equal, but read past a table" : "equal, but not-a-number"]++; if (a.null_write) repair(true); else if (a.nan || b.nan) soothe(); if (a.unset) goto aim; break; }
            else if (strayed && a.astray != ~0ull) { skipped++; faults["equal, but the original read where the console has no memory"]++; inside(); goto aim; }
            else if (past_table && anything() && beyond_table(a, b, fn) != ~0ull) { skipped++; faults["equal, but both went past the end of a table"]++; goto aim; }
            else { ok++; clean += a.astray == ~0ull; weak |= vague; reasons.insert(doubts.begin(), doubts.end()); }  // only a run that counts can leave a doubt
            if (!cut && b.fault.empty()) { for (auto* m : {&a, &b}) if (m->sane) { sane.insert(m->sane->begin(), m->sane->end()); if (!m->wild) whole.insert(m->sane->begin(), m->sane->end()); }
                if (a.astray != ~0ull) { for (u32 p : s1) if (!sa.count(p)) outside.insert(p); for (u32 p : s2) if (!sb.count(p)) outside.insert(p); for (auto& e : f1) if (!ea.count(e)) outer.insert(e); for (auto& e : f2) if (!eb.count(e)) outer.insert(e); }
                else if (!outside.empty() || !outer.empty()) { for (auto* z : {&s1, &s2}) for (u32 p : *z) outside.erase(p); for (auto* z : {&f1, &f2}) for (auto& e : *z) outer.erase(e); }
                sa.insert(s1.begin(), s1.end()); sb.insert(s2.begin(), s2.end()); ea.insert(f1.begin(), f1.end()); eb.insert(f2.begin(), f2.end()); if (size_t n = sa.size() + sb.size() + ea.size() + eb.size(); n > have_run) { have_run = n; gained = work; if (hunt) { hunted[goal] = 0; if (echoes.size() < 200) for (u32 k = 1; k <= 8; k++) { Input n = in; n.seed = in.seed + 5000000ull * k; n.mutate = k == 8; echoes.push_back(n); } } } }  // only what was really compared
            aim: for (int s : {0, 1}) for (auto [at, way] : s ? f2 : f1) if (way == 0 || way == 1) if (Goal g{s, {at, !way}}; !(s ? eb : ea).count(g.second)) { auto& q = near[g]; if (q.empty() || q.size() < 4 && !crowded()) { q.push_back(in); stored += weight(in); } }
            for (auto* m : {&a, &b}) for (auto& w : m->wants) { if (w.own || w.more.empty() && foreign(w.value)) continue; /* an address of the program: another one on the other side */ Goal g{m == &b, w.edge}; if ((m == &a ? ea : eb).count(w.edge) || attempts[g] >= (w.edge.second >= Machine::BESIDE ? 4 : TRIES * 2)) continue; if (crowded() && !goals[g].empty()) continue; attempts[g]++; Input n = in; n.mutate = false; if (w.more.empty()) n.set[w.key] = w.value; else for (auto& [k, v] : w.more) n.set[k] = v; goals[g].push_back(n); stored += weight(n);
                // the same place was looked at before, and what it held then is needed to get here: a call in between changes it
                if (w.edge.second < Machine::BESIDE && w.when && w.key.kind == 1 && w.more.size() < 2 && in.later.size() < 6 && !in_stack(w.key.a) && !image_at(w.key.a)) { Input l = in; l.mutate = false; l.later[{w.when - 1, w.key.a}] = w.value; if (auto& q = moved[g]; q.empty() || q.size() < 12 && !crowded()) q.push_back(l), stored += weight(l); }
                if (attempts[g] == 1 && w.edge.second < Machine::BESIDE && queue.size() < 2000 && !crowded()) for (u32 k = 1; k <= 2; k++) { n.seed = in.seed + 1000000 * k; queue.push_back(n); stored += weight(n); } }
            break; } }
    if (strayed && !clean && ok) { weak = true; reasons.insert("no equal run without a read where the console has no memory"); }
    if (!ok && excused) { ok = excused; weak = true; reasons.insert("every equal run was excused"); }
    late = runs >= 100;  // the short runs only learn addresses
    {   auto cover = [&](std::set<u32>& s, u32 lo, u32 n) { int c = 0; for (u32 p : s) c += p >= lo && p < lo + n; return c; };
        auto jumps = [&](std::set<u32>& s, u32 lo, u32 n) { return (int)idle(s, lo, n).size(); };
        int ca = cover(sa, fn.a, fn.sa), cb = cover(sb, fn.b, fn.sb); printf("%s %s runs=%d skipped=%d original=%d/%u ours=%d/%u%s%s", ok ? "SAME" : "NORUN", fn.name.c_str(), ok, skipped, ca, fn.sa / 4 - jumps(sa, fn.a, fn.sa), cb, fn.sb / 4 - jumps(sb, fn.b, fn.sb), approx ? " approx" : "", weak ? " weak" : ""); if (order) printf(" order=%d {%s}", order, other.c_str());
        if (getenv("WEAK")) { fprintf(stderr, "WEAK %s begin\n", fn.name.c_str()); if (weak) for (auto& x : reasons) fprintf(stderr, "WEAK %s %s\n", fn.name.c_str(), x.c_str()); }
        for (u32 x : expand) if (func_size.count(x) && x != fn.a && sa.count(x)) printf(" part=%08X:%d/%u", x, cover(sa, x, func_size[x]), func_size[x] / 4 - jumps(sa, x, func_size[x]));  // what the original has as a function of its own
        if (!expand.empty()) { printf(" builtin="); for (u32 x : expand) if (!always.count(x) || sa.count(x)) printf("%08X,", x); } for (auto& [k, v] : faults) printf(" [%s x%d]", k.c_str(), v); for (auto& [k, v] : unsettled) printf(" [the original never set %s x%d]", k.c_str(), v); printf("\n");
        if (!first.empty()) printf("FIRST %s\n", first.c_str());
        if (verbose) { printf("  aimed %d runs, %llu steps; ", aimed, (unsigned long long)work); printf("  branches of the original that went only one way (tries):"); for (auto [at, way] : ea) if (way < 2 && !ea.count({at, !way})) printf(" %08X(%d/%d)", at, tries.count({0, {at, !way}}) ? tries[{0, {at, !way}}] : 0, attempts.count({0, {at, !way}}) ? attempts[{0, {at, !way}}] : 0); printf("\n"); for (int k : {0, 1}) { auto& s = k ? sb : sa; const u32 lo = k ? fn.b : fn.a, z = k ? fn.sb : fn.sa; auto c = idle(s, lo, z); printf("  not run in %s:", k ? "ours" : "the original"); for (u32 p = lo; p < lo + z; p += 4) if (!s.count(p) && !c.count(p)) printf(" %08X", p); printf("\n"); }
            for (u32 x : expand) if (func_size.count(x) && x != fn.a && sa.count(x)) { auto c = idle(sa, x, func_size[x]); bool any = false; for (u32 p = x; p < x + func_size[x]; p += 4) if (!sa.count(p) && !c.count(p)) printf(any ? " %08X" : "  not run in the part %08X: %08X", any ? p : x, p), any = true; if (any) printf("\n"); } } }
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
        for (auto & w : m->log) left[w.first] = w.second; }
    for (auto [at, v] : left) printf("%08X %02X\n", at, v); }

int main(int argc, char** argv) {
    vector<u32> todo;
    std::ifstream f(argv[1]); std::string line; vector<Fn> fns; int runs = 300; bool verbose = false; setvbuf(stdout, nullptr, _IOFBF, 1 << 16);
    while (std::getline(f, line)) { std::istringstream s(line); std::string k; s >> k;
        if (k == "image") { std::string p; int c; Image i; s >> std::hex >> i.addr >> std::dec >> c >> p; std::ifstream g(p, std::ios::binary); i.data.assign(std::istreambuf_iterator<char>(g), {}); i.constant = c; images.push_back(std::move(i)); }
        else if (k == "frame") { u32 a, x, z; s >> std::hex >> a; while (s >> x >> z) frames[a].push_back({x, z}); }
        else if (k == "marks") { std::string p; s >> p; std::ifstream g(p); g >> std::hex; for (u32 a; g >> a;) marks.push_back(a); }
        else if (k == "begun") { std::string p, q; s >> std::hex >> begun.addr >> p >> q; std::ifstream g(p, std::ios::binary), h(q, std::ios::binary); begun.data.assign(std::istreambuf_iterator<char>(g), {}); begun_mask.data.assign(std::istreambuf_iterator<char>(h), {}); }
        else if (k == "first") { std::string p; s >> std::hex >> first.addr >> p; std::ifstream g(p, std::ios::binary); first.data.assign(std::istreambuf_iterator<char>(g), {}); }
        else if (k == "plain") { u32 a; std::string h; s >> std::hex >> a >> h; for (size_t i = 0; i + 1 < h.size(); i += 2) plain[a + i / 2] = std::stoul(h.substr(i, 2), nullptr, 16); }
        else if (k == "alias") { u32 a, b; s >> std::hex >> a >> b; alias[a] = b; }
        else if (k == "helper") s >> std::hex >> helper_lo >> helper_hi;
        else if (k == "size") { u32 a, n; s >> std::hex >> a >> n; func_size[a] = n; }
        else if (k == "inline") { u32 a; s >> std::hex >> a; always.insert(a); }
        else if (k == "single") { u32 a, by; s >> std::hex >> a >> by; single[a] = by; }
        else if (k == "never") { u32 a; s >> std::hex >> a; never.insert(a); }
        else if (k == "start") { u32 a; s >> std::hex >> a; todo.push_back(a); }
        else if (k == "gap") { u32 a, n; s >> std::hex >> a >> n; gaps.push_back({a, n}); }
        else if (k == "local") { u32 a, n; s >> std::hex >> a >> n; locals[a] = n; }
        else if (k == "fixed") { u32 a, n; s >> std::hex >> a >> n; fixed_parts[a] = n; }
        else if (k == "object") { u32 a, n; s >> std::hex >> a >> n; objects[a] = n; }
        else if (k == "reads") { u32 a, m; s >> std::hex >> a >> m; reads[a] = m; }
        else if (k == "writes") { u32 a; s >> std::hex >> a >> std::dec; auto& v = writes[a]; Reach r; while (s >> r.k >> r.lo >> r.hi) v.push_back(r); }
        else if (k == "keeps") { u32 a; s >> std::hex >> a; keeps.insert(a); }
        else if (k == "wide") wide = true;
        else if (k == "dtor") { u32 a; s >> std::hex >> a; dtors.insert(a); }
        else if (k == "builtin") { u32 a; std::string n; s >> std::hex >> a >> n; builtins[a] = n; }
        else if (k == "sig") { u32 a; Sig g; int r, z; s >> std::hex >> a >> std::dec >> g.g >> g.f >> g.less >> g.back >> g.uses; while (s >> r >> z) { if (r >= 200) { if (r < 232 || (r >= 300 && r < 332)) g.out.push_back({r, z}); } else if (r >= 100) g.in.push_back({r - 100, z}); else if (r < 32) g.out.push_back({r, z}); } sigs[a] = g; }
        else if (k == "fn") { Fn n; s >> n.name >> std::hex >> n.a >> n.sa >> n.b >> n.sb >> std::dec >> n.args >> n.ret >> n.retsize; if (n.args == "-") n.args = ""; fns.push_back(n); }
        else if (k == "scene") { u32 a, p, v; s >> std::hex >> a; Scene w; while (s >> p >> v) w[p] = v; scenes[a].push_back(w); }
        else if (k == "runs") s >> runs; else if (k == "verbose") verbose = true; }
    if (!todo.empty()) { start_up(todo); return 0; }
    const char* most = getenv("WORKERS"); const int workers = verbose ? 1 : std::min<int>(most ? std::max(1, atoi(most)) : 8, fns.size() / 25 + 1);
    if (workers == 1) { for (auto& n : fns) check(n, runs, verbose); return 0; }
    // many functions: several processes, each takes the next one that is left; what they print is put in order at the end
    auto* next = (std::atomic<int>*)mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0); vector<FILE*> parts; vector<pid_t> kids;
    fflush(stdout);
    for (int k = 0; k < workers; k++) { FILE* t = tmpfile(); parts.push_back(t); pid_t p = fork();
        if (!p) { dup2(fileno(t), 1); for (int i; (i = (*next)++) < (int)fns.size();) { printf("@%d\n", i); check(fns[i], runs, verbose); } fflush(stdout); _exit(0); }
        kids.push_back(p); }
    int bad = 0; for (pid_t p : kids) { int st; waitpid(p, &st, 0); bad |= st; }
    vector<std::string> out(fns.size()); for (FILE* t : parts) { rewind(t); char* l = nullptr; size_t cap = 0; int i = 0; ssize_t n; while ((n = getline(&l, &cap, t)) > 0) if (l[0] == '@') i = atoi(l + 1); else out[i].append(l, n); }
    for (auto& o : out) fputs(o.c_str(), stdout); fflush(stdout); return bad ? 1 : 0; }
