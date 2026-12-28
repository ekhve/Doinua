# Tine Keys · four voices, twelve patches

[Download the offline instrument](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/Keys.html) · [Phone layout](phone.png)

![Stage 73 with a minor seventh held](preview.png)

Open the downloaded HTML in a browser. Start quietly. Choose **Stage 73**, engage **Minor 7** and hold a key. Compare **Velvet** at soft and hard velocities. Switch to **Suitcase**, start the chords loop, then open **Motion** and adjust tremolo. Try **Pocket** against **Round Sub** over the same bass part. Selecting a preset restarts the matching loop. Playing a key takes over from the loop. Escape silences it. No USB, saving or flashing.

- **Tone** controls brightness. **Bite** controls the attack harmonics. **Decay** controls the held body. **Tail** controls release.
- **Touch** remaps the next strike's velocity. **Trem** sets tremolo depth. **Rate** changes its speed. **Drive** adds soft saturation. The dial changes are smoothed while playing.

## Phone listening

| Demo | Order |
|---|---|
| [Keys, 7 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/keys.mp3) | Stage 73, Velvet, Suitcase, Back Room, Soft Reed, After Hours |
| [Bass, 6 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/bass.mp3) | Pocket, Flat Mute, Round Sub, Rubber |
| [Plucks, 6 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/plucks.mp3) | Dry Clav, Felt |

The first, third and fourth keys use real Mark II attacks. The others use two or four FM operators. The bass patches are synthetic. Same original Doinua workshop phrases as the blind lab. The three attack zones are derived from [tim.kahn’s Mark II recordings](https://freesound.org/people/tim.kahn/packs/3957/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), cropped to 96 ms, resampled, quantized to signed 8-bit PCM and blended into a fitted harmonic tail. [Source files and attribution](../README.md#samples-and-attribution).

## Studio experiment

![Emulator snapshots of both prototype Sound Edit pages](screens.png)

The experiment uses the same C voice code for the browser and the pinned device compiler. A temporary copy of Studio adds one four-note engine, 32-frame rendering, three attacks (4,608 bytes), twelve patch definitions, names, PRESETS navigation, key handling, two EDIT pages, eight dial handlers and the existing dial graphics. The executable is only for the emulator. These are unapproved design studies. Production firmware stays untouched.

| Linked build on main 8cb372a9 | Image | Static RAM | Pool |
|---|---:|---:|---:|
| Stock Studio | 558,992 B | 97,172 B | 343,656 B |
| Studio with experiment | 567,600 B | 97,688 B | 343,656 B |
| Remaining under current limits | 11,056 B | 616 B | 408 B |

The net difference includes compiler layout and shared code. This uses a temporary EDIT shortcut and mixes after Studio's output. Final browser routing, per-track instances, sequencer integration, CPU admission, FX sends, USER storage, preset transfer and stack margin need separate measurements. Do not multiply this single-part result into a multi-track promise.

The strict emulator measured 14 entire audio periods with USB attached. Idle on the page ran at 26.70 million interrupt instructions/s. Four held voices measured 44.79 M for Velvet, 50.97 M for Stage 73 and 51.85 M for Soft Reed. The Soft Reed chord plus the factory mixed workload’s MIDI bass, melody and hat events measured 64.35 M. These spot checks do not replace the full production CPU sweeps.

## Reproduce

From the repository root with the pinned environment activated, run `python3 tools/build.py companion`. From this folder run `python3 build.py` (set CLANG and WASM_LD for wasm32), `node check.mjs --audio` (ffmpeg), `python3 browser_test.py` (Playwright and Chromium), and `python3 measure.py` (factory emulator). The last command builds and tests a temporary copy and saves panel images under build/tine. The lab reads the credited samples directly from the first lab's offline bundle.
