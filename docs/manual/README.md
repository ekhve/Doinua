# The manual's source

The user manual is written here, one file a chapter, and built into two editions:

- [`docs/MANUAL-STUDIO.md`](../MANUAL-STUDIO.md): Doinua Studio
- [`docs/MANUAL-LEARN.md`](../MANUAL-LEARN.md): Doinua Learn

**Edit a chapter, then:**

    python3 tools/manual_shots.py      # the pictures (only when a shot or a screen changed; ID ... for some)
    python3 tools/manual.py            # the two editions
    python3 tools/manual.py --check    # both up to date, every picture made

- **Order:** `manual.json` lists the parts and chapters. A chapter only one edition has says `"editions": ["learn"]`.
- **Text for one edition** goes between `<!-- studio -->` and `<!-- /studio -->` (or `learn`). `{{EDITION}}` becomes
  Studio or Learn.
- **Pictures** are made by the firmware: each is a shot in `shots.json` (a key script, a moment, a title), run on the
  host simulator by `tools/manual_shots.py` into `img/<id>.png`, a 1280×720 scene: the screen at twice its size, what
  was pressed in yellow, and the keyboard's lights. Write them as `![what it shows](img/<id>.png)`. After a screen
  changes, run the shots again and look at them.
- **Style (#287):** each section opens with a **Scene**: one or two sentences you could say over the picture in a
  video, then the picture, then numbered steps that each name one control. Plain words, for a ten-year-old and their
  grown-up. A "Try this" is something to play.

## Filming the first song

Use [Your first song in ten minutes](04-first-song.md) as a single performance. The eight captures in
`shots.json` starting with `lesson-` replay the same song from an empty device. Use the Learn version of a picture
where it exists. Each **Scene** is a line to say aloud. Give the sound a turn before explaining the next control.

| Picture | Show | Leave room to hear |
|---|---|---|
| count | The REC cards, then a finger pressing F3 on the last click | Four clicks without speech |
| beat | Lift the hand and let the red dot go out | A full bar with nobody touching the keys |
| pads | Alternate between C4 and A4, holding each for four beats | The same beat under two chords |
| follow | Keep both hands in view, clear of the keys | The bass moving from C to A |
| note | Show the green E, wait for the next chord and play E again | Sing E, then match it on the keyboard |
| copy | Hold F3 while tapping G3. Release both, then tap G3 alone | Pause here so the viewer can copy the gesture |
| order | Point along the empty melody row in block 1 and the coloured row in block 2 | Ask when the melody will enter. Wait for an answer |
| show | Start on block 1, then open Vibe | All four bars without speech, about 11 seconds at 90 BPM |

For a shorter clip, start with the question over the order picture, play the four bars, then show how the second
block got its own tune. Leave the first pass in so the listener can hear what changed.
