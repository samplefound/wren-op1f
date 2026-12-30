// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Wren's page: the birds on wires of mockups/wren/screen.js, picked 2026-12-27, function for function. Its
// numbers are that file's. Change nothing here that isn't changed there first. A bird is a note that sounds, and a wire is
// an octave. The words, the wires and the sixteen chords are the still picture, drawn again only where they change.
#pragma once
#define DRAW_ART "../wren/art.h"
#define SHORT_STILLS                                        // the arp's Hold is drawn as one
#include "../pack/draw.h"
namespace birds {
using namespace draw;
enum : unsigned { BLUE = rgb(0x5f94cf), OCHRE = rgb(0xc8954f), GREY = rgb(0xb9bbbd), RED = rgb(0xee3a26), WHITE = rgb(0xe9ebe8), DIM = rgb(0x4a4d50), MID = rgb(0x85888b) };
static const u16 INK[4] = {BLUE, OCHRE, GREY, RED};
enum { NAMES = 48, WORDS = 24, CELLS = 16, CELLS_A_FRAME = 4, FLOCK = 16, FAR = 34, FOOT = 195, SIDE = 332, HEAD = 58 };
// What the page says. row: the last chord's, -1 before the first. down: a bit a chord key that is held. mode: the tab. arp: what the arp plays, while another page is up.
struct Look { char name[NAMES], roman[WORDS], notes[WORDS], tag[WORDS], num[CELLS][8], tail[CELLS][WORDS], label[4][WORDS], value[4][WORDS], mode[12], arp[40]; int row; u32 down; };
static Look shown; static bool begun;
struct Bird { u8 note, row, bass, wire, on; i32 x, in, sing; };
struct Gone { u8 note, bass, t; i32 x, y; };                 // t 0: nobody
static Bird flock[FLOCK]; static Gone gone[FLOCK]; static int next_gone;
static u32 spotted[4]; static i32 spot_x[128]; static u8 owner[128];         // where each note of the held chords sits, and whose it is: row, and 4 for the bass
static u32 f; static int doze, zs;

static bool same(const char* a, const char* b) { while (*a && *a == *b) a++, b++; return *a == *b; }
static void copy(char* to, const char* from) { while ((*to++ = *from++)) {} }
static bool differs(char* was, const char* is) { if (same(was, is)) return false; copy(was, is); return true; }
static i32 width(const char* s) { i32 n = 0; for (; *s; s++) { const art::glyph_t* g = glyph(*s); if (g) n += g->wide + 96; } return n ? n - 96 : 0; }
static i32 scaled(i32 n, i32 k) { return (n * (k >> 2)) >> 12; }
static i32 fit(i32 wide, i32 room, i32 most_scale) { return wide > 0 ? least(most_scale, (i32)udiv((u32)room << 14, (u32)wide)) : most_scale; }        // the scale at which `wide` fills `room`, both in 64ths

static i32 natural(int m) { return q(42) + (((most(24, least(100, m)) - 24) * 55619) >> 8); }          // where a note sits by its height alone
static i32 wire_y(int w, i32 x) { return q(172) - w * q(21) + ((sine(((x - q(26)) * 452) >> 8) * 576) >> 14); }         // half a turn from pole to pole

// ---- the birds ----
static void lines(const int16_t* p, int n, i32 wide, unsigned colour) { for (int i = 0; i < n; i++) set(i, p[i * 2], p[i * 2 + 1]); stroke(n, wide, colour); }
static void bird(i32 x, i32 y, unsigned colour, i32 sing, bool bass, int kind, bool flying, i32 beat) {      // its feet at x, y. sing: how open the beak is, 16384 = 1
    static const int16_t EARS[2][6] = {{q(-1), q(-18.5), q(-2), q(-23), q(2), q(-19)}, {q(2), q(-19), q(5), q(-23), q(6), q(-18)}};
    static const int16_t PLUME[4] = {q(1), q(-19), q(-1), q(-24)}, CREST[6] = {q(-1), q(-23), q(2), q(-19), q(4), q(-24)}, WING[6] = {q(-3), q(-11), 0, q(-7), q(3), q(-10)};
    Move m(x, y, 0, bass ? part(1.25) : (i32)ONE); const i32 wide = bass ? q(1.6) : q(2), thin = bass ? q(1.2) : q(1.5), b = sing >> 8;        // b in 64ths
    if (!flying) { line(q(-2), 0, q(-2), q(-4), colour, thin); line(q(2), 0, q(2), q(-4), colour, thin); }
    shape(art::BIRD, colour, EMPTY, wide);
    set(0, q(8), q(-14) - b); set(1, q(13), q(-14) - b * 3); set(2, q(8.4), q(-12.5)); stroke(3, wide, colour);
    if (sing > part(.15)) line(q(8.2), q(-11.5), q(12), q(-10) + b * 2, colour, wide);
    if (bass) { lines(EARS[0], 3, wide, colour); lines(EARS[1], 3, wide, colour); }          // the bass has ears: an owl
    else if (kind == 1) lines(PLUME, 2, wide, colour); else if (kind == 3) lines(CREST, 3, wide, colour);
    dot(q(3.6), q(-14.5), bass ? q(1.9) : q(1.3), colour);
    if (flying) { set(0, q(-3), q(-11)); set(1, q(-7), q(-11) - ((sine(beat) * 11) >> 8)); set(2, q(2), q(-10)); stroke(3, wide, colour); }
    else lines(WING, 3, thin, colour);
}
static int kind_of(u32 note) { while (note >= 5) note -= 5; return (int)note; }
// Finds each note of the held chords its place, low to high, no two closer than a bird. The ones already there move over.
static void perch(const u32* notes) {
    static u8 of[128]; static i32 x[128]; int n = 0;
    for (int m = 0; m < 128; m++) if (notes[m >> 5] >> (m & 31) & 1) { of[n] = (u8)m; x[n] = natural(m); n++; }
    if (!n) return;
    const i32 gap = n < 2 ? q(27) : least(q(27), (i32)udiv(q(262), (u32)n - 1));
    for (int i = 1; i < n; i++) x[i] = most(x[i], x[i - 1] + gap);
    if (x[n - 1] > q(302)) { x[n - 1] = q(302); for (int i = n - 2; i >= 0; i--) x[i] = least(x[i], x[i + 1] - gap); }
    for (int i = 0; i < 4; i++) spotted[i] = notes[i];
    for (int i = 0; i < n; i++) spot_x[of[i]] = x[i];
    for (int i = 0; i < FLOCK; i++) if (flock[i].on && (notes[flock[i].note >> 5] >> (flock[i].note & 31) & 1)) flock[i].x = spot_x[flock[i].note];
}
static u8 wire_of(int note) { int w = 0; for (int v = 44; v <= note && w < 4; v += 12) w++; return (u8)w; }
// The notes sounding now, a bit each: a new one lands, and one that ended flies off.
static void hear(const u32* notes) {
    u32 there[4] = {0, 0, 0, 0};
    for (int i = 0; i < FLOCK; i++) {
        Bird& b = flock[i]; if (!b.on) continue;
        if (notes[b.note >> 5] >> (b.note & 31) & 1) { there[b.note >> 5] |= 1u << (b.note & 31); continue; }
        Gone& g = gone[next_gone]; next_gone = (next_gone + 1) & (FLOCK - 1); g.note = b.note; g.bass = b.bass; g.x = b.x; g.y = wire_y(b.wire, b.x); g.t = 1; b.on = 0;
    }
    for (int w = 0; w < 4; w++) for (u32 left = notes[w] & ~there[w]; left;) {
        int bit = 0; while (!(left >> bit & 1)) bit++; left &= left - 1; int m = w * 32 + bit, i = 0; while (i < FLOCK && flock[i].on) i++;
        if (i == FLOCK) return;                                // the wires are full
        Bird& b = flock[i]; bool known = spotted[w] >> bit & 1; b.note = (u8)m; b.row = owner[m] & 3; b.bass = owner[m] >> 2 & 1; b.x = known ? spot_x[m] : natural(m); b.wire = wire_of(m); b.in = b.sing = ONE; b.on = 1;
    }
}

// ---- what stays the same from frame to frame ----
static void scene(const Look& o) {                          // the poles, the wires, and the tab that names the knobs' bank
    begin_still(0, HEAD, SIDE, FOOT);
    for (int side = 0; side < 2; side++) {
        const i32 x = side ? q(326) : q(16), in = side ? q(-10) : q(10); line(x, q(60), x, q(188), DIM);
        for (int w = 0; w < 5; w++) { i32 y = q(172) - w * q(21); line(x - q(6), y, x + in, y, DIM); }
    }
    for (int w = 0; w < 5; w++) { int n = 0; for (i32 x = q(26); x <= q(316); x += q(10)) set(n++, x, wire_y(w, x)); stroke(n, q(1), MID); }
    const i32 n = o.mode[0] ? ((scaled(width(o.mode), part(1.5)) + 32) >> 6) + 12 : 0;
    if (n) { solid(26, 182, n, FOOT - 182, WHITE); text(o.mode, q(32), q(192), part(1.5), 0, q(1.8)); }
    if (o.arp[0]) text(o.arp, q(320), q(193), part(1.3), MID, q(1.3), RIGHT);
    begin_still(0, FOOT, WIDE, 198); line(0, q(196), q(480), q(196), n ? WHITE : DIM, q(1)); if (n) solid(26, FOOT, n, 1, WHITE);
}
static void chord(const Look& o) {
    begin_still(0, 0, SIDE, HEAD); if (o.row < 0) { text("Wren", q(10), q(32), part(4), WHITE, q(2.5)); text("press a chord", q(10), q(54), part(1.8), MID, q(1.5)); return; }
    text(o.name, q(10), q(32), fit(width(o.name), q(314), part(4)), WHITE, q(2.5)); text(o.roman, q(10), q(54), part(1.8), INK[o.row], q(1.5)); text(o.notes, q(322), q(54), part(1.6), MID, q(1.5), RIGHT);
}
static void cell(const Look& o, int i) {                    // one of the sixteen, one row a knob
    const int r = i >> 2, x = 343 + (i & 3) * 33, y = 26 + r * 41; const bool down = o.down >> i & 1; begin_still(x, y, x + 33, y + 41);
    if (down) solid(x, y, 32, 37, INK[r]);
    text(o.num[i], x * 64 + q(16), y * 64 + q(20), part(2), down ? 0u : (unsigned)WHITE, q(2), MIDDLE);
    if (o.tail[i][0]) text(o.tail[i], x * 64 + q(16), y * 64 + q(32), fit(width(o.tail[i]), q(29), part(1.3)), down ? 0u : (unsigned)MID, q(1.2), MIDDLE);
}
static void knob(const Look& o, int i) {
    const int x = 10 + i * 118; begin_still(x - 2, 198, x + 116 > WIDE ? (int)WIDE : x + 116, TALL); solid(x, 203, 4, 15, INK[i]); if (!o.label[i][0]) return;
    const i32 n = scaled(width(o.label[i]), part(1.5)); text(o.label[i], x * 64 + q(10), q(215), part(1.5), MID, q(1.3));
    text(o.value[i], x * 64 + q(17) + n, q(215), fit(width(o.value[i]), q(88) - n, part(1.8)), INK[i], q(1.6));
}
static void keep_still(const Look& o) {
    const bool all = !begun; begun = true;
    if (differs(shown.mode, o.mode) | differs(shown.arp, o.arp) | all) scene(o);
    if (differs(shown.name, o.name) | differs(shown.roman, o.roman) | differs(shown.notes, o.notes) | (shown.row != o.row) | all) { shown.row = o.row; chord(o); }
    if (differs(shown.tag, o.tag) | all) { begin_still(SIDE, 0, WIDE, 26); text(o.tag, q(470), q(16), part(1.6), MID, q(1.5), RIGHT); }
    if (all) { begin_still(SIDE, 26, 343, FOOT); for (int r = 0; r < 4; r++) line(q(337), (29 + r * 41) * 64, q(337), (59 + r * 41) * 64, INK[r], q(3)); }
    // All sixteen at once, as a new genre asks, would take the whole of a frame, so no more than CELLS_A_FRAME are drawn in one.
    // The rest are still different in the next, and wait for it. The keys that moved go first.
    const u32 moved = all ? 0u : shown.down ^ o.down; int room = all ? (int)CELLS : (int)CELLS_A_FRAME;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < CELLS && room; i++) {
        const bool key = moved >> i & 1; if (pass == 0 ? !key : key) continue;
        if (differs(shown.num[i], o.num[i]) | differs(shown.tail[i], o.tail[i]) | key | all) { shown.down = (shown.down & ~(1u << i)) | (o.down & 1u << i); cell(o, i); room--; }
    }
    for (int i = 0; i < 4; i++) if (differs(shown.label[i], o.label[i]) | differs(shown.value[i], o.value[i]) | all) knob(o, i);
}

static void sleeper() {                                     // on the middle wire, when nothing sounds
    const i32 x = q(250), y = wire_y(2, x); if (++doze == 40) { doze = 0; if (++zs == 3) zs = 0; }
    { Move m(x, y); shape(art::SLEEPER, MID); line(q(2), q(-8), q(5), q(-7), MID); }
    for (int i = 0; i <= zs; i++) text("z", x + q(14) + i * q(8), y - q(14) - i * q(8), ONE + i * part(.4), MID, q(1.5));
}
static void paint(void* canvas, const Look& o, unsigned held = 0, unsigned picture = 0) {
    f++; keep_still(o); home(); clip.y0 = HEAD; clip.x1 = SIDE; clip.y1 = FOOT;             // nothing that moves leaves the wires' part
    bool any = false; for (int i = 0; i < FLOCK; i++) any |= flock[i].on || gone[i].t;
    if (!any) sleeper();
    for (int w = 4; w >= 0; w--) for (int i = 0; i < FLOCK; i++) {
        Bird& b = flock[i]; if (!b.on || b.wire != w) continue;
        b.in = mul(b.in, part(.55)); b.sing = most(part(.25), mul(b.sing, part(.97))); const int k = kind_of(b.note); const i32 bob = most(0, sine((i32)(f * (u32)turn(.22)) + k * turn(1)) >> 9);
        bird(b.x - ((b.in * 14) >> 8), wire_y(w, b.x) - ((b.in * 30) >> 8) - bob, INK[b.row], b.sing, b.bass, k, b.in > part(.12), (i32)(f * (u32)turn(1)));
    }
    static const u8 DRIFT[4] = {96, 118, 141, 163};         // 64ths of a pixel a frame
    for (int i = 0; i < FLOCK; i++) {
        Gone& g = gone[i]; if (!g.t) continue; const i32 t = g.t;
        bird(g.x + t * DRIFT[g.note & 3], g.y - ((t * t * 41) >> 2) - t * 64, MID, 0, g.bass, kind_of(g.note), true, t * turn(.9)); g.t = t == FAR ? 0 : (u8)(t + 1);
    }
    send(canvas, held, picture);
}
} // namespace birds
