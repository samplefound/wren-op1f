// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// The arp, added 2026-12-27: Found OS's 25 patterns, by its names and in its order, its ten rates, one to
// four octaves, a gate and a hold. It stands between Player and the unit. While it's on, the notes Player begins and ends
// are keys pressed and let go here, so a strum's direction is the order As Played keeps, and tick plays one of them at a time.
// The patterns' rounds are Found OS's own (src/melodee/engine/arp_modes.h, Sample Found's). The rest is written for the
// Field: Found OS's arp.h is Melodee's, under another license, and none of it is here.
// No floating point, and no division but udiv's.
#pragma once
namespace arp {
using renfield::u8; using renfield::u32; using renfield::i32;
enum { PATTERNS = 25, RATES = 10, OCTAVES = 4, GATES = 20, KEYS_MOST = 16, SPAN_MOST = KEYS_MOST * OCTAVES, BEAT = 192, LATE = 8 };      // LATE: the most pulses into a bar that a start is still caught up. BEAT: the shortest run of pulses every rate goes into
static const u8 RATE[RATES] = {96, 64, 48, 32, 24, 16, 12, 8, 6, 4};         // in pulses, 96 a quarter: 1/4, 1/4 triplet, 1/8 and so on to 1/64 triplet

// ---- one time round a pattern ----
// Places in the held notes, lowest first and stacked over the octaves, `span` of them. A pattern is a way there and a way
// back: the first, the second, there and back, or back and there. Going both ways, a note at a turn plays once, or twice
// for the two that repeat. A thumb plays the lowest note before each of the others, a pinky the highest after each.
enum { PLAIN, THUMB, PINKY, SKIP, MEET, RANDOM, PLAYED };
struct Shape { u8 way, legs, twice; };                      // legs: 0 there, 1 back, 2 there and back, 3 back and there
static const Shape SHAPE[PATTERNS] = {{PLAIN, 0, 0}, {PLAIN, 1, 0}, {PLAIN, 2, 0}, {PLAIN, 3, 0}, {PLAIN, 2, 1}, {PLAIN, 3, 1}, {RANDOM, 0, 0},
    {THUMB, 0, 0}, {THUMB, 1, 0}, {THUMB, 2, 0}, {THUMB, 3, 0}, {PINKY, 0, 0}, {PINKY, 1, 0}, {PINKY, 2, 0}, {PINKY, 3, 0},
    {SKIP, 0, 0}, {SKIP, 1, 0}, {SKIP, 2, 0}, {SKIP, 3, 0}, {MEET, 0, 0}, {MEET, 1, 0}, {MEET, 2, 0}, {MEET, 3, 0}, {PLAYED, 0, 0}, {PLAYED, 1, 0}};

inline int there(int way, int span, u8* to) {               // span 2 or more. At most 126 places, for Skip
    int n = 0;
    if (way == MEET) { for (int lo = 0, hi = span - 1; lo <= hi; lo++, hi--) { to[n++] = (u8)lo; if (hi != lo) to[n++] = (u8)hi; } return n; }
    if (way == SKIP && span > 2) {                          // two up, one back, until the top plays with every note heard
        int at = 0; to[n++] = 0;
        for (bool up = true;; up = !up) { const int next = at + (up ? 2 : -1); if (next >= span || (at == span - 1 && n > 2)) return n; to[n++] = (u8)next; at = next; }
    }
    const int from = way == THUMB ? 1 : 0, end = way == PINKY ? span - 1 : span;
    for (int i = from; i < end; i++) to[n++] = (u8)i;
    return n;
}
inline int back(int way, int span, const u8* go, int n, u8* to) {
    if (way == SKIP) for (int i = 0; i < n; i++) to[i] = (u8)(span - 1 - go[i]); else for (int i = 0; i < n; i++) to[i] = go[n - 1 - i];
    return n;
}
// Writes the round and says how long it is, 248 at most. 0 for Random and the two As Played, which have none.
inline int round_of(int pattern, int span, u8* out) {
    static u8 a[2 * SPAN_MOST], b[2 * SPAN_MOST]; const Shape s = SHAPE[pattern];
    if (span < 1 || s.way == RANDOM || s.way == PLAYED) return 0;
    if (span > SPAN_MOST) span = SPAN_MOST;
    if (span == 1) { out[0] = 0; return 1; }
    const int m = there(s.way, span, a); back(s.way, span, a, m, b);
    const u8 *one = s.legs & 1 ? b : a, *two = s.legs & 1 ? a : b; int from = 0, to = s.legs & 2 ? m : 0, n = 0;
    if (to && !s.twice) { if (two[from] == one[m - 1]) from++; if (to > from && two[to - 1] == one[0]) to--; }
    const bool thumb = s.way == THUMB, pinky = s.way == PINKY;
    for (int i = 0; i < m + to - from; i++) { if (thumb) out[n++] = 0; out[n++] = i < m ? one[i] : two[from + i - m]; if (pinky) out[n++] = (u8)(span - 1); }
    return n;
}

// ---- the keys, the clock and the note that sounds ----
struct Arp {
    struct Key { u8 note, vel, kept; } keys[KEYS_MOST];     // in the order they were pressed. kept: let go, and held by Hold
    u8 low[KEYS_MOST]; int n;                               // which key is lowest, next and so on
    u8 pattern, rate, octaves, gate, hold, on;              // octaves 1 to 4; gate in twentieths of a step, 1 to 20
    u8 round[4 * SPAN_MOST]; int steps, round_span, round_pattern;
    u32 position, seed, at; int sounding, left;             // at: the pulse, 0 to BEAT - 1. left: pulses until the note ends
    u32 was; bool late;                                     // late: the clock was set back, and its first pulse seen is this far into the bar. was: where `at` would have been
    bool renew, truly;                                      // renew: the next note lets go of the kept ones first. truly: an end is an end, Hold or not

    void init() { n = 0; on = 0; pattern = 0; rate = 4; octaves = 1; gate = 12; hold = 0; steps = 0; round_span = round_pattern = -1; position = at = was = 0; late = false; seed = 7; sounding = -1; left = 0; renew = truly = false; }
    void forget() { n = 0; position = 0; sounding = -1; renew = false; }          // the unit was stopped, and ended the note itself
    void sort() {
        for (int i = 0; i < n; i++) { int j = i; while (j > 0 && keys[low[j - 1]].note > keys[i].note) { low[j] = low[j - 1]; j--; } low[j] = (u8)i; }
        if (!n) position = 0;
    }
    void drop(bool kept_only, int note) {                   // the kept ones, or the one with this note
        int to = 0; for (int i = 0; i < n; i++) { if (kept_only ? keys[i].kept != 0 : keys[i].note == note) continue; keys[to].note = keys[i].note; keys[to].vel = keys[i].vel; keys[to].kept = keys[i].kept; to++; }
        n = to; sort();
    }
    // Player's notes. `rolling`: the tape or a clock from outside leads, so the first note waits for the grid. With neither it plays at once.
    void key(bool down, u8 note, u8 vel, bool rolling) {
        if (down && renew) { renew = false; drop(true, 0); }
        int i = 0; while (i < n && keys[i].note != note) i++;
        if (!down) { if (i == n) return; if (hold && !truly) keys[i].kept = 1; else drop(false, note); return; }
        if (i < n) { keys[i].vel = vel; keys[i].kept = 0; return; }
        if (n == KEYS_MOST) return;
        if (!n && !rolling) at = 0;
        keys[n].note = note; keys[n].vel = vel; keys[n].kept = 0; n++; sort();
    }
    void set_hold(bool to) { if (hold && !to) drop(true, 0); hold = to; if (!to) renew = false; }
    // Once a pulse, before the keys. jumped: the count was set back, which is a bar's first pulse. pulse: the leading clock's own, 0 to 47.
    void clock(bool rolling, bool jumped, u32 pulse) {
        if (++at == BEAT) at = 0;
        was = at;
        if (jumped) at = 0;
        if (rolling && pulse < 48) { u32 in = at; while (in >= 48) in -= 48; if (in != pulse) at = pulse; }
        late = rolling && jumped && at && at <= (u32)LATE;
    }
    // Once a pulse, after the keys.
    template <class Out> void step(Out& out) {
        if (sounding >= 0 && --left <= 0) { out(false, (u8)sounding, 0); sounding = -1; }
        const int each = RATE[rate]; u32 in = at; while (in >= (u32)each) in -= (u32)each;
        // A start seen a few pulses late has gone past the bar's first step: it's played at once, unless the old count played it.
        bool missed = false; if (late && in && in == at) { while (was >= (u32)each) was -= (u32)each; missed = was != in; }
        if ((in && !missed) || !n) return;
        const int span = n * octaves, way = SHAPE[pattern].way; u32 place;
        if (way == RANDOM) { seed = seed * 1664525u + 1013904223u; const u32 v = seed >> 8; place = v - draw::udiv(v, (u32)span) * (u32)span; }
        else {
            if (span != round_span || pattern != round_pattern) { steps = round_of(pattern, span, round); round_span = span; round_pattern = pattern; }
            const u32 of = way == PLAYED ? (u32)span : (u32)steps; place = position - draw::udiv(position, of) * of; if (way != PLAYED) place = round[place];
        }
        position++;
        int octave = 0; while (place >= (u32)n) { place -= (u32)n; octave++; }
        const Key& k = keys[way == PLAYED ? (SHAPE[pattern].legs ? n - 1 - (int)place : (int)place) : low[place]];
        const int note = k.note + 12 * octave; if (sounding >= 0) out(false, (u8)sounding, 0);
        sounding = note > 127 ? 127 : note; out(true, (u8)sounding, k.vel);
        left = 0; for (int twentieths = each * gate + 10; twentieths >= 20; twentieths -= 20) left++;       // to the nearest pulse. A whole step ends on the pulse the next begins
        if (left < 1) left = 1;
    }
};
}  // namespace arp
