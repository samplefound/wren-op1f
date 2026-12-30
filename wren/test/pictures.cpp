// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Paints 6,000 pages across the chords, versions, voicings, banks and arps, with birds landing, singing and leaving, and
// prints one sum for them all. The drawing may be made faster, but the sum in pictures.txt must stay: a new one means a
// picture changed. Give it a folder and it writes seven pages there.
#include <cstdio>
#include <cstring>
#include <string>
static volatile unsigned char counts_in;
#define COUNTS_IN counts_in
#include "../wren.cpp"
extern "C" { extern const Op1fCard op1f_card_wren OP1F_NAMED("op1f_card_wren"); const Op1fCard op1f_card_wren = {}; }
static unsigned short two[2][480 * 224], *fb = two[0];      // the display's two pictures, each kept from two frames before as the base keeps them
extern "C" unsigned op1f_mask() { return 0; } extern "C" void op1f_unmask(unsigned) {} extern "C" void op1f_log(int, const char*, int, const char*, ...) {} extern "C" unsigned op1f_ms() { return 5; }
extern "C" int op1f_note_on(const Op1fCard*, unsigned, unsigned, unsigned) { return 1; } extern "C" int op1f_note_off(const Op1fCard*, unsigned, unsigned) { return 1; }
extern "C" int op1f_page_stand_in(const Op1fCard*, unsigned, void*) { return 1; } extern "C" int op1f_page_hold(const Op1fCard*, unsigned) { return 1; }
extern "C" int op1f_value_get(const Op1fCard*, unsigned, unsigned, const char*, char*, unsigned) { return OP1F_NO_FILE; } extern "C" int op1f_value_set(const Op1fCard*, unsigned, unsigned, const char*, const char*) { return 0; }
extern "C" void op1f_paint_block(void*, int x, int y, int w, int h, const unsigned short* p, int stride, int key) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (p[j * stride + i] != key) fb[(y + j) * 480 + x + i] = p[j * stride + i]; }

extern "C" int op1f_tape_now(Op1fTapeNow* t) { t->blocks = t->place = 0; t->flags = 0; return 0; }
static int n; static void frame(Op1fFrameHeld& f) {          // one frame of the pack, on the picture it takes its turn on
    fb = two[n & 1]; const bool keeps = n % 50 > 3; if (!keeps) std::memset(fb, 0, sizeof two[0]);
    f.held = keeps; f.picture = (unsigned)n & 1; wren_frame(&f.frame); n++;
}
static void save(const std::string& to) { FILE* o = std::fopen(to.c_str(), "wb"); std::fprintf(o, "P6 480 224 255\n"); for (int i = 0; i < 480 * 224; i++) { unsigned v = fb[i]; unsigned char c[3] = {(unsigned char)((v >> 11) * 255 / 31), (unsigned char)((v >> 5 & 63) * 255 / 63), (unsigned char)((v & 31) * 255 / 31)}; std::fwrite(c, 1, 3, o); } std::fclose(o); }
int main(int argc, char** argv) {
    u32 all = 2166136261u, r = 5; Op1fFrameHeld f = {}; f.frame.bytes = sizeof f; f.frame.page = &op1f_card_wren; f.frame.canvas = &f; frame(f);
    auto sum = [&] { u32 h = 2166136261u; for (int i = 0; i < 480 * 224; i++) h = (h ^ fb[i]) * 16777619u; all = (all ^ h) * 16777619u; };
    while (n < 6000) {
        const u32 z = next(r) >> 8, y = next(r) >> 8;
        if (!(n & 63)) { for (int i = 0; i < SETTINGS; i++) set.v[i] = (u8)pick(r, (u32)MOST[i] + 1); for (int k = 0; k < PADS; k++) { set.voice[k] = (u8)pick(r, 25); set.code[k] = (u8)(pick(r, 3) ? 0 : pick(r, 13)); } search(); }
        if (!(z & 31)) mine_.bank = (u8)pick(r, 5);
        if (!(z >> 5 & 15)) { held = y & 7 ? 1u << (y >> 3 & 15) | (y & 56 ? 0u : 1u << (y >> 9 & 15)) : 0u; if (held) { int k = 0; while (!(held >> k & 1)) k++; last = k; struck = held; } }
        for (int i = 0; i < 4; i++) sounding[i] = 0;
        if (mine_.table) for (int k = 0; k < PADS; k++) if (held >> k & 1) for (int i = 0; i < mine_.table->n[k]; i++) { int m = mine_.table->note[k][i]; if (set.v[S_ARP]) { if (((u32)n >> 2) % mine_.table->n[k] != (u32)i) continue; m += 12 * (int)(((u32)n >> 5) % (set.v[S_OCTAVES] + 1u)); if (m > 127) continue; } sounding[m >> 5] = sounding[m >> 5] | 1u << (m & 31); }
        f.frame.shift = (z >> 9 & 15) == 0; frame(f); sum();
    }
    std::printf("%08x\n", all); if (argc < 2) return 0;
    // the seven to look at
    const std::string to = std::string(argv[1]) + "/"; first(); held = 0; last = -1; mine_.shown = -1; f.frame.shift = 0; mine_.bank = BANK_ROWS; auto settle = [&](int many) { while (many--) frame(f); }; for (int i = 0; i < 4; i++) sounding[i] = 0;
    search(); settle(80); save(to + "1-asleep.ppm");
    auto hold = [&](int k) { held = struck = 1u << k; last = k; for (int i = 0; i < 4; i++) sounding[i] = 0; for (int i = 0; i < mine_.table->n[k]; i++) { int m = mine_.table->note[k][i]; sounding[m >> 5] = sounding[m >> 5] | 1u << (m & 31); } };
    hold(5); settle(12); save(to + "2-chord.ppm"); order(COLOR_, 5, held); settle(1); hold(5); settle(6); save(to + "3-color.ppm");
    mine_.bank = BANK_FEEL; settle(8); save(to + "4-feel.ppm"); mine_.bank = BANK_KEY; settle(4); save(to + "5-key.ppm");
    set.v[S_ARP] = 10; set.v[S_HOLD] = 1; set.v[S_OCTAVES] = 1; publish(0); mine_.bank = BANK_ARP; for (int i = 0; i < 4; i++) sounding[i] = 0; settle(6); const Table& t = *mine_.table;
    for (int i = 0; i < 6; i++) { for (int j = 0; j < 4; j++) sounding[j] = 0; int m = t.note[5][i % t.n[5]] + 12 * (i & 1); sounding[m >> 5] = 1u << (m & 31); settle(7); } save(to + "6-arp.ppm");
    mine_.bank = BANK_ROWS; settle(3); save(to + "7-arp-rows.ppm");
}
