# Funk · four bass and drum studies

Listen to the first four bars for the bass and drum pattern. The keys and melody enter on bar five. The first two chord sets come from Chromeo's on-screen captions supplied by the owner. The bass lines, drums, melodies, voicings, tempos and placement are original Doinua sketches. These are NumPy renders for listening before firmware integration.

| Listen | BPM | Full arrangement enters | Harmony by bar |
|---|---:|---:|---|
| [Lift](Lift.wav?raw=true) | 114 | 8.42 s | F#m7 → G#m7 → Amaj7 → B |
| [Turn](Turn.wav?raw=true) | 108 | 8.89 s | F#m then F#m7 → Dmaj7 then Dmaj9 → Gmaj7 then Gmaj9 → Gmaj9 then Bm7 |
| [Loose](Loose.wav?raw=true) | 86 | 11.16 s | Em9 → Cmaj7 → Am9 → B7 |
| [Coast](Coast.wav?raw=true) | 96 | 10.00 s | Dm9 → G7 → Dm9 → G7 |

## Chord Pads preview

[Preview branch](https://github.com/ekhve/Doinua/tree/codex-funk-pads) · [Playable lab source](https://github.com/ekhve/Doinua/blob/codex-funk-pads/docs/labs/chord-lab.html)

Turn PROGRESSION to the last two entries. The chord order follows the white keys from F3 or F4. The blue strip shows the complete names. The keys use shorter labels. The lab has a generic header and the device shows the current song key. These two sets are in the preview only. The audio above includes original accompaniment that you can play separately.

| Play | Lab | FM-1 emulator |
|---|---|---|
| 125 · Lift in E major, F4 | ![Lift lab](lift-lab.png) | ![Lift device](lift-device.png) |
| 126 · Turn in D major, menu | ![Menu lab](menu-lab.png) | ![Menu device](menu-device.png) |
| F4 starts Turn | ![Start lab](turn-lab.png) | ![Start device](turn-device.png) |
| E5 jumps to the turnaround | ![End lab](end-lab.png) | ![End device](end-device.png) |

## Try it on a 16-step grid

Count from 1. Beats start at 1, 5, 9 and 13. Put the snare on 5 and 13. R is the current root, 5 its fifth and O its octave. Leave the gaps empty.

| Study | Kick | Bass attacks |
|---|---|---|
| Lift | 1 5 9 13 | 1 R · 4 O · 7 5 · 9 R · 11 O · 14 5 |
| Turn | 1 7 9 12 | 1 R · 6 5 · 7 O · 9 R · 12 O · 15 5 |
| Loose | 1 4 8 11 | 1 R · 4 5 · 8 R · 11 O · 14 5 |
| Coast | 1 7 10 15 | 1 R · 7 5 · 10 O · 14 5 · 15 R |

**Lift** uses the four chords in the BTS caption. Gb and Ab are written F# and G# to keep everything in E major. Play short octave pops between steady kicks. Let the top of the keyboard voicing rise one step at a time.

**Turn** uses the Jupiter-8 changes from *Replacements* with La Roux. Change colour on beat three. Hold Gmaj9 into the last bar and turn back through Bm7. The SQ-80 F#m7 and G are separate accents, placed here on the last offbeat of bars one and three. The captions leave the timing open.

**Loose** takes its timing from Doinua’s J Dilla feel. Kick, snare, hats and bass use 72%, 50%, 60% and 64% sixteenth swing with respective shifts of −4, +32, +6 and +10 ms. Vary the hats and tap ghost snares on 8 and 16 at about a quarter of the main hit. Let the snare drag while the kick pushes.

**Coast** uses a G-funk bass glide and high whistle. Hold the root across the first beat, cut the fifth short and slide up an octave. The bass rests under the first clap. The lead answers above the second one.

[Score and renderer](pocket.py) uses zero-based steps. Run `python3 pocket.py` with NumPy to regenerate the four stereo WAVs. Peak is capped at 80% of full scale.

## Earlier melody sketches

The [Doinua style notes](https://github.com/ekhve/Doinua/blob/main/docs/concepts/v0.4/STYLES.md) suggest these two progressions. Both clips start with four bars of keys, bass and drums in C major. The second pass adds an original lead. These are synthesized listening sketches.

| Listen | Tempo | One chord per bar | Lead enters |
|---|---|---|---|
| [Sidewalk](Sidewalk.wav?raw=true) | 114 BPM | Fmaj7 → G → Em7 → Am7 | 0:08.42 |
| [Switchback](Switchback.wav?raw=true) | 106 BPM | Am7 → Dm7 → Em7 → Fmaj7 | 0:09.06 |

**Sidewalk** starts just after the beat. The first three bars repeat a short rising figure and change the landing note. The answer comes in on beat one of the Am7 bar.

**Switchback** starts with a low A and its octave. The bass replies in the gaps. The last bar leaves the octave pattern and leans on E, the major seventh of Fmaj7.

The [score and renderer](render.py) contain the voicings, bass, drum patterns and lead notes. Run `python3 render.py` with NumPy installed to recreate the WAVs. These sketches are separate from the 120 progressions in #267.
