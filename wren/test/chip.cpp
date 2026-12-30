// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The same scripted run of playing on two machines: a computer, and the Blackfin code the compiler wrote, in a
// simulator. Each prints sums of every note, every pixel painted and every saved text. They must agree, line for line.
static volatile unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../wren.cpp"
#ifndef SEED
#define SEED 99
#endif
extern "C" { extern const Op1fCard op1f_card_wren OP1F_NAMED("op1f_card_wren"); const Op1fCard op1f_card_wren = {}; }
static u32 notes_sum = 2166136261u, paint_sum = 2166136261u, text_sum = 2166136261u, ons, wrong; static u8 down_[128]; static char kept[256]; static int has;
inline void mixin(u32& h, u32 v) { h = (h ^ v) * 16777619u; }
#ifdef __bfin__
static u32 clock_() { u32 c; asm volatile("%0 = cycles;" : "=d"(c)); return c; }
static int sys(int f, u32 a, u32 b, u32 c) { static u32 v[6]; v[0] = a; v[1] = b; v[2] = c; register u32 r0 asm("R0") = (u32)v; register int p0 asm("P0") = f; asm volatile("excpt 0;" : "+d"(r0) : "a"(p0) : "memory"); return (int)r0; }
static void out(const char* s, int n) { sys(5, 1, (u32)s, (u32)n); }
#else
#include <unistd.h>
static u32 clock_() { return 0; }
static void out(const char* s, int n) { if (write(1, s, n)) {} }
#endif
static void say(const char* what, u32 v) { char b[80]; int n = 0; while (what[n]) { b[n] = what[n]; n++; } b[n++] = ' '; for (int i = 28; i >= 0; i -= 4) b[n++] = "0123456789abcdef"[v >> i & 15]; b[n++] = '\n'; out(b, n); }
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {} extern "C" unsigned op1f_ms();
extern "C" int op1f_note_on(const Op1fCard*, unsigned n, unsigned v, unsigned) { if (n > 127 || down_[n]) { wrong++; return 0; } down_[n] = 1; ons++; mixin(notes_sum, n * 256 + v); return 1; }
extern "C" int op1f_note_off(const Op1fCard*, unsigned n, unsigned) { if (n > 127 || !down_[n]) { wrong++; return 0; } down_[n] = 0; mixin(notes_sum, n); return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char*, char* o, unsigned) { if (!has) return OP1F_NO_FILE; int i = 0; do o[i] = kept[i]; while (kept[i++]); return i - 1; }
extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char*, const char* t) { int i = 0; do { kept[i] = t[i]; mixin(text_sum, (u32)t[i]); } while (t[i++]); has = 1; return 0; }
static u32 summing;                                          // the cycles these sums take, which are no part of the pack's
extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int key) { const u32 began = clock_(); mixin(paint_sum, (u32)(x * 1000 + y)); mixin(paint_sum, (u32)(w * 1000 + h)); for (int j = 0; j < h; j++, p += stride) for (int i = 0; i < w; i++) if ((int)p[i] != key) mixin(paint_sum, (u32)p[i] + ((u32)i << 16)); summing += clock_() - began; }
static u32 frames, pulses, beat, rolled; static bool tape_plays;
extern "C" int op1f_tape_now(Op1fTapeNow* t) { t->blocks = rolled; t->place = rolled * 64; t->flags = tape_plays ? OP1F_TAPE_PLAYS | OP1F_TAPE_MOVES : 0; return 0; }
extern "C" unsigned op1f_ms() { return frames * 16; }
static void a_frame() { Op1fFrameHeld h = {}; Op1fFrame& f = h.frame; f.bytes = sizeof h; h.held = frames > 1; h.picture = frames & 1; f.frame = frames++; f.ms = frames * 16; f.page = &op1f_card_wren; f.canvas = &f; wren_frame(&f); }
static void a_tick() { Op1fTick t = {}; t.bytes = 32; t.count = pulses++; t.tempo = 12000; t.us = 5208; const u32 part = pulses & 0x3ff; t.clock = part < 400 ? OP1F_CLOCK_OWN : OP1F_CLOCK_TAPE; tape_plays = part >= 400; if (tape_plays) rolled += 3 + (pulses & 1); counts_in = part > 950; t.pulse = beat; if (++beat == 48) beat = 0; t.jumped = part == 700; if (t.jumped) beat = 1, t.pulse = 0; wren_tick(&t); }
int body_() {
    wren_shown(0, OP1F_SHOWN_UP); a_frame(); wren_run(0, OP1F_RUN_ON);
    u32 r = SEED, frame_most = 0, tick_most = 0; bool dn[24] = {};
    for (int i = 0; i < 700; i++) {
        int k = (int)pick(r, 24); u32 z = next(r) >> 8;
        if (!(z & 3)) { dn[k] = !dn[k]; Op1fKey e = {}; e.bytes = 32; e.key = k; e.what = dn[k] ? OP1F_DOWN : OP1F_UP; e.shift = k == 20 && (z >> 17 & 1); wren_key(&e); }
        if (!(z >> 2 & 7)) { Op1fInput e = {}; e.bytes = 40; e.what = OP1F_TURN; e.key = z >> 5 & 3; e.turn = (z >> 7 & 1 ? 1 : -1) * 2048; e.shift = z >> 8 & 1; e.mine = 1; wren_input(&e); }
        if (!(z >> 9 & 255)) wren_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
        const int part = i - 90 * (int)draw::udiv((u32)i, 90); if (part == 60) { wren_run(0, OP1F_RUN_STOP); for (int m = 0; m < 128; m++) down_[m] = 0; } if (part == 70) wren_run(0, OP1F_RUN_ON);          // switched off and on; and a clock that stops dead
        if ((part >= 60 && part < 70) || (part >= 20 && part < 34)) { rolled += 11; beat = (beat + 3) & 31; }
        else for (int j = 0; j < 3; j++) { u32 a = clock_(); a_tick(); a = clock_() - a; if (a > tick_most) tick_most = a; }
        summing = 0; u32 a = clock_(); a_frame(); a = clock_() - a - summing; if (a > frame_most) frame_most = a;
    }
    say("notes  ", notes_sum); say("painted", paint_sum); say("saved  ", text_sum); say("begun  ", ons); say("refused", wrong);
#ifdef __bfin__
    say("cycles, a frame without the display, most", frame_most); say("cycles, a pulse, most", tick_most); sys(1, 0, 0, 0);
#endif
    return 0;
}
#ifdef __bfin__
extern "C" void go() __asm__("go"); extern "C" void go() { asm volatile("r0.l = 0; r0.h = 0; r0 = 6; syscfg = r0;"); body_(); }
#else
int main() { return body_(); }
#endif
