// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Holds versions_int.h to Found OS's own grid (render::build) with every version set, after its voicing.
#include "melodee/render/render_chords.h"
#include "versions_int.h"
namespace r = renfield; namespace f = melodee::render;
static long bad; static void miss(const char* what, long at) { if (++bad <= 8) printf("MISMATCH %s, case %ld\n", what, at); }
int main(int argc, char** argv) {
    int part = atoi(argc > 1 ? argv[1] : "0"); long grids = 0, played = 0, none = 0, named = 0; r::u32 R = 20261227 + part; static r::Takes T; static r::Chord G[16]; static f::Takes U;
    for (int code = 0; code < 13; code++) for (int fam = 0; fam < 3; fam++) for (int n = 0; n < 5; n++) if (r::version_step(code, fam, n) != f::version_step(code, fam, n)) miss("a tap", code);
    if (r::version_pad(0, 3) != -1 || r::version_pad(0x28, 5) != 5 || r::version_pad(0x28, 4) != 3 || r::version_pad(0x28, -1) != 3) miss("the key a tap steps", 0);
    for (int sc = part; sc < 9; sc += 3) for (int ge = 0; ge < 7; ge++) for (int sz = 0; sz < 3; sz++) for (int dv = 0; dv < 3; dv++) for (int bs = 0; bs < 3; bs++) for (int key = 0; key < 12; key++) {
        f::Settings s; s.scale = sc; s.genre = ge; s.size = sz; s.dev = dv; s.bass = bs; s.key = key; s.octave = (int)r::pick(R, 3); s.voicelead = (int)r::pick(R, 2);
        const eng_t t = f::engine_settings(s); r::Settings e = {(r::u8)t.scale, (r::u8)t.genre, (r::u8)t.dev, (r::u8)t.bass, (r::u8)t.voicelead, (r::u8)t.size, (r::u8)t.tonic};
        T.start(e); while (!T.step(40)) {}
        for (int code = 0; code < 13; code++) {
            r::u8 take[4]; for (int h = 0; h < 4; h++) { take[h] = (r::u8)r::pick(R, T.count[h]); s.rows[3 - h] = take[h]; }
            for (int p = 0; p < 16; p++) { s.version[p] = code; s.voice[p] = r::pick(R, 2) ? (int)r::pick(R, 25) - 12 : 0; }
            T.rows(take, G); const f::Grid g = f::build(s, U); grids++;
            for (int p = 0; p < 16; p++) {
                const f::PadChord& w = g.pad[p]; static r::Chord c; r::u32 out; r::u8 counts[3], v[6]; char x[16], name[32]; int taken;
                r::offered(e, G[p], counts); int plays = r::versioned(e, G[p], code, c, out), n = r::voiced(c, s.voice[p], v, taken);
                r::outside_names(out, r::root_of(e, G[p]), x); if (taken) snprintf(name, 32, "%s %+d", c.letter, taken); else snprintf(name, 32, "%s", c.letter);
                if (memcmp(counts, w.counts, 3)) miss("how many are offered", grids);
                if (plays != w.version) miss("the version played", grids);
                if (n != w.n || memcmp(v, w.notes, (size_t)n)) miss("the notes", grids);
                if (strcmp(name, w.name)) miss("the name", grids);
                if (strcmp(x, w.outside)) miss("the notes out of the key", grids);
                if ((c.cls == r::DIM ? (int)r::SUS : (int)c.cls) != w.cls) miss("the class", grids);
                if (strlen(c.letter) >= r::NAME || strlen(c.roman) >= r::NAME) miss("a name too long", grids);
                plays ? played++ : none++; named += *x != 0;
            }
        }
    }
    printf("%ld grids: %ld versions and %ld chords as dealt, %ld with a note out of the key: %ld differ\n", grids, played, none, named, bad); return bad != 0;
}
