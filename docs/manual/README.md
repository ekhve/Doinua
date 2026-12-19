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
