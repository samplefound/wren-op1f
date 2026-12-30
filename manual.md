# Wren × OP-1 Field

Finds a voice for every chord.

Wren puts sixteen chords on the keys and plays them on the synth sound you have up.

![A chord on the wires, with the sixteen chords beside it and the knobs along the foot](pictures/chord.png)

> This is a beta. Update open-field on [the install page](https://lap0573.github.io/open-field/) first: Wren was made with release 0.58, and an older one may leave it out. If you haven't installed open-field yet, read the last chapter first: one wrong key in the install erases the Field.

## Wake Wren up

1. Press `synth` and pick a sound.
2. Hold `shift` and press `sequencer`. Turn `blue` to **wren**.
3. Press `sequencer` to switch it on.
4. Hold one of the first twelve white keys. That is a chord.

Wren plays whether the tape is moving or still. To record, arm a track and play. Switch the sequencer off and the keys play single notes again.

## Find a chord

The sixteen chords are four rows of four. Each row is a progression, so try one from left to right.

| Keys, from the left | Chords |
|---|---|
| White 1 to 4 | Row 1 |
| White 5 to 8 | Row 2 |
| White 9 to 12 | Row 3 |
| Black 1 to 4 | Row 4 |

Turn a knob to give its row a new take, up to 20 of them. All the way back is the row **as dealt**.

- `blue`: row 1
- `ochre`: row 2
- `grey`: row 3
- `orange`: row 4

Hold `shift` and turn to change what all the rows are made from.

- `blue`: genre. Ambient, gospel, house, lo-fi, neo-soul, pop or trap
- `ochre`: size. Triad, 7th or 9th
- `grey`: deviation, how far the chords stray. Tight, balanced or loose
- `orange`: bass. Off, the root or a chord tone

A genre brings its own size and bass, until you have turned those yourself.

## Give it another voice

Hold a chord and press one of these. You hear the change under your fingers, and the key keeps it.

| Key, from the left | What it does |
|---|---|
| Black 6 | Sus: the next suspended version |
| Black 7 | Color: the plain triad, a 6th, a 7th or a 9th |
| Black 8 | Flip: major turns minor, or minor major |
| White 13 | Voice down, one inversion |
| White 14 | Voice up, one inversion |

Past the last sus, color or flip, the chord comes back as dealt. With no key down, voice changes the last chord you played, and you hear it the next time. That goes for a chord kept by hold too.

A setting with fewer takes can move a row to its last one, and the row stays there when you change back. A new take puts its row back as dealt. Changing genre, size, deviation or bass puts every chord back, but keeps the inversions.

## Set the feel and the key

Black key 9 gives the knobs to **feel**, and black key 10 gives them to **key**. A white tab on the screen says so. Press the same key again to go back to the rows.

| Knob | Feel | Key |
|---|---|---|
| `blue` | Humanize: mechanical, rigid, loose, sloppy, drunk | Key |
| `ochre` | Strum: off, tight, medium, wide, roll | Scale, nine of them |
| `grey` | Direction: up, down, outside in, inside out, random | Octave |
| `orange` | Voice-lead: moves smoothly from chord to chord | |

## Break it up

Hold `shift` and press black key 9 for the **arp**. The same again closes it.

![The arp page, playing a chord one note at a time](pictures/arp.png)

- `blue`: pattern, 25 of them. All the way back is off
- `ochre`: rate, from 1/4 to 1/64, with triplets
- `grey`: one to four octaves
- `orange`: gate, how much of each step the note lasts

While this page is up, black key 9 alone turns **hold** on or off. With hold on, a chord plays on after you let go, until you press another.

While the tape plays, the arp counts from where you pressed play, so start on a bar line. It stays on the beat when you switch to the drum and back or load a sound. If a slow rate or a triplet lands between the beats, which can still happen when the tempo changes while you're away and now and then after a sound load, stop the tape, go back to a bar line and start it again. A chord held through a count-in is heard during the count, and its pattern carries on into the recording.

## Read the birds

Each wire is an octave and each bird is a note. The bass is the one with ears.

![A bird asleep on the wires](pictures/asleep.png)

## What Wren remembers

Your chords, voices, feel, key and arp are kept with each tape. Open a tape that has never had Wren and it takes the settings you have now, even with the sequencer off.

## Good to know

- A sampler sound can turn a held chord into a staggered pattern after a few beats, where the sample loops. Hold the same notes with the sequencer off to check.
- A sound that swells is quieter with the arp on, since each note is short. Turn the gate up, slow the rate or shorten the attack.
- The synth has six voices, so a big chord can cut off the tail of the one before it.
- If the Field follows another machine's clock and that clock is stopped, Wren may be silent until it runs again. A chord let go just as it stops can keep sounding: press another chord, or press `sequencer` to switch Wren off. This hasn't been tried on a Field.
- If a computer sends the Field's notes back to it, turn that off, or Wren may take them as keys and leave chords sounding.
- Found a problem? Say what you pressed, which sound was loaded and which open-field release you have, at [the issues page](https://github.com/samplefound/wren-op1f/issues).

## If the Field won't start

Hold `help`, the speech bubble, as you switch it on, and keep holding until the start screen appears. It starts that one time without packs, so you can delete the pack's file from the `packs` folder in disk mode. On a Mac that takes an MTP program such as OpenMTP.

## Before you install open-field

This is for installing open-field, and for going back to the original firmware. [samplefound.com/wren](https://samplefound.com/wren#op-1) has the steps.

- **Check the OS version before anything else.** It shows as the Field starts, and has to be 1.7.3 or 1.7.3+1. If it shows anything else, don't update yet: read [open-field's guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first, because an update can bring 1.7.6. A Field that has once been on OS 1.7.6 can never take open-field.
- **Know what can go wrong.** open-field replaces the unit's firmware, which voids the warranty. A write that is interrupted or goes wrong can leave a Field unable to start for good, and bringing one back hasn't been tested.
- **Keep the copy of your own firmware.** The install saves it as `os-1.7.3-yours.ldr` in the folder you pick on the computer. Keep a second copy somewhere safe, because it is the way back to the original firmware. Skip teenage engineering's updates while you want to keep Wren, since any of them takes open-field off.
- **Copy your tapes and sounds to a computer first, and play the copies there.** A Mac needs an MTP program such as OpenMTP, and you quit it before the install. On the original firmware, a tape with capitals or more than 12 letters in its name can copy as an empty tape. Putting a whole tape back on a Field hasn't been tested.
- **One wrong key in the install erases the Field.** Holding `COM` while you switch on opens the bootloader menu. Press 3 there once and wait for the developer menu. In the developer menu, press 2 or 4, and only when open-field's steps ask for that key. Key 1 in the developer menu erases every recording and patch at once, without asking, and key 3 in it resets the calibration. Later in the install you switch the Field off and open these menus again the same way, with `COM` and then 3. Going back to the original firmware uses the same keys. Adding a pack or taking one off needs none of them.
