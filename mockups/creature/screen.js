// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// The creature: Generate's page on the Field's own 480 by 224 pixels. Original artwork. Thin lines and flat fills only,
// since a pack draws with lines, boxes, masks and parts that move, all of which the Field's base offers.
const C = { blue: "#5f94cf", ochre: "#c8954f", grey: "#b9bbbd", red: "#ee3a26", white: "#e9ebe8", dim: "#4a4d50", bg: "#000" };
const INK = [C.blue, C.ochre, C.grey, C.red], DARK = ["#22364d", "#4a361d", "#45474a", "#561a13"];
const DRUM = ["kick", "snare", "hats", "ghost"], FEELS = ["mechanical", "rigid", "loose", "sloppy", "drunk"], DENS = ["sparsest", "sparser", "sparse", "as played", "busy", "busier", "busiest"];
const FXW = ["roll", "speed roll", "kick roll", "flam", "fill", "fill no hats", "fill hats", "strip", "half-time", "repeat 1/4", "repeat 1/8", "drop", "cut"];
// a single-stroke alphabet, one weight, round ends
const GL = { a: ["M3-4V0M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], b: ["M0-6V0M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], c: ["M2.8-3.4A1.6 2 0 1 0 2.8-.6", 2.8], d: ["M3-6V0M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], e: ["M0-2H3A1.5 2 0 1 0 2.6-.6", 3], f: ["M2.2-6Q.9-6 .9-4.6V0M0-4H2", 2.1], g: ["M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2M3-4V.3Q3 1.8 1.5 1.8Q.6 1.8 .2 1.3", 3], h: ["M0-6V0M0-2.5Q0-4 1.5-4T3-2.5V0", 3], i: ["M0-4V0M0-5.9V-5.8", 0], j: ["M1-4V.6Q1 1.8 0 1.8M1-5.9V-5.8", 1], k: ["M0-6V0M2.6-4L0-1.6M1-2.4L2.8 0", 2.8], l: ["M0-6V0", 0], m: ["M0-4V0M0-2.7Q0-4 1.2-4T2.4-2.7V0M2.4-2.7Q2.4-4 3.6-4T4.8-2.7V0", 4.8], n: ["M0-4V0M0-2.5Q0-4 1.5-4T3-2.5V0", 3], o: ["M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], p: ["M0-4V1.8M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], q: ["M3-4V1.8M0-2A1.5 2 0 1 0 3-2A1.5 2 0 1 0 0-2", 3], r: ["M0-4V0M0-2.4Q0-4 1.9-4", 1.9], s: ["M2.6-3.5Q2-4 1.4-4Q.2-4 .2-3Q.2-2.1 1.4-2Q2.7-1.9 2.7-1Q2.7 0 1.4 0Q.6 0 0-.6", 2.7], t: ["M.9-5.6V-1.2Q.9 0 2.1 0M0-4H2.1", 2.1], u: ["M0-4V-1.5Q0 0 1.5 0T3-1.5M3-4V0", 3], v: ["M0-4L1.5 0L3-4", 3], w: ["M0-4L1.2 0L2.4-3.4L3.6 0L4.8-4", 4.8], x: ["M0-4L2.8 0M2.8-4L0 0", 2.8], y: ["M0-4L1.6-.2M3-4L.9 1.8H.2", 3], z: ["M0-4H2.7L0 0H2.8", 2.8], 0: ["M0-3A1.6 3 0 1 0 3.2-3A1.6 3 0 1 0 0-3", 3.2], 1: ["M0-4.8L1.3-6V0", 1.4], 2: ["M.1-4.6Q.1-6 1.6-6T3.1-4.5Q3.1-3.4 1.8-2.2L0 0H3.2", 3.2], 3: ["M.1-6H3L1.5-3.7Q3.2-3.6 3.2-1.9T1.5 0Q.5 0 0-.9", 3.2], 4: ["M2.4 0V-6L0-1.7H3.2", 3.2], 5: ["M2.9-6H.4L.2-3.3Q.8-3.9 1.6-3.9Q3.2-3.9 3.2-2T1.5 0Q.5 0 0-.8", 3.2], 6: ["M2.7-6Q0-4.6 0-1.9A1.6 1.9 0 1 0 3.2-1.9A1.6 1.9 0 0 0 .1-2.3", 3.2], 7: ["M0-6H3.1L1 0", 3.1], 8: ["M.3-4.6A1.3 1.4 0 1 0 2.9-4.6A1.3 1.4 0 1 0 .3-4.6M0-1.6A1.6 1.6 0 1 0 3.2-1.6A1.6 1.6 0 1 0 0-1.6", 3.2], 9: ["M.5 0Q3.2-1.4 3.2-4.1A1.6 1.9 0 1 0 0-4.1A1.6 1.9 0 0 0 3.1-3.7", 3.2], "-": ["M0-2H1.8", 1.8], ".": ["M0-.1V0", 0], "/": ["M0 .6L2-6", 2], "!": ["M0-6V-2M0-.1V0", 0], "?": ["M0-4.8Q.1-6 1.4-6T2.8-4.7Q2.8-3.6 1.4-2.8V-1.8M1.4-.1V0", 2.8], " ": ["", 1.2] };
const GP = {}; const glyph = c => GP[c] || (GP[c] = new Path2D(GL[c][0].replace(/([A-Z])/g, " $1 ").replace(/-/g, " -")));
const seeded = n => { let x = mix32(n * 2654435761 >>> 0); return () => ((x = mix32(x + 0x6d2b79f5 >>> 0)) >>> 8) / 16777216; };
class Screen {
  constructor(cv) { this.g = cv.getContext("2d", { alpha: false }); this.env = [0, 0, 0, 0]; this.open = 0; this.stick = 0; this.wake = 0; this.jolt = 0; this.show = { t: 0 }; this.f = 0; this.lift = 0; }
  text(s, x, y, k, col, w = 1.5, al = 0) {
    const g = this.g; s = String(s).toLowerCase(); let n = 0; for (const c of s) if (GL[c]) n += GL[c][1] + 1.5; n = (n - 1.5) * k; x -= n * al;
    g.save(); g.strokeStyle = col; g.lineWidth = w / k; g.lineCap = g.lineJoin = "round"; g.translate(x, y); g.scale(k, k);
    for (const c of s) if (GL[c]) { g.stroke(glyph(c)); g.translate(GL[c][1] + 1.5, 0); } g.restore(); return n;
  }
  line(p, col, w = 2) { const g = this.g; g.strokeStyle = col; g.lineWidth = w; g.beginPath(); p.forEach(([x, y], i) => i ? g.lineTo(x, y) : g.moveTo(x, y)); g.stroke(); }
  path(d, col, fill = "#000", w = 2) { const g = this.g, p = new Path2D(d); if (fill) { g.fillStyle = fill; g.fill(p); } g.strokeStyle = col; g.lineWidth = w; g.stroke(p); }
  at(x, y, r, fn, sx = 1, sy = 1) { const g = this.g; g.save(); g.translate(x, y); g.rotate(r); g.scale(sx, sy); fn(); g.restore(); }
  arc(x0, y0, x1, y1, amp, col, w = 1.5, seed = this.f >> 1) {
    const r = seeded(seed * 97 + x0 * 13 + x1 | 0), n = Math.max(5, Math.hypot(x1 - x0, y1 - y0) / 9 | 0), p = [[x0, y0]], a = Math.atan2(y1 - y0, x1 - x0) + Math.PI / 2;
    for (let i = 1; i < n; i++) { const o = (r() - .5) * 2 * amp * Math.sin(Math.PI * i / n) ** .5; p.push([x0 + (x1 - x0) * i / n + Math.cos(a) * o, y0 + (y1 - y0) * i / n + Math.sin(a) * o]); }
    p.push([x1, y1]); this.line(p, col, w);
    if (amp > 6) { const k = 1 + (r() * (n - 2) | 0), [bx, by] = p[k]; this.line([[bx, by], [bx + (r() - .5) * 22, by + 6 + r() * 9], [bx + (r() - .5) * 34, by + 14 + r() * 12]], col, 1); }
  }
  stripes(n, x, y, col) { for (let i = 0; i < n; i++) this.line([[x + i * 4, y - 3], [x + i * 4, y + 3]], col, 1.5); }
  boot(k, n, col) {   // the ankle at 0,0 and the toe to the right
    const P = ["M-5-6V9H15Q15 1 7 0L5-6Z", "M-5-6V5H13Q13-1 5-2V-6Z M-3 8.5a2.6 2.6 0 1 0 .1 0Z M9 8.5a2.6 2.6 0 1 0 .1 0Z", "M-2-6V1L-6 9H17Q13 7 17 4Q12 4 13 0Q6 2 3-6Z", "M-4-6H5V-3L-5-1L6 2L-5 5L6 8M-7 11H9", "M-3-6L-1 9H3L5-6Z", "M-6-6V3Q-7 9-1 9H12A4 4 0 0 0 12 2Q8 1 6-6Z M3 9V5M8 9V5", "M-5-6L-8 9H0L2 5L4 9H12L6-6Z"][k];
    this.path(P, col, k === 3 ? null : "#000"); this.stripes(n, -1, k === 3 ? -9 : -1, col);
  }
  tool(k, n, col) {   // the wrist at 0,0, pointing along +x
    const P = ["M0 0H13M13-5H20V5H13Z", "M0 0H20M20-1a2 2 0 1 0 .1 0Z", "M0 0H9M9-5V5M9-5H19M9 0H19M9 5H19", "M0 0H10M19-6L13-4V4L19 6", "M0-4H7Q9-9 12-7L10-3H18Q20-1 18 1H17Q18 4 15 4H14Q14 7 10 6H0Z", "M0 0H10M10-7Q20-6 20 0T10 7Z", "M0 0H8L18-6V6L8 0"][k];
    this.path(P, col); this.stripes(n, 2, 0, col);
  }
  hat(k, n, col, up) {   // the head's top at 0,0
    const g = this.g, h = -3 - up * 7;
    if (k === 0) { this.path("M-24 0Q0-7 24 0Z", col); this.at(0, h - 2, -up * .12, () => this.path("M-24 0Q0-8 24 0Q0 3-24 0Z", col)); this.line([[0, h - 6], [0, h - 11]], col); return; }
    const P = ["", "M-19 0H19M-11 0V-15H11V0M-11-5H11", "M-20 0H20M-13 0Q-13-13 0-13T13 0", "M-12 0L0-17L12 0Z M-1.5-18a2 2 0 1 0 .1 0", "M-14 0Q-14-10 0-10T14 0Z M0-10V-14", "M-6 0V-4Q-10-8-8-13Q-5-18 0-18T8-13Q10-8 6-4V0Z M-3-5L0-10L3-5", "M-15 0L-17-12L-8-6L0-14L8-6L17-12L15 0Z"][k];
    this.at(0, k ? h + 3 : 0, up * .16, () => { this.path(P, col); if (k === 4) { const w = 15 * Math.cos(this.f * .35); this.line([[-w, -14], [w, -14]], col); } this.stripes(n, -2, -3, col); });
  }
  ghost(k, n, col, e) {
    const w = [13, 11, 15, 12, 16, 10, 13][k], h = [30, 34, 24, 28, 20, 26, 32][k], m = [3, 2, 4, 3, 5, 2, 4][k], ph = this.f * .12; let d = `M${-w} ${h / 2}V${-h / 2 + w}`; d += k === 3 ? `L${-w} ${-h / 2}L${-w * .3} ${-h / 2 + 5}L${w * .3} ${-h / 2 + 5}L${w} ${-h / 2}V${h / 2}` : `A${w} ${w} 0 0 1 ${w} ${-h / 2 + w}V${h / 2}`;
    for (let i = 0; i < m; i++) { const x1 = w - (2 * w / m) * (i + .5), x2 = w - (2 * w / m) * (i + 1); d += `Q${x1} ${h / 2 + (i % 2 ? 5 : -7) + Math.sin(ph + i) * 2} ${x2} ${h / 2}`; }
    this.path(d + "Z", col); const g = this.g; g.fillStyle = col; const ey = -h / 2 + w * .85, r = k === 4 ? 1.6 : 2.2;
    for (const s of k === 5 ? [0] : [-1, 1]) { g.beginPath(); g.arc(s * w * .38, ey, r, 0, 7); g.fill(); } g.beginPath(); e = Math.min(1, e); g.ellipse(0, ey + 8, 2 + e * 2, .8 + e * 3.4, 0, 0, 7); g.stroke(); this.stripes(n, -3, h / 2 - 7, col);
  }
  hit(pad, vel, grace) { const d = pad === 4 ? 0 : pad === 5 ? 1 : pad === 0 || pad === 8 ? 3 : 2; this.env[d] = Math.max(this.env[d], .45 + vel / 230); if (pad === 7) this.open = 1; if (grace) this.flam = 1; }
  tell(big, small, col) { this.show = { t: 80, big, small, col }; }
  draw(st) {   // st: G, set, on, beat, step, fx (names on), hold, shift, calm
    const g = this.g, { G, set, on } = st, fx = st.fx, F = k => fx.includes(k); this.f++;
    g.fillStyle = C.bg; g.fillRect(0, 0, 480, 224); g.lineCap = g.lineJoin = "round";
    for (let i = 0; i < 4; i++) this.env[i] *= [.8, .74, .72, .9][i]; this.open *= .9; this.flam = (this.flam || 0) * .8;
    this.wake += ((on ? 1 : 0) - this.wake) * .12; if (this.jolt > 0) this.jolt--;
    const cut = F(12), W = cut ? "#26282a" : C.white, tone = i => cut ? "#26282a" : set.mute[i] || (i === 0 && F(11)) ? C.dim : INK[i], [ek, es, eh, eg] = this.env, wake = this.wake;
    this.lanes(st, cut); this.tag(st, W, cut); this.dial(st, W, cut);
    // the coils, and what jumps off them
    for (const s of [-1, 1]) { const x = 240 + s * 100; this.line([[x, 166], [x, 34]], cut ? "#1b1c1d" : C.dim, 1.5); for (let y = 60; y < 128; y += 5) this.line([[x - 6, y], [x + 6, y + 2.5]], cut ? "#1b1c1d" : C.dim, 1.5); g.fillStyle = "#000"; g.strokeStyle = W; g.lineWidth = 2; g.beginPath(); g.ellipse(x, 30, 9, 6, 0, 0, 7); g.fill(); g.stroke(); }
    this.line([[128, 168], [352, 168]], cut ? "#1b1c1d" : C.dim, 1.5);
    const surge = [4, 5, 6].some(F) || [0, 1, 2].some(F), beat = st.beat, sw = [0, .02, .045, .085, .15][set.feel];
    let lean = on ? set.feel === 0 ? (Math.floor(beat) % 2 ? .035 : -.035) : Math.sin(beat * Math.PI / 2) * sw + Math.sin(beat * Math.PI / 4 + 1) * sw * .5 : 0; if (st.calm) lean = 0;
    const ghosts = F(9) || F(10) ? [[-26, .22], [26, .22], [0, 1]] : [[0, 1]];
    for (const [ox, al] of ghosts) { g.save(); g.globalAlpha = al; g.translate(ox, 0); this.body(st, { W, tone, F, ek, es, eh, eg, wake, lean, cut }); g.restore(); }
    if (!cut) {
      const tip = [240 + lean * 150, 20 - this.lift]; g.save();
      if (this.jolt > 0) { this.arc(240, 0, tip[0], tip[1] - 4, 9, C.white, 2.5); this.arc(140, 30, tip[0] - 26, 46, 14, C.white, 2); this.arc(340, 30, tip[0] + 26, 46, 14, C.white, 2); }
      else if (surge) { this.arc(149, 30, 206 + lean * 120, 42, 11, C.white, 1.5); this.arc(331, 30, 274 + lean * 120, 42, 11, C.white, 1.5); }
      else if (on && es > .62) this.arc(149, 30, 206 + lean * 120, 42, 8, C.grey, 1.5); else if (on && ek > .8) this.arc(331, 30, 274 + lean * 120, 42, 8, C.grey, 1.5);
      else if (!on && this.f % 150 < 7) this.arc(149, 30, 331, 30, 10, C.dim, 1.5); g.restore();
    }
  }
  body(st, o) {
    const { set, G } = st, { W, tone, F, ek, es, eh, eg, wake, lean, cut } = o, g = this.g, n = set.groove, v = i => [(set.take[i] + n * [1, 3, 5, 2][i]) % 7, set.take[i] / 7 | 0], pop = i => this.jolt > 0 ? this.jolt / 22 : 0, xr = F(7), half = F(8);
    // the drums it plays
    this.at(302 + ek * 3, 150, 0, () => { g.lineWidth = 2; g.strokeStyle = tone(0); g.beginPath(); g.arc(0, 0, 17 + ek * 2.5, 0, 7); g.stroke(); g.lineWidth = 1.5; g.beginPath(); g.arc(0, 0, 12 + ek * 2, 0, 7); g.stroke(); this.line([[-13, 13], [-17, 18]], tone(0)); this.line([[13, 13], [17, 18]], tone(0)); });
    this.at(160, 134 + es * 2, 0, () => { this.path("M-17-6H17V6H-17Z", tone(1)); this.line([[-17, -2], [17, -2]], tone(1), 1); this.line([[-9, 6], [-14, 34 - es * 2]], tone(1), 1.5); this.line([[9, 6], [14, 34 - es * 2]], tone(1), 1.5); this.line([[0, 6], [0, 34 - es * 2]], tone(1), 1.5); });
    g.save(); g.translate(240, 168); g.rotate(lean); g.translate(-240, -168);
    const slump = (1 - wake) * 10, bob = ek * 2.5 + slump * .6, hy = 128 + bob * .5;
    // legs
    this.line([[230, hy], [226, 150], [227, 160]], W, 2.5); this.path("M221 158V166H238Q237 160 232 158Z", W);
    const kr = -(ek * 1.0 * wake) - .1, kv = v(0), hx = 250;
    this.at(hx + pop(0) * 60, hy, kr, () => { this.line([[0, 0], [2, 27]], W, 2.5); this.at(2, 29, 0, () => this.boot(kv[0], kv[1], tone(0))); });
    // the ghost on its string
    const gv = v(3), gx = 318 + Math.sin(this.f * .03) * 4 + pop(3) * 50, gy = 66 - eg * 16 + Math.sin(this.f * .05) * 3 + (1 - wake) * 34, hand = [286, 108 + bob + (1 - wake) * 14];
    g.strokeStyle = tone(3); g.lineWidth = 1; g.beginPath(); g.moveTo(...hand); g.quadraticCurveTo(gx - 16, gy + 38, gx, gy + 15); g.stroke();
    this.at(gx, gy, Math.sin(this.f * .04) * .08, () => this.ghost(gv[0], gv[1], tone(3), eg), 1 + eg * .18, 1 + eg * .18);
    // trunk
    const T5 = ["M214 82H266V126Q240 134 214 126Z", "M218 82Q240 76 262 82Q276 104 262 128H218Q204 104 218 82Z", "M222 82H258L270 128H210Z", "M210 82H270L260 128H220Z", "M216 82H264V96H270V116H264V128H216V116H210V96H216Z"], ty = bob * .7;
    g.save(); g.translate(0, ty); const sh = xr ? 20 : [27, 23, 17, 29, 25][n % 5]; if (xr) this.line([[240 - sh, 90], [240 + sh, 90]], W, 2.5); this.line([[240 - sh, 90], [190, 104]], W, 2.5); this.line([[240 + sh, 90], [280, 104], [286, 108 - ty + bob + (1 - wake) * 14]], W, 2.5);
    if (xr) { this.line([[240, 80], [240, 128]], W, 2.5); for (let y = 86; y < 122; y += 9) this.path(`M240 ${y}Q222 ${y - 3} 218 ${y + 6}M240 ${y}Q258 ${y - 3} 262 ${y + 6}`, W, null); this.path("M224 130Q240 120 256 130Q240 138 224 130Z", W); }
    else {
      this.path(T5[n % 5], W, "#000", 2.5); const r = seeded(n + 5), sx = 224 + r() * 32, dir = r() > .5 ? 1 : -1; let q = [[sx, 83], [sx + dir * 5, 98], [sx - dir * 3, 112], [sx + dir * 2, 127]]; this.line(q, W, 1.5);
      for (let y = 88; y < 126; y += 7) { const t = (y - 83) / 44 * 3, i = Math.min(2, t | 0), x = q[i][0] + (q[i + 1][0] - q[i][0]) * (t - i); this.line([[x - 4, y - 1], [x + 4, y + 1]], W, 1.5); }
      const px = sx > 240 ? 221 : 247; this.path(`M${px} 104h11v11h-11Z`, tone(n % 4), null, 1.5); this.line([[px + 3, 102], [px + 3, 106]], tone(n % 4), 1.5); this.line([[px + 8, 113], [px + 8, 117]], tone(n % 4), 1.5);
    }
    // the snare arm: up and back, then down onto the drum
    const sv = v(1), down = Math.min(1, es * 1.25) * wake, an = -2.05 + (wake < .5 ? -1.6 * (1 - wake) : 0) - down * 1.72 - .1;
    const arm = a => this.at(190 - pop(1) * 60, 104, a, () => { this.line([[0, 0], [19, 0]], W, 2.5); this.at(19, 0, 0, () => this.tool(sv[0], sv[1], tone(1))); });
    if (this.flam > .1 || F(3)) { g.save(); g.globalAlpha *= .45; arm(an + .38); g.restore(); } arm(an); g.restore();
    // head
    const hv = v(2), nod = (st.calm ? 0 : lean * 1.1) + (1 - wake) * .3, hb = bob + slump * .9;
    this.at(240, 78 + hb, nod, () => {
      this.line([[-5, 0], [5, -2], [-5, -4], [5, -6]], W, 1.5); g.fillStyle = "#000"; g.strokeStyle = W; g.lineWidth = 2.5; g.beginPath(); g.roundRect(-34, -55, 68, 48, 9); g.fill(); g.stroke(); g.lineWidth = 1.5; g.beginPath(); g.roundRect(-28, -49, 46, 36, 10); g.stroke();
      for (const y of [-43, -34]) { g.beginPath(); g.arc(26, y, 2.6, 0, 7); g.stroke(); } this.line([[23, -24], [29, -24]], W, 1.5); this.line([[23, -20], [29, -20]], W, 1.5); this.line([[23, -16], [29, -16]], W, 1.5);
      this.face(st, o, half); this.lift = Math.max(eh * .7, this.open) * wake * 6; this.at(pop(2) * -30, -57 - pop(2) * 26, 0, () => this.hat(hv[0], hv[1], tone(2), Math.max(eh * .7, this.open) * wake));
    });
    g.restore();
  }
  face(st, o, half) {
    const g = this.g, { F, es, ek, wake, cut } = o, x = -5, y = -34, W = cut ? C.white : C.white; g.fillStyle = g.strokeStyle = W; g.lineWidth = 2;
    if (cut) { g.beginPath(); g.arc(x, -31, 1.6, 0, 7); g.fill(); return; }
    if (wake < .5) { this.line([[x - 13, y], [x - 6, y]], W); this.line([[x + 6, y], [x + 13, y]], W); this.line([[x - 14, -23], [x + 14, -23]], C.dim, 1.5); return; }
    if (F(9) || F(10)) { const a = st.beat * Math.PI * (F(10) ? 4 : 2); for (const s of [-1, 1]) { g.beginPath(); g.arc(x + s * 9, y, 4.5, a, a + 4.8); g.stroke(); } }
    else if (half) for (const s of [-1, 1]) { g.beginPath(); g.arc(x + s * 9, y, 4.5, 0, Math.PI); g.fill(); this.line([[x + s * 9 - 6, y], [x + s * 9 + 6, y]], W); }
    else if (st.set.feel === 4) { for (const s of [-1, 1]) { this.line([[x + s * 9 - 3.5, y - 3.5], [x + s * 9 + 3.5, y + 3.5]], W); this.line([[x + s * 9 + 3.5, y - 3.5], [x + s * 9 - 3.5, y + 3.5]], W); } }
    else { const h = es > .5 ? 1.5 : [4, 5, 6].some(F) ? 11 : 8; for (const s of [-1, 1]) { g.beginPath(); g.roundRect(x + s * 9 - 2, y - h / 2, 4, h, 2); g.fill(); } }
    const p = []; for (let i = 0; i <= 28; i++) { const e = Math.sin(Math.PI * i / 28); p.push([x - 14 + i, -22 + Math.sin(i * .9 + this.f * .5) * e * (1 + ek * 5 + es * 4)]); } this.line(p, W, 1.5);
  }
  tag(st, W, cut) {   // the toe tag: which creature this is
    const { G, set } = st, g = this.g, sway = Math.sin(this.f * .025) * .03; this.at(62, 6, sway, () => {
      this.line([[0, -8], [0, 10]], cut ? "#26282a" : C.dim, 1); this.path("M-44 20L-34 8H34L44 20V78H-44Z", W); g.lineWidth = 1.5; g.beginPath(); g.arc(0, 15, 3, 0, 7); g.stroke();
      this.text(set.groove + 1, 0, 49, 3.5, W, 2.5, .5); this.text(G.name[0], 0, 62, 1.3, W, 1.3, .5); this.text(G.name[1], 0, 73, 1.3, W, 1.3, .5); });
    const s = this.show; if (s.t > 0) { s.t--; this.text(s.small, 12, 116, 1.5, s.col, 1.5); this.text(s.big, 12, 137, s.big.length > 8 ? 2 : 2.7, s.col, 2.2); }
    else if (!st.on) { this.text("asleep", 12, 137, 2, C.dim, 2); }
  }
  dial(st, W, cut) {   // how steady it is on its feet
    const { set } = st, g = this.g, cx = 418, cy = 66, R = 46; this.needle = (this.needle ?? 0) + ((set.feel - 2) * .42 - (this.needle ?? 0)) * .15;
    for (let i = 0; i < 5; i++) { const a = (i - 2) * .42 - Math.PI / 2, on = i === set.feel; this.line([[cx + Math.cos(a) * (R - (on ? 9 : 5)), cy + Math.sin(a) * (R - (on ? 9 : 5))], [cx + Math.cos(a) * R, cy + Math.sin(a) * R]], on ? W : cut ? "#26282a" : C.dim, 2); }
    const wob = st.on && !st.calm ? Math.sin(this.f * .4) * .012 * set.feel ** 1.6 + this.env[1] * .05 : 0, a = this.needle + wob - Math.PI / 2; this.line([[cx, cy], [cx + Math.cos(a) * 36, cy + Math.sin(a) * 36]], cut ? "#26282a" : C.red, 2); g.fillStyle = W; g.beginPath(); g.arc(cx, cy, 3, 0, 7); g.fill();
    this.text(FEELS[set.feel], cx, 86, 1.6, W, 1.6, .5);
    const names = st.fx.map(k => FXW[k]); if (names.length) { const t = names[names.length - 1], x = 470; this.text(t, x, 137, t.length > 9 ? 1.6 : 2.4, C.white, 2.2, 1); if (names.length > 1) this.text(names[names.length - 2], x, 116, 1.4, C.grey, 1.4, 1); } if (st.hold) this.text("hold", 470, names.length ? 155 : 137, 1.6, C.red, 1.8, 1);
  }
  lanes(st, cut) {   // four sutures, 32 stitches each
    const { G, set } = st, g = this.g, X = i => 92 + i * 9.9, now = st.on ? st.step : -1;
    for (let d = 0; d < 4; d++) {
      const y = 180 + d * 11.4, off = set.mute[d], col = cut ? "#26282a" : off ? C.dim : INK[d], dk = cut ? "#1b1c1d" : off ? "#26282a" : DARK[d]; this.text(DRUM[d], 10, y + 3, 1.45, col, 1.5); this.text(set.take[d] ? set.take[d] : "-", 76, y + 3, 1.45, col, 1.5, 1);
      g.setLineDash(off ? [2, 5] : []); this.line([[X(0) - 4, y], [X(31) + 5, y]], dk, 1); g.setLineDash([]);
      for (let s = 0; s < 32; s++) { let v = 0, op = 0; for (const p of DRUM_PADS[d]) { const q = G.play[p * 32 + s]; if (q > v) v = q; if (q && p === 7) op = 1; } if (!v) continue; const h = 1.6 + v / 100 * 3, x = X(s), lit = now === s && !off && !cut, c = lit ? C.white : col; if (op) { g.strokeStyle = c; g.lineWidth = 1.5; g.beginPath(); g.arc(x, y, h * .8, 0, 7); g.stroke(); } else { this.line([[x - h * .7, y - h], [x + h * .7, y + h]], c, lit ? 2.2 : 1.6); if (v > 45) this.line([[x + h * .7, y - h], [x - h * .7, y + h]], c, lit ? 2.2 : 1.6); } }
      for (let i = 0; i < 7; i++) { g.fillStyle = i <= set.dens[d] ? col : dk; g.fillRect(418 + i * 8, y - 3, 5, 6); }
    }
    for (let b = 0; b < 8; b++) this.line([[X(b * 4), 173], [X(b * 4), b % 4 ? 174.5 : 176]], C.dim, 1);
    if (now >= 0 && !cut) this.arc(X(st.stepf), 172, X(st.stepf), 222, 3, C.white, 1.5);
  }
}
