# Sound match listening test

Start with **Choices**. Each file plays the reference once, then three candidates in rank order, with short silences. Note your favourite by ear before opening the ranking. “None” is a useful result.

**Range** plays three pairs, low to high. Each pair is the synthetic reference followed by the top match at the same key. All clips are peak-normalized. Use headphones for the bass. Import a patch into the [workshop](https://ekhve.github.io/Doinua/presets/) to play it. The comparison bypasses ARP.

| Reference | Choices | Range | Scores | Winner |
|---|---|---|---|---|
| Brass · noisy control | [Listen](brass-choices.wav) | [Listen](brass-range.wav) | [Ranking](brass.md) | [Patch](brass.json) |
| Bass · edited patch | [Listen](bass-choices.wav) | [Listen](bass-range.wav) | [Ranking](bass.md) | [Patch](bass.json) |
| Tine · independent FM | [Listen](tine-choices.wav) | [Listen](tine-range.wav) | [Ranking](tine.md) | [Patch](tine.json) |
| Reeds · detuned pair | [Listen](reed-choices.wav) | [Listen](reed-range.wav) | [Ranking](reed.md) | [Patch](reed.json) |

- **Brass** checks whether the workshop can recover a factory sound after gain reduction, silence and noise.
- **Bass** starts with Grit Bass and changes cutoff, resonance and decay. Listen for the length of the initial punch.
- **Tine** uses independent FM synthesis. Listen for the metallic strike fading into a softer body.
- **Reeds** uses two independently synthesized harmonic stacks 12 cents apart. Listen for shimmer and the short release.

These are generated tests. A small score means a closer fit to the measured features and is not a listening verdict. A poor result could be due to the ranking, the limited knob search or the sound engine itself.
