# Doinua

**Start with the part you can play. Build the rest of the song around it.**

Doinua is an open-source firmware for the **M-VAVE FM-1**. Record a tune, a bassline, a beat or a few chords. The other tracks can use what you recorded to help you find the next part. You decide when to play by hand, when to follow the lights and when to let a pattern play.

*Doinua* is Basque for “melody”.

[Make your first song](docs/manual/studio/04-first-song.md) · [Explore the map](https://ekhve.github.io/Doinua/map/) · [Choose a manual](docs/manual/README.md) · [Compare FM-1 firmwares](docs/CHOOSING-FIRMWARE.md)

## What does that sound like?

Imagine you have a melody but no chords yet. Record a long **E** in C major. On **CHORDS → PLAY**, choose **Pads → Follow melody**. Press **NEXT** while E sounds. Try it again with **Mel 7**.

![The recorded E stays in place. The FM-1 shows Am7, with SELECT and the NEXT key highlighted.](docs/manual/img/play-guide3.png)

You just heard **C major** and **A minor seventh** under the same E. Sing the E through both. Which one would you put under the last word of a verse?

[Hear both chords under E](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/melody-note.wav) · [Try it step by step](docs/manual/studio/ref-chord-play.md#follow--put-two-chords-under-one-tune)

### Start somewhere else next time

| What you already have | What to try next |
|---|---|
| A drum loop and chords | On BASS AUTO, switch from **chords** to **+ kick**. The bass moves its attacks onto your kick hits. Try **+ fills** for a busier player. [Hear all three](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/kick.wav) |
| A bass riff | Choose **Follow bass** on Chord Pads. Compare a plain chord with a seventh over the same low note. [Try it](docs/manual/studio/ref-chord-play.md#follow--build-upwards-from-the-bass) |
| A chord progression | Play its chords in your own order and rhythm. Try a spare pad, repeat it with **AGAIN**, then use **NEXT** to come back. [Hear the detour](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/detour.wav) |
| A blank song | Open **IDEAS**. Slow a pattern down, listen once, then take the next turn yourself. [Learn a beat](docs/manual/studio/08-beat.md) |

## Why choose Doinua?

If you already use CoralFlower for chords, SLOOP for live sets or JAZZY for sounds, the familiar features are easy to spot. The reason to try Doinua is **how you can change your role from one track to the next**. Play the bass yourself. Let the chord track suggest harmony from that recording. Learn one of those shapes from the lights. Play the chord yourself when you’re ready.

If you prefer to generate a complete backing first, look at Pocket Band or COMPOSER. For detailed beat programming, compare r10.groove. [The firmware guide](docs/CHOOSING-FIRMWARE.md) walks through these choices, including what each project does well and Doinua’s limits.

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
| Choose it for | Making and performing tracks with the full sound library | Learning an instrument, teaching or sharing it with a child |
| Tracks | 6 | 4 |
| Pitched engines | 13, including Juno, OberVave and Grain | 10 |
| Extras | Glitch, vocoder, scratch and sample silencing | Guided play, knob explanations and four games for children |
| Manual | [Studio chapters](docs/manual/studio/README.md) | [Learn chapters](docs/manual/learn/README.md) |

Both editions include Producer mode with PLAY, IDEAS, AUTO, recording, sequencing, sampling, Sound Edit and mixing.

### Playing with a child

![Unicorn Jump in Easy mode](docs/hub/card-learn.png)

**The games are for kids and live in Learn.** Hold **HOME**, choose **Game** with **SELECT** and confirm with **HOME**. In [Unicorn Jump](docs/manual/learn/ref-game-unicorn.md), the unicorn waits at each fence. In Easy, any key makes it jump and plays the next note. In Key, the child looks for the lit key. A grown-up can even teach the unicorn a short tune for the child to play back.

Try [Hiru Damatxo](docs/manual/learn/ref-game-damatxo.md), [Aldapeko Sagarra](docs/manual/learn/ref-game-aldapa.md) or [the Night Train](docs/manual/learn/ref-game-train.md) next. **PLAY** gives a demonstration.

Adult beginners can go straight to [Guided](docs/manual/learn/ref-guided.md) for a first lesson, or open Producer and learn inside their own song. **Studio has no games.**

## Explore the instrument

- [Choose a sound by ear](docs/manual/studio/07-engines.md) and [shape it with the four knobs](docs/manual/studio/06-edit.md). Try a dry bass, a bright organ or a pad made from a recording.
- [Record, chop and play your own samples](docs/manual/studio/09-sample.md) over USB or resample Doinua’s output. Keep slices on keys in **MY KIT 1** or **MY KIT 2**.
- [Arrange a song](docs/manual/studio/ref-seq-song.md), [balance the mix](docs/manual/studio/ref-mixer.md) and [connect other instruments](docs/manual/studio/ref-midi.md).

## Try a build

This README describes the development branch. Check [Releases](https://github.com/ekhve/Doinua/releases) for published packages. If you have a Doinua `.fwsc` file, you can [try it in the browser](#play-it-in-the-browser) before changing your FM-1. To build a package yourself, follow the Linux instructions below.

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
