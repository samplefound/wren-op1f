// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Turns the paths of a mockup into tables of points in 64ths of a pixel, for draw.h. Frank's make_art.mjs and Wren's use it.
const TOL = .06;
function flat(d) {   // the path's lines, curves cut to straight pieces that stay within TOL of a pixel
  const t = d.match(/[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)/g) || [], subs = []; let i = 0, c = "", x = 0, y = 0, sx = 0, sy = 0, cur = null; const n = () => parseFloat(t[i++]);
  const to = (a, b) => { cur.p.push([a, b]); x = a; y = b; };
  const quad = (a, b, u, v) => { const k = Math.max(2, Math.ceil(Math.sqrt(Math.hypot(x - 2 * a + u, y - 2 * b + v) / 4 / TOL))), x0 = x, y0 = y; for (let j = 1; j <= k; j++) { const s = j / k; to(x0 * (1 - s) ** 2 + 2 * a * s * (1 - s) + u * s * s, y0 * (1 - s) ** 2 + 2 * b * s * (1 - s) + v * s * s); } };
  const arc = (rx, ry, rot, la, sw, u, v) => { const px = (x - u) / 2, py = (y - v) / 2, l = px * px / rx / rx + py * py / ry / ry; if (l > 1) { rx *= Math.sqrt(l); ry *= Math.sqrt(l); } const q = Math.sqrt(Math.max(0, (rx * rx * ry * ry - rx * rx * py * py - ry * ry * px * px) / (rx * rx * py * py + ry * ry * px * px))) * (la === sw ? -1 : 1), cx = q * rx * py / ry, cy = -q * ry * px / rx, a0 = Math.atan2((py - cy) / ry, (px - cx) / rx); let da = Math.atan2((-py - cy) / ry, (-px - cx) / rx) - a0; if (!sw && da > 0) da -= 2 * Math.PI; if (sw && da < 0) da += 2 * Math.PI; const ox = cx + (x + u) / 2, oy = cy + (y + v) / 2, k = Math.max(3, Math.ceil(Math.abs(da) / (2 * Math.acos(Math.max(0, 1 - TOL / Math.max(rx, ry)))))); for (let j = 1; j <= k; j++) j === k ? to(u, v) : to(ox + rx * Math.cos(a0 + da * j / k), oy + ry * Math.sin(a0 + da * j / k)); };
  while (i < t.length) {
    if (/[A-Za-z]/.test(t[i])) c = t[i++]; const r = c !== c.toUpperCase(), bx = r ? x : 0, by = r ? y : 0;
    switch (c.toUpperCase()) {
      case "M": x = bx + n(); y = by + n(); sx = x; sy = y; cur = { p: [[x, y]], z: 0 }; subs.push(cur); c = r ? "l" : "L"; break;
      case "L": to(bx + n(), by + n()); break; case "H": to(bx + n(), y); break; case "V": to(x, by + n()); break;
      case "Q": quad(bx + n(), by + n(), bx + n(), by + n()); cur.lastQ = 1; break;
      case "T": quad(x + (x - cur.qx || 0), y, bx + n(), by + n()); break;
      case "A": { const a = [n(), n(), n(), n(), n()]; arc(...a, bx + n(), by + n()); break; }
      case "Z": cur.z = 1; to(sx, sy); break; default: throw Error("path " + c + " in " + d);
    }
  }
  return subs;
}
// T, the smooth curve, is rewritten as Q first, since it needs the last control point
const noT = d => { let out = "", last = null, pos = [0, 0]; const t = d.match(/[A-Za-z]|-?(?:\d+\.?\d*|\.\d+)/g) || []; let i = 0, c = ""; const n = () => parseFloat(t[i++]); while (i < t.length) { if (/[A-Za-z]/.test(t[i])) { c = t[i++]; if (c === "Z") { out += "Z"; continue; } } const need = { M: 2, L: 2, H: 1, V: 1, Q: 4, T: 2, A: 7 }[c.toUpperCase()]; const a = []; for (let k = 0; k < need; k++) a.push(n()); if (c === "T") { const q = last ? [2 * pos[0] - last[0], 2 * pos[1] - last[1]] : pos; out += `Q${q[0]} ${q[1]} ${a[0]} ${a[1]}`; last = q; pos = a; } else { out += c + a.join(" "); if (c === "Q") { last = [a[0], a[1]]; pos = [a[2], a[3]]; } else { last = null; if (c === "H") pos = [a[0], pos[1]]; else if (c === "V") pos = [pos[0], a[0]]; else if (c === c.toUpperCase()) pos = a.slice(-2); } } } return out; };
export const pts = [], subs = [], shapes = []; export const add = d => { const s = flat(noT(d)); shapes.push([subs.length, s.length]); for (const q of s) { subs.push([pts.length / 2, q.p.length, q.z]); for (const [x, y] of q.p) pts.push(Math.round(x * 64), Math.round(y * 64)); } return shapes.length - 1; };
export const table = (t, n, a, per = 24) => `static const ${t} ${n}[] = {\n  ${a.map((v, i) => v + "," + ((i + 1) % per ? "" : "\n  ")).join("")}\n};\n`;
