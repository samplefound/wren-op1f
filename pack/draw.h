// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Smooth lines and flat fills in whole numbers, painted on a page of our own that send() hands to the base. No floating point, no
// division by a variable (udiv below shifts and subtracts), nothing large on the stack.
#pragma once
#ifdef DRAW_ART          // another pack brings its own shapes and letters
#include DRAW_ART
#else
#include "art.h"
#endif
typedef int32_t i32; typedef uint32_t u32; typedef uint8_t u8;
typedef uint16_t u16; typedef uint32_t __attribute__((may_alias)) word;     // word: four bytes, or two pixels, at once
extern "C" void op1f_paint_block(void*, int, int, int, int, const unsigned short*, int, int) __asm__("op1f_paint_block");
namespace draw {
enum { WIDE = 480, TALL = 224, ONE = 16384, POINTS = 160 };
constexpr i32 q(double v) { return (i32)(v * 64 + (v < 0 ? -.5 : .5)); }             // pixels, in 64ths; constants only
constexpr i32 turn(double r) { return (i32)(r * 10430.378 + (r < 0 ? -.5 : .5)); }   // radians, 65536 a turn; constants only
constexpr i32 part(double v) { return (i32)(v * 16384 + (v < 0 ? -.5 : .5)); }       // 16384 = 1; constants only
constexpr unsigned rgb(unsigned c) { return ((c >> 8) & 0xf800u) | ((c >> 5) & 0x7e0u) | ((c >> 3) & 0x1fu); }
inline i32 mul(i32 a, i32 b) { return (a * b) >> 14; }                                // b: 16384 = 1; a under 131072
inline i32 least(i32 a, i32 b) { return a < b ? a : b; }
inline i32 most(i32 a, i32 b) { return a > b ? a : b; }
inline i32 away(i32 a) { return a < 0 ? -a : a; }
inline u32 udiv(u32 n, u32 d) { u32 r = 0, o = 0; for (int i = n < 65536 ? 15 : n < 1u << 24 ? 23 : 31; i >= 0; i--) { r = r << 1 | (n >> i & 1); o <<= 1; if (r >= d) { r -= d; o |= 1; } } return o; }
inline u32 root(u32 n) { u32 r = 0, b = 1u << 30; while (b > n) b >>= 2; while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
inline i32 sine(i32 a) { u32 u = (u32)a & 0xffff; i32 i = (i32)(u >> 6), f = (i32)(u & 63), s = art::SINE[i]; return s + (((art::SINE[(i + 1) & 1023] - s) * f) >> 6); }
inline i32 cosine(i32 a) { return sine(a + 16384); }

struct Place { i32 a, b, c, d, x, y, size; };       // the page's turn, scale and place: x' = a x + c y + x
static Place at;
static i32 alpha;                                   // 256 = solid
static u32 ink[WIDE * TALL / 4 + 1];                 // room for one shape's cover, or for a whole creature kept to be stamped
static u8* cover;                                   // where the shape being drawn is worked out: in ink
enum { FLOORS = 4096, OVERS = 1024, STAMPS = 192 };
static u8 floors[FLOORS]; static u32 overs[OVERS];  // whole square roots, and 262144 / n: a short line needs one of each
struct Span { int16_t x, y, h; };                   // a run of one column
struct Stamp { int16_t x, y, w, h; i32 alpha; const u8* at; unsigned colour; int marks; };   // h 0: `w` spans at `at`, not a cover

static i32 px[POINTS], py[POINTS];                  // a path in the page's own places, 16ths of a pixel
static u32 drawn;                                   // pixels looked at, for the frame's cost

struct Box { i32 x0, y0, x1, y1; };                 // whole pixels, the last ones outside
enum { SQUARES = WIDE / 8, TINTS = 16 };
// Two pages of our own. `still` holds what stays the same from frame to frame, drawn again only when it changes. `live` is
// this frame's: the still picture with the moving parts over it. The base's picture is written once a frame, by send().
static u16 still[WIDE * TALL] __attribute__((aligned(4))), live[WIDE * TALL] __attribute__((aligned(4)));
static u16* page;                                   // the one being drawn on
static Box clip;                                    // and the part of it that may be
static struct { unsigned colour; u16 of[256]; } tints[TINTS]; static int tint_count, tint_next;     // a colour over black, by its cover
enum { MARKS = 1536 };
static struct { Stamp of[STAMPS]; Box mark[MARKS]; int n, on, full, marks; } kept;   // see keep() below
// Which squares of 8 by 8 pixels have a line in them this frame: a word a column of squares, a bit a square. The page
// starts black, so a black inside needs painting only where a line has been.
// Two sets, one for each page: under() has both, for the page being drawn on may show what the still one has.
static u32 lined[SQUARES], stilled[SQUARES], changed[SQUARES], owed[2][SQUARES];     // owed: what each of the display's two pictures has yet to be sent
static u32* marks;                                  // the set of the page being drawn on
inline u32 under(i32 square) { return lined[square] | stilled[square]; }
static void mark(i32 x0, i32 y0, i32 x1, i32 y1) { u32 bits = (2u << ((y1 - 1) >> 3)) - (1u << (y0 >> 3)); for (i32 x = x0 >> 3; x <= (x1 - 1) >> 3; x++) marks[x] |= bits; }
static void make_tables() { u32 k = 0; for (u32 i = 0; i < FLOORS; i++) { if ((k + 1) * (k + 1) <= i) k++; floors[i] = (u8)k; } for (u32 i = 1; i < OVERS; i++) overs[i] = udiv(4u << 16, i); }
// root() without its sixteen steps: the first six bits from the table, the rest one at a time.
inline u32 quick_root(u32 n) { if (n < FLOORS) return floors[n]; int k = 1; while (n >> (2 * k) >= FLOORS) k++; u32 r = (u32)floors[n >> (2 * k)] << k; for (u32 b = 1u << (k - 1); b; b >>= 1) if ((r + b) * (r + b) <= n) r += b; return r; }
inline void afresh() { if (!overs[1]) make_tables(); cover = (u8*)ink; kept.on = 0; alpha = 256; at.a = at.d = at.size = ONE; at.b = at.c = at.x = at.y = 0; clip.x0 = clip.y0 = 0; clip.x1 = WIDE; clip.y1 = TALL; }
static void copy_squares(i32 square, u32 rows) {    // the still picture back over a column of squares, wherever `rows` says
    for (i32 y = 0; rows; y += 8, rows >>= 1) if (rows & 1) for (i32 j = 0; j < 8; j++) { word* to = (word*)(live + (y + j) * WIDE + square * 8); const word* from = (const word*)(still + (y + j) * WIDE + square * 8); to[0] = from[0]; to[1] = from[1]; to[2] = from[2]; to[3] = from[3]; }
}
// Begins a part of the still picture again: black, and what is drawn from here to home() goes on it.
static void begin_still(i32 x0, i32 y0, i32 x1, i32 y1) {
    afresh(); page = still; marks = changed; mark(x0, y0, x1, y1); marks = stilled;
#ifdef SHORT_STILLS                                         // a still that fills no whole square. None of Frank's is one, so his pack stays the tested one, byte for byte
    const i32 top = (y0 + 7) >> 3, foot = y1 >> 3; u32 gone = top < foot ? (1u << foot) - (1u << top) : 0;
#else
    u32 gone = (1u << (y1 >> 3)) - (1u << ((y0 + 7) >> 3));
#endif
    for (i32 x = (x0 + 7) >> 3; x < x1 >> 3; x++) stilled[x] &= ~gone;     // squares wholly inside
    clip.x0 = x0; clip.y0 = y0; clip.x1 = x1; clip.y1 = y1;
    for (i32 y = y0; y < y1; y++) for (i32 x = x0; x < x1; x++) still[y * WIDE + x] = 0;
}
// Begins the frame: the still picture wherever the last frame drew, or the still one has changed.
static void home() { afresh(); for (int i = 0; i < SQUARES; i++) { u32 on = lined[i] | changed[i]; copy_squares(i, on); owed[0][i] |= on; owed[1][i] |= on; lined[i] = changed[i] = 0; } page = live; marks = lined; }
// To the base's picture. The display has two and shows them in turn. A held one still has what was sent to it two frames
// ago, and gets the squares drawn on since; one the base has just drawn is black, and gets every square with something in
// it. Side by side ones with the same rows go as one block.
static void send(void* canvas, unsigned held, unsigned picture) {
    u32* due = owed[picture & 1]; for (int i = 0; i < SQUARES; i++) { owed[0][i] |= lined[i]; owed[1][i] |= lined[i]; if (!held) due[i] = under(i); }
    for (i32 i = 0; i < SQUARES;) {
        u32 rows = due[i]; i32 e = i + 1; while (e < SQUARES && due[e] == rows) e++;
        for (i32 y = 0; rows;) { while (!(rows & 1)) { rows >>= 1; y += 8; } i32 h = 0; while (rows & 1) { rows >>= 1; h += 8; } op1f_paint_block(canvas, i * 8, y, (e - i) * 8, h, live + y * WIDE + i * 8, WIDE, held ? -1 : 0); y += h; }
        for (; i < e; i++) due[i] = 0;
    }
}
static const u16* tint(unsigned colour) {
    for (int i = 0; i < tint_count; i++) if (tints[i].colour == colour) return tints[i].of;
    int k = tint_next; tint_next = (k + 1) & (TINTS - 1); if (tint_count < TINTS) tint_count++;
    u16* to = tints[k].of; tints[k].colour = colour; u32 a = (colour & 0xf800) << 5 | (colour & 0x1f), g = colour >> 5 & 0x3f;
    for (u32 v = 0; v < 256; v++) { u32 w = v + (v >> 7), m = (a * w) >> 8; to[v] = (u16)((m & 0x1f0000) >> 5 | ((g * w) >> 8) << 5 | (m & 0x1f)); }
    return to;
}
// `colour` over one pixel, by a cover of 1 to 255, to the bit as the base's op1f_paint_mask does it: each part is
// (its own x (256 - weight) + the colour's x weight) / 256. Red and blue go together in one word.
inline void over(u16* to, u32 v, const u16* black, unsigned colour) {
    u32 p = *to; if (!p) { *to = black[v]; return; }
    u32 w = v + (v >> 7), n = 256 - w, m = (((p & 0xf800) << 5 | (p & 0x1f)) * n + ((colour & 0xf800) << 5 | (colour & 0x1f)) * w) >> 8, g = ((p >> 5 & 0x3f) * n + (colour >> 5 & 0x3f) * w) >> 8;
    *to = (u16)((m & 0x1f0000) >> 5 | g << 5 | (m & 0x1f));
}
// A block of cover, its rows `stride` bytes apart and starting on a word, on the page. Most of it is empty: four at a time.
static void lay_cover(i32 x, i32 y, i32 w, i32 h, const u8* from, i32 stride, i32 a, unsigned colour) {
    const u16* black = tint(colour); i32 skip = x < 0 ? -x : 0, end = least(w, WIDE - x);
    for (i32 j = 0; j < h; j++, from += stride) {
        u16* row = page + (y + j) * WIDE + x;
        for (i32 i = skip & ~3; i < end; i += 4) {
            if (!*(const word*)(from + i)) continue;
            for (i32 k = most(i, skip), l = least(i + 4, end); k < l; k++) { u32 v = from[k]; if (a < 256) v = (v * (u32)a) >> 8; if (v) over(row + k, v, black, colour); }
        }
    }
}
// Holds the place and puts it back at the end of its block, as the mockup's `at` does.
struct Move {
    Place old;
    Move(i32 x, i32 y, i32 angle = 0, i32 scale = ONE) {
        old.a = at.a; old.b = at.b; old.c = at.c; old.d = at.d; old.x = at.x; old.y = at.y; old.size = at.size;
        i32 s = mul(sine(angle), scale), k = mul(cosine(angle), scale);
        at.x = old.x + mul(x, old.a) + mul(y, old.c); at.y = old.y + mul(x, old.b) + mul(y, old.d);
        at.a = mul(old.a, k) + mul(old.c, s); at.b = mul(old.b, k) + mul(old.d, s);
        at.c = mul(old.c, k) - mul(old.a, s); at.d = mul(old.d, k) - mul(old.b, s); at.size = mul(old.size, scale);
    }
    ~Move() { at.a = old.a; at.b = old.b; at.c = old.c; at.d = old.d; at.x = old.x; at.y = old.y; at.size = old.size; }
};
inline void set(int i, i32 x, i32 y) { px[i] = (at.x + mul(x, at.a) + mul(y, at.c)) >> 2; py[i] = (at.y + mul(x, at.b) + mul(y, at.d)) >> 2; }

static Box box;
inline void open_box(int n, i32 reach) {            // the pixels whose middles a path of n points can reach
    i32 a = px[0], b = py[0], c = a, d = b;
    for (int i = 1; i < n; i++) { a = least(a, px[i]); c = most(c, px[i]); b = least(b, py[i]); d = most(d, py[i]); }
    box.x0 = most(clip.x0, (a - reach + 7) >> 4); box.y0 = most(clip.y0, (b - reach + 7) >> 4); box.x1 = least(clip.x1, ((c + reach - 8) >> 4) + 1); box.y1 = least(clip.y1, ((d + reach - 8) >> 4) + 1);
}
inline i32 room() { return (i32)sizeof ink - (i32)(cover - (u8*)ink); }
inline i32 stride_of(i32 w) { return (w + 3) & ~3; }
static bool wipe() {                                // false: no room left for it, only while a creature is being kept
    i32 n = (stride_of(box.x1 - box.x0) * (box.y1 - box.y0)) >> 2; if (n * 4 > room()) { kept.full = 1; return false; }
    word* to = (word*)cover; for (i32 i = 0; i < n; i++) to[i] = 0; return true;
}
inline bool nothing() { return box.x0 >= box.x1 || box.y0 >= box.y1; }
static void lay(unsigned colour) {
    i32 w = box.x1 - box.x0, h = box.y1 - box.y0;
    if (kept.on) {
        if (kept.n == STAMPS) { kept.full = 1; return; }
        Stamp& s = kept.of[kept.n++]; s.x = (int16_t)box.x0; s.y = (int16_t)box.y0; s.w = (int16_t)w; s.h = (int16_t)h; s.alpha = alpha; s.at = cover; s.colour = colour; s.marks = kept.marks; cover += stride_of(w) * h; return;
    }
    lay_cover(box.x0, box.y0, w, h, cover, stride_of(w), alpha, colour);
}
// Repeat shows the creature three times over. Between keep(true) and keep(false) nothing is painted: every shape's cover
// is left in `ink` in order. stamp() then paints the lot, moved sideways and as faint as asked. False from keep(false): it
// didn't fit, and the caller draws it the long way.
[[gnu::unused]] static bool keep(bool on) { kept.on = on; if (on) { kept.n = kept.full = kept.marks = 0; return true; } return !kept.full; }
// Solid columns.
static void columns(const Span* p, int n, i32 dx, i32 a, unsigned colour) {
    const u16* black = a < 256 ? tint(colour) : 0; u32 v = (u32)(255 * a) >> 8;
    for (int i = 0; i < n; i++, p++) {
        i32 x = p->x + dx, y = p->y, e = y + p->h; if (x < 0 || x >= WIDE) continue;
        if (!colour) {                              // black: from the first square with a line in it to the last
            u32 on = under(x >> 3) & ((2u << ((e - 1) >> 3)) - (1u << (y >> 3))); if (!on) continue;
            i32 a8 = y >> 3, b8 = (e - 1) >> 3; while (!(on >> a8 & 1)) a8++; while (!(on >> b8 & 1)) b8--;
            y = most(y, a8 * 8); e = least(e, b8 * 8 + 8);
        }
        mark(x, y, x + 1, e); u16* to = page + y * WIDE + x;
        if (a == 256) for (; y < e; y++, to += WIDE) *to = (u16)colour; else if (v) for (; y < e; y++, to += WIDE) over(to, v, black, colour);
    }
}
[[gnu::unused]] static void stamp(i32 dx, i32 faint) {
    int m = 0;
    for (int k = 0; k < kept.n; k++) {
        const Stamp& s = kept.of[k]; const u8* from = s.at; i32 a = s.alpha == 256 ? faint : (s.alpha * faint) >> 8;
        if (!s.h) { columns((const Span*)from, s.w, dx, a, s.colour); continue; }
        for (; m < s.marks; m++) { const Box& b = kept.mark[m]; i32 x0 = most(0, b.x0 + dx), x1 = least(WIDE, b.x1 + dx); if (x0 < x1) mark(x0, b.y0, x1, b.y1); }
        lay_cover(s.x + dx, s.y, s.w, s.h, from, stride_of(s.w), a, s.colour);
    }
}
// One straight piece, `half` its half width in 64ths of a pixel: each pixel keeps the most it is covered by any piece.
// ALONE: it is the whole line, so it goes straight on the page.
template <bool ALONE> static void piece(i32 ax, i32 ay, i32 bx, i32 by, i32 half, unsigned colour) {
    i32 vx = bx - ax, vy = by - ay, reach = (half + 32) >> 2, w = stride_of(box.x1 - box.x0);
    i32 x0 = most(box.x0, (least(ax, bx) - reach + 7) >> 4), x1 = least(box.x1, ((most(ax, bx) + reach - 8) >> 4) + 1);
    i32 y0 = most(box.y0, (least(ay, by) - reach + 7) >> 4), y1 = least(box.y1, ((most(ay, by) + reach - 8) >> 4) + 1);
    if (x0 >= x1 || y0 >= y1) return;
    if (!kept.on) mark(x0, y0, x1, y1); else if (kept.marks < MARKS) { Box& m = kept.mark[kept.marks++]; m.x0 = x0; m.y0 = y0; m.x1 = x1; m.y1 = y1; } else kept.full = 1;
    i32 long2 = vx * vx + vy * vy, len = (i32)quick_root((u32)long2), inv = len < OVERS ? (i32)overs[len] : (i32)udiv(4u << 16, (u32)len), far = len * (reach + 1), full = half + 32;
    drawn += (u32)((x1 - x0) * (y1 - y0)); const u16* black = ALONE ? tint(colour) : 0; const i32 a = alpha;
    for (i32 y = y0; y < y1; y++) {
        i32 wx = x0 * 16 + 8 - ax, wy = y * 16 + 8 - ay, dot = wx * vx + wy * vy, off = wx * vy - wy * vx;
        u8* out = ALONE ? 0 : cover + (y - box.y0) * w + (x0 - box.x0); u16* to = page + y * WIDE + x0;
        for (i32 x = x0; x < x1; x++, wx += 16, dot += vx * 16, off += vy * 16, out++, to++) {
            i32 d;
            if (dot <= 0) { i32 s = wx * wx + wy * wy; if (s > 4096) continue; d = art::ROOT[s]; }
            else if (dot >= long2) { i32 ex = wx - vx, ey = wy - vy, s = ex * ex + ey * ey; if (s > 4096) continue; d = art::ROOT[s]; }
            else { i32 o = away(off); if (o > far) continue; d = (o * inv) >> 16; }
            i32 c = (full - d) * 4;
            if (c > 255) c = 255;
            if (!ALONE) { if (c > *out) *out = (u8)c; continue; }
            if (a < 256) c = (c * a) >> 8;
            if (c > 0) over(to, (u32)c, black, colour);
        }
    }
}
// The path in px, py as a line `wide` 64ths of a pixel wide, round at its ends and corners.
static void stroke(int n, i32 wide, unsigned colour) {
    i32 half = mul(wide, at.size) >> 1;
    open_box(n, (half + 32) >> 2);
    if (nothing()) return;
    if (n < 3 && !kept.on) { piece<true>(px[0], py[0], px[n - 1], py[n - 1], half, colour); return; }
    if (!wipe()) return;
    if (n == 1) piece<false>(px[0], py[0], px[0], py[0], half, colour);
    for (int i = 1; i < n; i++) piece<false>(px[i - 1], py[i - 1], px[i], py[i], half, colour);
    lay(colour);
}
// The inside of a closed path: each side is walked along its own columns once, leaving where it crosses each of them.
static void fill(int n, unsigned colour) {
    enum { SIDES = 12 };
    static i32 cross[WIDE][SIDES]; static u8 many[WIDE];
    open_box(n, 0);
    if (nothing()) return;
    for (i32 x = box.x0; x < box.x1; x++) many[x] = 0;
    for (int i = 0; i < n; i++) {
        int j = i + 1 < n ? i + 1 : 0; i32 dy = py[j] - py[i], dx = px[j] - px[i];
        i32 x = most(box.x0, (least(px[i], px[j]) + 7) >> 4), end = least(box.x1, (most(px[i], px[j]) + 7) >> 4);
        if (!dx || x >= end) continue;
        i32 slope = (i32)udiv((u32)away(dy) << 10, (u32)away(dx)) * ((dx < 0) == (dy < 0) ? 1 : -1), run = (x * 16 + 8 - px[i]) * slope;
        for (; x < end; x++, run += slope * 16) { int m = many[x]; if (m == SIDES) continue; many[x] = (u8)(m + 1); i32 v = py[i] + (run >> 10), *col = cross[x]; while (m > 0 && col[m - 1] > v) { col[m] = col[m - 1]; m--; } col[m] = v; }
    }
    Span* out = (Span*)cover; int spans = 0; const int most_spans = (int)udiv((u32)room(), sizeof(Span));
    for (i32 x = box.x0; x < box.x1; x++) for (int m = 0; m + 1 < many[x]; m += 2) {
        i32 y = most(box.y0, (cross[x][m] + 7) >> 4), e = least(box.y1, (cross[x][m + 1] + 7) >> 4); if (y >= e) continue;
        if (spans == most_spans) { kept.full = 1; break; }
        out[spans].x = (int16_t)x; out[spans].y = (int16_t)y; out[spans].h = (int16_t)(e - y); spans++;
    }
    if (!kept.on) { columns(out, spans, 0, alpha, colour); return; }
    if (kept.n == STAMPS) { kept.full = 1; return; }
    Stamp& s = kept.of[kept.n++]; s.x = s.y = s.h = 0; s.w = (int16_t)spans; s.alpha = alpha; s.at = cover; s.colour = colour; cover += (spans * (i32)sizeof(Span) + 3) & ~3;
}
inline void line(i32 x0, i32 y0, i32 x1, i32 y1, unsigned colour, i32 wide = q(2)) { set(0, x0, y0); set(1, x1, y1); stroke(2, wide, colour); }
inline void dot(i32 x, i32 y, i32 radius, unsigned colour) { set(0, x, y); stroke(1, radius * 2, colour); }
enum { EMPTY = 1, HOLLOW = 0 };
// A fixed shape: its inside in black first (EMPTY), or left as it is (HOLLOW), then its outline.
static void shape(int which, unsigned colour, int inside = EMPTY, i32 wide = q(2), i32 lift = 0) {
    const art::shape_t& s = art::SHAPE[which];
    for (int pass = inside ? 0 : 1; pass < 2; pass++) for (int k = 0; k < s.n; k++) {
        const art::sub_t& u = art::SUB[s.first + k];
        for (int i = 0; i < u.n; i++) set(i, art::PT[(u.first + i) * 2], art::PT[(u.first + i) * 2 + 1] + lift);
        if (pass) stroke(u.n, wide, colour); else if (u.n > 2) fill(u.n, 0);
    }
}
static void solid(i32 x, i32 y, i32 w, i32 h, unsigned colour) { mark(x, y, x + w, y + h); for (i32 j = 0; j < h; j++) for (i32 i = 0; i < w; i++) page[(y + j) * WIDE + x + i] = (u16)colour; }
static const art::glyph_t* glyph(char c) { for (int i = 0; i < art::GLYPHS; i++) if (art::GLYPH[i].ch == c) return &art::GLYPH[i]; return 0; }
enum { LEFT, MIDDLE, RIGHT };
// Words in the page's own letters. `scale`: 16384 = one unit of the alphabet a pixel.
static void text(const char* s, i32 x, i32 y, i32 scale, unsigned colour, i32 wide, int side = LEFT) {
    i32 n = 0; for (const char* c = s; *c; c++) { const art::glyph_t* g = glyph(*c); if (g) n += g->wide + 96; }
    n = ((n - 96) * (scale >> 2)) >> 12; if (side == MIDDLE) x -= n >> 1; else if (side == RIGHT) x -= n;
    for (; *s; s++) {
        const art::glyph_t* g = glyph(*s); if (!g) continue;
        if (g->shape >= 0) { const art::shape_t& h = art::SHAPE[g->shape]; for (int k = 0; k < h.n; k++) { const art::sub_t& u = art::SUB[h.first + k]; for (int i = 0; i < u.n; i++) set(i, x + ((art::PT[(u.first + i) * 2] * (scale >> 2)) >> 12), y + ((art::PT[(u.first + i) * 2 + 1] * (scale >> 2)) >> 12)); stroke(u.n, wide, colour); } }
        x += ((g->wide + 96) * (scale >> 2)) >> 12;
    }
}
} // namespace draw
