# Tine Keys · four voices, sixteen patches

[Download the offline instrument](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/Keys.html) · [Phone layout](phone.png)

![Stage 73 with a minor seventh held](preview.png)

Open the downloaded HTML in a browser. Start quietly. Choose **Stage 73**, engage **Minor 7** and hold a key. Compare **Velvet** at soft and hard velocities. Switch to **Suitcase**, start the chords loop, then open **Motion** and adjust tremolo. Try **Pocket** against **Round Sub** over the same bass part. Selecting a preset restarts the matching loop. Playing a key takes over from the loop. Escape silences it. No USB, saving or flashing.

- **Tone** controls brightness. **Bite** controls the attack harmonics. **Decay** controls the held body. **Tail** controls release.
- **Touch** remaps the next strike's velocity. **Trem** sets tremolo depth. **Rate** changes its speed. **Drive** adds soft saturation. The dial changes are smoothed while playing.

## Reed and piano listening test

[Play the four new sounds](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/reed-piano.mp3) over the same chords, seven seconds each.

| Start | Patch | What to listen for |
|---|---|---|
| 0 s | 13 · Reed 200 | Play softly, then dig in for the Wurli-style bark. |
| 7 s | 14 · Reed Room | Turn Trem down to hear the dry reed under the pulse. |
| 14 s | 15 · Tape Piano | Listen for a hammer strike and a short body for rhythmic comping. |
| 21 s | 16 · Felt Room | Hold a chord. Does the synthetic tail stay convincing? |

The reeds use the existing four-operator engine. The piano blends three grand piano strikes into a three-harmonic sustain. There is no pedal or sympathetic resonance model. The attacks use [Salamander Grand Piano V2 by Alexander Holm](https://github.com/Tonejs/audio/tree/master/salamander), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). The lab crops A2, A3 and A4 to 96 ms, converts them to mono at 16 kHz, normalizes each strike, fits the partials and stores 8-bit PCM in the device experiment. To regenerate piano.json, run `python3 piano.py /path/to/salamander` with those three MP3s.

## Phone listening

| Demo | Order |
|---|---|
| [Keys, 7 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/keys.mp3) | Stage 73, Velvet, Suitcase, Back Room, Soft Reed, After Hours |
| [Bass, 6 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/bass.mp3) | Pocket, Flat Mute, Round Sub, Rubber |
| [Plucks, 6 seconds each](https://github.com/ekhve/Doinua/raw/refs/heads/codex-tine-keys/docs/labs/tine/keys/plucks.mp3) | Dry Clav, Felt |

The first, third and fourth keys use real Mark II attacks. The others use two or four FM operators. The bass patches are synthetic. Same original Doinua workshop phrases as the blind lab. The three attack zones are derived from [tim.kahn’s Mark II recordings](https://freesound.org/people/tim.kahn/packs/3957/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), cropped to 96 ms, resampled, quantized to signed 8-bit PCM and blended into a fitted harmonic tail. [Source files and attribution](../README.md#samples-and-attribution).

## Studio experiment

![Emulator snapshots of both prototype Sound Edit pages](screens.png)

The experiment uses the same C voice code for the browser and the pinned device compiler. A temporary copy of Studio adds one four-note engine, 32-frame rendering, six attacks (9,216 bytes), sixteen patch definitions, names, PRESETS navigation, key handling, two EDIT pages, eight dial handlers and the existing dial graphics. The executable is only for the emulator. These are unapproved design studies. Production firmware stays untouched.

| Linked build on main 2776731f | Image | Static RAM | Pool |
|---|---:|---:|---:|
| Stock Studio | 559,584 B | 97,172 B | 343,656 B |
| Original 12 patches | 568,160 B | 97,688 B | 343,656 B |
| Add two reed presets | 568,324 B | 97,688 B | 343,656 B |
| Add two hybrid pianos | 573,272 B | 97,688 B | 343,656 B |
| Remaining under current limits | 5,384 B | 616 B | 408 B |

The two reeds add 164 bytes. The two pianos together add another 4,948 bytes. The 12 and 14 patch trials use the original voice code at 3ccef228. Each trial includes both Sound Edit pages.

The net difference includes compiler layout and shared code. This uses a temporary EDIT shortcut and mixes after Studio's output. Final browser routing, per-track instances, sequencer integration, CPU admission, FX sends, USER storage, preset transfer and stack margin need separate measurements. Do not multiply this single-part result into a multi-track promise.

The strict emulator measured 14 entire audio periods with USB attached. Idle on the page ran at 26.70 million interrupt instructions/s. Four held voices measured 44.78 M for Velvet, 50.95 M for Stage 73, 51.84 M for Soft Reed, 51.83 M for Reed 200 and 50.96 M for Tape Piano. The Soft Reed chord plus the factory mixed workload’s MIDI bass, melody and hat events measured 64.06 M. These spot checks do not replace the full production CPU sweeps.

## Reproduce

From the repository root with the pinned environment activated, run `python3 tools/build.py companion`. From this folder run `python3 build.py` (set CLANG and WASM_LD for wasm32), `node check.mjs --audio` (ffmpeg), `python3 browser_test.py` (Playwright and Chromium), and `python3 measure.py` (factory emulator). The last command builds and tests a temporary copy and saves panel images under build/tine. The lab reads the Mark II samples directly from the first lab's offline bundle.
