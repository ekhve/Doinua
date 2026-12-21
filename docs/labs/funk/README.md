# Funk · two melody sketches

The [Doinua style notes](https://github.com/ekhve/Doinua/blob/main/docs/concepts/v0.4/STYLES.md) suggest these two progressions. Both clips start with four bars of keys, bass and drums in C major. The second pass adds an original lead. These are synthesized listening sketches. The [Chromeo breakdown](https://youtube.com/shorts/EebtbrYYocU) has yet to be verified.

| Listen | Tempo | One chord per bar | Lead enters |
|---|---|---|---|
| [Sidewalk](Sidewalk.wav?raw=true) | 114 BPM | Fmaj7 → G → Em7 → Am7 | 0:08.42 |
| [Switchback](Switchback.wav?raw=true) | 106 BPM | Am7 → Dm7 → Em7 → Fmaj7 | 0:09.06 |

**Sidewalk** starts just after the beat. The first three bars repeat a short rising figure and change the landing note. The answer comes in on beat one of the Am7 bar.

**Switchback** starts with a low A and its octave. The bass replies in the gaps. The last bar leaves the octave pattern and leans on E, the major seventh of Fmaj7.

The [score and renderer](render.py) contain the voicings, bass, drum patterns and lead notes. Run `python3 render.py` with NumPy installed to recreate the WAVs. These sketches are separate from the 120 progressions in #267.
