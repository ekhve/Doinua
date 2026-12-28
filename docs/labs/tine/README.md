# Tine · a blind listening lab for Doinua

[Download Tine.html](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/Tine.html) and open it in a browser. One offline file, no USB or firmware installation. Start at low volume.

![Doinua Tine listening room with five blind versions and a separate real Mark II reference](preview.png)

## First listen

1. In **Mark II**, try **Real Mark II**. Listen for the short attack, then the softer ring. These are isolated recordings of G2, G3 and E4.
2. Tap **A–E** to swap sounds at the same place in the loop. The letter keys also work. Use **Restart** to compare the first strike. Escape stops playback.
3. Switch to **Soft · hard · chord** to hear how the same model responds to velocity. Try **Musical phrase** for the workshop's two-bar sketches. All three tests keep the same letters within a round.
4. **Pick** the version you’d actually use. Repeat for Funk bass, Soul keys and Trap bell. Each round uses a different fixed order. **Save picks** before revealing for a blind text ballot, or after revealing for the names. The current clip is also downloadable as a WAV.

### Phone listening files

The MP3s use the same letters as the lab. Each plays A through E in order. Only the first file plays a real instrument before A. The gaps are intentional.

| Round | A starts | B | C | D | E |
|---|---:|---:|---:|---:|---:|
| [Real Mark II first, then three notes per version](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/reference.mp3) | 6.5 s | 13 s | 19.5 s | 26 s | 32.5 s |
| [Mark II chords](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/mark-ii.mp3) | 0 s | 7 s | 14 s | 21 s | 28 s |
| [Funk bass](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/funk-bass.mp3) | 0 s | 6 s | 12 s | 18 s | 24 s |
| [Soul keys](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/soul-keys.mp3) | 0 s | 8 s | 16 s | 24 s | 32 s |
| [Trap bell](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-lab/docs/labs/tine/trap-bell.mp3) | 0 s | 5 s | 10 s | 15 s | 20 s |

## What this experiment measures

Five original C prototypes use the same pitch, velocity, timing and dry mono mix. Each test matches the clips by K-weighted RMS over the whole passage and applies one common peak ceiling. Soft and accented hits retain their level differences. This is a comparison of these particular voicings. Operator count alone cannot predict a favourite.

Two operators make a body with a changing harmonic spectrum. Four add a separate ringing pair. Six add two more modulators. The simplified modal version sums damped vibrations through a nonlinear pickup. The hybrid blends a real attack into a phase-fitted, three-partial sustain. Bass and bell also use the Mark II attacks in the hybrid round to test how widely one tiny sample set could be reused. Only the Mark II round has a recorded reference. All musical phrases come from the existing [workshop sketches](../preset-workshop/phrases.js).

### Integration study for [#404](https://github.com/ekhve/Doinua/issues/404) and [#402](https://github.com/ekhve/Doinua/issues/402)

Isolated PI32v2 object text and read-only data, one method per compilation, including tone parameters. Compiled with the activated Doinua toolchain using the audio FPU flags. Each uses a host-supplied 1,025-entry sine table. The browser builds the same C into WebAssembly.

| Render kernel | Object bytes | Extra attack data |
|---|---:|---:|
| Two operators | 1,198 | 0 |
| Four operators | 1,336 | 0 |
| Six operators | 1,328 | 0 |
| Modal pickup | 1,116 | 0 |
| Hybrid | 1,212 | 9,216 bytes PCM + 96 bytes fit parameters |

These figures exclude the linker, shared utilities, voice management, presets, UI, FX and storage. The six-operator voice has a fixed routing. It does not implement a DX7 editor or patch format. The compiler can fold branches differently across configurations. A small object does not establish a low CPU cost. State is local to a full-note render, so zero BSS in this probe does not mean zero working RAM.

The next experiment after listening is a persistent 32-frame voice for the preferred sound, with four simultaneous notes, repeated chord changes and a drum backing. Measure the linked deltas, voice stealing, release, stack, CPU and peak levels under the existing gates. If the hybrid wins, compare a compressed or externally loaded attack bank before considering a dedicated keys variant. No changes to Studio or Learn are included.

## Samples and attribution

Adapted from **tim.kahn**'s [C_S Fender Rhodes Mark II](https://freesound.org/people/tim.kahn/packs/3957/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The recordings are individual notes from a Rhodes Mark II 73 Stage Piano recorded from the harp through a Bellari preamp. The Freesound high-quality Ogg previews are resampled to mono 16 kHz, trimmed, level matched and faded for the reference. The hybrid uses up to 96 ms of PCM per key zone with pitch shifting, crossfading and synthetic sustain. Keep this credit with shared audio.

| Original | Measured pitch near the splice | Lab note |
|---|---:|---|
| [G1, 65762](https://freesound.org/people/tim.kahn/sounds/65762/) | 98.1 Hz | G2 |
| [G2, 65730](https://freesound.org/people/tim.kahn/sounds/65730/) | 196.3 Hz | G3 |
| [E3aif, 65726](https://freesound.org/people/tim.kahn/sounds/65726/) | 330.6 Hz | E4 |

## Reproduce

From this directory, the checked-in HTML is sufficient for the tests. Rebuilding requires Python with NumPy and SciPy, ffmpeg, clang with wasm32 and wasm-ld. Set CLANG and WASM_LD if needed. The browser test uses Python Playwright and Chromium. The size probe requires Doinua's activated JieLi compiler.

```sh
mkdir -p /tmp/tine-sources
for id in 65762 65730 65726; do
  curl -fLsS "https://cdn.freesound.org/previews/65/${id}_7037-hq.ogg" -o "/tmp/tine-sources/$id.ogg"
done
python3 pack.py /tmp/tine-sources
node demos.mjs --test
node demos.mjs
python3 browser_test.py
sh probe.sh
```
