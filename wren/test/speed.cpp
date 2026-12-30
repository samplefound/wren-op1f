// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// How long a page takes on a simulated Blackfin, sending it to the display included: the average of 32 frames, and the
// longest one, in cycles. The unit runs at about 400 MHz, 60 frames a second, and its sound takes a fifth of that when
// idle and two fifths or more while playing.
static volatile unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../wren.cpp"
extern "C" { extern const Op1fCard op1f_card_wren OP1F_NAMED("op1f_card_wren"); const Op1fCard op1f_card_wren = {}; }
static u32 clock_() { u32 c; asm volatile("%0 = cycles;" : "=d"(c)); return c; }
static int sys(int f, u32 a, u32 b, u32 c) { static u32 v[6]; v[0] = a; v[1] = b; v[2] = c; register u32 r0 asm("R0") = (u32)v; register int p0 asm("P0") = f; asm volatile("excpt 0;" : "+d"(r0) : "a"(p0) : "memory"); return (int)r0; }
static void say_(const char* what, u32 v) { char b[80]; int n = 0; while (what[n]) { b[n] = what[n]; n++; } b[n++] = ' '; for (int i = 28; i >= 0; i -= 4) b[n++] = "0123456789abcdef"[v >> i & 15]; b[n++] = '\n'; sys(5, 1, (u32)b, (u32)n); }
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {} extern "C" unsigned op1f_ms() { return 5; }
extern "C" int op1f_note_on(const Op1fCard*, unsigned, unsigned, unsigned) { return 1; } extern "C" int op1f_note_off(const Op1fCard*, unsigned, unsigned) { return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; } extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char*, char*, unsigned) { return OP1F_NO_FILE; } extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char*, const char*) { return 0; }
extern "C" int op1f_tape_now(Op1fTapeNow* t) { t->blocks = t->place = 0; t->flags = 0; return 0; }
static volatile unsigned short picture[480 * 256];              // columns from the right, 256 apart, as the base writes them
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int key) {
    for (int c = 0; c < w; c++) { volatile unsigned short* to = picture + ((u32)(479 - (x + c)) << 8) + y; const unsigned short* from = p + c; for (int r = 0; r < h; r++) { unsigned short v = from[r * stride]; if ((int)v != key) to[r] = v; } }
}
static u32 n, beat;
static u32 a_frame() { Op1fFrameHeld h = {}; h.frame.bytes = sizeof h; h.held = n > 1; h.picture = n & 1; n++; h.frame.page = &op1f_card_wren; h.frame.canvas = &h; const u32 a = clock_(); wren_frame(&h.frame); return clock_() - a; }
static void press(int does, bool down) { Op1fKey e = {}; e.bytes = 32; e.what = down ? OP1F_DOWN : OP1F_UP; for (int i = 0; i < KEYBOARD; i++) if (KEY_DOES[i] == does) e.key = i; wren_key(&e); }
// every: frames between one chord and the next, 0 for the same all through. two: a second chord with it
static void one(const char* average, const char* longest, int every, bool two) {
    u32 all = 0, most_ = 0; int k = 0;
    for (int i = 0; i < 40; i++) {
        if (every && (i == 0 || i == (int)(draw::udiv((u32)i, (u32)every) * (u32)every))) { press(k, false); press(k + 8, false); k = (k + 3) & 7; press(k, true); if (two) press(k + 8, true); }
        for (int j = 0; j < 3; j++) { Op1fTick t = {}; t.bytes = 32; t.us = 5208; t.pulse = beat; if (++beat == 48) beat = 0; wren_tick(&t); }
        const u32 a = a_frame(); if (i > 7) { all += a; if (a > most_) most_ = a; }
    }
    press(k, false); press(k + 8, false); say_(average, all >> 5); say_(longest, most_);
}
extern "C" void go() __asm__("go");
extern "C" void go() {
    asm volatile("r0.l = 0; r0.h = 0; r0 = 6; syscfg = r0;"); wren_run(0, OP1F_RUN_ON);
    for (int i = 0; i < 24; i++) a_frame();                     // the search for the takes, over before anything is timed
    one("cycles, a page asleep", "cycles, the longest of those", 0, false);
    one("cycles, a page with a chord every tenth frame", "cycles, the longest of those", 10, false);
    one("cycles, a page with two chords", "cycles, the longest of those", 40, true);
    u32 most_ = 0; for (int i = 0; i < 40; i++) { if (!(i & 7)) { shifted[0] = shifted[0] + (i & 8 ? 1u : (u32)-1); } const u32 a = a_frame(); if (a > most_) most_ = a; }
    say_("cycles, the longest while the genre is turned", most_);
    set.v[S_ARP] = 1; set.v[S_RATE] = 6; set.v[S_OCTAVES] = 3; publish(0);
    one("cycles, a page with an arp of four octaves at 1/32", "cycles, the longest of those", 40, false);
    sys(1, 0, 0, 0);
}
