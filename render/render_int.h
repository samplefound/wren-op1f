// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Wren's chords and their playing, in whole numbers, for an open-field pack on the OP-1 Field. Ported from
// Wren x FM-1 (app/render/rn_engine.c and rn_play.c, d7b8a47), which is held to render.html chord for chord.
//
// What a pack may not use, and so what changed: no floating point, no division by a variable, no 64-bit multiplication,
// no memcpy or memset, nothing large on a stack. The random draws stay in the page's order, marked RNG, and that order is
// the one thing never to tidy. The two MIDI ports of the FM-1 are gone, because here a note goes straight to the synth.
//
// The threads, for whoever writes the pack: Takes and grid() belong in the frame function. Player keeps its own state and
// takes no lock, so the pack calls it from one place at a time.
#ifndef RENDER_INT_H
#define RENDER_INT_H
#include <stdint.h>

namespace renfield {
typedef uint8_t u8; typedef int8_t i8; typedef uint32_t u32; typedef int32_t i32;

enum { SCALES = 9, GENRES = 7, KEYS = 12, NOTES = 6, PADS = 16, ROWS = 4, ROW_TAKES = 20, ROW_SEARCH = 160, NAME = 16 };
enum { MAJ, MIN, DOM, SUS, AUG, DIM };                      // a chord's class, in the page's order
enum { TIGHT, BALANCED, LOOSE };                            // Deviation
enum { BASS_OFF, BASS_ROOT, BASS_TONE };
enum { HUMANIZES = 5, STRUMS = 5, DIRECTIONS = 5, VELOCITY = 100, MIN_HOLD_MS = 40, VOICING_MOST = 12 };
enum { DIR_UP, DIR_DOWN, DIR_OUTIN, DIR_INOUT, DIR_RANDOM };

// size: the notes in a chord before any bass, 3 to 5. tonic: 60, plus the key, plus the octave in semitones.
struct Settings { u8 scale, genre, dev, bass, voicelead, size, tonic; };
struct Chord { u8 degree, cls, n, midis[NOTES]; char letter[NAME], roman[NAME]; };      // the bass first when there is one

// ---- sums a pack has no library for ----
inline u32 mulhi(u32 a, u32 b) {                            // the high word of a 32 by 32 bit product, from 16-bit halves
    u32 al = a & 0xffff, ah = a >> 16, bl = b & 0xffff, bh = b >> 16;
    u32 m = ah * bl + ((al * bl) >> 16), k = al * bh + (m & 0xffff);
    return ah * bh + (m >> 16) + (k >> 16);
}
inline u32 by1000(u32 x) { return mulhi(x, 0x10624dd3u) >> 6; }                       // x / 1000, exact for every x
inline i32 seventh(i32 x) { return ((x + 7) * 37 >> 8) - 1; }                         // floor(x / 7), x from -7 to 70
inline i32 mod7(i32 x) { return x - seventh(x) * 7; }
inline i32 mod12(i32 x) { x += 24; return x - (x * 171 >> 11) * 12; }                 // x mod 12, x from -24 to 480
// a * b / c for a * b / c under 2^32 and c under 2^31: the 64-bit product, divided a bit at a time.
inline u32 muldiv(u32 a, u32 b, u32 c) {
    u32 r = mulhi(a, b), lo = a * b, q = 0;
    for (int i = 0; i < 32; i++) { r = r << 1 | lo >> 31; lo <<= 1; q <<= 1; if (r >= c) { r -= c; q |= 1; } }
    return q;
}
inline u32 next(u32& x) { u32 v = x; v ^= v << 13; v ^= v >> 17; v ^= v << 5; return x = v; }        // xorshift32
inline u32 pick(u32& x, u32 n) { return ((next(x) >> 8) * n) >> 24; }                 // floor(random * n), n under 256
inline void sort(i32* m, int n) { for (int a = 1; a < n; a++) for (int b = a; b > 0 && m[b] < m[b - 1]; b--) { i32 t = m[b]; m[b] = m[b - 1]; m[b - 1] = t; } }

// ---- the tables, as rn_engine.c has them ----
static const i8 SCALE[SCALES][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10},
    {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10}, {0, 1, 3, 5, 6, 8, 10},
    {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 11}};
static const char NOTE[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char ROMAN[7][4] = {"I", "II", "III", "IV", "V", "VI", "VII"};
enum { Q_TRIAD, Q_SEVENTH, Q_NINTH, Q_SUS2, Q_SUS4, Q_SUS4_7, Q_SIX, Q_ADD9, QUALS };
static const u8 QUAL_N[QUALS] = {3, 4, 5, 3, 3, 4, 4, 4};
static const i8 QUAL_STEPS[QUALS][5] = {{0, 2, 4}, {0, 2, 4, 6}, {0, 2, 4, 6, 8}, {0, 1, 4}, {0, 3, 4}, {0, 3, 4, 6}, {0, 2, 4, 5}, {0, 2, 4, 8}};
enum { OPEN_CLOSED, OPEN_DROP2, OPEN_WIDE };
enum { RANGE_LO = 36, RANGE_HI = 88, BASS_FLOOR = 28 };
struct Genre { u8 nmajor, nminor, majlen[6], minlen[6]; i8 major[6][4], minor[6][4]; u8 ncore, ncolor, core[3], color[3], size, size_floor, bass, invert, nopen, open[3]; i8 reg; };
static const Genre GENRE[GENRES] = {
    {3, 3, {4, 4, 4}, {4, 4, 4}, {{0, 3, 5, 3}, {0, 5, 3, 0}, {0, 2, 3, 5}}, {{0, 5, 2, 6}, {0, 3, 0, 6}, {0, 6, 3, 5}}, 3, 2, {Q_SUS2, Q_SUS4, Q_ADD9}, {Q_NINTH, Q_SEVENTH}, 5, 0, 0, 1, 1, {OPEN_WIDE}, 0},  // Ambient
    {5, 3, {4, 4, 4, 4, 4}, {4, 4, 4}, {{5, 1, 4, 0}, {0, 2, 3, 4}, {3, 4, 2, 5}, {0, 4, 5, 3}, {0, 3, 4, 0}}, {{0, 3, 6, 2}, {0, 5, 3, 4}, {0, 2, 5, 4}}, 2, 3, {Q_NINTH, Q_SIX}, {Q_ADD9, Q_SEVENTH, Q_SUS4}, 5, 0, 2, 1, 1, {OPEN_DROP2}, 0},  // Gospel
    {4, 4, {4, 4, 4, 4}, {4, 4, 4, 4}, {{1, 4, 0, 3}, {5, 1, 4, 0}, {1, 4, 5, 3}, {0, 3, 1, 4}}, {{0, 6, 5, 3}, {0, 3, 6, 5}, {1, 4, 0, 5}, {0, 5, 3, 6}}, 2, 1, {Q_SEVENTH, Q_NINTH}, {Q_SUS4_7}, 4, 1, 1, 0, 1, {OPEN_CLOSED}, 12},  // House
    {3, 3, {4, 4, 4}, {4, 4, 4}, {{1, 4, 0, 5}, {0, 5, 1, 4}, {3, 2, 1, 0}}, {{0, 5, 3, 6}, {1, 4, 0, 5}, {0, 3, 6, 5}}, 2, 1, {Q_SEVENTH, Q_NINTH}, {Q_ADD9}, 4, 1, 1, 0, 1, {OPEN_CLOSED}, 0},  // Lo-fi / Boom Bap
    {4, 4, {4, 4, 4, 4}, {4, 4, 4, 4}, {{1, 4, 0, 5}, {3, 2, 1, 4}, {0, 3, 1, 4}, {1, 4, 2, 5}}, {{0, 3, 6, 2}, {1, 4, 0, 3}, {0, 5, 1, 4}, {0, 3, 5, 4}}, 2, 3, {Q_SEVENTH, Q_NINTH}, {Q_ADD9, Q_SIX, Q_SUS4_7}, 5, 0, 2, 1, 1, {OPEN_DROP2}, 0},  // Neo-Soul / R&B
    {6, 4, {4, 4, 4, 3, 3, 4}, {4, 3, 4, 4}, {{0, 4, 5, 3}, {0, 5, 3, 4}, {5, 3, 0, 4}, {0, 3, 4}, {3, 4, 0}, {0, 4, 3, 4}}, {{0, 5, 2, 6}, {0, 3, 4}, {0, 5, 3, 4}, {0, 6, 5, 4}}, 1, 2, {Q_TRIAD}, {Q_SUS4, Q_ADD9}, 3, 0, 1, 0, 1, {OPEN_CLOSED}, 0},  // Pop / Rock
    {3, 4, {4, 4, 4}, {4, 4, 4, 4}, {{5, 3, 0, 4}, {5, 4, 3, 4}, {5, 2, 3, 4}}, {{0, 5, 6, 5}, {0, 6, 5, 6}, {0, 5, 2, 6}, {0, 3, 0, 5}}, 2, 1, {Q_TRIAD, Q_SEVENTH}, {Q_SUS2}, 3, 0, 1, 0, 1, {OPEN_CLOSED}, -12},  // Trap
};

// ---- one chord ----
inline void realize(const i8* scale, i32 degree, int q, i32* out) { for (int i = 0; i < QUAL_N[q]; i++) { i32 x = degree + QUAL_STEPS[q][i]; out[i] = scale[mod7(x)] + seventh(x) * 12; } }
inline i32 least(const i32* m, int n) { i32 v = m[0]; for (int i = 1; i < n; i++) if (m[i] < v) v = m[i]; return v; }
inline i32 most(const i32* m, int n) { i32 v = m[0]; for (int i = 1; i < n; i++) if (m[i] > v) v = m[i]; return v; }
// The rotation whose mean is nearest the last chord's, the first of equals winning, the means compared as fractions.
inline void voice_lead(i32* t, int n, bool have, i32 psum, i32 pn) {
    if (!have) return;
    int best = 0; i32 best_d = -1;
    for (int inv = 0; inv < n; inv++) { i32 sum = 0; for (int k = 0; k < n; k++) sum += t[k] + (k < inv ? 12 : 0); i32 d = sum * pn - psum * n; if (d < 0) d = -d; if (best_d < 0 || d < best_d) { best_d = d; best = inv; } }
    for (int k = 0; k < best; k++) t[k] += 12;
}
inline void open_style(i32* m, int n, int style) {
    if (style == OPEN_CLOSED || n < 3) return;
    m[n - 2] -= 12;
    if (style == OPEN_WIDE) { if (n >= 4) m[n - 4] -= 12; else m[n - 1] += 12; }
    sort(m, n);
}
inline void fit_range(i32* m, int n) {                      // whole octaves, and only while the other end stays inside
    while (most(m, n) > RANGE_HI && least(m, n) - 12 >= RANGE_LO) for (int i = 0; i < n; i++) m[i] -= 12;
    while (least(m, n) < RANGE_LO && most(m, n) + 12 <= RANGE_HI) for (int i = 0; i < n; i++) m[i] += 12;
}
// The genre's qualities that fit the chord size, weighted by Deviation by repetition. A pick is an index into it.
inline int quality_pool(const Genre& g, int cap, int dev, u8* pool) {
    u8 core[3], color[3]; int nc = 0, nl = 0, n = 0;
    for (int i = 0; i < g.ncore; i++) { int q = g.core[i]; if (QUAL_N[q] <= cap && (!g.size_floor || QUAL_N[q] >= cap)) core[nc++] = (u8)q; }
    for (int i = 0; i < g.ncolor; i++) { int q = g.color[i]; if (QUAL_N[q] <= cap && (!g.size_floor || QUAL_N[q] >= cap)) color[nl++] = (u8)q; }
    if (!nc) { core[0] = cap >= 5 ? Q_NINTH : cap >= 4 ? Q_SEVENTH : Q_TRIAD; nc = 1; }
    int sw = dev == TIGHT ? 1 : dev == LOOSE ? 2 : 3, cw = dev == TIGHT ? 0 : dev == LOOSE ? 2 : 1;
    for (int i = 0; i < nc; i++) for (int k = 0; k < sw; k++) pool[n++] = core[i];
    for (int i = 0; i < nl; i++) for (int k = 0; k < cw; k++) pool[n++] = color[i];
    return n;
}
inline int chord_class(const i32* t, int n, int q) {
    if (q == Q_SUS2 || q == Q_SUS4 || q == Q_SUS4_7) return SUS;
    i32 third = t[1] - t[0], fifth = t[2] - t[0];
    if (fifth == 6) return n >= 4 && t[3] - t[0] == 10 ? MIN : DIM;
    if (fifth == 8) return AUG;
    if (third == 3) return MIN;
    if (n >= 4 && t[3] - t[0] == 10) return DOM;
    return MAJ;
}
inline char* cat(char* at, const char* s) { while (*s) *at++ = *s++; *at = 0; return at; }
inline void small(char* c) { for (; *c; c++) *c = (char)(*c - 'A' + 'a'); }
inline char* chord_label(int degree, const i32* t, int q, char* out) {
    char* r = cat(out, ROMAN[degree]); i32 third = t[1] - t[0], fifth = t[2] - t[0];
    if (q == Q_SUS2) return cat(r, "sus2");
    if (q == Q_SUS4) return cat(r, "sus4");
    if (q == Q_SUS4_7) return cat(r, "7sus4");
    if (third == 3) small(out);
    if (q == Q_SIX) return cat(r, "6");
    if (q == Q_ADD9) return cat(r, "add9");
    if (q == Q_TRIAD) return cat(r, fifth == 6 ? "dim" : fifth == 8 ? "aug" : "");
    i32 sev = t[3] - t[0];
    if (q == Q_NINTH) return cat(r, sev == 11 ? "maj9" : "9");
    return cat(r, fifth == 6 && sev == 9 ? "dim7" : fifth == 6 && sev == 10 ? "m7b5" : sev == 11 ? "maj7" : "7");
}
inline char* letter_label(int root_pc, const i32* t, int q, char* out) {
    char* l = cat(out, NOTE[root_pc]); i32 fifth = t[2] - t[0]; bool min = t[1] - t[0] == 3;
    if (q == Q_SUS2) return cat(l, "sus2");
    if (q == Q_SUS4) return cat(l, "sus4");
    if (q == Q_SUS4_7) return cat(l, "7sus4");
    if (q == Q_SIX) return cat(l, min ? "m6" : "6");
    if (q == Q_ADD9) return cat(l, min ? "m(add9)" : "add9");
    if (q == Q_TRIAD) return cat(l, fifth == 6 ? "dim" : fifth == 8 ? "aug" : min ? "m" : "");
    i32 sev = t[3] - t[0];
    if (q == Q_NINTH) return cat(l, min ? "m9" : sev == 11 ? "maj9" : "9");
    if (fifth == 6 && sev == 9) return cat(l, "dim7");
    if (fifth == 6 && sev == 10) return cat(l, "m7b5");
    if (sev == 11) return cat(l, min ? "mMaj7" : "maj7");
    return cat(l, min ? "m7" : "7");
}
inline u8 midi(i32 m) { return (u8)(m < 0 ? 0 : m > 127 ? 127 : m); }
struct Lead { bool have; i32 sum, n; };                     // the last chord's notes, for Voice-lead
inline void build(const Settings& e, u32& rng, int deg, Lead& lead, const u8* pool, int npool, int force, int open, Chord& out) {
    const i8* scale = SCALE[e.scale]; const Genre& gen = GENRE[e.genre]; int q; i32 tb[5], t[NOTES], m[NOTES];
    if (force >= 0) q = force;
    else {
        u8 legal[16]; int nl = 0;
        for (int i = 0; i < npool; i++) { realize(scale, deg, pool[i], tb); if (chord_class(tb, QUAL_N[pool[i]], pool[i]) != DIM) legal[nl++] = pool[i]; }
        q = nl ? legal[pick(rng, (u32)nl)] : pool[pick(rng, (u32)npool)];             // RNG: the quality
    }
    realize(scale, deg, q, tb);
    if (chord_class(tb, QUAL_N[q], q) == DIM) { q = Q_SUS4; realize(scale, deg, q, tb); }
    int n = QUAL_N[q];
    for (int i = 0; i < n; i++) t[i] = tb[i];
    if (e.voicelead) voice_lead(t, n, lead.have, lead.sum, lead.n);
    else if (gen.invert) { int inv = (int)pick(rng, (u32)n); for (int k = 0; k < inv; k++) t[k] += 12; sort(t, n); }        // RNG: the inversion
    lead.have = true; lead.n = n; lead.sum = 0;
    for (int i = 0; i < n; i++) lead.sum += m[i] = e.tonic + t[i];
    open_style(m, n, open);
    for (int i = 0; i < n; i++) m[i] += gen.reg;
    fit_range(m, n);
    int root = mod12(e.tonic + scale[deg]), bass_pc = root, at = 0;
    if (e.bass != BASS_OFF) {
        i32 bd = scale[deg]; bool is_root = true;
        if (e.bass == BASS_TONE) { int st = QUAL_STEPS[q][pick(rng, (u32)n)]; is_root = st == 0; i32 x = deg + st; bd = scale[mod7(x)] + seventh(x) * 12; }       // RNG: the bass's chord tone
        i32 bm = e.tonic + bd - 12, lo = least(m, n);
        while (bm >= lo) bm -= 12;
        while (bm < BASS_FLOOR && bm + 12 < lo) bm += 12;
        if (!is_root) bass_pc = mod12(bm);
        out.midis[at++] = midi(bm);
    }
    for (int i = 0; i < n; i++) out.midis[at++] = midi(m[i]);
    out.n = (u8)at; out.cls = (u8)chord_class(tb, n, q); out.degree = (u8)deg;
    char *r = chord_label(deg, tb, q, out.roman), *l = letter_label(root, tb, q, out.letter);
    if (bass_pc != root) { cat(cat(r, "/"), NOTE[bass_pc]); cat(cat(l, "/"), NOTE[bass_pc]); }
}
// Sixteen chords, four rows of four. Each row is one progression of the genre's.
inline void row_chords(const Settings& e, u32& rng, Chord* out) {
    const Genre& gen = GENRE[e.genre]; bool minorish = SCALE[e.scale][2] == 3; u8 pool[16]; int npool = quality_pool(gen, e.size, e.dev, pool);
    for (int r = 0; r < ROWS; r++) {
        u32 pi = pick(rng, minorish ? gen.nminor : gen.nmajor);                       // RNG: the progression
        const i8* prog = minorish ? gen.minor[pi] : gen.major[pi]; int plen = minorish ? gen.minlen[pi] : gen.majlen[pi];
        int force = e.dev == TIGHT ? pool[pick(rng, (u32)npool)] : -1;                // RNG: the row's quality
        int open = gen.open[pick(rng, gen.nopen)];                                    // RNG: the row's openness
        Lead lead; lead.have = false; lead.sum = 0; lead.n = 1;
        for (int k = 0; k < 4; k++) build(e, rng, prog[k < plen ? k : k - plen], lead, pool, npool, force, open, out[r * 4 + k]);
    }
}

// ---- the Rows knobs ----
// Take t of a row is the t-th different row over candidate seeds 0, 1, 2 and on. The search runs a few candidates a frame,
// and the grid in place goes on playing until it ends.
inline u32 cand_seed(u32 c) { u32 x = (c + 1) * 0x9e3779b1u ^ 0x5346526eu; x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x ? x : 1; }       // never change it
inline void row_hash(const Chord* c, u32& a, u32& b) {
    a = 2166136261u; b = 0x9e3779b9u;
    for (int k = 0; k < 4; k++) {
        const Chord& h = c[k]; int i = -1, stage = 0;        // the note count, the notes, the letter name and its end
        for (;;) {
            u32 v = stage == 0 ? h.n : stage == 1 ? h.midis[i] : (u8)h.letter[i];
            a = (a ^ v) * 16777619u; b = (b ^ v) * 0x85ebca6bu; b ^= b >> 13;
            if (stage == 2 && !v) break;
            i++; if (stage == 0) stage = 1; else if (stage == 1 && i == h.n) { stage = 2; i = 0; }
        }
    }
}
struct Takes {
    Settings set; u32 tried; u8 count[ROWS], seed[ROWS][ROW_TAKES]; u32 hash[ROWS][ROW_TAKES][2];
    Chord grid[PADS];                                       // the search's own, so that nothing large is on a stack
    bool done() const { return tried >= ROW_SEARCH; }
    void start(const Settings& e) { set.scale = e.scale; set.genre = e.genre; set.dev = e.dev; set.bass = e.bass; set.voicelead = e.voicelead; set.size = e.size; set.tonic = e.tonic; tried = 0; for (int h = 0; h < ROWS; h++) count[h] = 0; }
    bool step(int budget) {
        for (; budget > 0 && !done(); budget--) {
            if (count[0] >= ROW_TAKES && count[1] >= ROW_TAKES && count[2] >= ROW_TAKES && count[3] >= ROW_TAKES) { tried = ROW_SEARCH; break; }
            u32 rng = cand_seed(tried); row_chords(set, rng, grid);
            for (int h = 0; h < ROWS; h++) {
                int n = count[h]; if (n >= ROW_TAKES) continue;
                u32 a, b; row_hash(&grid[h * 4], a, b);
                bool dup = false; for (int k = 0; k < n && !dup; k++) dup = hash[h][k][0] == a && hash[h][k][1] == b;
                if (!dup) { seed[h][n] = (u8)tried; hash[h][n][0] = a; hash[h][n][1] = b; count[h] = (u8)(n + 1); }
            }
            tried++;
        }
        return done();
    }
    void rows(const u8* take, Chord* out) {                 // row h on take[h], held to the row's count
        for (int h = 0; h < ROWS; h++) {
            int n = count[h], k = take[h] < n ? take[h] : n - 1; u32 rng = cand_seed(n ? seed[h][k] : 0);
            row_chords(set, rng, grid);
            for (int p = h * 4; p < h * 4 + 4; p++) { const u8* f = (const u8*)&grid[p]; u8* t = (u8*)&out[p]; for (unsigned i = 0; i < sizeof(Chord); i++) t[i] = f[i]; }
        }
    }
};

// ---- a chord's voicing ----
// `steps` clicks from the chord as made: a click is one inversion, a chord's note count of them an octave. One that would
// leave MIDI 12 to 108 isn't taken, and the nearest toward the chord as made is. The notes come out low to high.
inline int voiced(const Chord& c, int steps, u8* out, int& taken) {
    static const u32 PER[NOTES + 1] = {0, 65536, 32768, 21846, 16384, 13108, 10923}, SIXTY[NOTES + 1] = {0, 60, 30, 20, 15, 12, 10};
    int n = c.n; taken = 0; if (!n || n > NOTES) return 0;
    i32 m[NOTES], t[NOTES]; for (int k = 0; k < n; k++) m[k] = c.midis[k];
    sort(m, n);
    for (int k = steps;; k += k > 0 ? -1 : 1) {
        int oct = (int)((u32)(k + 60) * PER[n] >> 16) - (int)SIXTY[n], inv = k - oct * n;      // floor(k / n), k from -60 to 60
        for (int i = 0; i < n; i++) t[i] = m[i] + 12 * oct;
        for (int i = 0; i < inv; i++) { t[0] += 12; sort(t, n); }
        if (!k || (t[0] >= 12 && t[n - 1] <= 108)) { for (int i = 0; i < n; i++) out[i] = midi(t[i]); taken = k; return n; }
    }
}

// ---- the keys ----
// Press, strum, humanize and release, in milliseconds. Out is called as out(on, note, velocity). Two keys share a note: it
// stops when the last lets go, and one struck again is ended first, since the base refuses a note already sounding.
static const u32 SWEEP_MS[STRUMS] = {0, 25, 60, 120, 320};
static const i32 HUM_AMT[HUMANIZES] = {0, 22, 50, 80, 125};                           // percent
static const u32 CURVE[NOTES - 1][NOTES] = {{0, 65535}, {0, 36358, 65535}, {0, 25759, 46430, 65535}, {0, 20171, 36358, 51319, 65535}, {0, 16686, 30077, 42453, 54213, 65535}};
static const u8 TRAIL[NOTES - 1][NOTES] = {{0, 150}, {0, 75, 150}, {0, 50, 100, 150}, {0, 37, 75, 112, 150}, {0, 30, 60, 90, 120, 150}};
struct Player {
    enum { IDLE, WAITING, SOUNDING };
    struct Voice { u8 note, vel, state, off_set; u32 on, off; };
    struct Key { u8 n, down; u32 pressed_at; Voice v[NOTES]; } keys[PADS];
    u8 sounding[128]; u32 rng;

    void init(u32 seed) { for (int k = 0; k < PADS; k++) keys[k].n = keys[k].down = 0; for (int i = 0; i < 128; i++) sounding[i] = 0; rng = seed ? seed : 1; }
    u32 draw() { return next(rng) >> 8; }
    i32 spread(i32 amount) { i32 a = 2 * (i32)draw() - (1 << 24); return ((a >> 12) * amount + ((a & 4095) * amount >> 12)) >> 12; }        // -amount to just under it
    static bool after(u32 now, u32 t) { return (i32)(now - t) >= 0; }
    template <class Out> void on(Voice& v, Out& out) { if (sounding[v.note]) out(false, v.note, 0); sounding[v.note]++; out(true, v.note, v.vel); v.state = SOUNDING; }
    template <class Out> void off(Voice& v, Out& out) { if (v.state == SOUNDING && sounding[v.note] && --sounding[v.note] == 0) out(false, v.note, 0); v.state = IDLE; }
    // Everything due by now. Once a pulse.
    template <class Out> void poll(u32 now, Out& out) {
        for (int p = 0; p < PADS; p++) for (int k = 0; k < keys[p].n; k++) {
            Voice& v = keys[p].v[k];
            if (v.state == WAITING && after(now, v.on)) on(v, out);
            if (v.state == SOUNDING && v.off_set && after(now, v.off)) off(v, out);
        }
    }
    void order(int n, int dir, u8* o) {
        int k = 0;
        if (dir == DIR_DOWN) { for (int i = n - 1; i >= 0; i--) o[k++] = (u8)i; return; }
        if (dir == DIR_OUTIN) { for (int lo = 0, hi = n - 1; lo <= hi;) { o[k++] = (u8)lo++; if (lo <= hi) o[k++] = (u8)hi--; } return; }
        if (dir == DIR_INOUT) { int mid = (n - 1) >> 1; o[k++] = (u8)mid; for (int d = 1; k < n; d++) { if (mid - d >= 0) o[k++] = (u8)(mid - d); if (k < n && mid + d <= n - 1) o[k++] = (u8)(mid + d); } return; }
        for (int i = 0; i < n; i++) o[k++] = (u8)i;
        if (dir == DIR_RANDOM) for (int i = n - 1; i > 0; i--) { int j = (int)(draw() * (u32)(i + 1) >> 24); u8 t = o[i]; o[i] = o[j]; o[j] = t; }
    }
    // The notes come sorted low to high. Striking a key again ends all its last strike started.
    template <class Out> void press(int key, const u8* notes, int n, int humanize, int strum, int dir, u32 now, Out& out) {
        if (key < 0 || key >= PADS || n < 1 || n > NOTES) return;
        Key& k = keys[key]; for (int i = 0; i < k.n; i++) off(k.v[i], out);
        u8 o[NOTES]; u32 onset[NOTES], weight[NOTES], cum[NOTES]; order(n, dir, o);
        k.n = (u8)n; k.down = 1; k.pressed_at = now;
        for (int i = 0; i < n; i++) { onset[i] = 0; weight[i] = 1000; }
        if (strum && n > 1) {
            const u32* c = CURVE[n - 2]; u32 sweep = SWEEP_MS[strum] * (u32)(1000 + spread(150)); cum[0] = 0;                               // RNG: the sweep
            for (int i = 1; i < n; i++) cum[i] = cum[i - 1] + (c[i] - c[i - 1]) * (u32)(1000 + spread(250));                                 // RNG: each gap
            for (int i = 1; i < n; i++) onset[i] = muldiv(cum[i], sweep, cum[n - 1]);
            for (int i = 0; i < n; i++) { u32 w = 1000u - TRAIL[n - 2][i]; if (o[i] != 0 && o[i] != n - 1) w = by1000(w * 880); weight[i] = by1000(w * (u32)(1000 + spread(50))); }       // RNG: each level
        }
        i32 amount = HUM_AMT[humanize];
        for (int i = 0; i < n; i++) {
            Voice& v = k.v[o[i]]; u32 dt = onset[i], g = weight[i];
            if (amount) {
                u32 d = draw(), a = 550u * (u32)amount; dt += ((d >> 12) * a + ((d & 4095) * a >> 12)) >> 12;                                 // RNG: up to 55 ms times its amount
                i32 h = 1000 + spread(3 * amount); g = by1000(g * (u32)(h < 350 ? 350 : h > 1250 ? 1250 : h));                                // RNG: 30 percent times it
            }
            u32 vel = by1000(VELOCITY * g + 500);
            v.note = notes[o[i]]; v.vel = (u8)(vel < 1 ? 1 : vel > 127 ? 127 : vel); v.on = now + by1000(dt + 500); v.off_set = 0; v.state = WAITING;
        }
        poll(now, out);
    }
    // Notes sounding stop. Notes still waiting in a strum play anyway, each held as long as the key was, 40 ms at least.
    template <class Out> void release(int key, u32 now, Out& out) {
        if (key < 0 || key >= PADS || !keys[key].down) return;
        Key& k = keys[key]; k.down = 0; u32 hold = now - k.pressed_at; if (hold < MIN_HOLD_MS) hold = MIN_HOLD_MS;
        for (int i = 0; i < k.n; i++) { Voice& v = k.v[i]; if (v.state == SOUNDING) off(v, out); else if (v.state == WAITING) { v.off = v.on + hold; v.off_set = 1; } }
    }
    // The sequencer stopped: the base ends the notes, so only the record goes.
    void forget() { for (int k = 0; k < PADS; k++) keys[k].n = keys[k].down = 0; for (int i = 0; i < 128; i++) sounding[i] = 0; }
};
}  // namespace renfield
#endif
