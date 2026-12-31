# Listening test with outside instruments

[Preview the player](nsynth-review.png)

[Download the NSynth comparison](https://github.com/ekhve/Doinua/raw/refs/heads/codex-match-mvp/docs/labs/preset-workshop/listening/NSynth.html) and open it in a recent Chrome browser. Start quietly.

1. Choose an instrument and listen to **Reference → A** and **Reference → B** on the middle key. The recording plays first. The Doinua sound follows a short pause.
2. Repeat on **Low** and **High**. The order stays fixed for that instrument until you reload. Listen for changes in pitch, attack, sustain and release.
3. Pick A, B, a tie or neither. **Reveal patches** shows which was the untouched factory sound and which was tuned. Download either JSON to play in the [workshop](https://ekhve.github.io/Doinua/presets/).

## What was measured

The matcher searched 262 pitched starting sounds on the middle key. It refined candidates from the three leading engines. The low and high notes were held out until after selection. Both competitors were rendered with Doinua Studio's synth in WebAssembly at velocity 100, with ARP disabled. As in the workshop, scores use the first 65,536 samples after onset at 44.1 kHz (about 1.49 seconds). Listening covers the full four seconds, including the key release after three seconds. The score therefore misses some long-term modulation and release differences.

All numbers are distances. Smaller means a closer fit to the measured features. They are not percentages or listening votes. The NSynth recordings are sampled at 16 kHz, so very high frequencies on the FM-1 may count against the match.

| Instrument ID | MIDI keys | Factory, low / middle / high | Tuned, low / middle / high |
|---|---|---|---|
| bass_electronic_025 | 40, 47, 52 | 6.49 / 4.86 / 4.27 | 9.77 / 3.41 / 6.53 |
| bass_synthetic_009 | 36, 42, 54 | 5.12 / 5.91 / 10.59 | 4.32 / 4.47 / 6.77 |
| bass_synthetic_068 | 40, 45, 48 | 6.18 / 4.45 / 5.37 | 4.33 / 2.69 / 3.35 |
| keyboard_electronic_001 | 52, 57, 65 | 6.52 / 5.98 / 8.96 | 6.11 / 4.45 / 8.92 |
| guitar_acoustic_010 | 50, 60, 69 | 6.09 / 3.58 / 4.09 | 5.72 / 2.53 / 3.12 |
| reed_acoustic_018 | 55, 61, 66 | 11.23 / 6.31 / 7.34 | 9.27 / 3.58 / 9.65 |

The reed deserves special attention. A strong fourth harmonic dominates its middle note. The tuned patch also has a strong fourth harmonic but a much weaker fundamental, which can make it sound too high. The keyboard's exact model is unknown.

## Source and reproduction

Isolated notes from the [NSynth test split](https://magenta.tensorflow.org/datasets/nsynth) by Google Inc., [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The player loads the selected WAV on demand from [DaveLoay's mirror](https://huggingface.co/datasets/DaveLoay/Nsynth_Test_Split_Tango_Format/tree/95783153b559f5de41331cb28a358f3acb0ecdb3/audio). All 18 files were verified byte-for-byte against Google's test archive. Playback resamples, normalizes peaks and fades the edges. No reference WAVs are stored in the repository.

With Node and FFmpeg, extract the [official test archive](https://storage.googleapis.com/download.magenta.tensorflow.org/datasets/nsynth/nsynth-test.jsonwav.tar.gz) outside the checkout. Run `node docs/labs/preset-workshop/nsynth_test.mjs /path/to/nsynth-test/audio --write` to rebuild the page. Omit `--write` to run the comparisons alone.
