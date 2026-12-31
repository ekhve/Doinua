# The labs

Interactive HTML mock-ups the owner tried and shaped. **A lab is the contract for its screen** (D-084, CLAUDE.md
rule 10): the firmware draws a screen as its lab does (layout, names, places, colours, messages); only what the FM-1
cannot do differs, and each difference is listed in the PR. Open a file in a browser; each is one self-contained page.
These are the latest versions, and the ones the owner worked with: no newer owner-approved version exists elsewhere
(the Sound Browser lab of 2026-11-21, approved for D-087; the Sound Edit Lab v3 of 2026-11-18, whose navigation the
owner approved in D-072). Older drafts were not kept.

| Lab | What it shapes | In the firmware |
|---|---|---|
| `fm1-companion-sim.html` | the companion as a whole (early simulator) | the app's frame |
| `track-modes.html` | the four tracks and their modes | ST-36 |
| `chord-lab.html` | CHORDS: help ladder, pads, IDEAS, AUTO | ST-79..83 |
| `bass-lab.html` | BASS: SPEED, PLUS, ideas; version 2 (2026-12-20): AUTO grooves with the drums (FOLLOW + kick, + fills) | ST-84; the groove: to approve |
| `melody-lab.html` | MELODY | ST-26..29 |
| `drum-lab.html` | DRUMS: kits, styles, FEEL, ghosts | D-053..D-056 |
| `arp-lab.html` | ARP on every track | D-088 |
| `sequencer-drums-mock.html` | Drums in the sequencer: the IDEAS piano with sample dots, STEPS lights, navigation (tap and hold SEQ) | a mock-up (2026-12-13) |
| `sequencer-lab.html`, `sequencer-study.html` | Version 4: TRACK (piano or the DRUMS PLAY rows), STEPS (zoomed; the kit with sample dots), SEQUENCE, SONG; a MOTION lane under the notes | D-081..D-083; version 4 from the owner's answers (2026-12-13) |
| `drums-play-mock.html` | DRUMS PLAY as an instrument: a standard kit (the sound big, the IDEAS and AUTO piano) and the SAMPLE kit (SLICE n, the TAKE with its slices); K1 LEVEL, K2 TUNE, K3 DECAY, K4 REVERB | the owner's proposal (2026-12-14), story #216 (Codex) |
| `sound-browser-lab.html` | the Sound Browser | D-087 |
| `kursaal-lab.html` (+ `kursaal-bg-32.png`, the owner's sketch) | Vibe: the Kursaal scene lit by the music: the doors (track, MIX), patterns by feeling, lamps, windows, water, bus, sky, moon, chord in the stars, knob in the water, SCENE ONLY | v13, played with the owner 2026-12-06, issue #94: ST-107 (D-191) |
| `mixer-lab.html` | MIX on GLO: TRACK, VOLUMES, CUSTOM (EDIT + knob assigns), dB with meter, pan, mute/solo (hold), keys mixer or play (SELECT), PLAY and REC, three songs | v5, issue #53: three stories (basic mixer, PAN, the sound's parameters) |
| `vocoder-lab.html` | VOCODER, the sixth FX page (v5, 2026-12-22: CHOP and PLAY NEXT, #313): a voice (the owner's "Listen to the Music", "baby baby", a file or the mic) sung by a synth; the FM-1 page's VOICE and TONE views; lab-only CARRIER, CHORD, DELAY, REVERB and presets; FOLLOW sings the voice over a chord progression | D-319, #310 (Studio) |
| `scratch-lab.html` | SCRATCH, the seventh FX page (v6, 2026-12-22: the vinyl fills the screen while you play, D-323): a boom-bap beat and a turntable; the baby scratch's five levels, CALL, CHIRP, TRANSFORMER, FLARE, TEAR and STAB, SWING and HUMAN, a HAND key and the PLATTER; the FM-1 screen. Its record is our own AHHH (made in the page) or a file you load: the recordings it was tried with are not in the repo (copyright, personal) | D-321, #314 (Studio) |
| `silence-lab.html` | SILENCE, drum EDIT's page after TRIM (v2, 2026-12-21): a sample's part made silent with fades; K1 FROM and K2 TO 5 ms a click with a zoom on the edge, K3 FADE, K4 the pauses found, SELECT asks; a made-up voice (load your own recording to try it), a noise slider | D-320, #315 (Studio) |
| `sample-toys-lab.html` | Sampler ideas to try (v2, 2026-12-31): a kit from one sound, shuffle and new beats from a chop, beatbox to beat, hum a melody and move its notes; and AUTO and IDEAS naming each part's key and sound | AUTO and IDEAS: D-479; the toys: an experiment |
| `glitch-lab.html` | GLITCH, the fifth FX page (v4, 2026-12-20): PATTERN (16 steps, 14 named patterns then the dice, WHERE) and PLAY (16 held punch-ins); the black keys choose the tracks | D-313, #307 (Studio) |
| `sound-edit-lab.html` | sound editing and FX pages (v3: OSC FILTER ENV LFO MOD; FX PERFORM DELAY REVERB DIRT) | **next** (D-072 navigation) |
| `sampler-lab.html` | the sampler | v11: the DRUMS track as a mini MPC: sampler, kit and pad FX, ENV (16 levels, notes, chords pads), HOLD key; D-121, issue #22 |
| `beat-guide-lab.html`, `guide-lab.html`, `guide-screens.html` | guided lessons | D-07x guided mode, lesson 1 built |
| `controls-map.html` | every screen, button and way out | audit |
| `izar-lab.html` | Izar's flute (v3, 2026-12-31, a forest in ink and wash, the firefly a small light; v1 was Kiriki the hedgehog alone, in pixels): our own small wanderer in pencil and watercolour; a firefly sits on the next note, each right note paints more of a sketched forest; a song is taught with its rhythm, PLAY sings it, the child follows; two wrong in a row bring a joke | a proposal for a fifth game, nothing built |
| `unicorn-lab.html`, `train-*.html`, `damatxo-lab.html`, `aldapa-lab.html` | the games | built (the owner found the unicorn and train sounds too strident) |
| `visual-lab.html`, `stillworlds-lab.html`, `stillworlds-studies.html` | the "just play" visual mode | later (Donostia bay; the Kursaal from the María Cristina bridge) |

Not here: the sound audition page (171 MB of recordings, too big for the repo). The owner's 208 picks from it are
`assets/sounds/browser.json`; the recording tools are `tools/audition/`.

## Progression library

In Chord Lab, choose a key and narrow the 122 progressions by genre, mood,
complexity or length. **Hear loop** auditions one pass. **Use on pads**
switches to PLAY and places the distinct chords in first-occurrence order. An
asterisk flags a chord with tones outside the current major or natural
minor scale. Complexity counts distinct pitch classes in the largest
chord. Mood is an editorial suggestion. Scale choice is for audition only.

The [catalogue](chord-catalogue.md) lists the lab IDs. The four source
options (None, Mine and the two Follow modes) keep their slots outside
the browser. Preserve these indices when adding to the catalogue.

For the Chromeo examples, choose **Funk** in the browser. Play **Lift** in
E major and **Turn** in D major. On hardware turn PROGRESSION to the last
two entries, 125 and 126. F4 starts both and E5 jumps to the Bm7 turnaround
in Turn. The separate F#m7 and G accents are an arrangement option.
The earlier Funk lessons in IDEAS stay in their original order.

For the 29-scale comparison use Sketchpad's `codex-doinua-library` branch.
Its initial `progressions.json` contains 120 entries. The 122-entry candidate needs the updated export for the full check. Sketchpad's original
17-scale library lacks that file. Check for drift before regenerating it.
Run these commands from Doinua's root with the checkouts side by side.

```sh
node --test docs/labs/chord-library.test.cjs
node docs/labs/chord-catalogue.cjs ../Sketchpad
```

To inspect a candidate export without overwriting the reference, run
`node docs/labs/chord-catalogue.cjs --export`. The check compares the 29 scale definitions and Sketchpad's 18
eight-pad sets. There is no network dependency at playback time.

### Firmware and browser parity for #263

The firmware stores each step in one byte. Codes 0–76 encode degree and
colour. Codes 77–244 encode a shape and root offset. The first 52 selections
keep their IDs and the 72 additions occupy IDs 52–123. Funk Lift and Turn append IDs 124 and 125. The 939-byte
variable-length score remains a lab experiment. Firmware uses fixed rows
of up to eight steps for direct lookup. The scale audition stays in the lab.

After building companion, run `sh docs/labs/check-chord-firmware.sh`.
It compares all 14 white keys, the written steps and both NEXT registers
between the C mapper and the browser model across 122 progressions in 24
keys. For a listening check use F major and Pop I-V-vi-IV at 40 BPM with
Rolled feel. Play F3, G3, A3, AGAIN, NEXT and F4. The roots are F3, C4,
D4, D4, Bb3 and F4.
