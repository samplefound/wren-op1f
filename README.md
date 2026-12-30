# Wren × OP-1 Field

Finds a voice for every chord. For the OP-1 Field.

![Four birds on wires, one for each note of the chord](pictures/chord.png)

Wren puts sixteen chords on the keys and plays them on whichever synth sound you have up. It is a chord sequencer by Sample Found, made as a pack for [open-field](https://github.com/LaP0573/open-field), the unofficial add-on system for the OP-1 Field. [The manual](manual.md) says how to play it.

## Before you use it

- **It is a beta.** It has been played on one OP-1 Field, running OS 1.7.3 with open-field 0.58. Wren has been played beside Frank, and not beside other packs or on 1.7.3+1.
- **Check the OS version before anything else.** It shows as the Field starts, and has to be 1.7.3 or 1.7.3+1. If it shows anything else, don't update yet: read [open-field's guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first, because an update can bring 1.7.6. A Field that has once been on OS 1.7.6 can never take open-field.
- **It needs open-field,** which replaces the unit's firmware with a patched one. That voids the warranty, and a write that is interrupted or goes wrong can leave a Field unable to start for good. Bringing one back hasn't been tested. Read [open-field's notice](https://github.com/LaP0573/open-field/blob/main/NOTICE.md) first, since it is at your own risk.
- **Keep the copy of your own firmware.** The install saves it as `os-1.7.3-yours.ldr` in the folder you pick on the computer. Keep a second copy somewhere safe, because it is the way back to the original firmware. Skip teenage engineering's updates while you want to keep Wren, since any of them takes open-field off.
- **Copy your tapes and sounds to a computer first, and play the copies there.** A Mac needs an MTP program such as OpenMTP, and you quit it before the install. On the original firmware, a tape with capitals or more than 12 letters in its name can copy as an empty tape. Putting a whole tape back on a Field hasn't been tested.
- **One wrong key in the install erases the Field.** Holding `COM` while you switch on opens the bootloader menu. Press 3 there once and wait for the developer menu. In the developer menu, press 2 or 4, and only when open-field's steps ask for that key. Key 1 in the developer menu erases every recording and patch at once, without asking, and key 3 in it resets the calibration. Later in the install you switch the Field off and open these menus again the same way, with `COM` and then 3. Going back to the original firmware uses the same keys. Adding a pack or taking one off needs none of them.
- **The pack changes nothing in the firmware.** Wren keeps its settings with your tapes, through open-field.

Not made, endorsed or supported by teenage engineering. The names OP-1 Field and teenage engineering are used only to say what this is for. Nothing of theirs is in this repository.

## Install Wren

[samplefound.com/wren](https://samplefound.com/wren#op-1) has the steps in full. In short:

1. Charge the Field, and install open-field once from [its install page](https://lap0573.github.io/open-field/), in Chrome on a computer. A Mac also needs Python 3 and libusb, which open-field's guide explains.
2. Open the install page again with the Field switched on and plugged in, and press **connect**. Search the packs for **wren**. If the page says the match is in beta, press that line. Press **add**, then **send to your OP-1**.
3. Press `T1` on the Field to say yes. It restarts with Wren on it.

If the Field won't start with a pack on, hold `help`, the speech bubble, as you switch it on, and keep holding until the start screen appears. It starts that one time without packs, so you can delete the pack's file from the `packs` folder in disk mode. On a Mac that takes an MTP program such as OpenMTP.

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

Art direction by Worn PK, drawn with Claude.
