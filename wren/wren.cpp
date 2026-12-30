// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// With the additional permission in LICENSE-EXCEPTION.md.
// Wren, for the OP-1 Field: an open-field pack. A sequencer for the synth, in the unit's own list. Sixteen of the keys
// play chords on the sound the synth has up. It changes no place of the firmware. Everything goes through the base's
// interface but one byte it reads, COUNTS_IN.
//
// The threads. tick comes on the sequencer's thread, key on any (the audio thread among them), run on another, input on
// the key thread, frame on the display's. key and input only note what happened. frame changes the settings, deals the
// chords, writes them into the table nobody plays from, and offers it. tick takes the offer at its next pulse, and it
// alone begins notes. It ends them too, but for a key let go while no pulse comes (let_go). What two of them share is one word, or is read and written between op1f_mask and op1f_unmask.
// The page is birds.h, the birds on wires picked.
#include "build_r6e_card.h"
#include "../render/render_int.h"
#include "../render/versions_int.h"
#include "birds.h"
#include "arp.h"
using namespace renfield;

extern "C" const Op1fCard op1f_card_wren OP1F_NAMED("op1f_card_wren");
extern "C" int op1f_tape_now(Op1fTapeNow* now) OP1F_NAMED("op1f_tape_now") __attribute__((weak));     // from base 71 on
#ifndef COUNTS_IN                                           // the checks on a computer bring their own
#define COUNTS_IN (*(const volatile unsigned char*)0x84c680d4u)     // not 0 while a recording counts in, on OS 1.7.3: the base reads it too, and hands it to no pack
#endif
static const char LOG_FILE[] = "op1f/wren.cpp", KEPT[] = "wren_op1f";         // tapes hold their settings under this name, so it never changes
enum { SYNTH_HOST = 0, RING = 64, KEYBOARD = 24, SEARCH_A_FRAME = 12 };

// ---- what each key does, from the low F ----
enum { VOICE_DOWN = PADS, VOICE_UP, SUS_, COLOR_, FLIP_, FEEL_, KEY_, NOTHING, ARP_ };           // ARP_: Feel with shift
static const u8 KEY_DOES[KEYBOARD] = {0, 12, 1, 13, 2, 14, 3, 4, 15, 5, NOTHING, 6, 7, SUS_, 8, COLOR_, 9, FLIP_, 10, 11, FEEL_, VOICE_DOWN, KEY_, VOICE_UP};

// ---- the settings, frame's own ----
// In the order of the knobs: four of the chord bank, four of feel, three of key, four of the arp. A knob's setting is
// bank * 4 + knob. The key bank's fourth place is the arp's Hold, which a key turns and no knob does.
enum { S_GENRE, S_SIZE, S_DEV, S_BASS, S_HUM, S_STRUM, S_DIR, S_LEAD, S_KEY, S_SCALE, S_OCT, S_HOLD, S_ARP, S_RATE, S_OCTAVES, S_GATE, SETTINGS };
enum { BANK_CHORD, BANK_FEEL, BANK_KEY, BANK_ARP, BANK_ROWS };
static const u8 MOST[SETTINGS] = {GENRES - 1, 2, 2, 2, HUMANIZES - 1, STRUMS - 1, DIRECTIONS - 1, 1, KEYS - 1, SCALES - 1, 2, 1, arp::PATTERNS, arp::RATES - 1, arp::OCTAVES - 1, arp::GATES - 1};        // the arp's 0 is off
static const u8 FIRST[SETTINGS] = {3, 1, BALANCED, BASS_ROOT, 0, 1, DIR_UP, 0, 9, 1, 1, 0, 0, 4, 0, 11};
static const u8 GENRE_SIZE[GENRES] = {2, 2, 1, 1, 2, 0, 0}, GENRE_BASS[GENRES] = {0, 2, 1, 1, 2, 1, 1};
struct Kept { u8 v[SETTINGS], moved, take[ROWS], voice[PADS], code[PADS]; };   // moved: bit 0 Size, bit 1 Bass, once turned by hand. voice: clicks + VOICING_MOST
static Kept set;
static Takes takes; static Settings dealt_by; static Chord dealt[PADS], plays[PADS]; static u32 outside[PADS];
static struct { u8 started, stood, must_deal, dirty, keeps, load_waits, bank, opened, heard[PADS]; int shown; u32 turned[4], shifted[4], perched; const struct Table* table; char text[256]; } mine_;

// ---- shared ----
struct Table { u8 n[PADS], note[PADS][NOTES], hum, strum, dir, arp, rate, octaves, gate, hold; };
static Table tables[2];
static Table* volatile ready;                               // frame offers it, tick takes it
static Table* volatile live;                                // tick's; frame reads which
static volatile u32 again;                                  // frame to tick: keys to strike once more, a bit each
static volatile u32 fresh, held, turned[4], shifted[4], told_load, told_made;     // held: a bit a chord key that is down
static volatile u32 struck, sounding[4], rang[4];           // struck: a bit a chord key pressed since the last frame. sounding: a bit a note. rang: one begun since then
static volatile u32 ticked_at;                              // op1f_ms at the last pulse
static volatile u32 joined;                                 // tick to frame: where in the half bar the arp's beat was found again, plus 1
static volatile int last = -1;                              // the chord key pressed last
static struct { volatile u32 head, tail; struct { u8 k, down; } e[RING]; } presses;                    // key to tick
static struct { volatile u32 head, tail; struct { u8 does; signed char last; unsigned short held; } e[RING]; } orders;       // key to frame

// ---- the sequencer ----
static Player player; static arp::Arp arps; static u32 now_ms, spare_us; static u8 player_ready;      // tick's
struct Unit {                                               // a note not begun once the sequencer has been stopped, so none is left hanging
    void operator()(bool on, u8 note, u8 vel) const {
        if (fresh) return;
        u32 was, bit = 1u << (note & 31); volatile u32& at = sounding[note >> 5 & 3];
        if (at & bit) op1f_note_off(&op1f_card_wren, note, 0); else if (!on) return;          // the unit refuses a note already sounding
        if (on) op1f_note_on(&op1f_card_wren, note, vel, 0);
        was = op1f_mask(); if (!fresh) { at = on ? at | bit : at & ~bit; if (on) rang[note >> 5 & 3] = rang[note >> 5 & 3] | bit; } op1f_unmask(was);
    }
};
struct Out {                                                // the player's notes: to the unit, or while the arp is on, to the arp as its keys
    bool rolling;
    void operator()(bool on, u8 note, u8 vel) const { if (fresh) return; if (arps.on) arps.key(on, note, vel, rolling); else Unit()(on, note, vel); }
};
static void strike(int k, Out& out) { const Table* t = live; if (t) player.press(k, t->note[k], t->n[k], t->hum, t->strum, t->dir, now_ms, out); }
// The arp goes on or off under the hands: what sounds ends, and the chords still held are struck again, the new way.
static void change_over(bool on, Out& out) {
    u32 down = 0; for (int p = 0; p < PADS; p++) if (player.keys[p].down) down |= 1u << p;
    Unit unit; for (int m = 0; m < 128; m++) if (sounding[m >> 5] >> (m & 31) & 1) unit(false, (u8)m, 0);
    player.forget(); arps.forget(); arps.on = on;
    for (int p = 0; p < PADS; p++) if (down >> p & 1) strike(p, out);
}

// With Hold on, a chord pressed while no other is down takes over from the one held, and from the rest of its strum.
static void takes_over(int k, Out& out) {
    for (int p = 0; p < PADS; p++) if (p != k && player.keys[p].down) return;
    for (int p = 0; p < PADS; p++) if (p != k) for (int i = 0; i < player.keys[p].n; i++) player.off(player.keys[p].v[i], out);
    arps.renew = true;
}

// ---- the arp's beat ----
// While the tape plays the arp's steps are counted from where play was pressed, over half a bar, the shortest stretch every
// rate goes into. The clock says where in an eighth that is, and only what the tape has rolled says which eighth. The mark
// is where the beat stood when the tape had rolled so many blocks. frame notes it while the tape stands, whether Wren is
// on or not, and tick at each pulse it follows the tape. Masked. The way of it is Frank's (pack/frank.cpp).
enum { UNKNOWN, STOOD, FOLLOWED };                          // STOOD: at the beat's start, for the next play
static struct { u32 how, blocks, at, pulse; } mark;
static u32 follows, skew, last_tempo; static bool joins, other_tempo, counted;       // tick's: pulses since play that it has followed the tape, up to 255; how far the clock was set back from the beat; whether it was switched on since it last did, and the tempo had changed by then; whether a recording counted in at the last pulse

// The pulses in so many blocks of the tape: blocks * 64 * tempo / 2756250, with 64 frames to a block, 44,100 of them a
// second, 96 pulses to the quarter and a tempo in hundredths. Done a bit at a time: the product is longer than a word.
static u32 pulses_in(u32 blocks, u32 tempo) {
    enum { WHOLE = 2756250 };
    u32 whole = 0, rest = 0, each = tempo * 64;
    for (int bit = 31; bit >= 0; bit--) { rest = rest * 2 + (blocks >> bit & 1 ? each : 0); whole *= 2; if (rest >= (u32)WHOLE) { rest -= WHOLE; whole++; } if (rest >= (u32)WHOLE) { rest -= WHOLE; whole++; } }
    return whole + (rest * 2 >= (u32)WHOLE);
}
inline u32 over(u32 v, u32 by) { return v - draw::udiv(v, by) * by; }
// Where the beat is now, had Wren never missed a pulse. The clock's count is the finer of the two, so the nearest place
// that fits it is taken. If the clock is more than NEAR away, a key or another sequencer has set it back, and the tape has
// the last word. That isn't so where the tape can be the one that is out: a tempo that changed, or one only measured.
static u32 where_now(const Op1fTick* now, u32 blocks, bool tempo_changed) {
    enum { NEAR = 6 };
    u32 at = over(mark.at + over(pulses_in(blocks - mark.blocks, now->tempo), arp::BEAT), arp::BEAT);
    const i32 off = (i32)over(at + 4 * 48 - now->pulse + mark.pulse + 4 * 48 - mark.at + 24, 48) - 24;
    if (tempo_changed || now->clock == (unsigned)OP1F_CLOCK_MIDI || (off <= NEAR && off >= -NEAR)) at = over(at + arp::BEAT - (u32)off, arp::BEAT);
    return at;
}
static void keep_time(const Op1fTick* now, bool begin) {
    enum { JUST = 12, FEW = 40 };                           // the clock can be set back this many pulses after play. FEW: blocks, fewer than two pulses take at any tempo
    const bool rolling = now->clock != (unsigned)OP1F_CLOCK_OWN, midi = now->clock == (unsigned)OP1F_CLOCK_MIDI, jumped = now->jumped != 0, changed = last_tempo != now->tempo;
    last_tempo = now->tempo;
    if (begin) { joins = true; other_tempo = changed; follows = 0; }
    Op1fTapeNow t; t.bytes = sizeof t; t.flags = t.blocks = 0;
    const bool said = &op1f_tape_now && !op1f_tape_now(&t), counts = rolling && COUNTS_IN != 0;
    if (!rolling || !said || counts || !(t.flags & (u32)OP1F_TAPE_PLAYS)) {      // no tape to follow: the clock that leads, or its own
        arps.clock(rolling, jumped, now->pulse); follows = skew = 0; joins = false; counted = counts; return;
    }
    const u32 gone = t.blocks - mark.blocks;
    // Pulses missed since the last one, or since play was pressed, as while a sound loads: the base marks the first one after them.
    // At a first play the tape alone may show it, when the clock's count happens to follow on.
    const bool missed = mark.how && gone > (u32)FEW && (jumped || (!follows && mark.how == (u32)STOOD && !midi && now->pulse)), set_back = follows > (u32)JUST && jumped;
    // The first pulse after play, however late, or another machine started again.
    const bool afresh = now->pulse == 0 && ((mark.how == (u32)STOOD && (midi || !joins)) || (midi && jumped));
    if (!afresh && mark.how && (joins || missed || set_back)) {
        const u32 at = where_now(now, t.blocks, joins ? other_tempo : changed);
        skew = over(at + 48 - now->pulse, 48); arps.clock(true, false, over(now->pulse + skew, 48)); arps.at = at; joined = at + 1; follows = JUST;
    } else if (!follows || jumped || (!midi && follows <= (u32)JUST && now->pulse == 0)) {
        // Play was pressed. The clock starts with it, or its first pulse seen is a few in, or it is set back a few pulses on. Set back
        // from 47 the base has no jump to tell of.
        skew = 0; arps.clock(true, jumped, now->pulse);
        // Where the clock didn't start with it, after a count-in or with another machine's, the eighth nearest to play is the first.
        arps.at = (midi || counted) && now->pulse >= 24 ? arp::BEAT - 48 + now->pulse : now->pulse;
    } else arps.clock(true, false, over(now->pulse + skew, 48));
    joins = counted = false; if (follows < 255) follows++;
    u32 was = op1f_mask(); mark.how = FOLLOWED; mark.blocks = t.blocks; mark.at = arps.at; mark.pulse = now->pulse; op1f_unmask(was);
}
static void note_standing() {                               // frame's
    Op1fTapeNow t; t.bytes = sizeof t;
    if (!&op1f_tape_now || op1f_tape_now(&t) || ((t.flags & (u32)OP1F_TAPE_PLAYS) && !COUNTS_IN)) return;
    u32 was = op1f_mask(); mark.how = STOOD; mark.blocks = t.blocks; mark.at = mark.pulse = 0; op1f_unmask(was);
}

extern "C" void wren_run(unsigned host, unsigned how) OP1F_NAMED("wren_run");
extern "C" void wren_run(unsigned host, unsigned) {
    if (host != (unsigned)SYNTH_HOST) return;
    // It may come while tick is halfway, so it only says so. The base ends the notes left sounding.
    u32 was = op1f_mask(); fresh = 1; held = 0; again = 0; for (int i = 0; i < 4; i++) sounding[i] = rang[i] = 0; presses.head = presses.tail; op1f_unmask(was);
}

extern "C" void wren_tick(const Op1fTick* now) OP1F_NAMED("wren_tick");
extern "C" void wren_tick(const Op1fTick* now) {
    if (now->bytes < 32u || now->host != (unsigned)SYNTH_HOST) return;
    // Wren is played by hand, so it plays whichever clock leads, the tape still or not. The pulses only tell it the time.
    ticked_at = op1f_ms(); spare_us += now->us; u32 ms = by1000(spare_us); spare_us -= ms * 1000; now_ms += ms;
    u32 was = op1f_mask();
    if (ready) { live = ready; ready = 0; }
    u32 begin = fresh, strike_again = again; fresh = 0; again = 0;
    op1f_unmask(was);
    if (!player_ready) { player_ready = 1; player.init(op1f_ms() + 1); arps.init(); }
    if (begin) player.forget(), arps.forget();
    Out out; out.rolling = now->clock != (unsigned)OP1F_CLOCK_OWN; Unit unit;
    keep_time(now, begin != 0);
    if (const Table* t = live) {
        if ((t->arp != 0) != (arps.on != 0)) change_over(t->arp != 0, out);
        if (t->arp) arps.pattern = (u8)(t->arp - 1);
        arps.rate = t->rate; arps.octaves = (u8)(t->octaves + 1); arps.gate = (u8)(t->gate + 1); if (t->hold != arps.hold) arps.set_hold(t->hold != 0);
    }
    for (;;) {
        was = op1f_mask(); bool any = presses.head != presses.tail; int k = 0, down = 0;
        if (any) { u32 h = presses.head; k = presses.e[h & (RING - 1)].k; down = presses.e[h & (RING - 1)].down; presses.head = h + 1; }
        u32 is_held = held; op1f_unmask(was);
        if (any) {
            if (down && arps.on && arps.hold) takes_over(k, out);
            if (down) strike(k, out); else player.release(k, now_ms, out);
            continue;
        }
        // An up lost to a full ring would leave its chord sounding, so any chord nobody holds is let go here.
        for (int p = 0; p < PADS; p++) if (player.keys[p].down && !(is_held >> p & 1)) player.release(p, now_ms, out);
        break;
    }
    arps.truly = true;                                      // a chord struck again gives up its old notes, held or not
    for (int p = 0; p < PADS; p++) if ((strike_again >> p & 1) && player.keys[p].down) strike(p, out);
    arps.truly = false;
    player.poll(now_ms, out);
    if (arps.on) arps.step(unit);
}

// Another machine's clock has stopped, so no pulse comes to end anything: a key let go ends its chord here, all but the
// notes of chords still held. A note is ended by whoever clears its bit, so tick finds nothing left to end.
static void let_go() {
    enum { SILENT = 150 };                                  // ms without a pulse. The slowest tempo has one every 31
    const u32 since = ticked_at; if (op1f_ms() - since < (u32)SILENT) return;
    u32 stay[4] = {0, 0, 0, 0}; const u32 down = held;
    for (int p = 0; p < PADS; p++) if ((down >> p & 1) && player.keys[p].down) { if (arps.on) return; for (int i = 0; i < player.keys[p].n; i++) { const int m = player.keys[p].v[i].note & 127; stay[m >> 5] |= 1u << (m & 31); } }
    for (int m = 0; m < 128; m++) {
        const u32 bit = 1u << (m & 31); if (!(sounding[m >> 5] & ~stay[m >> 5] & bit)) continue;
        u32 was = op1f_mask(); const bool mine = ticked_at == since && (sounding[m >> 5] & bit); if (mine) sounding[m >> 5] = sounding[m >> 5] & ~bit; op1f_unmask(was);
        if (mine) op1f_note_off(&op1f_card_wren, (unsigned)m, 0);
    }
}

// Every key of the keyboard while the sequencer is on is Wren's, down and up. Off, the keys play the synth as ever.
extern "C" int wren_key(const Op1fKey* e) OP1F_NAMED("wren_key");
extern "C" int wren_key(const Op1fKey* e) {
    if (e->bytes < 32u || e->host != (unsigned)SYNTH_HOST || e->key < 0 || e->key >= (int)KEYBOARD) return 0;
    int does = KEY_DOES[e->key]; if (does == FEEL_ && e->shift) does = ARP_; bool down = e->what == (unsigned)OP1F_DOWN;
    u32 was = op1f_mask();
    if (does < PADS) {
        if (down) { held = held | 1u << does; struck = struck | 1u << does; last = does; } else held = held & ~(1u << does);
        u32 t = presses.tail; if (t - presses.head < (u32)RING) { presses.e[t & (RING - 1)].k = (u8)does; presses.e[t & (RING - 1)].down = down; presses.tail = t + 1; }
    } else if (down && does != NOTHING) {
        u32 t = orders.tail; if (t - orders.head < (u32)RING) { orders.e[t & (RING - 1)].does = (u8)does; orders.e[t & (RING - 1)].last = (signed char)last; orders.e[t & (RING - 1)].held = (unsigned short)held; orders.tail = t + 1; }
    }
    op1f_unmask(was);
    if (does < PADS) let_go();
    return 1;
}
extern "C" void wren_shown(unsigned where, unsigned how) OP1F_NAMED("wren_shown");
extern "C" void wren_shown(unsigned, unsigned) {}

// The four knobs on its page, a turn and a turn with shift. A press of one does nothing yet. Only this writes the counts.
extern "C" int wren_input(const Op1fInput* e) OP1F_NAMED("wren_input");
extern "C" int wren_input(const Op1fInput* e) {
    if (e->bytes < 36u || !e->mine) return 0;
    if (e->what == (unsigned)OP1F_TURN && e->key < 4u) { volatile u32* to = e->shift ? shifted : turned; to[e->key] = to[e->key] + (u32)(e->turn >> 10); return 1; }
    return (e->what == (unsigned)OP1F_DOWN || e->what == (unsigned)OP1F_DOWN_SHIFT) && e->key >= 54u && e->key <= 57u;
}
extern "C" void wren_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("wren_changed");
extern "C" void wren_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0) return;
    if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_START) { told_made = 0; told_load = 1; } else if (how == (unsigned)OP1F_KEPT_MADE) { told_made = 1; told_load = 1; }
}

// ---- frame: the chords ----
static void first() {
    for (int i = 0; i < SETTINGS; i++) set.v[i] = FIRST[i];
    for (int h = 0; h < ROWS; h++) set.take[h] = 0;
    for (int k = 0; k < PADS; k++) { set.voice[k] = VOICING_MOST; set.code[k] = 0; }
    set.moved = 0;
}
static void search() {
    Settings e; e.scale = set.v[S_SCALE]; e.genre = set.v[S_GENRE]; e.dev = set.v[S_DEV]; e.bass = set.v[S_BASS]; e.voicelead = set.v[S_LEAD];
    e.size = (u8)(set.v[S_SIZE] + 3); e.tonic = (u8)(48 + set.v[S_KEY] + (set.v[S_OCT] == 0 ? -12 : set.v[S_OCT] == 2 ? 12 : 0));
    takes.start(e); mine_.must_deal = 1;
}
static void publish(u32 strike_again) {                     // the table to play from, with the versions and voicings on
    u32 was = op1f_mask(); ready = 0; const Table* playing = live; op1f_unmask(was);
    Table* t = playing == &tables[0] ? &tables[1] : &tables[0]; int taken;
    for (int k = 0; k < PADS; k++) {
        mine_.heard[k] = (u8)versioned(dealt_by, dealt[k], set.code[k], plays[k], outside[k]);          // as dealt where the chord offers no such version, and what is set stays, as in Found OS
        t->n[k] = (u8)voiced(plays[k], (int)set.voice[k] - VOICING_MOST, t->note[k], taken);
    }
    t->hum = set.v[S_HUM]; t->strum = set.v[S_STRUM]; t->dir = set.v[S_DIR];
    t->arp = set.v[S_ARP]; t->rate = set.v[S_RATE]; t->octaves = set.v[S_OCTAVES]; t->gate = set.v[S_GATE]; t->hold = set.v[S_HOLD];
    was = op1f_mask(); ready = t; again = again | strike_again; op1f_unmask(was); mine_.table = t; mine_.perched = 0;
}
// The rows as soon as the search has met their takes, which for the first takes is at once. It goes on for the knobs' ranges.
static bool deal() {
    if (!mine_.must_deal) return false;
    if (takes.done()) { for (int h = 0; h < ROWS; h++) if (set.take[h] >= takes.count[h]) { set.take[h] = (u8)(takes.count[h] ? takes.count[h] - 1 : 0); mine_.dirty = 1; } }
    else for (int h = 0; h < ROWS; h++) if (set.take[h] >= takes.count[h]) return false;
    takes.rows(set.take, dealt); mine_.must_deal = 0;
    dealt_by.scale = takes.set.scale; dealt_by.genre = takes.set.genre; dealt_by.dev = takes.set.dev; dealt_by.bass = takes.set.bass; dealt_by.voicelead = takes.set.voicelead; dealt_by.size = takes.set.size; dealt_by.tonic = takes.set.tonic;
    return true;
}
static i32 clamp(i32 v, i32 most_) { return v < 0 ? 0 : v > most_ ? most_ : v; }
static bool turn(int bank, int knob, i32 by) {              // true when the table must be written again
    if (bank == BANK_ROWS) {
        i32 v = clamp(set.take[knob] + by, takes.done() ? (i32)takes.count[knob] - 1 : ROW_TAKES - 1); if (v == set.take[knob]) return false;
        set.take[knob] = (u8)v; mine_.must_deal = mine_.dirty = 1;
        for (int k = knob * 4; k < knob * 4 + 4; k++) { set.voice[k] = VOICING_MOST; set.code[k] = 0; }              // a new take starts as dealt
        return false;
    }
    int s = bank * 4 + knob; if (s == S_HOLD || s >= SETTINGS) return false;
    i32 v = clamp(set.v[s] + by, MOST[s]); if (v == set.v[s]) return false;
    set.v[s] = (u8)v; mine_.dirty = 1;
    if (bank == BANK_CHORD) for (int k = 0; k < PADS; k++) set.code[k] = 0;
    if (s == S_SIZE) set.moved |= 1;
    if (s == S_BASS) set.moved |= 2;
    if (s == S_GENRE) { if (!(set.moved & 1)) set.v[S_SIZE] = GENRE_SIZE[v]; if (!(set.moved & 2)) set.v[S_BASS] = GENRE_BASS[v]; }       // a genre brings its own, until they're turned by hand
    if (s == S_HUM || s == S_STRUM || s == S_DIR || bank == BANK_ARP) return true;
    search(); return false;
}
static void order(int does, int last_key, u32 held_keys) {          // a spare key
    if (does == ARP_) { mine_.bank = mine_.bank == BANK_ARP ? BANK_ROWS : BANK_ARP; mine_.opened = mine_.bank == BANK_ARP; return; }
    if (does == FEEL_ && mine_.bank == BANK_ARP) { set.v[S_HOLD] ^= 1; mine_.dirty = 1; publish(0); return; }         // on the arp's page, Feel is Hold
    if (does == FEEL_) { mine_.bank = mine_.bank == BANK_FEEL ? BANK_ROWS : BANK_FEEL; return; }
    if (does == KEY_) { mine_.bank = mine_.bank == BANK_KEY ? BANK_ROWS : BANK_KEY; return; }
    if (does == VOICE_DOWN || does == VOICE_UP) {           // the chord key pressed last, one inversion. At once if it is still down
        if (last_key < 0) return;
        u8 notes[NOTES]; int at, to; voiced(plays[last_key], (int)set.voice[last_key] - VOICING_MOST, notes, at);        // from where it is heard, which a change of key can hold short of what is set
        int want = at + (does == VOICE_UP ? 1 : -1); if (want < -VOICING_MOST || want > VOICING_MOST) return;
        voiced(plays[last_key], want, notes, to); if (to != want) return;
        set.voice[last_key] = (u8)(want + VOICING_MOST); mine_.dirty = 1; publish(1u << last_key); return;
    }
    int k = version_pad(held_keys, last_key); if (k < 0) return;               // Sus, Color, Flip: the held chord's next version, at once. With none held, nothing
    u8 counts[FAMILIES]; offered(dealt_by, dealt[k], counts); int fam = does - SUS_;
    set.code[k] = (u8)version_step(set.code[k], fam, counts[fam]); mine_.dirty = 1; publish(1u << k);
}

// ---- frame: what the tape keeps ----
// {"s":[the settings, moved],"t":[takes],"v":[voicings],"c":[versions]}, 53 whole numbers in all.
enum { NUMBERS = SETTINGS + 1 + ROWS + PADS + PADS };
static u8* number_at(int i) { if (i < SETTINGS) return &set.v[i]; i -= SETTINGS; if (i == 0) return &set.moved; i--; if (i < ROWS) return &set.take[i]; i -= ROWS; return i < PADS ? &set.voice[i] : &set.code[i - PADS]; }
static int number_most(int i) { if (i < SETTINGS) return MOST[i]; i -= SETTINGS; if (i == 0) return 3; i--; if (i < ROWS) return ROW_TAKES - 1; i -= ROWS; return i < PADS ? 2 * VOICING_MOST : FAMILIES * STEPS; }
static char* number(char* at, u32 v) { u32 tens = 0; while (v >= 10) { v -= 10; tens++; } if (tens) *at++ = (char)('0' + tens); *at++ = (char)('0' + v); *at = 0; return at; }       // 0 to 99
static void write_kept(char* at) {
    at = cat(at, "{\"s\":[");
    for (int i = 0; i < NUMBERS; i++) {
        if (i) at = cat(at, i == SETTINGS + 1 ? "],\"t\":[" : i == SETTINGS + 1 + ROWS ? "],\"v\":[" : i == SETTINGS + 1 + ROWS + PADS ? "],\"c\":[" : ",");
        at = number(at, *number_at(i));
    }
    cat(at, "]}");
}
static bool read_kept(const char* s) {                      // all of it or none: anything odd leaves the settings as they are
    if (s[0] != '{') return false;
    for (int pass = 0; pass < 2; pass++) {
        int n = 0; u32 v = 0; bool in = false;
        for (const char* c = s; ; c++) {
            if (*c >= '0' && *c <= '9') { v = in ? v * 10 + (u32)(*c - '0') : (u32)(*c - '0'); in = true; if (v > 99) return false; continue; }
            if (*c == '-' || *c == '.') return false;
            if (in) { if (n >= NUMBERS || v > (u32)number_most(n)) return false; if (pass) *number_at(n) = (u8)v; n++; in = false; }
            if (!*c) break;
        }
        if (n != NUMBERS) return false;
    }
    return true;
}
static bool tape_loaded() {
    int got = op1f_value_get(&op1f_card_wren, OP1F_KEEP_TAPE, 0, KEPT, mine_.text, sizeof mine_.text);
    if (got == OP1F_NOT_NOW) return false;                  // the unit is between two tapes: asked again next frame
    mine_.load_waits = 0; mine_.keeps = 1;
    if (got > 0 && read_kept(mine_.text)) { mine_.dirty = 0; op1f_log(3, LOG_FILE, 2, "wren: the tape's genre %u, key %u, scale %u", (unsigned)set.v[S_GENRE], (unsigned)set.v[S_KEY], (unsigned)set.v[S_SCALE]); return true; }
    if (told_made) first();                                 // a new tape starts anew. An old one with nothing of ours keeps what is playing
    mine_.dirty = 1; return true;
}
static void tape_keep() {
    if (!mine_.dirty || !mine_.keeps || mine_.load_waits) return;
    write_kept(mine_.text); int a = op1f_value_set(&op1f_card_wren, OP1F_KEEP_TAPE, 0, KEPT, mine_.text);
    if (a == OP1F_NOT_NOW) return;
    mine_.dirty = 0;
    if (a) { mine_.keeps = 0; op1f_log(2, LOG_FILE, 3, "wren: the tape did not take its settings (answer %d)", a); }
}

// ---- frame: what the page shows ----
static const char* const WORD[S_HOLD][12] = {
    {"ambient", "gospel", "house", "lo-fi", "neo-soul", "pop", "trap"}, {"triad", "7th", "9th"}, {"tight", "balanced", "loose"}, {"off", "root", "chord tone"},
    {"mechanical", "rigid", "loose", "sloppy", "drunk"}, {"off", "tight", "medium", "wide", "roll"}, {"up", "down", "outside-in", "inside-out", "random"}, {"off", "on"},
    {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, {"major", "nat minor", "dorian", "phrygian", "lydian", "mixolydian", "locrian", "harm minor", "mel minor"}, {"-1", "0", "+1"}};
static const char* const LABEL[SETTINGS] = {"genre", "size", "deviation", "bass", "humanize", "strum", "direction", "voice-lead", "key", "scale", "octave", "", "arp", "rate", "octaves", "gate"};
// Found OS's names, in its order
static const char* const PATTERN[arp::PATTERNS + 1] = {"off", "up", "down", "up down", "down up", "up down rpt", "down up rpt", "random", "thumb up", "thumb down", "thumb up down", "thumb down up", "pinky up", "pinky down",
    "pinky up down", "pinky down up", "skip up", "skip down", "skip up down", "skip down up", "converge", "diverge", "converge diverge", "diverge converge", "as played", "as played reverse"};
static const char* const RATE_WORD[arp::RATES] = {"1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t", "1/64", "1/64t"};
static const char* const FAMILY[FAMILIES] = {"sus ", "color ", "flip "};
static const char* const TAB[5] = {"chord", "feel", "key", "arp", ""};
static char* setting(char* at, int s) {
    const u32 v = set.v[s]; if (s < S_HOLD) return cat(at, WORD[s][v]);
    if (s == S_ARP) return cat(at, PATTERN[v]);
    if (s == S_RATE) return cat(at, RATE_WORD[v]);
    if (s == S_GATE && v == arp::GATES - 1) return cat(at, "100");
    return number(at, s == S_GATE ? (v + 1) * 5 : v + 1);
}
static void say(birds::Look& o, int bank, u32 down) {
    const int k = mine_.shown; o.row = k < 0 ? -1 : k >> 2; o.down = down; o.name[0] = o.roman[0] = o.notes[0] = 0; char* at = cat(o.mode, TAB[bank]); if (bank == BANK_ARP && set.v[S_HOLD]) cat(at, " hold");
    at = o.arp; *at = 0; if (set.v[S_ARP] && bank != BANK_ARP) { at = setting(cat(setting(cat(at, "arp "), S_ARP), " "), S_RATE); if (set.v[S_HOLD]) cat(at, " hold"); }
    at = o.tag; const int code = k < 0 ? 0 : mine_.heard[k];
    if (bank == BANK_ARP) setting(at, S_ARP);               // in full, since the strip has little room for the long ones
    else if (code) { u8 counts[FAMILIES]; offered(dealt_by, dealt[k], counts); const int fam = (code - 1) >> 2; at = cat(at, FAMILY[fam]); at = number(at, (u32)((code - 1) & 3) + 1); number(cat(at, " of "), counts[fam]); }
    else cat(cat(cat(at, WORD[S_GENRE][set.v[S_GENRE]]), " "), NOTE[set.v[S_KEY]]);
    if (k >= 0) {
        const Chord& c = plays[k]; u8 notes[NOTES]; int taken; const int n = voiced(c, (int)set.voice[k] - VOICING_MOST, notes, taken);
        at = cat(o.name, c.letter); if (outside[k]) outside_names(outside[k], mod12(dealt_by.tonic + SCALE[dealt_by.scale][c.degree]), cat(at, " | "));          // the bar is drawn as a dot
        at = cat(o.roman, c.roman); if (taken) number(cat(at, taken < 0 ? " -" : " +"), (u32)(taken < 0 ? -taken : taken));
        at = o.notes; for (int i = 0; i < n; i++) at = cat(cat(at, i ? " " : ""), NOTE[mod12(notes[i])]);
    }
    for (int i = 0; i < PADS; i++) {                        // the numeral, and what follows it as far as the bass
        const char* from = plays[i].roman; char* to = o.num[i]; while (*from == 'I' || *from == 'V' || *from == 'i' || *from == 'v') *to++ = *from++;
        *to = 0; to = o.tail[i]; while (*from && *from != '/') *to++ = *from++; *to = 0;
    }
    for (int i = 0; i < 4; i++) {
        const int s = bank * 4 + i; o.label[i][0] = o.value[i][0] = 0;
        if (bank == BANK_ROWS) { number(cat(o.label[i], "row "), (u32)i + 1); if (set.take[i]) number(cat(o.value[i], "take "), set.take[i]); else cat(o.value[i], "as dealt"); }
        else if (s != S_HOLD) { cat(o.label[i], LABEL[s]); setting(o.value[i], s); }
    }
}
// Places for the notes of the chords held, then the birds: one for each note the player has sounding, so a strum lands them in turn.
static void watch(u32 pads, const u32* notes) {
    if (pads && mine_.table && pads != mine_.perched) {
        mine_.perched = pads; u32 all[4] = {0, 0, 0, 0}; const Table& t = *mine_.table;
        for (int k = 0; k < PADS; k++) if (pads >> k & 1) for (int i = 0; i < t.n[k]; i++) { const int m = t.note[k][i] & 127; all[m >> 5] |= 1u << (m & 31); birds::owner[m] = (u8)(k >> 2 | (i == 0 && set.v[S_BASS] ? 4 : 0)); }
        if (t.arp) for (int k = 0; k < PADS; k++) if (pads >> k & 1) for (int o = 1; o <= t.octaves; o++) for (int i = 0; i < t.n[k]; i++) {       // and the octaves the arp climbs
            const int up = t.note[k][i] + 12 * o, m = up > 127 ? 127 : up; if (!(all[m >> 5] >> (m & 31) & 1)) { all[m >> 5] |= 1u << (m & 31); birds::owner[m] = (u8)(k >> 2); }
        }
        birds::perch(all);
    }
    birds::hear(notes);
}
static birds::Look look;

extern "C" void wren_frame(const Op1fFrame* now) OP1F_NAMED("wren_frame");
extern "C" void wren_frame(const Op1fFrame* now) {
    if (now->bytes < 40u) return;
    if (!mine_.started) { mine_.started = 1; mine_.bank = BANK_ROWS; mine_.shown = -1; first(); search(); mine_.load_waits = 1; for (int i = 0; i < 4; i++) { mine_.turned[i] = turned[i]; mine_.shifted[i] = shifted[i]; } }
    if (!mine_.stood && op1f_page_stand_in(&op1f_card_wren, 0, 0)) { mine_.stood = 1; op1f_log(3, LOG_FILE, 1, "wren: its page stands in for the sequencer's screen"); }
    note_standing();
    if (joined) { op1f_log(3, LOG_FILE, 4, "wren: found the tape's beat again, %u pulses into the half bar", (unsigned)joined - 1); joined = 0; }
    if (told_load) { told_load = 0; mine_.load_waits = 1; }
    if (mine_.load_waits && tape_loaded()) search();
    bool write = false;
    while (orders.head != orders.tail) {
        u32 h = orders.head; int does = orders.e[h & (RING - 1)].does, l = orders.e[h & (RING - 1)].last; u32 was_held = orders.e[h & (RING - 1)].held; orders.head = h + 1;
        order(does, l, was_held);
    }
    if (!now->shift) mine_.opened = 0;
    for (int i = 0; i < 4; i++) {
        i32 t = (i32)(turned[i] - mine_.turned[i]), s = (i32)(shifted[i] - mine_.shifted[i]); mine_.turned[i] += (u32)t; mine_.shifted[i] += (u32)s;
        if (t && turn(mine_.bank, i, t)) write = true;
        if (s && turn(mine_.opened ? (int)mine_.bank : (int)BANK_CHORD, i, s)) write = true;            // shift and a turn is the chord bank, but for the shift that opened the arp's page
    }
    if (!takes.done()) takes.step(SEARCH_A_FRAME);
    if (deal()) write = true;
    if (write) publish(0);
    tape_keep();
    if (last >= 0) mine_.shown = last;
    u32 notes[4], was = op1f_mask(), down = held, pads = down | struck; struck = 0; for (int i = 0; i < 4; i++) notes[i] = sounding[i] | rang[i], rang[i] = 0; op1f_unmask(was);
    watch(pads, notes);
    if (now->page != &op1f_card_wren || !now->canvas) return;
    say(look, now->shift && !mine_.opened ? (int)BANK_CHORD : (int)mine_.bank, down);
    birds::paint(now->canvas, look, op1f_frame_held(now), op1f_frame_picture(now)); op1f_page_hold(&op1f_card_wren, 0);           // the next frame starts from this one's picture
}
