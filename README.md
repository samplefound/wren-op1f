# Wren × OP-1 Field

Finds a voice for every chord. For the OP-1 Field.

![Four birds on wires, one for each note of the chord](pictures/chord.png)

Wren puts sixteen chords on the keys and plays them on whichever synth sound you have up. It is a chord sequencer by Sample Found, made as a pack for [open-field](https://github.com/LaP0573/open-field), the unofficial add-on system for the OP-1 Field. [The manual](manual.md) says how to play it.

## Before you use it

- **It is a beta.** It has been played on one OP-1 Field, running OS 1.7.3 with open-field 0.58. It has not been tried on 1.7.3+1, or tested beside other packs.
- **Keep your Field off OS 1.7.6.** A Field that has once been on it can never take open-field.
- **It needs open-field,** which replaces the unit's firmware with a patched one. Read [open-field's notice](https://github.com/LaP0573/open-field/blob/main/NOTICE.md) first: that can brick a unit, and it is at your own risk.
- **The pack changes nothing in the firmware.** Wren keeps its settings with your tapes, through open-field.

Not made, endorsed or supported by teenage engineering. The names OP-1 Field and teenage engineering are used only to say what this is for. Nothing of theirs is in this repository.

## What is here

| | |
|---|---|
| `Wren.pack` | The pack |
| `manual.md`, `changes.json`, `picture.png` | What open-field's install page shows |
| `render/` | The chord engine, and the test that holds Sus, Color and Flip to the original |
| `wren/` | The pack's source, build and checks |
| `pack/` | Drawing code shared with Frank, Sample Found's drum pack |
| `mockups/` | The drawings the pack's artwork is made from |
| `tools/` | Sets up the compiler on Linux |

Wren was called Render at first. That name stays in parts of the source. [BUILDING.md](BUILDING.md) says how to build the pack.

## License

GNU Affero General Public License, version 3 only ([LICENSE](LICENSE)), with an added permission so it can be shared for use with the Field's closed system ([LICENSE-EXCEPTION.md](LICENSE-EXCEPTION.md)). Copyright (C) 2026 Sample Found. What came from others is in [CREDITS.md](CREDITS.md). The music you make with it is yours.
