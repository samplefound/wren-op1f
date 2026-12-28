// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Sus, Color and Flip: a chord stepped through other versions of itself while its key is held. Ported from Found OS's
// Render versions (src/melodee/render/versions.h and render_chords.h, 9d62838, AGPL-3.0-only), under render_int.h's limits.
//
//   SUS    sus2, sus4, 7sus4, 9sus4.
//   COLOR  the chord's own third: plain, 6, add9, 7, 9, less the shape that was dealt, the first four.
//   FLIP   the other third: plain, 6, 7, 9, the 7 a flat seventh.
//
// Each is a true shape on the dealt chord's root, never the shape that was dealt. A note keeps its place and its job in
// the chord (root, third, fifth, sixth or seventh, ninth) and moves to that job's note in the version. Nothing here draws a
// random number, and code 0 is the chord exactly as dealt.
//
// For whoever writes the pack. A tap: k = version_pad(held, last), code[k] = version_step(code[k], family, counts[family]),
// versioned(), voiced(), then Player::press() again, so the new version sounds at once. Codes go back to 0 for a row given a
// new take, and for every key when Genre, Size, Bass or Deviation changes, as in Found OS.
#ifndef VERSIONS_INT_H
#define VERSIONS_INT_H
#include "render_int.h"

namespace renfield {
enum { FAM_SUS, FAM_COLOR, FAM_FLIP, FAMILIES, STEPS = 4, CODES = 1 + FAMILIES * STEPS };      // code: 0, or 1 + family * 4 + step
enum { JOB_ROOT, JOB_THIRD, JOB_FIFTH, JOB_SEVENTH, JOB_NINTH, JOBS };
struct Shape { i8 iv[JOBS]; };                              // each job's semitones above the root, -1 for none

inline u32 shape_mask(const Shape& s) { u32 m = 0; for (int j = 0; j < JOBS; j++) if (s.iv[j] >= 0) m |= 1u << s.iv[j]; return m; }
inline int step_job(int step) { return step == 0 ? JOB_ROOT : step <= 3 ? JOB_THIRD : step == 4 ? JOB_FIFTH : step <= 6 ? JOB_SEVENTH : JOB_NINTH; }
inline i32 root_of(const Settings& e, const Chord& c) { return mod12(e.tonic + SCALE[e.scale][c.degree]); }
inline int uppers(const Settings& e) { return e.bass != BASS_OFF ? 1 : 0; }           // where the notes over the bass start
inline u32 dealt_mask(const Settings& e, const Chord& c) { u32 m = 0; i32 root = root_of(e, c); for (int i = uppers(e); i < c.n; i++) m |= 1u << mod12(c.midis[i] - root); return m; }

// What a family offers a dealt chord, in order. Returns how many, STEPS at most.
inline int family_shapes(const Settings& e, const Chord& c, int fam, Shape* out) {
    static const i8 THIRD[FAMILIES][5] = {{2, 5, 5, 5, 0}, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}};                                       // 0: the scale's, below
    static const i8 SEVENTH[FAMILIES][5] = {{-1, -1, 10, 10, 0}, {-1, 9, -1, 0, 0}, {-1, 9, 10, 10, 0}};
    static const i8 NINTH[FAMILIES][5] = {{-1, -1, -1, 2, 0}, {-1, -1, 2, -1, 2}, {-1, -1, -1, 2, 0}};
    static const u8 MANY[FAMILIES] = {4, 5, 4};
    i32 t[5]; realize(SCALE[e.scale], c.degree, Q_SEVENTH, t);
    int third = t[1] - t[0] == 3 ? 3 : 4, seventh = t[3] - t[0] == 11 ? 11 : 10, n = 0; u32 dealt = dealt_mask(e, c);
    if (fam == FAM_FLIP) third = 7 - third;
    for (int i = 0; i < MANY[fam] && n < STEPS; i++) {
        Shape& s = out[n]; s.iv[JOB_ROOT] = 0; s.iv[JOB_FIFTH] = 7; s.iv[JOB_NINTH] = NINTH[fam][i];
        s.iv[JOB_THIRD] = THIRD[fam][i] ? THIRD[fam][i] : (i8)third; s.iv[JOB_SEVENTH] = SEVENTH[fam][i] ? SEVENTH[fam][i] : (i8)seventh;
        if (shape_mask(s) != dealt) n++;                                      // else the next is written over it
    }
    return n;
}
inline void offered(const Settings& e, const Chord& c, u8* counts) { Shape s[STEPS]; for (int f = 0; f < FAMILIES; f++) counts[f] = (u8)family_shapes(e, c, f, s); }
// A tap on a family: its first version, or its next, and after its last the chord as dealt.
inline int version_step(int code, int fam, int count) {
    if (count <= 0) return code;
    int first = 1 + fam * STEPS;
    if (code < first || code >= first + STEPS) return first;
    return code - first + 1 < count ? code + 1 : 0;
}
// The key a tap steps, of those held (a bit each): the last pressed while it is held, else the lowest. -1 with none.
inline int version_pad(u32 held, int last) { if (last >= 0 && last < PADS && (held >> last & 1)) return last; for (int k = 0; k < PADS; k++) if (held >> k & 1) return k; return -1; }

inline const char* shape_name(const Shape& s) {
    int t = s.iv[JOB_THIRD], v = s.iv[JOB_SEVENTH]; bool n = s.iv[JOB_NINTH] >= 0;
    if (t == 2) return "sus2";
    if (t == 5) return v == 10 ? n ? "9sus4" : "7sus4" : "sus4";
    if (t == 3) return v == 9 ? "m6" : v == 10 ? n ? "m9" : "m7" : v == 11 ? n ? "mMaj9" : "mMaj7" : n ? "madd9" : "m";
    return v == 9 ? "6" : v == 10 ? n ? "9" : "7" : v == 11 ? n ? "maj9" : "maj7" : n ? "add9" : "";
}
inline i32 nearest(i32 from, i32 to) { return mod12(to - from + 6) - 6; }              // -6 to 5 semitones
// The chord a key plays: `dealt` as version `code`, or as dealt when its family offers no such version. outside: its notes
// out of the key, a bit a pitch class from C, none for a chord as dealt. Returns the code it plays.
inline int versioned(const Settings& e, const Chord& dealt, int code, Chord& out, u32& outside) {
    Shape all[STEPS]; int fam = 0, step = code - 1; outside = 0;
    while (step >= STEPS) { step -= STEPS; fam++; }
    if (code < 1 || code >= CODES || step >= family_shapes(e, dealt, fam, all)) { const u8* f = (const u8*)&dealt; u8* t = (u8*)&out; for (unsigned i = 0; i < sizeof(Chord); i++) t[i] = f[i]; return 0; }
    const Shape& s = all[step]; const i8* scale = SCALE[e.scale]; i32 root = root_of(e, dealt); int first = uppers(e), n = dealt.n - first;
    // each pitch class's job in the chord as dealt: from the quality that stacks to exactly its notes
    u8 job[12]; u32 mask = dealt_mask(e, dealt);
    for (int p = 0; p < 12; p++) job[p] = (u8)(p == 0 ? JOB_ROOT : p <= 5 ? JOB_THIRD : p <= 8 ? JOB_FIFTH : JOB_SEVENTH);
    for (int q = 0; q < QUALS; q++) {
        i32 t[5]; u32 m = 0; realize(scale, dealt.degree, q, t); for (int i = 0; i < QUAL_N[q]; i++) m |= 1u << mod12(t[i] - t[0]);
        if (m == mask) { for (int i = 0; i < QUAL_N[q]; i++) job[mod12(t[i] - t[0])] = (u8)step_job(QUAL_STEPS[q][i]); break; }
    }
    i32 m[JOBS], sum = 0; int c = 0; u32 done = 0;
    for (int i = 0; i < n; i++) sum += dealt.midis[first + i];
    for (int i = 0; i < n; i++) {
        i32 at = dealt.midis[first + i]; int pc = mod12(at - root), j = job[pc];
        if (s.iv[j] >= 0 && !(done >> j & 1)) { m[c++] = at + nearest(pc, s.iv[j]); done |= 1u << j; }
    }
    for (int j = 0; j < JOBS; j++) if (s.iv[j] >= 0 && !(done >> j & 1)) {               // a job the version adds: the octave nearest the middle, ties up
        i32 at = root + s.iv[j]; while ((at + 6) * n <= sum) at += 12; while ((at - 6) * n > sum) at -= 12;
        m[c++] = at;
    }
    sort(m, c); fit_range(m, c);
    int k = 0; i32 bass_pc = root;
    if (first) {
        i32 b = dealt.midis[0]; int pc = mod12(b - root), iv = s.iv[job[pc]]; b += nearest(pc, iv >= 0 ? iv : 0);
        while (b >= m[0]) b -= 12;
        while (b < BASS_FLOOR && b + 12 < m[0]) b += 12;
        out.midis[k++] = midi(b); bass_pc = mod12(b);
    }
    for (int i = 0; i < c; i++) out.midis[k++] = midi(m[i]);
    int third = s.iv[JOB_THIRD]; const char* name = shape_name(s);
    out.n = (u8)k; out.degree = dealt.degree; out.cls = (u8)(third == 2 || third == 5 ? SUS : third == 3 ? MIN : s.iv[JOB_SEVENTH] == 10 ? DOM : MAJ);
    char *l = cat(cat(out.letter, NOTE[root]), name), *r = cat(out.roman, ROMAN[dealt.degree]);
    if (third == 3) { small(out.roman); name++; }           // a small numeral says minor already
    char* tail = r; r = cat(r, name); if (*tail == 'M') *tail = 'm';
    if (bass_pc != root) { cat(cat(l, "/"), NOTE[bass_pc]); cat(cat(r, "/"), NOTE[bass_pc]); }
    u32 key = 0; for (int i = 0; i < 7; i++) key |= 1u << mod12(e.tonic + scale[i]);
    for (int i = 0; i < k; i++) { u32 bit = 1u << mod12(out.midis[i]); if (!(key & bit)) outside |= bit; }
    return code;
}
// Those notes by name, a space between, lowest first from the chord's root. out holds 16.
inline void outside_names(u32 outside, i32 root, char* out) { char* at = out; *at = 0; for (int i = 0; i < 12; i++) { i32 p = mod12(root + i); if (outside >> p & 1) { if (at != out) at = cat(at, " "); at = cat(at, NOTE[p]); } } }
}  // namespace renfield
#endif
