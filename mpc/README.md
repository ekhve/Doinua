# Doinua on the MPC Sample (prototype)

Two effect plug-ins for the Akai MPC Sample, firmware 1.4 (stock app or SampQOL), with Doinua's synth engines inside:

- **Doinua Vox**: a synth sings your voice (a vocoder).
- **Doinua Synth**: our synths, played from the pads.

Checked on a PC only, never yet on an MPC Sample. Back up your projects first.

## Install

1. On the MPC: SHIFT + PAD 8 (MIDI Config): turn on **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
2. Copy the folder `VST2 Plugins` and the sample `Doinua Keys C4.wav` to the top level of the microSD card.
3. The plug-ins are at the end of the Knob FX list (SHIFT + KNOB FX) and, in SampQOL, in the insert list under **Plugins**.

To remove them, delete their two folders from `VST2 Plugins`.

## Knobs

| | K1 | K2 | K3 | SHIFT + K1 | SHIFT + K2 | SHIFT + K3 |
|---|---|---|---|---|---|---|
| **Vox** | Chords | Key | Sound | Each (how long a chord lasts) | Voice (deeper or higher) | Mix |
| **Synth** | Sound | Tone | Space (reverb) | Chords | Key | Each |

**Chords**: *Pads* (you play them, below), *Hold* (one chord), or a progression that follows the song: Pop (1 5 6 4), Sad
(6 4 1 5), Doo-wop (1 6 4 5), Jazz (2 5 1 1), Soul (4 3 2 1), Two (1 1 4 4), Dark (1 6 3 7). With the song stopped, the
first chord holds.

## Why there is a key-tone sample

The MPC Sample gives an effect sound, the tempo and the place in the song, but no notes. `Doinua Keys C4.wav` is a high
beep. Played over the pads (a keygroup, or 16 LEVELS on Tune) it has another pitch on each pad; the plug-in hears which
beeps sound, plays our synth on those notes and keeps the beeps out. The sequencer records the pads as it always does.
C2 to C6, chords too; a note comes up to 20 ms late. The beep is in opposite phase left and right, so Vox can tell it
from a voice in the middle: put the voice and the keys on one submix, and Vox on that submix.

## Build and check

```sh
pip install ziglang==0.13.0
git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk SDK
mpc/build.py --sdk SDK            # build/mpc/card/: what goes on the microSD card
mpc/test/check.py --sdk SDK --arm64
```

The engines are `fm1kit`'s, unchanged. They keep their state in globals, so each further plug-in in a project loads its own
copy of the library from memory (`src/plugin.cpp`). Licence: GPL-3.0-only, as Doinua.
