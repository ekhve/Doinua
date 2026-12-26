# Doinua

![Doinua · A musical sketchpad for the FM-1. An illustrated synth shows Em7 beside a beat grid, a waveform and a filter curve.](docs/img/doinua-sketchpad.jpg)

**Doinua turns the M-VAVE FM-1 into a pocket musical sketchpad.** Tap out a beat, borrow its rhythm for a synth riff, then hear which chords fit. Keep the loop playing while you change instruments, record a filter sweep or turn your own voice into a pad.

Doinua is open-source firmware. Its name means “melody” in Basque.

[Make your first song](docs/manual/studio/04-first-song.md) · [Hear one sample four ways](#one-drum-sample-four-ways-to-play-it) · [Load samples](https://ekhve.github.io/Doinua/samples/) · [Explore the map](https://ekhve.github.io/Doinua/map/) · [Choose a manual](docs/manual/README.md)

## Start with a sound

Record a few notes and loop them. Change the preset while the notes stay the same. Which sound makes you want to play the next bar?

| If you hear… | Try this engine | First move |
|---|---|---|
| A round funk bass that opens up on the last note | [Mini (FMini)](docs/manual/studio/07-engines.md#mini) · three oscillators and a Minimoog-style ladder filter | Lower the cutoff, then open it on the last note. [Hear the sweep](https://github.com/ekhve/Doinua/blob/f59128f7b3a0afdd9a8a9ef78c3e1099bfa53652/docs/labs/manual-listening/cutoff.wav) and record your own with **MOTION**. |
| A low bass line that slides into the next bar | [BS2 (Bass Something 2)](docs/manual/studio/07-engines.md#bs2) · a mono synth with two oscillators and a sub | Bring up **SUB** for weight. Add **GLIDE** and overlap two notes. |
| Wide chords behind a vocal | [Juno-106](docs/manual/studio/07-engines.md#juno) · one oscillator per note, a sub and chorus (Studio) | Hold a chord and switch **CHORUS** on. Trim the lows with **HPF** to leave room for the bass. |
| A soul organ answering the melody | [Organ Wheel](docs/manual/studio/07-engines.md#organ-wheel) · tonewheel synthesis | Play short chords in the gaps, then hold the last one. |

[Explore the other engines](docs/manual/studio/07-engines.md), from glassy phase distortion and chip leads to OberVave brass and granular textures.

## Give a synth the drummer’s timing

**ARP works on drums, bass, melody and chords.** All four share 28 rhythms. Drums get six more, including **Trap Burst** and **Broken Beat**.

1. On **DRUMS**, tap **ARP** to turn it on. Hold **ARP**, set **K2 RATE** to 1/16 and turn **SELECT** to **23 Hat Lift**. Hold the closed hi-hat on **F♯3**. Listen for the quiet pickup before the stronger hit.
2. On **MELODY**, turn on **ARP** and choose the same rate and pattern. Hold **C, E and G** together. Now the accents move between notes. Turn **K1 MODE** to change their order.
3. Press **REC** to capture the individual notes or hits. Switch ARP off and play a new part over the loop.

[Try more ARP patterns](docs/manual/studio/ref-arp.md#give-a-synth-the-drummers-timing) · [Edit the notes](docs/manual/studio/ref-seq-steps.md)

## Make an instrument from a recording

**Load a kit from the web.** Connect an FM-1 running Doinua over USB. Open [Doinua Samples](https://ekhve.github.io/Doinua/samples/) in desktop Chrome or Edge, click **Connect the FM-1** and allow MIDI access.

1. Choose **Try test sounds** for a kick, snare, hat, blip and pad, or drop in your own WAVs. For a simple drum kit, download our [kick](kits/user/01-kick1.wav), [hat](kits/user/02-hat1.wav) and [snare](kits/user/03-snare1.wav). Add them in that order to play them on F3, F♯3 and G3.
2. Preview the sounds and choose **MY KIT 1** or **MY KIT 2**. **Sending replaces the selected kit.** Save any samples you want to keep first.
3. Click **Send to the FM-1** and press **HOME** on the instrument to confirm.

**Record directly over USB.** In both editions, the [USB sampler](docs/manual/studio/09-sample.md) can record audio from a phone or computer. You can also resample Doinua’s own output, effects included. Chop the take into slices and put them on keys in **MY KIT**. Play the pieces in a different order, tune a drum hit or loop part of a held note.

### One drum sample, four ways to play it

[**Listen to the 12-second demo**](https://github.com/ekhve/Doinua/blob/4df35235986a0148a02647f6dc986aab3c5409df/docs/labs/manual-listening/one-slice.wav) · [Follow the four screens](docs/manual/studio/10-one-slice.md)

| Time | What to listen for | What you play |
|---|---|---|
| 0:00 | The original drum slice | Tap its key and let it ring out. |
| 0:03 | **Grain** turns the attack into a sustained texture | Hold a note and move through tiny overlapping pieces of the sample. |
| 0:06 | A **vocoder** gives a piano chord the rhythm of the drums | Play the pitches on the keys. Try a spoken sample to make the synth articulate words. |
| 0:09 | **Scratch** moves the same hit back and forth | Hold a scratch pattern or turn PRESETS like a platter. |

These four takes were recorded in the Studio simulator from the same **MY KIT** key. Grain, Vocoder and Scratch are Studio features. You can use Vocoder or Scratch one at a time.

**Try it in a song.** Put a short sound on the [arpeggiator](docs/manual/studio/ref-arp.md), record a rhythm, then leave a gap for the bass. In Studio, try a [Glitch](docs/manual/studio/ref-sound-browser.md#effects) repeat or tape stop at the end of the phrase.

## Start with a musical idea

Imagine you have a melody but no chords yet. Record a long **E** in C major. On **CHORDS → PLAY**, choose **Pads → Follow melody**. Press **NEXT** while E sounds. Try it again with **Mel 7**.

![The recorded E stays in place. The FM-1 shows Am7, with SELECT and the NEXT key highlighted.](docs/manual/img/play-guide3.png)

In this example you hear **C major** and **A minor seventh** under the same E. Sing the E through both. Which one would you put under the last word of a verse?

[Hear both chords under E](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/melody-note.wav) · [Try it step by step](docs/manual/studio/ref-chord-play.md#follow--put-two-chords-under-one-tune)

### Other starting points

| What you already have | What to try next |
|---|---|
| A drum loop and chords | On BASS AUTO, switch from **chords** to **+ kick**. The bass moves its attacks onto your kick hits. Try **+ fills** for a busier player. [Hear all three](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/kick.wav) |
| A bass riff | Choose **Follow bass** on Chord Pads. Compare a plain chord with a seventh over the same low note. [Try it](docs/manual/studio/ref-chord-play.md#follow--build-upwards-from-the-bass) |
| A chord progression | Play its chords in your own order and rhythm. Try a spare pad, repeat it with **AGAIN**, then use **NEXT** to come back. [Hear the detour](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/detour.wav) |
| A blank song | Open **IDEAS**. Slow a pattern down, listen once, then take the next turn yourself. [Learn a beat](docs/manual/studio/08-beat.md) |

## How the tracks work

A **template** gives the keys a job. A **preset** gives the notes a sound. For example, the MELODY template can play a flute, an organ or a synth lead. You can change the sound after recording. Two tracks can even have the same job.

Turn **ALGORITHM** to choose a track and tap **SCL** to move between three ways of playing.

| | CHORDS | BASS | MELODY | DRUMS |
|---|---|---|---|---|
| **PLAY** | Learn fingerings or play a chord with one key | See the current chord’s root | See chord tones inside the scale | Play and tune individual hits |
| **IDEAS** | Practise a progression | Copy a bassline | Answer a phrase | Follow the drum hits |
| **AUTO** | Cue song sections | Follow chords and kick | Trigger phrases | Switch between groove, fill and break |

You can play the melody yourself while the bass follows your chords. Record the parts you like, edit individual notes and knob movements, then arrange up to **16 sequences** of **1–8 bars** into a song. The FM-1 keeps **one song** across power cycles. Stop playback, release the keys and give it a few seconds to save before switching off.

## Studio or Learn?

| | **Studio** | **Learn** |
|---|---|---|
| Choose it for | Performing tracks and transforming samples | Learning an instrument, teaching or sharing it with a child |
| Tracks | 6 | 4 |
| Synths | Everything in Learn plus Juno, OberVave and Grain | Includes Mini, BS2, VA, Organ Wheel, Phase and Trio |
| Extras | Glitch, vocoder, scratch and sample silencing | Guided play, knob explanations and four games for children |
| Manual | [Studio chapters](docs/manual/studio/README.md) | [Learn chapters](docs/manual/learn/README.md) |

Both editions include Producer mode with PLAY, IDEAS, AUTO, recording, sequencing, sampling, Sound Edit and mixing.

### Playing with a child

![Unicorn Jump in Easy mode](docs/hub/card-learn.png)

**Learn includes four games for children.** Hold **HOME**, choose **Game** with **SELECT** and confirm with **HOME**. In [Unicorn Jump](docs/manual/learn/ref-game-unicorn.md), the unicorn waits at each fence. In Easy, any key makes it jump and plays the next note. In Key, the child looks for the lit key. A grown-up can even teach the unicorn a short tune for the child to play back.

Try [Hiru Damatxo](docs/manual/learn/ref-game-damatxo.md), [Aldapeko Sagarra](docs/manual/learn/ref-game-aldapa.md) or [the Night Train](docs/manual/learn/ref-game-train.md) next. **PLAY** gives a demonstration.

Adult beginners can go straight to [Guided](docs/manual/learn/ref-guided.md) for a first lesson, or open Producer and learn inside their own song. **Studio has no games.**

## Where to go next

- [Shape a sound](docs/manual/studio/06-edit.md), [arrange a song](docs/manual/studio/ref-seq-song.md) or [balance the mix](docs/manual/studio/ref-mixer.md).
- [Connect other instruments](docs/manual/studio/ref-midi.md) and record the FM-1’s stereo output over USB.
- [Compare 18 community firmwares](docs/CHOOSING-FIRMWARE.md) by what you want to play, record or practise.

## Try a build

This README describes the development branch. Check [Releases](https://github.com/ekhve/Doinua/releases) for published packages. If you have a Doinua `.fwsc` file, you can [try it in the browser](#play-it-in-the-browser) before changing your FM-1. To build a package yourself, follow the Linux instructions below.

The [Samples page](https://ekhve.github.io/Doinua/samples/) transfers sounds. A [web installer for firmware](https://github.com/ekhve/Doinua/issues/387) is still a proposal.

**Before changing firmware**, back up your work and check the [installation notes](#installing-on-a-real-fm-1). For a song you plan to open in both editions, use the first four tracks and sounds available in both.

## Inside the repository

| Path | What it is |
|---|---|
| `fm1kit/include/fm1kit.h` | **The platform API** (screen, text, lights, keys with velocity, the sound engines and drum kits, FX, music theory, the sequencer, a store that survives power-off, MIDI). Apps use this header and nothing else ([docs/PLATFORM.md](docs/PLATFORM.md), also the decision log D-001 onwards) |
| `fm1kit/src/` | `device.c` (the FM-1, on felucca-bsp), `host.c` (PC simulator), and the portable rest: `synth.c`, `drums.c`, `engines.c`, the ported engines (`fmini/`, `juno/`, `bs2/`, `obervave/`, `coralflower/`), `music.c`, `seq.c`, `store.c`, `midi.c`, `gfx.c`, `image.c` |
| `apps/companion/` | **The product firmware**: the track templates, recording, the sequencer, Sound Edit and FX, the drums, the guided mode and the games |
| `apps/hello/` | The first test app: plays the keys, names the note, lights the scale |
| `factory/` | The gates: `check.sh` runs all of them; `run.py` (scenarios), `safety.py`, `cpu.py`, `usb_midi.py`, `unit/`, `oracle/` (music theory vs Sketchpad), `scenarios/`, `approved/` (screens the owner signed off) |
| `docs/` | The manual; requirements (`R-nnn`), stories (`ST-nn`), use cases (`UC-nn`), hazards, architecture; `labs/` (the browser labs each screen is built from, D-084); `concepts/` (the product concepts) |
| `features/` | Behaviour scenarios in Gherkin |
| `tools/` | `setup.sh` (toolchain, SDK files, emulator), `build.py`, generators (fonts, tables, images, engines) |
| `third_party/` | Pinned submodules: [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0), [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT), [fm1-emu](https://github.com/joakimeriksson/fm1-emu) (MIT, with the factory patch in `factory/patches/`) |

## Build from source on Linux x86-64

```sh
git clone --recurse-submodules https://github.com/ekhve/Doinua && cd Doinua
tools/setup.sh                 # JieLi toolchain, 3 SDK files, Python packages, the emulator (~2 min)
factory/check.sh               # every build (Studio, Learn, hello) + every gate, about an hour
factory/check.sh --changed     # only what this branch's changes need (docs/VERIFICATION.md, D-249)
```

Outputs:
- `build/companion/Doinua-Studio-<rev>.fwsc` and `build/companion-learn/Doinua-Learn-<rev>.fwsc`: the packages an FM-1
  installs, one per variant (D-248, D-250): **Studio** for producers (no games or lessons), **Learn** for children and
  new players (the games, the lessons, guided play). The same bytes as `companion.fwsc` and `companion-learn.fwsc`,
  which the gates test.
- `build/companion/app-host`: the PC simulator.
- `work/factory/`: screens, audio and results.

Try the app on the PC:

```sh
mkdir -p work/try && build/companion/app-host --ms 3000 --keys '1000:C4@100,1800:C4^' --out work/try --snap 1500
```

## Play it in the browser

Open [fm1-emu](https://joakimeriksson.github.io/fm1-emu/), choose **Open .fwsc…** and select a Studio or Learn package. You can also drop the file onto the synth. The emulator runs the firmware with its screen, controls and audio.

## Installing on a real FM-1

Switching firmware can overwrite songs and presets stored on the device. Read the [storage notes](docs/manual/studio/ref-song-kept.md) and check the release instructions for your build.

1. Back up your FM-1, and have a way back to stock firmware: [Felucca's web installer](https://hugelton.github.io/Felucca/)
   has "Return to official V15", and there are rescue tools if an install fails.
2. Install with felucca-bsp's installer: `python3 third_party/felucca-bsp/tools/fm1_install.py build/companion/Doinua-Studio-<rev>.fwsc` (or Learn's)
   (needs `pip install mido python-rtmidi`).
3. If it doesn't start, it drops into update mode after two failed boots. Holding **OCT- and OCT+ for 5 s**
   also enters update mode at any time.

## The factory, in one paragraph

A behaviour is written down as a **scenario** (`factory/scenarios/*.json`): key presses with times,
then checks on what comes out (pitch in cents, silence, which key lights are off, dim, on or breathing, and screens).
`factory/run.py` plays each scenario twice: on the **PC simulator**, which takes milliseconds, and on
the **real firmware in the emulator**, at about 8× real time. The two screens must match pixel for pixel.
`factory/safety.py` checks that every build can still be updated over USB. `factory/oracle/` checks the music
theory against [Sketchpad](https://github.com/ekhve/sketchpad)'s tested JavaScript.
`factory/cpu.py` keeps every sound under 80 % of the FM-1's CPU, and the build stays under 90 % of the app's flash.
The owner does three things: approves the spec, approves the screens (in the conversation; the agent runs the
**Approve screens** workflow, D-123), and tries it on the FM-1.

## Licence

The selected OberVave factory programs in `fm1kit/src/obervave/bank.h` come from [OberVave 3.5.2](https://github.com/zvenson/obervave/tree/a1f660c), GPL-3.0-only.
The CoralFlower VA engine and nine selected factory patches in `fm1kit/src/coralflower/` come from [CoralFlower](https://github.com/FicusFicusov/CoralFlower/tree/46790b9), GPL-3.0-only.

GPL-3.0-only (`LICENSE`). `fm1kit/src/device.c` and `fm1kit/app.ld` are derived from felucca-bsp, so
they stay MPL-2.0. The Inter Tight font is SIL OFL 1.1 (`assets/fonts/OFL.txt`). The FMini engine (`fm1kit/src/fmini/`) is fmini-1's (GPL-3.0-only, https://github.com/ruppert/fmini-1), ported (D-086); three FMini sounds (TAURUS PEDAL, DUO LEAD, TRIBE) are our own, after Marcus Padrini's sounds in AMBER37 (https://github.com/4t59m4f784-creator/AMBER37), matched to its Sub 37 recordings (D-344). The Juno-106 engine (`fm1kit/src/juno/`) is FM-106's (GPL-3.0-only, https://github.com/PatttF/fm-106), ported (D-090). The selected Bass Something 2 patch data (`fm1kit/src/bs2/`) comes from John Brown’s MPL-2.0 factory bank (https://github.com/imijes/bass-something-2, 4c8a82f). Each package carries
three unmodified JieLi SDK files (Apache-2.0, `LICENSES/`). This is an independent project, not made
or endorsed by M-VAVE or Hügelton Instruments.

## Published

This repository starts from one commit: the work up to 2026-11-22, without its earlier history (which held the
owner's private requirements method, removed in D-058). The decisions behind everything are in `docs/PLATFORM.md`
(D-001 onwards); the licences of what it includes are under "Licence" above and in `LICENSES/`.
