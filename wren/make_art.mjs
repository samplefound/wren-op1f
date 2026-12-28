// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Writes art.h: the letters and the birds' fixed outlines of mockups/wren/screen.js as points, in 64ths of a pixel, so the
// pack draws the same birds. The bodies are taken from that file's own source, so a change there comes through here.
import fs from "node:fs"; import path from "node:path"; import vm from "node:vm"; import { fileURLToPath } from "node:url"; import { add, pts, shapes, subs, table } from "../pack/paths.mjs";
const here = path.dirname(fileURLToPath(import.meta.url)), M = path.join(here, "../mockups"), read = f => fs.readFileSync(path.join(M, f), "utf8");
const src = read("wren/screen.js"), one = (re, what) => { const m = src.match(re); if (!m) throw Error(what + " is not in screen.js as expected"); return m[1]; };
const base = read("creature/screen.js").match(/^const GL = .*$/m)[0], more = one(/^(Object\.assign\(GL, .*\);)$/m, "the letters"), ctx = {}; vm.createContext(ctx);
const GL = vm.runInContext(base + "\n" + more + "\nGL", ctx);
const BIRD = add(one(/this\.shape\("(M-9-3[^"]*Z)"/, "the bird").replace(/([A-Z])/g, " $1 ").replace(/-/g, " -"));
const at = one(/this\.shape\(`(M\$\{x - 12\}[^`]*Z)`/, "the sleeper").replace(/\$\{[xy](?: ([-+]) (\d+))?\}/g, (_, s, n) => (s === "-" ? "-" : "") + (n || 0)), SLEEPER = add(at);
// The dot between a name and its notes out of the key is one byte in the pack: a bar, which nothing here writes.
const gl = Object.keys(GL).map(c => [c === "\u00b7" ? 124 : c.charCodeAt(0), GL[c][0] ? add(GL[c][0].replace(/([A-Z])/g, " $1 ").replace(/-/g, " -")) : -1, Math.round(GL[c][1] * 64)]).sort((a, b) => a[0] - b[0]);
let o = `// Written by make_art.mjs from mockups/wren/screen.js, the birds on wires picked 2026-12-27: do not edit.\n// Original artwork. SPDX-License-Identifier: AGPL-3.0-only. Copyright (C) 2026 Sample Found\n#pragma once\n#include <stdint.h>\nnamespace art {\nstruct sub_t { uint16_t first, n, closed; };\nstruct shape_t { uint16_t first, n; };\nstruct glyph_t { int16_t ch, shape, wide; };\n`;
o += "// x, y pairs in 64ths\n" + table("int16_t", "PT", pts) + "static const sub_t SUB[] = {\n  " + subs.map(s => `{${s}}`).join(",") + "\n};\nstatic const shape_t SHAPE[] = {\n  " + shapes.map(s => `{${s}}`).join(",") + "\n};\n";
o += `enum { BIRD = ${BIRD}, SLEEPER = ${SLEEPER} };\nenum { GLYPHS = ${gl.length} };\nstatic const glyph_t GLYPH[] = {\n  ${gl.map(g => `{${g}}`).join(",")}\n};\n`;
o += "// a sine, 16384 = 1, 1024 steps a turn\n" + table("int16_t", "SINE", Array.from({ length: 1024 }, (_, i) => Math.round(16384 * Math.sin(i * Math.PI / 512))));
o += "// how much a line covers a pixel, by the squared distance in 16ths: the root, in 16ths of 16ths\n" + table("uint8_t", "ROOT", Array.from({ length: 4097 }, (_, i) => Math.min(255, Math.round(Math.sqrt(i) * 4))));
fs.writeFileSync(path.join(here, "art.h"), o + "}\n"); console.log(`${shapes.length} shapes, ${pts.length / 2} points, ${o.length} characters`);
