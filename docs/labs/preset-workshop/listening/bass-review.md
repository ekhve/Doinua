# Bass listening test

[Download Bass.html](https://github.com/ekhve/Doinua/raw/refs/heads/codex-match-mvp/docs/labs/preset-workshop/listening/Bass.html) and open it in a recent Chrome browser. Start quietly. Use headphones that reproduce low bass well.

1. Choose one of the seven original [Bass Something 2 auditions](../../../audition/bs2/README.md). The first play fetches that clip from the public Doinua archive. You can also open a local copy of the same OGG.
2. **Reference → A** plays three short excerpts from the original recording followed by the same keys on patch A. **Reference → B** repeats the test with patch B. Listen for body, attack and changes across pitches.
3. Pick A, B, a tie or neither. **Reveal patches** shows which was the untouched factory sound and which was tuned on the first note. Note the revealed patch type with your vote because the page randomizes the order each time you open it.
4. Download the patch you prefer and import the JSON into the [preset workshop](https://ekhve.github.io/Doinua/presets/). Try different keys and longer holds before deciding.

## What this checks

These are existing recordings of the original firmware, including its effects and OGG compression. They test how our port matches its source. They cannot establish how well Doinua reproduces an instrument from a different family.

The test follows [the 96 BPM bass audition](../../../../tools/audition/phrases.py). It takes the first 440 ms of A1, then 260 ms each from A2 and C2. These are the keys played. The oscillators can sound one or more octaves lower. The clips end ahead of the next strike and do not test release tails or sustained modulation.

The workshop searches all 262 pitched starting sounds on A1. One candidate is the best result after the workshop's single-note parameter search. The other is the unedited preset with the lowest average distance across all three keys from the five leading factory candidates on A1. The shortlist may contain several patches from the same engine. The extra notes help select the factory candidate, so the three-note score is a selection metric, not an independent test of generalization.

The page renders both patches locally with the workshop's embedded Studio engine. The audition notes are peak-matched and faded at the edges. The page never writes audio or data to the FM-1. No source audio is embedded.

Run `node docs/labs/preset-workshop/bass_test.mjs` with FFmpeg on the path. Use `--write` to rebuild the page with the current workshop's engine and search results.

## Results

The opening note ranked the original patch first for six of the seven recordings. Station Bass placed second after Bassline. The three-note pass recovered all seven source presets from the shortlists.

| Source | Factory, three keys | Tuned on A1, tested on three keys |
|---|---:|---:|
| Dub Plate | 5.68 | 5.87 |
| Station Bass | 4.18 | 4.48 |
| Acid Slide | 4.31 | 4.50 |
| Fm Growl | 4.05 | 4.02 |
| Wobble Dub | 3.91 | 3.39 |
| Sync Punch | 2.02 | 2.57 |
| Grit Bass | 1.81 | 1.76 |

Lower scores indicate a closer measured match. Small differences may be inaudible. A1 tuning starts from the single-note search result, so for Station Bass the tuned patch starts from Bassline.

[Preview the listening page](bass-review.png)
