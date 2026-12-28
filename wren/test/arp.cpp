// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The arp by itself: its patterns against Found OS's own expected notes, its rates and gate against a pulse counter, and its
// hold, late notes and clocks.
#include <cstdint>
#include <cstdio>
#include <vector>
#include "build_r6e_card.h"
#include "../../render/render_int.h"
#include "../birds.h"
#include "../arp.h"
#include "arp_cases.h"
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; } extern "C" void op1f_paint_block(void*, int, int, int, int, const unsigned short*, int, int) {}
static int fails; static void check(bool ok, const char* what, long got = 0) { if (!ok) fails++; std::printf("%s %s (%ld)\n", ok ? "pass" : "FAIL", what, got); }
struct Note { int note, vel, at, length; };
struct Unit { std::vector<Note>& notes; int& sounding; long& wrong; int now; void operator()(bool on, unsigned char n, unsigned char v) const {
    if (on) { if (sounding >= 0) wrong++; sounding = n; notes.push_back({n, v, now, -1}); } else { if (sounding != n) wrong++; sounding = -1; notes.back().length = now - notes.back().at; } } };
struct Desk { arp::Arp a; std::vector<Note> notes; int sounding = -1, now = 0; long wrong = 0; bool rolling = false;
    Desk(int pattern = 0) { a.init(); a.on = 1; a.pattern = (unsigned char)pattern; }
    void press(int n, int v = 100) { a.key(true, (unsigned char)n, (unsigned char)v, rolling); } void let(int n) { a.key(false, (unsigned char)n, 0, rolling); }
    void run(int pulses, int lead = -1, bool jumped = false) { while (pulses--) { Unit u = {notes, sounding, wrong, now}; a.step(u); now++; a.clock(rolling, jumped, lead < 0 ? 99u : (unsigned)(lead = lead == 47 ? 0 : lead + 1)); jumped = false; } } };

int main() {
    long bad = 0; for (const Case& c : CASES) for (int m = 0; m < 25; m++) { Desk d(m); d.a.octaves = (unsigned char)c.octaves; for (int n : c.pressed) if (n) d.press(n); d.run(32 * 24); for (int i = 0; i < 32; i++) if ((int)d.notes.size() != 32 || d.notes[(size_t)i].note != c.runs[m][i]) { bad++; std::printf("     pattern %d, octaves %d, note %d\n", m, c.octaves, i); break; } }
    check(!bad, "25 patterns play the notes Found OS's own tests expect, for three chords", bad);
    bad = 0; int longest = 0; for (int m = 0; m < 25; m++) for (int span = 1; span <= 64; span++) {
        unsigned char r[256]; int n = arp::round_of(m, span, r); if (m == 6 || m > 22) { if (n) bad++; continue; } if (n > longest) longest = n;
        bool heard[64] = {}; for (int i = 0; i < n; i++) { if (r[i] >= span) { bad++; break; } heard[r[i]] = true; } for (int i = 0; i < span; i++) if (!heard[i]) { bad++; break; } }
    check(!bad && longest <= 248, "every note plays in a time round every pattern, for 1 to 64 notes. The longest round:", bad ? bad : longest);
    static const int EACH[10] = {96, 64, 48, 32, 24, 16, 12, 8, 6, 4};
    bad = 0; for (int r = 0; r < 10; r++) for (int g = 1; g <= 20; g++) { Desk d; d.a.rate = (unsigned char)r; d.a.gate = (unsigned char)g; d.press(60); d.press(64); d.run(960); int want = (EACH[r] * g * 2 + 20) / 40; if (want < 1) want = 1;
        if ((int)d.notes.size() != 960 / EACH[r] || d.wrong) bad++; for (size_t i = 0; i + 1 < d.notes.size(); i++) if (d.notes[i].at != (int)i * EACH[r] || d.notes[i].length != want) { bad++; break; } }
    check(!bad, "ten rates and twenty gates, each note on its pulse and as long as its share of the step", bad);
    { Desk d; d.press(60, 20); d.press(64, 90); d.run(96); check(d.notes[0].vel == 20 && d.notes[1].vel == 90, "a note keeps the velocity its key was struck with"); }
    { Desk d; d.run(37); d.press(60); d.run(1); check(d.notes.size() == 1 && d.notes[0].at == 37, "with no clock leading, the first note plays at once"); d.run(48); check(d.notes[1].at == 61, "and the rest count from it", d.notes[1].at); }
    { Desk d; d.rolling = true; d.run(37, 0); d.press(60); d.run(48, 37); check(d.notes[0].at == 48, "with the tape leading, it waits for the grid", d.notes[0].at); }
    { Desk d; d.rolling = true; d.press(60); d.run(10, 0); int from = d.now; d.run(60, 46, true); bool on = true; for (Note n : d.notes) if (n.at > from && (n.at - from - 2) % 24 && (n.at - from - 1) % 24) on = false; check(on && d.wrong == 0, "a clock set back takes the grid with it"); }
    { Desk d; d.a.set_hold(true); for (int n : {60, 64, 67}) d.press(n); d.run(24); for (int n : {60, 64, 67}) d.let(n); d.run(240); check(d.notes.size() == 11 && d.a.n == 3, "Hold plays on after the keys are let go", (long)d.notes.size());
      d.a.renew = true; for (int n : {62, 65}) d.press(n); check(d.a.n == 2, "and the next chord takes over", d.a.n); d.a.set_hold(false); check(d.a.n == 2, "Hold turned off keeps what is still held"); d.a.set_hold(true); d.let(62); d.let(65); d.a.set_hold(false); check(!d.a.n, "and drops what isn't"); d.run(48); check(d.sounding < 0 && !d.wrong, "with nothing left sounding", d.wrong); }
    { Desk d; d.a.set_hold(true); d.press(60); d.let(60); d.a.truly = true; d.let(60); check(!d.a.n, "a chord struck again gives up its old notes, held or not"); }
    { Desk d(6); long most = 0; unsigned r = 3; for (int i = 0; i < 200000; i++) { r = r * 1664525u + 1013904223u; int z = (int)(r >> 8); if (!(z & 15)) { if (z & 16) d.press(40 + (z >> 5) % 80); else d.let(40 + (z >> 5) % 80); } if (!(z & 1023)) { d.a.pattern = (unsigned char)((z >> 10) % 25); d.a.octaves = (unsigned char)(1 + (z >> 12) % 4); d.a.rate = (unsigned char)((z >> 9) % 10); d.a.gate = (unsigned char)(1 + (z >> 11) % 20); d.a.set_hold(z >> 13 & 1); }
        d.run(1); if (d.a.n > most) most = d.a.n; } check(!d.wrong && most == 16, "200,000 pulses of anything: never two notes at once, and at most sixteen keys", d.wrong ? d.wrong : most); }
    std::printf(fails ? "%d FAILED\n" : "all pass\n", fails); return fails != 0;
}
