// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The pack on a computer: a stand-in for the base's functions, and the pack driven as the unit drives it. What it should
// play is worked out here from Wren's engine, which render/ holds to Wren x FM-1 and Found OS.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>
static volatile unsigned char counts_in;                  // the unit's own byte: a recording counts in
#define COUNTS_IN counts_in
#include "../wren.cpp"
typedef std::vector<int> V;
static int fails; static void check(bool ok, const char* what, long got = 0) { if (!ok) fails++; std::printf("%s %s (%ld)\n", ok ? "pass" : "FAIL", what, got); }
extern "C" { extern const Op1fCard op1f_card_wren OP1F_NAMED("op1f_card_wren"); const Op1fCard op1f_card_wren = {}; }

// ---- the base ----
static bool in_tick, in_frame, masked; static int stop_inside = -1; static bool stop_on_off; static long wrong, ons, painted; static u32 ms, us_now = 5208; static double clock_us;
static std::multiset<int> on_notes; struct Hit { double at; int note, vel; }; static std::vector<Hit> heard; static std::string kept; static int not_now, saves, refuse_save;
extern "C" unsigned op1f_mask() { if (masked) wrong++; masked = true; return 0; } extern "C" void op1f_unmask(unsigned) { masked = false; }
extern "C" void op1f_log(int, const char*, int, const char*, ...) { if (!in_frame) wrong++; } extern "C" unsigned op1f_ms() { return ms; }
static bool in_key;                                      // a key may end a note, and begins none
extern "C" int op1f_note_on(const Op1fCard*, unsigned n, unsigned v, unsigned) {
    if (!in_tick || masked || n > 127 || !v || v > 127 || on_notes.count((int)n)) { wrong++; return 0; }
    on_notes.insert((int)n); ons++; heard.push_back({clock_us, (int)n, (int)v});
    if (stop_inside == 0) { wren_run(0, OP1F_RUN_STOP); on_notes.clear(); stop_inside = -2; } else if (stop_inside > 0) stop_inside--; else if (stop_inside == -2) wrong++;     // nothing may begin after a stop
    return 1;
}
extern "C" int op1f_note_off(const Op1fCard*, unsigned n, unsigned) { if (!(in_tick || in_key) || masked || !on_notes.erase((int)n)) { wrong++; return 0; } if (stop_on_off) { stop_on_off = false; wren_run(0, OP1F_RUN_STOP); on_notes.clear(); stop_inside = -2; } return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char* k, char* out, unsigned room) { if (std::strcmp(k, "wren_op1f")) wrong++; if (not_now) return OP1F_NOT_NOW; if (kept.empty()) return OP1F_NO_FILE; if (kept.size() >= room) return OP1F_TOO_LARGE; std::strcpy(out, kept.c_str()); return (int)kept.size(); }
extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char* k, const char* t) { if (std::strcmp(k, "wren_op1f")) wrong++; if (not_now) return OP1F_NOT_NOW; if (refuse_save) return OP1F_BAD_VALUE; kept = t; saves++; return 0; }
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int) { if (!in_frame || x < 0 || y < 0 || w < 1 || h < 1 || x + w > 480 || y + h > 224 || stride < w) wrong++; painted += p[0] + p[(h - 1) * stride + w - 1] >= 0; }      // reads both corners, so the memory checks see them

// ---- the unit ----
static u32 frames, pulses; static double due; static unsigned leads = OP1F_CLOCK_OWN; static bool shift_down, jumps; static unsigned lead_pulse;
static void a_frame() { Op1fFrame f = {}; f.bytes = 40; f.frame = frames++; f.ms = ms; f.mode = 7; f.shift = shift_down; f.page = &op1f_card_wren; f.canvas = &f; in_frame = true; wren_frame(&f); in_frame = false; }
// The tape: how far it has rolled, in its blocks of 64 frames, whether or not Wren is called
static double rolled; static unsigned leads_tape = 1; static bool no_tape;       // leads_tape: under another machine's clock, whether the tape plays
static bool tape_plays() { return leads == OP1F_CLOCK_TAPE || (leads == OP1F_CLOCK_MIDI && leads_tape == 2); }
static unsigned tempo_now() { return 62500000u / us_now; }
static void rolls() { if (tape_plays() && !counts_in) rolled += 2756250.0 / tempo_now() / 64; }
extern "C" int op1f_tape_now(Op1fTapeNow* t) { if (t->bytes != sizeof *t) wrong++; if (no_tape) return 1; t->blocks = (unsigned)rolled; t->place = t->blocks * 64; t->flags = tape_plays() ? OP1F_TAPE_PLAYS | OP1F_TAPE_MOVES : 0; return 0; }
static void a_tick() { Op1fTick t = {}; t.bytes = 32; t.count = pulses++; t.tempo = tempo_now(); rolls(); t.us = us_now; t.clock = leads; t.pulse = lead_pulse; if (jumps) { t.jumped = 1; jumps = false; } if (leads != OP1F_CLOCK_OWN) lead_pulse = lead_pulse == 47 ? 0 : lead_pulse + 1; clock_us += us_now; in_tick = true; wren_tick(&t); in_tick = false; }
static void pass(int time_ms) { for (int i = 0; i < time_ms; i += 16) { due += 16000; while (due >= us_now) { due -= us_now; a_tick(); } ms += 16; a_frame(); } }
static int key(int k, bool down, unsigned host = 0, bool with_shift = false) { Op1fKey e = {}; e.bytes = 32; e.host = host; e.key = k; e.what = down ? OP1F_DOWN : OP1F_UP; e.velocity = 90; e.shift = with_shift; in_key = true; const int took = wren_key(&e); in_key = false; return took; }
static void knob(int i, int by, bool shifted_ = false) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = (unsigned)i; e.turn = by * 1024; e.shift = shifted_; e.mine = 1; if (!wren_input(&e)) wrong++; }
static void stop() { wren_run(0, OP1F_RUN_STOP); on_notes.clear(); }

// The keyboard as approved, left to right, white keys then black.
static const int WHITE[14] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23}, BLACK[10] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22};
static int chord_key(int c) { return c < 12 ? WHITE[c] : BLACK[c - 12]; }
enum { K_BLANK = 10, K_SUS = 13, K_COLOR = 15, K_FLIP = 17, K_FEEL = 20, K_KEY = 22, K_DOWN = 21, K_UP = 23 };
template <class When> static bool until(When when) { for (int i = 0; i < 2000; i++) { if (when()) return true; a_tick(); } return false; }          // a pulse at a time, and not for ever
static void tap(int k) { key(k, true); pass(16); key(k, false); pass(16); }

// ---- what should sound ----
struct Want { int genre = 3, size = 1, dev = 1, bass = 1, lead = 0, key = 9, scale = 1, oct = 1; u8 take[4] = {0, 0, 0, 0}; int voice[16] = {}, code[16] = {}; };
static Settings of(const Want& w) { Settings e = {}; e.genre = (u8)w.genre; e.size = (u8)(w.size + 3); e.dev = (u8)w.dev; e.bass = (u8)w.bass; e.voicelead = (u8)w.lead; e.scale = (u8)w.scale; e.tonic = (u8)(48 + w.key + (w.oct - 1) * 12); return e; }
static Chord dealt_[16]; static int row_count[4];
static void deal_(const Want& w) { static Takes t; t.start(of(w)); while (!t.done()) t.step(9); t.rows(w.take, dealt_); for (int h = 0; h < 4; h++) row_count[h] = t.count[h]; }
static V want_notes(const Want& w, int c) { Chord v; u32 out; u8 n[6]; int taken; versioned(of(w), dealt_[c], w.code[c], v, out); int m = voiced(v, w.voice[c], n, taken); return V(n, n + m); }
static V sounding_now() { V v(on_notes.begin(), on_notes.end()); return v; }
static V sorted(V v) { std::set<int> s(v.begin(), v.end()); return V(s.begin(), s.end()); }
static bool plays_all(const Want& w, long* bad = 0) {          // every chord key sounds its chord while down and nothing after
    deal_(w); pass(400); long wrong_ = 0;
    for (int c = 0; c < 16; c++) { key(chord_key(c), true); pass(480); if (sounding_now() != sorted(want_notes(w, c))) wrong_++; key(chord_key(c), false); pass(32); if (!on_notes.empty()) wrong_++; }
    if (bad) *bad = wrong_; return !wrong_;
}
static u32 rnd = 1; static u32 roll(u32 n) { return pick(rnd, n); }

int main() {
    long bad = 0; wren_shown(0, OP1F_SHOWN_UP); a_frame(); wren_run(0, OP1F_RUN_ON); Want w;
    check(plays_all(w, &bad), "sixteen keys play the engine's sixteen chords, and stop when let go", bad);
    key(chord_key(3), true); a_tick(); check(!on_notes.empty(), "a chord starts at the first pulse after its key"); key(chord_key(3), false); pass(400);
    bad = 0; for (int k = 0; k < 24; k++) { if (!key(k, true)) bad++; if (!key(k, false)) bad++; } pass(400); check(!bad && on_notes.empty(), "it takes all 24 keys, down and up", bad);
    tap(K_FEEL); tap(K_FEEL); tap(K_KEY); tap(K_KEY);        // the banks opened just now, closed
    w = Want(); check(!key(0, true, 1) && !key(-1, true) && !key(24, true), "it leaves the drum and notes past the keyboard alone");
    { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.turn = 1024; check(!wren_input(&e), "it leaves the knobs alone away from its page"); }
    {   // the sweep above went over Voice, Sus, Color and Flip with nothing held: only Voice may have moved anything
        key(chord_key(0), true); pass(480); V a = sounding_now(); key(chord_key(0), false); pass(32); check(a == sorted((deal_(w), want_notes(w, 0))), "Sus, Color and Flip do nothing with no chord held"); }

    // ---- Sus, Color and Flip ----
    bad = 0; long steps = 0; deal_(w);
    for (int c = 0; c < 16; c++) for (int f = 0; f < 3; f++) {
        u8 counts[3]; offered(of(w), dealt_[c], counts); key(chord_key(c), true); pass(480);
        for (int s = 1; s <= counts[f]; s++) {
            long before = ons; w.code[c] = 1 + f * 4 + s - 1; tap(f == 0 ? K_SUS : f == 1 ? K_COLOR : K_FLIP); pass(480); steps++;
            if (sounding_now() != sorted(want_notes(w, c)) || ons - before != (long)want_notes(w, c).size()) bad++;
        }
        tap(f == 0 ? K_SUS : f == 1 ? K_COLOR : K_FLIP); pass(480); w.code[c] = 0; if (sounding_now() != sorted(want_notes(w, c))) bad++;      // past the last, as dealt
        key(chord_key(c), false); pass(32); if (!on_notes.empty()) bad++;
    }
    check(!bad && steps > 140, "each tap plays the held chord's next version at once, and after the last the chord as dealt", bad ? bad : steps);
    key(chord_key(2), true); pass(100); key(chord_key(9), true); pass(100); tap(K_COLOR); w.code[9] = 5; key(chord_key(9), false); pass(50); tap(K_FLIP); w.code[2] = 9; key(chord_key(2), false); pass(50);
    check(plays_all(w, &bad), "a tap steps the key pressed last while it's held, else the one still held, and the keys keep it", bad);

    // ---- what clears and what keeps ----
    knob(1, 1); w.take[1] = 1; pass(16); check(plays_all(w, &bad), "a row's knob gives it its next take", bad);
    knob(0, 1); w.take[0] = 1; w.code[2] = 0; pass(16); check(plays_all(w, &bad) && w.code[9], "a new take puts its own row back as dealt, and no other", bad);
    auto voice_up = [&](int c, int n) { key(chord_key(c), true); pass(50); key(chord_key(c), false); pass(50); for (int i = 0; i < n; i++) tap(n > 0 ? K_UP : K_DOWN); w.voice[c] += n; };
    voice_up(9, 2); voice_up(5, 3); check(plays_all(w, &bad), "Voice + with the key up moves the chord pressed last, from its next press", bad);
    { key(chord_key(5), true); pass(300); long wrong_ = 0; for (int by : {-1, -1, 1}) { long before = ons; tap(by > 0 ? K_UP : K_DOWN); w.voice[5] += by; pass(300); V now_ = want_notes(w, 5); if (sounding_now() != sorted(now_) || ons - before != (long)now_.size()) wrong_++; }
      check(!wrong_, "Voice plays a held chord's next voicing at once, each note once", wrong_); long before = ons; pass(8000); check(ons == before && sounding_now() == sorted(want_notes(w, 5)), "a chord held sixteen beats with the arp off begins no further note", ons - before);
      key(chord_key(5), false); pass(50); check(on_notes.empty(), "and all of it ends with the key"); before = ons; tap(K_UP); w.voice[5]++; pass(200); check(ons == before, "Voice with the key up plays nothing"); }
    tap(K_KEY); knob(0, 2); w.key = 11; pass(16); check(plays_all(w, &bad), "a new key keeps versions and voicings", bad);
    knob(1, 1); w.scale = 2; pass(16); check(plays_all(w, &bad), "so does a new scale", bad);
    knob(2, 1); w.oct = 2; pass(16); check(plays_all(w, &bad), "and a new octave", bad);
    knob(2, -9); w.oct = 0; knob(3, 5); pass(16); check(plays_all(w, &bad), "a knob stops at its end, and the fourth of the key bank does nothing", bad);
    tap(K_FEEL); knob(3, 1); w.lead = 1; pass(16); check(plays_all(w, &bad), "voice-lead keeps them too", bad);
    knob(2, 1, true); w.dev = 2; for (int& c : w.code) c = 0; pass(16); check(plays_all(w, &bad), "shift and a turn is the chord bank from any bank. Deviation clears the versions and keeps the voicings", bad);
    knob(0, 2, true); w.genre = 5; w.size = 0; w.bass = 1; pass(16); check(plays_all(w, &bad), "a genre brings its own size and bass", bad);
    knob(1, 2, true); w.size = 2; pass(16); knob(0, -4, true); w.genre = 1; w.bass = 2; pass(16); check(plays_all(w, &bad), "a size turned by hand stays through a genre, and the bass still follows", bad);
    knob(3, -2, true); w.bass = 0; pass(16); knob(0, 1, true); w.genre = 2; pass(16); check(plays_all(w, &bad), "and then neither moves", bad);
    tap(K_FEEL); knob(3, 99); pass(400); deal_(w); w.take[3] = (u8)(row_count[3] - 1); check(plays_all(w, &bad), "a row's knob stops at its last take", row_count[3]);
    { Want x = w; long fewest = 99; for (int g = 0; g < 7; g++) { x.genre = g; x.dev = 0; deal_(x); if (row_count[3] < fewest) { fewest = row_count[3]; } } for (int g = 0; g < 7; g++) { x.genre = g; deal_(x); if (row_count[3] == fewest) break; }
      knob(2, -9, true); knob(0, -9, true); pass(16); knob(0, x.genre, true); w.genre = x.genre; w.dev = 0; pass(16); deal_(w); w.take[3] = (u8)(row_count[3] - 1); check(row_count[3] < 20 && plays_all(w, &bad), "a take past what the new setting has is held to its last", row_count[3]);
      knob(3, -1); w.take[3]--; pass(16); check(plays_all(w, &bad), "and the knob turns back from there", bad); }

    // ---- the strum ----
    { tap(K_FEEL); knob(1, 9); pass(16); heard.clear(); double from = clock_us; key(chord_key(1), true); pass(1000); double all = heard.back().at - from; bool rising = true; for (size_t i = 1; i < heard.size(); i++) if (heard[i].note < heard[i - 1].note || heard[i].at <= heard[i - 1].at) rising = false;
      key(chord_key(1), false); pass(100); check(rising && all > 200000 && all < 420000, "a roll climbs one note at a time in about a third of a second, in ms", (long)(all / 1000));
      us_now = 15625; heard.clear(); from = clock_us; key(chord_key(1), true); pass(1000); all = heard.back().at - from; key(chord_key(1), false); pass(100); us_now = 5208; check(all > 200000 && all < 430000, "and the same at 40 beats a minute", (long)(all / 1000));
      knob(2, 1); pass(16); heard.clear(); key(chord_key(1), true); pass(1000); key(chord_key(1), false); pass(100); check(heard.front().note > heard.back().note, "direction down strums from the top"); knob(2, -1); knob(1, -9); knob(1, 1); pass(16); tap(K_FEEL); }

    // ---- stopping ----
    key(chord_key(4), true); pass(100); stop(); stop(); pass(100); key(chord_key(4), false); pass(100); check(on_notes.empty() && !wrong, "a stop in the middle of a chord leaves nothing sounding and ends nothing twice", wrong);
    check(plays_all(w, &bad), "and the keys play on after it", bad);
    for (int at = 0; at < 3; at++) { stop_inside = at; key(chord_key(7), true); pass(200); key(chord_key(7), false); if (stop_inside >= 0) wrong++; stop_inside = -1; pass(100); }
    check(on_notes.empty() && !wrong, "a stop that comes while a chord is being struck lets no more of it begin", wrong);
    { tap(K_FEEL); knob(1, 9); pass(16); tap(K_FEEL); pass(32); key(chord_key(7), true); pass(16); const bool rolling_ = on_notes.size() < want_notes(w, 7).size(); stop(); key(chord_key(7), false); wren_run(0, OP1F_RUN_ON); heard.clear(); pass(1500);
      check(rolling_ && heard.empty(), "a stop in the middle of a roll forgets the rest of it", (long)heard.size()); tap(K_FEEL); knob(1, -99); knob(1, 1); pass(16); tap(K_FEEL); pass(32); }
    for (int i = 0; i < 300; i++) key(chord_key((int)roll(16)), roll(2)); for (int c = 0; c < 16; c++) key(chord_key(c), false); pass(1000); check(on_notes.empty(), "keys pressed faster than it can note them leave nothing sounding", (long)on_notes.size());

    // ---- the tape ----
    pass(100); std::string mine = kept; Want was = w; check(saves > 0 && mine.size() < 256, "the tape has the settings", (long)mine.size()); std::printf("     %s\n", mine.c_str());
    auto load = [&](const std::string& text, unsigned how) { kept = text; wren_changed(OP1F_KEEP_TAPE, 0, how); pass(400); };
    load("", OP1F_KEPT_MADE); w = Want(); check(plays_all(w, &bad), "a new tape starts at the first settings", bad);
    load(mine, OP1F_KEPT_LOADED); w = was; check(plays_all(w, &bad) && kept == mine, "a tape loaded brings all of its own back", bad);
    load("", OP1F_KEPT_MADE); not_now = 1; load(mine, OP1F_KEPT_LOADED); not_now = 0; kept = mine; pass(100); check(plays_all(w, &bad), "a tape not ready is asked again", bad);
    { long spoiled = 0, took = 0; std::string s0 = mine; for (int i = 0; i < 3000; i++) { std::string s = s0; int at = (int)roll((u32)(s.size() < 255 ? s.size() : 255)); switch (roll(4)) { case 0: s[(size_t)at] = "-.9x,"[roll(5)]; break; case 1: s = s.substr(0, (size_t)at); break; case 2: s.insert((size_t)at, "9"); break; default: s.insert((size_t)at, ",7"); }
        Kept before = set; kept = s; mine_.load_waits = 1; in_frame = true; bool ok = read_kept(s.c_str()); in_frame = false; mine_.load_waits = 0; if (!ok) { spoiled++; if (std::memcmp(&before, &set, sizeof set)) took++; } for (int n = 0; n < NUMBERS; n++) if (*number_at(n) > number_most(n)) took++; set = before; }
      check(!took && spoiled > 1500, "a spoiled value is refused whole, or read inside its limits", took ? took : spoiled); }
    refuse_save = 1; tap(K_KEY); knob(0, -1); pass(100); refuse_save = 0; knob(0, 1); pass(100); tap(K_KEY); check(plays_all(w, &bad), "a tape that won't take the settings stops nothing", bad); kept = mine; load(mine, OP1F_KEPT_LOADED);

    // ---- any setting at all ----
    bad = 0; for (int i = 0; i < 150; i++) {
        Want x; int v[SETTINGS]; std::string s = "{\"s\":["; for (int n = 0; n < NUMBERS; n++) { int g = n == S_ARP ? 0 : (int)roll((u32)number_most(n) + 1); if (n < SETTINGS) v[n] = g; else if (n > SETTINGS && n <= SETTINGS + 4) x.take[n - SETTINGS - 1] = (u8)g; else if (n > SETTINGS + 4 && n <= SETTINGS + 20) x.voice[n - SETTINGS - 5] = g - 12; else if (n > SETTINGS + 20) x.code[n - SETTINGS - 21] = g; s += (n ? "," : "") + std::to_string(g); }
        load(s + "]}", OP1F_KEPT_LOADED); x.genre = v[0]; x.size = v[1]; x.dev = v[2]; x.bass = v[3]; x.lead = v[7]; x.key = v[8]; x.scale = v[9]; x.oct = v[10]; deal_(x); for (int h = 0; h < 4; h++) if (x.take[h] >= row_count[h]) x.take[h] = (u8)(row_count[h] - 1); deal_(x);
        for (int c = 0; c < 16; c++) { key(chord_key(c), true); pass(600); if (sounding_now() != sorted(want_notes(x, c))) bad++; key(chord_key(c), false); pass(48); if (!on_notes.empty()) bad++; }
    }
    check(!bad, "150 tapes of settings at random, every chord the engine's", bad);
    // ---- a voicing held short by a new key can still be stepped ----
    { std::string s = "{\"s\":[3,2,1,1,0,0,0,0,11,1,2,0,0,4,0,11,0],\"t\":[0,0,0,0],\"v\":["; for (int i = 0; i < 16; i++) s += i ? ",24" : "24"; s += "],\"c\":["; for (int i = 0; i < 16; i++) s += i ? ",0" : "0"; load(s + "]}", OP1F_KEPT_LOADED); bad = 0; int short_ = 0;
      for (int c = 0; c < 16; c++) { u8 n[6]; int at; voiced(plays[c], 12, n, at); if (at < 12) short_++; key(chord_key(c), true); pass(32); key(chord_key(c), false); pass(32); tap(K_DOWN); if ((int)set.voice[c] - 12 != at - 1) bad++; } check(!bad, "Voice steps from where the chord is heard. Chords held short here:", bad ? bad : short_); }

    // ---- the arp ----
    load("", OP1F_KEPT_MADE); w = Want(); deal_(w); tap(K_FEEL); knob(1, -9); pass(16); tap(K_FEEL); pass(400);        // no strum, so a chord's notes all arrive at once
    auto arp_key = [&] { shift_down = true; key(K_FEEL, true, 0, true); pass(16); key(K_FEEL, false, 0, true); pass(16); shift_down = false; pass(16); };
    auto run_of = [&](int c, int pattern, int octaves, int count) { arp::Arp a; a.init(); a.on = 1; a.pattern = (u8)pattern; a.octaves = (u8)octaves; for (int n : want_notes(w, c)) a.key(true, (u8)n, 90, false); V got; auto put = [&](bool on, u8 n, u8) { if (on) got.push_back(n); }; while ((int)got.size() < count) { a.step(put); a.clock(false, false, 99); } return got; };
    auto notes_heard = [&] { V got; for (const Hit& h : heard) got.push_back(h.note); return got; };
    arp_key(); check(mine_.bank == BANK_ARP, "shift and Feel opens the arp's page"); knob(0, 1); pass(32); heard.clear(); key(chord_key(0), true); pass(3000); long single = (long)on_notes.size(); key(chord_key(0), false); pass(100);          // the last note plays to its end
    check(single <= 1 && on_notes.empty() && notes_heard() == run_of(0, 0, 1, (int)heard.size()) && heard.size() > 20, "its first knob starts it: a held chord plays Up one note at a time, and stops when let go, its last note played out", (long)heard.size());
    if (heard.size() > 9) { double gap = heard[9].at - heard[8].at; check(gap > 124000 && gap < 126000, "a sixteenth apart at 120", (long)gap); }
    bad = 0; for (int p = 1; p < 25; p++) { knob(0, 1); pass(32); heard.clear(); key(chord_key(3), true); pass(2500); key(chord_key(3), false); pass(50); if (p != 6 && notes_heard() != run_of(3, p, 1, (int)heard.size())) bad++; if (p == 6) { V in = want_notes(w, 3); for (int n : notes_heard()) if (std::find(in.begin(), in.end(), n) == in.end()) bad++; } if (heard.size() < 18) bad++; }
    check(!bad, "the knob goes through all 25 in Found OS's order", bad); knob(0, 9); pass(16); check(set.v[S_ARP] == 25, "and stops at the last"); knob(0, -24); knob(2, 2); pass(32);
    heard.clear(); key(chord_key(5), true); pass(3000); key(chord_key(5), false); pass(50); check(notes_heard() == run_of(5, 0, 3, (int)heard.size()), "octaves stack the chord", (long)heard.size()); knob(2, -9);
    { knob(3, -99); pass(32); double on_at = 0; key(chord_key(1), true); until([] { return !on_notes.empty(); }); on_at = clock_us; until([] { return on_notes.empty(); }); long low = (long)(clock_us - on_at); knob(3, 99); pass(200); bad = 0; for (int i = 0; i < 400; i++) { a_tick(); if (on_notes.size() != 1) bad++; } key(chord_key(1), false); pass(50); check(!bad && low < 16000, "a gate of 100 leaves no gap, and 5 a click of a note", bad ? bad : low); knob(3, -8); }
    // Hold
    tap(K_FEEL); check(set.v[S_HOLD] == 1 && mine_.bank == BANK_ARP, "Feel on the arp's page is Hold"); key(chord_key(0), true); pass(300); key(chord_key(0), false); heard.clear(); pass(1500); check(heard.size() > 9 && arps.n == (int)want_notes(w, 0).size(), "with Hold the chord plays on after its key is up", (long)heard.size());
    key(chord_key(6), true); pass(100); key(chord_key(6), false); { V in = sorted(want_notes(w, 6)); pass(200); heard.clear(); pass(1500); bad = 0; for (int n : notes_heard()) if (std::find(in.begin(), in.end(), n) == in.end()) bad++; check(!bad && !heard.empty(), "and the next chord takes over from it", bad); }
    key(chord_key(6), true); pass(100); key(chord_key(9), true); pass(300); key(chord_key(6), false); key(chord_key(9), false); pass(50); { V both = want_notes(w, 6), two = want_notes(w, 9); both.insert(both.end(), two.begin(), two.end()); both = sorted(both); check(arps.n == (int)both.size(), "two chords down together both stay", arps.n); }
    key(chord_key(2), true); pass(100); { tap(K_UP); w.voice[2]++; pass(100); V in; for (int i = 0; i < arps.n; i++) in.push_back(arps.keys[i].note); check(sorted(in) == sorted(want_notes(w, 2)), "Voice changes the arp under a held chord, with Hold on too"); tap(K_DOWN); w.voice[2]--; pass(100); key(chord_key(2), false); pass(100); }
    key(chord_key(2), true); pass(100); { const int was_n = arps.n; tap(K_COLOR); pass(100); w.code[2] = 5; deal_(w); V now_ = sorted(want_notes(w, 2)), in; for (int i = 0; i < arps.n; i++) in.push_back(arps.keys[i].note); check(sorted(in) == now_, "Color changes the arp under a held chord, with Hold on too", was_n); } key(chord_key(2), false); pass(100);
    tap(K_FEEL); pass(200); check(!set.v[S_HOLD] && on_notes.empty() && !arps.n, "Hold off stops it"); w.code[2] = 0;
    { tap(K_FEEL); arp_key(); tap(K_FEEL); knob(1, 9); pass(16); tap(K_FEEL); pass(32); key(chord_key(0), true); pass(16); key(chord_key(0), false); key(chord_key(7), true); pass(16); key(chord_key(7), false); pass(1200); V in = sorted(want_notes(w, 7)), has; for (int i = 0; i < arps.n; i++) has.push_back(arps.keys[i].note); check(sorted(has) == in, "a chord that takes over leaves none of the last one's roll to come", arps.n);
      tap(K_FEEL); knob(1, -9); pass(16); tap(K_FEEL); arp_key(); tap(K_FEEL); pass(200); check(on_notes.empty() && !set.v[S_HOLD], "and it is quiet again"); }
    { tap(K_FEEL); key(chord_key(1), true); pass(200); key(chord_key(1), false); pass(200); const bool played = arps.n > 0; stop(); wren_run(0, OP1F_RUN_ON); heard.clear(); pass(1500); check(played && heard.empty(), "a stop ends what Hold was holding", (long)heard.size()); tap(K_FEEL); pass(32); }
    { knob(3, 99); pass(16); key(chord_key(1), true); pass(300); stop_inside = -1; stop_on_off = true; until([] { return !stop_on_off; }); check(!stop_on_off && !wrong && on_notes.empty(), "a stop between two notes of the arp lets the second not begin", wrong); stop_inside = -1; key(chord_key(1), false); pass(50); }
    // on and off under a held chord
    key(chord_key(4), true); pass(300); knob(0, -99); pass(100); check(sounding_now() == sorted(want_notes(w, 4)), "the arp turned off under a held chord leaves the chord", (long)on_notes.size()); knob(0, 1); pass(100); check(on_notes.size() <= 1 && arps.n == (int)want_notes(w, 4).size(), "and turned on, plays it", arps.n); stop(); pass(300); check(on_notes.empty() && !wrong, "a stop ends it", wrong); key(chord_key(4), false); pass(50);
    // the clocks
    for (unsigned lead : {(unsigned)OP1F_CLOCK_TAPE, (unsigned)OP1F_CLOCK_MIDI}) { leads = lead; lead_pulse = 0; jumps = true; for (int i = 0; i < 29; i++) a_tick(); u32 before = pulses; heard.clear(); key(chord_key(0), true); until([] { return !heard.empty(); }); check(pulses - before == 20, lead == OP1F_CLOCK_TAPE ? "with the tape running, a chord waits for the next sixteenth" : "and with a clock from outside", (long)(pulses - before)); key(chord_key(0), false); pass(50); leads = OP1F_CLOCK_OWN; pass(50); }
    { leads = OP1F_CLOCK_MIDI; bad = 0; for (unsigned from : {5u, 18u, 31u}) { pass(200); lead_pulse = from; a_tick(); heard.clear(); key(chord_key(2), true); until([] { return !heard.empty(); }); const u32 at_ = lead_pulse; if (at_ != 1 && at_ != 25) bad++; key(chord_key(2), false); pass(200); } leads = OP1F_CLOCK_OWN; check(!bad, "a clock joined in the middle of a beat, with no word of a jump, is followed too", bad); }
    // A start with a chord held by Hold: the bar's first step is heard, though the unit shows the start a few pulses late. `had`: the count before the start played it on that very pulse, so it isn't played again.
    // Then a recording's count-in, as a Field's log of 2026-12-27 has it: the tape's clock from the count's first pulse, set back 384 pulses on for the take.
    { knob(1, -99); knob(3, -99); pass(16); knob(1, 4); knob(3, 11); pass(16); if (!set.v[S_HOLD]) { key(K_FEEL, true); key(K_FEEL, false); } key(chord_key(1), true); pass(50); key(chord_key(1), false); pass(300); long starts = 0, twice = 0, counted = 0, taken = 0, caught_up = 0;
        auto run_of = [](int ticks) { std::vector<int> at_; for (int i = 0; i < ticks; i++) { size_t before = heard.size(); a_tick(); if (heard.size() > before) at_.push_back(i); } return at_; };
        for (int off = 0; off < 24; off += 5) for (int seen = 0; seen < 5; seen++) { pass(200); std::vector<int> old = run_of(24 + off); const bool had = seen && !old.empty() && 24 + off - old.back() == seen; leads = OP1F_CLOCK_TAPE; lead_pulse = (unsigned)seen; jumps = true; std::vector<int> at_ = run_of(100); if (had) at_.insert(at_.begin(), 0); else if (seen) caught_up++; starts += at_.size() != 5 || at_[0] != 0 || at_[1] != 24 - seen || at_[2] != 48 - seen; leads = OP1F_CLOCK_OWN; }
        for (int seen = 0; seen < 5; seen++) for (int says = 0; says < 2; says++) { pass(200); leads = OP1F_CLOCK_TAPE; lead_pulse = 0; jumps = true; std::vector<int> count = run_of(384 + seen); for (size_t i = 0; i < count.size(); i++) counted += count[i] != (int)i * 24; twice += count.size() != 16u + (seen > 0); jumps = says; std::vector<int> take = run_of(384); for (size_t i = 0; i < take.size(); i++) taken += take[i] != (int)(seen ? i + 1 : i) * 24 - seen; leads = OP1F_CLOCK_OWN; }
        check(!starts && caught_up > 10, "a start seen late still plays the bar's first step, and keeps the beat", starts); check(!counted && !twice, "the arp keeps the beat through a recording's count-in", counted + twice); check(!taken, "and the take is on the same beat, no step missed or played twice", taken);
        key(K_FEEL, true); key(K_FEEL, false); pass(50); check(on_notes.empty() && !wrong, "and Hold turned off ends it", wrong); }
    // its page
    arp_key(); check(mine_.bank == BANK_ROWS, "shift and Feel closes the page"); arp_key(); shift_down = true; key(K_FEEL, true, 0, true); pass(16); key(K_FEEL, false); pass(16); shift_down = true; key(K_FEEL, true, 0, true); pass(16); key(K_FEEL, false);
    { int genre = set.v[S_GENRE], rate = set.v[S_RATE]; knob(1, 1, true); knob(0, 0, true); pass(16); check(mine_.bank == BANK_ARP && set.v[S_RATE] == rate + 1 && set.v[S_GENRE] == genre, "the knobs are the arp's while the shift that opened it is still down", set.v[S_RATE]); shift_down = false; pass(16); shift_down = true; pass(16); knob(0, 1, true); pass(16); check(set.v[S_GENRE] == genre + 1, "and a new shift is the chord bank as ever"); knob(0, -1, true); shift_down = false; knob(1, -1); pass(16); }
    { i32 most_tag = 0, most_words = 0; for (int p = 1; p <= 25; p++) for (int r = 0; r < 10; r++) for (int h = 0; h < 2; h++) { set.v[S_ARP] = (u8)p; set.v[S_RATE] = (u8)r; set.v[S_HOLD] = (u8)h; for (int b = 0; b < 5; b++) { say(look, b, 0); if (b == BANK_ARP) most_tag = std::max(most_tag, birds::scaled(birds::width(look.tag), birds::part(1.6))); i32 tab_ = look.mode[0] ? birds::scaled(birds::width(look.mode), birds::part(1.5)) + 16 * 64 : 0; most_words = std::max(most_words, tab_ + 26 * 64 + birds::scaled(birds::width(look.arp), birds::part(1.3))); } }
      check(most_tag <= 134 * 64, "every pattern's name fits over the numerals, in pixels", most_tag >> 6); check(most_words <= 320 * 64, "and what the arp plays fits beside the tab", most_words >> 6); }
    load(mine, OP1F_KEPT_LOADED); w = was; check(plays_all(w, &bad), "a tape saved with the arp off turns it off", bad);

    // ---- ten minutes of anything ----
    load(mine, OP1F_KEPT_LOADED); bool dn[24] = {}; long begun = ons;
    for (int i = 0; i < 37500; i++) {
        if (!roll(3)) { int k = (int)roll(24); dn[k] = !dn[k]; key(k, dn[k], 0, shift_down); if (!roll(40)) leads = roll(3); if (!roll(60)) jumps = true; }
        if (!roll(12)) knob((int)roll(4), (int)roll(7) - 3, roll(2)); if (!roll(400)) stop(); if (!roll(900)) wren_changed(OP1F_KEEP_TAPE, 0, 1 + roll(6)); shift_down = !roll(4); not_now = !roll(9); if (!roll(200)) us_now = 2500 + roll(200) * 60; pass(16);
    }
    for (int k = 0; k < 24; k++) if (dn[k]) key(k, false); pass(1000);
    set.v[S_HOLD] = 0; publish(0); pass(100);
    check(on_notes.empty() && !wrong, "ten minutes of anything: no note refused, begun twice or left hanging", wrong ? wrong : (long)on_notes.size()); check(ons - begun > 4000, "and it played throughout, in notes", ons - begun);
    check(painted > 0, "the page painted inside the screen every time, in blocks", painted);
    std::printf(fails ? "%d FAILED\n" : "all pass\n", fails); return fails != 0;
}
