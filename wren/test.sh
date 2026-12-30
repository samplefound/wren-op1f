#!/bin/bash
# Checks the pack on a computer. Give it a clone of open-field:   wren/test.sh ~/open-field
# With a Blackfin compiler and simulator too:                      wren/test.sh ~/open-field TOOLCHAIN SIMULATOR
# Then with --break as the fourth: each planted fault must fail one of the first three checks.
set -eo pipefail
cd "$(dirname "$0")"; HERE="$PWD"; OF="${1:?give the folder of an open-field clone}"; TC="$2"; SIM="$3"; OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT
CXX=(g++ -w "-Dstatic_assert(...)=" -I"$OF/module"); export ASAN_OPTIONS=detect_leaks=0
# checked NAME PACK TO [FLAGS]: compiles PACK/test/NAME.cpp, under the memory checks unless told otherwise, and runs it, its lines in TO/NAME.txt
checked() { "${CXX[@]}" -std=gnu++17 ${4:--g -O1 -fsanitize=address,undefined} "$2/test/$1.cpp" -o "$3/$1" && timeout 300 "$3/$1" > "$3/$1.txt" 2>&1; }
# extra ROOT TO [FLAGS]: the off-normal cases, with the pack and its stand-in from ROOT. A copy that doesn't compile isn't a fault caught
EXTRA="$HERE/../checks/wren-op1f-extra.cpp"
extra() { "${CXX[@]}" -I"$1" -std=gnu++17 ${3:--g -O1 -fsanitize=address,undefined} "$EXTRA" -o "$2/extra" || { echo "FAIL to compile"; return 0; }; timeout 300 "$2/extra" > "$2/extra.txt" 2>&1; }
pictures() { "${CXX[@]}" -std=gnu++17 -O2 "$1/test/pictures.cpp" -o "$2/pictures" && "$2/pictures" | diff - "$HERE/test/pictures.txt" > /dev/null; }
echo "== the arp by itself, then the pack played, under the memory checks"
checked host "$HERE" "$OUT" & PLAYED=$!
checked arp "$HERE" "$OUT" || { grep -v ^pass "$OUT/arp.txt"; exit 1; }
wait $PLAYED || { grep -v ^pass "$OUT/host.txt"; exit 1; }
echo "$(cat "$OUT/arp.txt" "$OUT/host.txt" | grep -c ^pass) checks pass"
echo "== 6,000 pictures"
pictures "$HERE" "$OUT" && echo "the same as before" || { echo "a picture has changed: test/pictures.txt says $(cat test/pictures.txt), this drew $("$OUT/pictures")"; exit 1; }
if [ "$4" = --break ]; then
    echo "== faults planted, each of which must fail"
    N=0
    # fault WHAT FILE OLD NEW: a copy of the pack with OLD made NEW, checked four at a time, and without the memory checks, which are slow
    fault() {
        while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n || true; done
        N=$((N + 1)); planted "$(printf %03d $N)" "$@" &
    }
    planted() {
        local b="$OUT/b$1"; mkdir "$b"; cp -r "$HERE" "$HERE/../render" "$HERE/../pack" "$b/"
        if ! python3 -I - "$b/wren/$3" "$4" "$5" > "$b.said" 2>&1 <<'P'
import sys
p, a, b = sys.argv[1:]; s = open(p).read()
if s.count(a) != 1: sys.exit("NO LONGER FITS the source, %d times: %s" % (s.count(a), a))
open(p, "w").write(s.replace(a, b))
P
        then return 0; fi
        local by=""
        checked arp "$b/wren" "$b" -O1 || by="the arp's checks"
        [ -n "$by" ] || [ -z "$CASES" ] || extra "$b" "$b" -O1 || by="$(grep -c ^FAIL "$b/extra.txt" || true) of the off-normal cases"
        [ -n "$by" ] || pictures "$b/wren" "$b" || by="the pictures"
        [ -n "$by" ] || checked host "$b/wren" "$b" -O1 || by="$(grep -c ^FAIL "$b/host.txt" || true) of the played checks"
        if [ -n "$by" ]; then echo "caught: $2, by $by"; else echo "NOT CAUGHT: $2"; fi > "$b.said"
        rm -rf "$b"
    }
    fault "two chord keys swapped" wren.cpp "{0, 12, 1, 13," "{0, 12, 13, 1,"
    fault "Sus and Color swapped" wren.cpp "7, SUS_, 8, COLOR_" "7, COLOR_, 8, SUS_"
    fault "a version waits for the next press" wren.cpp "publish(1u << k)" "publish(0)"
    fault "a voicing waits for the next press" wren.cpp "publish(1u << last_key)" "publish(0)"
    fault "a new take keeps its row's versions" wren.cpp "set.voice[k] = VOICING_MOST; set.code[k] = 0; }              //" "set.voice[k] = VOICING_MOST; }              //"
    fault "the chord bank keeps the versions" wren.cpp "if (bank == BANK_CHORD) for" "if (false) for"
    fault "a genre leaves size and bass" wren.cpp "if (s == S_GENRE)" "if (false)"
    fault "shift turns the bank that is open" wren.cpp "turn(mine_.opened ? (int)mine_.bank : (int)BANK_CHORD, i, s)" "turn((int)mine_.bank, i, s)"
    fault "takes not held to a row's count" wren.cpp "if (takes.done()) { for" "if (takes.done()) { if (false) for"
    fault "Voice steps from what is set" wren.cpp "int want = at +" "int want = (int)set.voice[last_key] - VOICING_MOST +"
    fault "a stop forgotten" wren.cpp "if (begin) player.forget(), arps.forget();" ""
    fault "notes begun after a stop" wren.cpp "        if (fresh) return;" ""
    fault "a lost up left sounding" wren.cpp "player.keys[p].down && !(is_held >> p & 1)" "false"
    fault "the time not kept" wren.cpp "now_ms += ms;" "now_ms += 5;"
    fault "a saved number not checked" wren.cpp "v > (u32)number_most(n)" "false"
    fault "a tape between loads not asked again" wren.cpp "if (got == OP1F_NOT_NOW) return false;" ""
    fault "shift and Feel opens Feel" wren.cpp "if (does == FEEL_ && e->shift) does = ARP_;" ""
    fault "the arp's page turns the chord bank while shift is still down" wren.cpp "turn(mine_.opened ? (int)mine_.bank : (int)BANK_CHORD, i, s)" "turn((int)BANK_CHORD, i, s)"
    fault "Hold on Feel turned nowhere" wren.cpp "set.v[S_HOLD] ^= 1;" ""
    fault "a held chord doesn't give way to the next" wren.cpp "if (down && arps.on && arps.hold) takes_over(k, out);" ""
    fault "the arp turned on leaves the chord sounding" wren.cpp "if ((t->arp != 0) != (arps.on != 0)) change_over(t->arp != 0, out);" "arps.on = t->arp != 0;"
    fault "a new version adds to the old one's notes" wren.cpp "arps.truly = true;" ""
    fault "a start seen late loses the bar's first step" arp.h "late = rolling && jumped && at && at <= (u32)LATE;" "late = false;"
    fault "a late take plays its first step twice" arp.h "missed = was != in;" "missed = true;"
    fault "the clock set back for a take not followed" arp.h "if (in != pulse) at = pulse;" "if (in != pulse && !jumped) at = pulse;"
    fault "a clock from outside not followed" wren.cpp "arps.clock(rolling, jumped, now->pulse);" "arps.clock(false, jumped, now->pulse);"
    fault "a pattern out of its place" wren.cpp "arps.pattern = (u8)(t->arp - 1);" "arps.pattern = (u8)(t->arp % 25);"
    fault "a gate a step short" arp.h "each * gate + 10" "each * (gate - 1) + 10"
    fault "a triplet that isn't" arp.h "{96, 64, 48," "{96, 72, 48,"
    fault "a turn's note played twice" arp.h "if (two[from] == one[m - 1]) from++;" ""
    fault "the octaves not climbed" arp.h "k.note + 12 * octave" "k.note"
    fault "a bird on the wrong wire" birds.h "v += 12) w++;" "v += 11) w++;"
    fault "the bass has no ears" birds.h "if (bass) { lines(EARS[0]" "if (false) { lines(EARS[0]"
    fault "the open bank not named" birds.h "if (n) { solid(26, 182" "if (false) { solid(26, 182"
    fault "a chord's cell not lit" birds.h "if (down) solid(x, y, 32, 37" "if (false) solid(x, y, 32, 37"
    fault "a note that ended leaves its bird" birds.h "g.t = 1; b.on = 0;" "g.t = 1;"
    [ -f "$EXTRA" ] || echo "the 16 faults that only the off-normal cases show are left out: those cases aren't in this copy"
    CASES=1; [ ! -f "$EXTRA" ] || {        # what follows shows in the off-normal cases, checks/wren-op1f-extra.cpp
    fault "come back to, the arp not put in time" wren.cpp "(joins || missed || set_back)" "(missed || set_back)"
    fault "pulses missed not made up" wren.cpp "(joins || missed || set_back)" "(joins || set_back)"
    fault "a clock set back from 47 just after play not a start" wren.cpp "(!midi && follows <= (u32)JUST && now->pulse == 0)" "false"
    fault "a first play the clock says nothing of, missed" wren.cpp "(jumped || (!follows && mark.how == (u32)STOOD && !midi && now->pulse))" "jumped"
    fault "a clock set back followed" wren.cpp "(joins || missed || set_back)" "(joins || missed)"
    fault "the clock's word taken over the tape's" wren.cpp "(off <= NEAR && off >= -NEAR)" "true"
    fault "the tape's word taken over the clock's" wren.cpp "if (tempo_changed || now->clock" "if (false && now->clock"
    fault "the count-in not waited out" wren.cpp "if (!rolling || !said || counts ||" "if (!rolling || !said ||"
    fault "a tape that stands not noted" wren.cpp "    note_standing();
" ""
    fault "another machine's new start not a start" wren.cpp "(midi && jumped));" "false);"
    fault "play under another machine's clock taken from its count" wren.cpp "arps.at = (midi || counted)" "arps.at = (counted)"
    fault "a tape start with no word of a jump" wren.cpp "arp::BEAT - 48 + now->pulse : now->pulse;" "arp::BEAT - 48 + now->pulse : jumped || midi ? now->pulse : arps.at;"
    fault "a stopped clock leaves a chord on" wren.cpp "if (does < PADS) let_go();" ""
    fault "a key ends notes with the clock running" wren.cpp "if (op1f_ms() - since < (u32)SILENT) return;" ""
    fault "a key ends the notes of chords still held" wren.cpp "stay[m >> 5] |= 1u << (m & 31);" ""
    fault "part of the page not sent again" ../pack/draw.h "top < foot ? (1u << foot) - (1u << top) : 0" "(1u << foot) - (1u << top)"
    }
    wait || true
    cat "$OUT"/b*.said; ! cat "$OUT"/b*.said | grep -q '^NO' && [ "$(cat "$OUT"/b*.said | grep -c ^caught)" = $N ] || exit 1
    echo "all $N caught"
fi
[ -z "$TC" ] && exit 0
echo "== the Blackfin code against the computer's"
"${CXX[@]}" -std=gnu++11 -O2 test/chip.cpp -o "$OUT/pc" && "$OUT/pc" > "$OUT/chip.pc"
"${CXX[@]}" -std=gnu++11 -O2 -DSEED=7 test/chip.cpp -o "$OUT/pc" && "$OUT/pc" > "$OUT/chip7.pc"
printf '.global start_\nstart_:\n sp.l=0xfff0; sp.h=0x00ff; sp += -12; p0.l=go; p0.h=go; call (p0);\n' > "$OUT/s.s"; "$TC/bin/bfin-elf-as" -mcpu=bf537 "$OUT/s.s" -o "$OUT/s.o"
FLAGS="-mcpu=bf537 -O2 -std=gnu++11 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-common -fno-tree-loop-distribute-patterns -fomit-frame-pointer -nostdinc++ -w"
for t in chip chip7 speed; do
    "$TC/bin/bfin-elf-g++" $FLAGS $([ $t = chip7 ] && echo -DSEED=7) -I"$OF/module" -c test/${t%7}.cpp -o "$OUT/$t.o"
    "$TC/bin/bfin-elf-ld" -Ttext 0x10000 -e start_ "$OUT/s.o" "$OUT/$t.o" -o "$OUT/$t.elf"
    "$SIM" --memory-region 0,0x1000000 "$OUT/$t.elf" > "$OUT/$t.txt" &
done; wait
for t in chip chip7; do head -5 "$OUT/$t.txt" | diff - "$OUT/$t.pc"; done && echo "the same notes, pictures and saved text"
{ tail -n +6 "$OUT/chip.txt"; tail -n +6 "$OUT/chip7.txt"; cat "$OUT/speed.txt"; } | while read -r l; do echo "$((16#${l##* })) ${l% *}"; done
# The pack asks for nothing but the base's own functions: no division, no float, no memcpy.
"$TC/bin/bfin-elf-g++" ${FLAGS/ -w/} -Wall -Werror -Wno-unused-variable -fstack-usage -I"$OF/module" -c wren.cpp -o "$OUT/wren.o"
OTHER="$("$TC/bin/bfin-elf-nm" -u "$OUT/wren.o" | awk '{print $2}' | grep -v '^_\?op1f_' || true)"; [ -z "$OTHER" ] && echo "it asks for the base's functions alone" || { echo "it also asks for: $OTHER"; exit 1; }
[ -s "$OUT/wren.su" ] && { echo "the largest stack frames, in bytes:"; sort -t$'\t' -k2 -nr "$OUT/wren.su" | head -4 | awk -F'\t' '{print $2, $1}' | sed 's/ .*:/ /'; } || true
