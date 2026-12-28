// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Wren's page on the Field's own 480 by 224 pixels. Original artwork. Every note is a bird, on a real staff, on five wires,
// or on a staff strung from wires.
// The wires were picked 2026-12-27: `staff` and `strung` off. wren/birds.h draws that look in the pack, function for function.
// On the staff each bird sits where its note is written. A wire is an octave. Lines and flat fills only, as a pack draws.
const C = { white: "#e9ebe8", dim: "#4a4d50", mid: "#85888b", bg: "#000" }, INK = ["#5f94cf", "#c8954f", "#b9bbbd", "#ee3a26"];
/*GLYPHS*/
Object.assign(GL, { A: ["M0 0L1.9-6L3.8 0M.7-2H3.1", 3.8], B: ["M0 0V-6H1.8A1.4 1.4 0 0 1 1.8-3.2H0M1.8-3.2A1.6 1.6 0 0 1 1.8 0H0", 3.4], C: ["M3.5-4.7A1.9 3 0 1 0 3.5-1.3", 3.5], D: ["M0 0V-6H1.2Q3.6-6 3.6-3T1.2 0H0", 3.6], E: ["M3 0H0V-6H3M0-3.1H2.5", 3], F: ["M0 0V-6H3M0-3.1H2.5", 3], G: ["M3.5-4.7A1.9 3 0 1 0 3.6-1.6V-2.7H2.1", 3.6], I: ["M0 0V-6", 0], V: ["M0-6L1.9 0L3.8-6", 3.8], R: ["M0 0V-6H1.8A1.5 1.5 0 0 1 1.8-3H0M1.8-3L3.5 0", 3.5], M: ["M0 0V-6L2.2-2L4.4-6V0", 4.4], "#": ["M.9-5.4L.5-.6M2.5-5.4L2.1-.6M0-3.9H3M0-2.1H3", 3], "(": ["M1-6.6Q-.4-3 1 .6", 1], ")": ["M0-6.6Q1.4-3 0 .6", 1], W: ["M0-6L1.4 0L2.8-5L4.2 0L5.6-6", 5.6], "+": ["M0-2.6H2.6M1.3-3.9V-1.3", 2.6], "\u00b7": ["M0-2.6V-2.5", 0] });
const GP = {}, glyph = c => GP[c] || (GP[c] = new Path2D(GL[c][0].replace(/([A-Z])/g, " $1 ").replace(/-/g, " -")));
const X0 = 26, X1 = 316, wireY = (w, x) => 172 - w * 21 + 9 * Math.sin(Math.PI * (x - X0) / (X1 - X0));
const sag = x => 6 * Math.sin(Math.PI * (x - X0) / (X1 - X0)) - 3;           // how the strung staff hangs, every wire alike
// where a note is written: its step from middle C on the white keys. A chord that runs off the staves moves by whole octaves, all
// of it together so the birds still rise left to right; only one too wide for that moves note by note
const STEP = [0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6], SHARP = m => [1, 3, 6, 8, 10].includes(m % 12), staffY = s => 126 - s * 4;
const step = m => Math.floor(m / 12) * 7 - 35 + STEP[m % 12], fits = s => Math.abs(s) <= 14;
const together = u => [0, 1, -1, 2, -2, 3, -3].find(o => u.every(m => fits(step(m) - 7 * o)));
const written = (m, all) => { if (all !== undefined && fits(step(m) - 7 * all)) return [step(m) - 7 * all, all]; let s = step(m), o = 0; while (s > 14) s -= 7, o++; while (s < -14) s += 7, o--; return [s, o]; };
class Screen {
  constructor(cv) { this.g = cv.getContext("2d", { alpha: false }); this.birds = new Map(); this.gone = []; this.f = 0; this.boxes = []; this.staff = false; this.strung = false; this.all = 0; }
  wide(s, k) { let n = 0; for (const c of s) n += GL[c][1] + 1.5; return (n - 1.5) * k; }
  // al: 0 from x, .5 around it, 1 up to it. most: the room it has, which the test reads.
  text(s, x, y, k, col, al = 0, w = 1.5, most = 0) {
    const g = this.g, n = this.wide(s, k); x -= n * al; this.boxes.push([s, x, y - 6.6 * k, n, 7.6 * k, most]);
    g.save(); g.strokeStyle = col; g.lineWidth = w / k; g.lineCap = g.lineJoin = "round"; g.translate(x, y); g.scale(k, k);
    for (const c of s) { g.stroke(glyph(c)); g.translate(GL[c][1] + 1.5, 0); } g.restore(); return n;
  }
  line(p, col, w = 1.5) { const g = this.g; g.strokeStyle = col; g.lineWidth = w; g.beginPath(); p.forEach(([x, y], i) => i ? g.lineTo(x, y) : g.moveTo(x, y)); g.stroke(); }
  shape(d, col, fill, w = 2) { const g = this.g, p = new Path2D(d); if (fill) { g.fillStyle = fill; g.fill(p); } g.strokeStyle = col; g.lineWidth = w; g.stroke(p); }
  // places every note of the held chords along the wires, low to high, no two closer than a bird
  perch(notes) {
    const u = [...new Set(notes)].sort((a, b) => a - b); if (u.length) this.all = together(u); const gap = Math.min(27, 262 / Math.max(1, u.length - 1)), x = u.map(m => 42 + (Math.min(100, Math.max(24, m)) - 24) * 258 / 76);
    for (let i = 1; i < x.length; i++) x[i] = Math.max(x[i], x[i - 1] + gap);
    if (x.length && x[x.length - 1] > 302) { x[x.length - 1] = 302; for (let i = x.length - 2; i >= 0; i--) x[i] = Math.min(x[i], x[i + 1] - gap); }
    if (this.staff) { const n = x.length, d = Math.min(38, 232 / Math.max(1, n - 1)); for (let i = 0; i < n; i++) x[i] = 76 + i * d; }
    this.spot = new Map(u.map((m, i) => [m, [x[i], Math.min(4, Math.max(0, Math.floor((m - 32) / 12)))]]));
  }
  hang(x) { return this.strung ? sag(x) : 0; }
  // a bird's feet
  foot(b) { return this.staff ? staffY(written(b.m, this.all)[0]) + 11 * this.size(b) + this.hang(b.x) : wireY(b.w, b.x); }
  size(b) { return this.staff ? .74 : b.bass ? 1.25 : 1; }
  on(m, col, bass, calm) { const [x, w] = this.spot.get(m) || [42 + (Math.min(100, Math.max(24, m)) - 24) * 258 / 76, Math.min(4, Math.max(0, Math.floor((m - 32) / 12)))]; this.birds.set(m, { m, x, w, col, bass, in: calm ? 0 : 1, sing: 1, k: m % 5 }); }
  off(m, calm) { const b = this.birds.get(m); if (!b) return; this.birds.delete(m); if (!calm) this.gone.push({ ...b, y: this.foot(b), t: 0, dx: 3 + (m % 4) * .7 }); }
  bird(x, y, s, col, o) {   // feet at x, y. o: open beak 0 to 1, wings, kind
    const g = this.g; g.save(); g.translate(x, y); g.scale(s, s); const w = 2 / s, b = o.sing || 0;
    if (!o.fly && !this.staff) this.line([[-2, 0], [-2, -4]], col, 1.5 / s), this.line([[2, 0], [2, -4]], col, 1.5 / s);
    this.shape("M-9-3L-5-9Q-5-19 2-19Q8-19 8-13Q8-4 0-4Q-4-4-9-3Z", col, this.staff ? col : "#000", w);                                       // the tail, back, head and belly
    this.line([[8, -14 - b], [13, -14 - b * 3], [8.4, -12.5]], col, w); if (b > .15) this.line([[8.2, -11.5], [12, -10 + b * 2]], col, w);   // the beak
    if (o.bass) { this.line([[-1, -18.5], [-2, -23], [2, -19]], col, w); this.line([[2, -19], [5, -23], [6, -18]], col, w); }        // the bass has ears: an owl
    else if (o.k === 1) this.line([[1, -19], [-1, -24]], col, w); else if (o.k === 3) this.line([[-1, -23], [2, -19], [4, -24]], col, w);
    g.fillStyle = this.staff ? "#000" : col; g.beginPath(); g.arc(3.6, -14.5, (this.staff ? 1.7 : 1.3) + (o.bass ? .6 : 0), 0, 7); g.fill();
    if (o.fly) { const u = Math.sin(o.fly) * 11; this.line([[-3, -11], [-7, -11 - u], [2, -10]], col, w); } else if (!this.staff) this.line([[-3, -11], [0, -7], [3, -10]], col, 1.5 / s);
    g.restore();
  }
  staves() {
    for (const s of [2, 4, 6, 8, 10, -2, -4, -6, -8, -10]) {
      const y = staffY(s); if (!this.strung) { this.line([[X0 - 10, y], [X1 + 10, y]], "#66696c", 1); continue; }
      const p = []; for (let x = X0 - 10; x <= X1 + 10; x += 10) p.push([x, y + this.hang(x)]); this.line(p, "#66696c", 1);
      for (const x of [X0 - 10, X1 + 10]) this.line([[x - 5, y + this.hang(x)], [x + 5, y + this.hang(x)]], C.dim, 2);          // the crossarms
    }
    for (const x of [X0 - 10, X1 + 10]) this.strung ? this.line([[x, 60], [x, 194]], C.dim, 2) : this.line([[x, staffY(10)], [x, staffY(-10)]], C.dim, 1.5);
    const g = this.g, at = (x, s, d) => { g.save(); g.translate(x, staffY(s) + this.hang(x)); this.shape(d, C.mid, null, 1.5); g.restore(); };
    at(34, 4, "M2 4Q-4 4 -4 -1Q-4 -6 2 -6Q8 -6 8 0Q8 8 0 8Q-9 8 -9 -2Q-9 -10 0 -17Q5 -22 4 -28Q1 -33 -1 -26L3 13Q3 18 -2 18Q-5 17 -4 14");   // the treble clef, round G
    at(32, -4, "M-6 0Q-6 -8 1 -8Q9 -8 9 1Q9 11 -6 17M13.5 -4V-3.9M13.5 4V4.1");                                                                 // the bass clef, round F
  }
  signs(b) {   // the short lines past the staves, the sharp, and the 8 for a note written an octave nearer
    const [s, o] = written(b.m, this.all), h = this.hang(b.x), y = staffY(s) + h, short = v => this.line([[b.x - 11, staffY(v) + h], [b.x + 11, staffY(v) + h]], C.mid, 1);
    if (!s) short(0); for (let v = 12; v <= s; v += 2) short(v); for (let v = -12; v >= s; v -= 2) short(v);
    if (SHARP(b.m)) this.text("#", b.x - 10, y + 4.2, 1.5, b.col, 1, 1.3);
    if (o) this.text(["8", "15", "22"][Math.abs(o) - 1], b.x, o > 0 ? y - 9 : Math.min(195, y + 17), 1.1, C.mid, .5, 1.2);
  }
  draw(st) {   // st: name, roman, notes, row (of the last chord), grid [{num, tail}], down (keys held), strip [{k, v}], mode (what the knobs are on: "", or a word), arp (what it plays, or nothing), tag, calm
    const g = this.g, { calm } = st; this.f++; this.boxes = []; g.fillStyle = C.bg; g.fillRect(0, 0, 480, 224); g.lineCap = g.lineJoin = "round";
    if (this.staff) this.staves(); else {   // the poles and the wires
    for (const x of [X0 - 10, X1 + 10]) { this.line([[x, 60], [x, 188]], C.dim, 2); for (let w = 0; w < 5; w++) { const y = 172 - w * 21, s = x < 160 ? 1 : -1; this.line([[x - 6, y], [x + 10 * s, y]], C.dim, 2); } }
    for (let w = 0; w < 5; w++) { const p = []; for (let x = X0; x <= X1; x += 10) p.push([x, wireY(w, x)]); this.line(p, C.mid, 1); } }
    // asleep when nothing sounds
    if (!this.birds.size && !this.gone.length) { const x = 250, y = this.staff ? staffY(6) + this.hang(x) : wireY(2, x); this.shape(`M${x - 12} ${y - 3}L${x - 7} ${y - 8}Q${x - 5} ${y - 15} ${x + 2} ${y - 15}Q${x + 10} ${y - 15} ${x + 9} ${y - 7}Q${x + 7} ${y} ${x - 2} ${y}Q${x - 6} ${y} ${x - 12} ${y - 3}Z`, C.mid, "#000"); this.line([[x + 2, y - 8], [x + 5, y - 7]], C.mid); const n = calm ? 1 : (this.f / 40 | 0) % 3; for (let i = 0; i <= n; i++) this.text("z", x + 14 + i * 8, y - 14 - i * 8, 1 + i * .4, C.mid); }
    for (const b of [...this.birds.values()].sort((a, c) => c.w - a.w)) {
      b.in *= .55; b.sing = Math.max(.25, b.sing * .97); const y = this.foot(b) - b.in * 30, bob = calm ? 0 : Math.sin(this.f * .22 + b.k) * .5;
      if (this.staff) this.signs(b); this.bird(b.x - b.in * 14, y - (this.staff ? 0 : Math.max(0, bob)), this.size(b), b.col, { sing: b.sing, bass: b.bass, k: b.k, fly: b.in > .12 ? this.f : 0 });
    }
    this.gone = this.gone.filter(b => b.t < 34); for (const b of this.gone) { b.t++; this.bird(b.x + b.t * b.dx * .5, b.y - b.t * b.t * .16 - b.t, this.size(b), C.mid, { bass: b.bass, k: b.k, fly: b.t * .9 }); }
    g.fillStyle = "#000"; g.fillRect(0, 0, 332, 58); g.fillRect(332, 0, 148, 196);
    // the chord
    const col = st.name ? INK[st.row] : C.mid;
    if (st.name) { const k = Math.min(4, 314 / this.wide(st.name, 1)); this.text(st.name, 10, 32, k, C.white, 0, 2.5, 316); this.text(st.roman, 10, 54, 1.8, col, 0, 1.5, 104); this.text(st.notes, 322, 54, 1.6, C.mid, 1, 1.5, 190); }
    else { this.text("Wren", 10, 32, 4, C.white, 0, 2.5, 316); this.text("press a chord", 10, 54, 1.8, C.mid, 0, 1.5, 200); }
    // the sixteen, one row a knob
    this.text(st.tag, 470, 16, 1.6, C.mid, 1, 1.5, 128);
    st.grid.forEach((c, i) => {
      const r = i >> 2, x = 343 + (i & 3) * 33, y = 26 + r * 41, held = st.down.includes(i); if (!(i & 3)) this.line([[337, y + 3], [337, y + 33]], INK[r], 3);
      if (!c) { this.line([[x + 13, y + 18], [x + 19, y + 18]], C.dim); return; }
      if (held) { g.fillStyle = INK[r]; g.fillRect(x, y, 32, 37); }
      this.text(c.num, x + 16, y + 20, 2, held ? "#000" : C.white, .5, 2, 31); if (c.tail) this.text(c.tail, x + 16, y + 32, Math.min(1.3, 29 / this.wide(c.tail, 1)), held ? "#000" : C.mid, .5, 1.2, 31);
    });
    // what the four knobs do now
    this.line([[0, 196], [480, 196]], st.mode ? C.white : C.dim, 1);
    if (st.mode) { const n = this.wide(st.mode, 1.5); g.fillStyle = C.white; g.fillRect(26, 182, Math.round(n) + 12, 14); this.text(st.mode, 32, 192, 1.5, "#000", 0, 1.8, 60); }   // a tab on the line, whenever they aren't on the rows
    if (st.arp) this.text(st.arp, 320, 193, 1.3, C.mid, 1, 1.3, 200);                   // what the arp plays, while another page is up
    st.strip.forEach((s, i) => { const x = 10 + i * 118; g.fillStyle = INK[i]; g.fillRect(x, 203, 4, 15); if (!s) return; const n = this.text(s.k, x + 10, 215, 1.5, C.mid, 0, 1.3, 104); this.text(s.v, x + 17 + n, 215, Math.min(1.8, (88 - n) / this.wide(s.v, 1)), INK[i], 0, 1.6, 89 - n); });
  }
}
