# Wren × OP-1 Field

Finds a voice for every chord.

Wren puts sixteen chords on the keys and plays them on the synth sound you have up.

![A chord on the wires, with the sixteen chords beside it and the knobs along the foot](pictures/chord.png)

> This is a beta. Update open-field on the install page first: Wren was made with release 0.58, and an older one may leave it out.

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

Past the last sus, color or flip, the chord comes back as dealt. With no chord held, voice changes the last one you played, and you hear it the next time.

A new take puts its row back as dealt. Changing genre, size, deviation or bass puts every chord back, but keeps the inversions.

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

The arp keeps to the tape's beat while the tape is moving. A chord held through a count-in is heard during the count, and its pattern carries on into the recording.

## Read the birds

Each wire is an octave and each bird is a note. The bass is the one with ears.

![A bird asleep on the wires](pictures/asleep.png)

## What Wren remembers

Your chords, voices, feel, key and arp are kept with each tape.

## Good to know

- A sampler sound can turn a held chord into a staggered pattern after a few beats, where the sample loops. Hold the same notes with the sequencer off to check.
- A sound that swells is quieter with the arp on, since each note is short. Turn the gate up, slow the rate or shorten the attack.
- The synth has six voices, so a big chord can cut off the tail of the one before it.
- If the Field follows another machine's clock and that clock is stopped, Wren may be silent. This hasn't been tried.
- Found a problem? Say what you pressed, which sound was loaded and which open-field release you have, at [the issues page](https://github.com/samplefound/wren-op1f/issues).
