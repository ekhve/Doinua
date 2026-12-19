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
| `bass-lab.html` | BASS: SPEED, PLUS, ideas | ST-84 |
| `melody-lab.html` | MELODY | ST-26..29 |
| `drum-lab.html` | DRUMS: kits, styles, FEEL, ghosts | D-053..D-056 |
| `arp-lab.html` | ARP on every track | D-088 |
| `sequencer-drums-mock.html` | Drums in the sequencer: the IDEAS piano with sample dots, STEPS lights, navigation (tap and hold SEQ) | a mock-up (2026-12-13) |
| `sequencer-lab.html`, `sequencer-study.html` | Version 4: TRACK (piano or the DRUMS PLAY rows), STEPS (zoomed; the kit with sample dots), SEQUENCE, SONG; a MOTION lane under the notes | D-081..D-083; version 4 from the owner's answers (2026-12-13) |
| `drums-play-mock.html` | DRUMS PLAY as an instrument: a standard kit (the sound big, the IDEAS and AUTO piano) and the SAMPLE kit (SLICE n, the TAKE with its slices); K1 LEVEL, K2 TUNE, K3 DECAY, K4 REVERB | the owner's proposal (2026-12-14), story #216 (Codex) |
| `sound-browser-lab.html` | the Sound Browser | D-087 |
| `kursaal-lab.html` (+ `kursaal-bg-32.png`, the owner's sketch) | Vibe: the Kursaal scene lit by the music: the doors (track, MIX), patterns by feeling, lamps, windows, water, bus, sky, moon, chord in the stars, knob in the water, SCENE ONLY | v13, played with the owner 2026-12-06, issue #94: ST-107 (D-191) |
| `mixer-lab.html` | MIX on GLO: TRACK, VOLUMES, CUSTOM (EDIT + knob assigns), dB with meter, pan, mute/solo (hold), keys mixer or play (SELECT), PLAY and REC, three songs | v5, issue #53: three stories (basic mixer, PAN, the sound's parameters) |
| `sound-edit-lab.html` | sound editing and FX pages (v3: OSC FILTER ENV LFO MOD; FX PERFORM DELAY REVERB DIRT) | **next** (D-072 navigation) |
| `sampler-lab.html` | the sampler | v11: the DRUMS track as a mini MPC: sampler, kit and pad FX, ENV (16 levels, notes, chords pads), HOLD key; D-121, issue #22 |
| `beat-guide-lab.html`, `guide-lab.html`, `guide-screens.html` | guided lessons | D-07x guided mode, lesson 1 built |
| `controls-map.html` | every screen, button and way out | audit |
| `unicorn-lab.html`, `train-*.html`, `damatxo-lab.html`, `aldapa-lab.html` | the games | built (the owner found the unicorn and train sounds too strident) |
| `visual-lab.html`, `stillworlds-lab.html`, `stillworlds-studies.html` | the "just play" visual mode | later (Donostia bay; the Kursaal from the María Cristina bridge) |

Not here: the sound audition page (171 MB of recordings, too big for the repo). The owner's 208 picks from it are
`assets/sounds/browser.json`; the recording tools are `tools/audition/`.

## Progression library

In Chord Lab, choose a key and narrow the 120 progressions by genre, mood,
complexity or length. **Hear loop** auditions one pass. **Use on pads**
switches to PLAY and assigns the ordered chords to the white keys. An
asterisk flags a chord with tones outside the current major or natural
minor scale. Complexity counts distinct pitch classes in the largest
chord. Mood is an editorial suggestion. Scale choice is for audition only.

The [catalogue](chord-catalogue.md) lists the lab IDs. The four source
options (None, Mine and the two Follow modes) keep their slots outside
the browser. Preserve these indices when adding to the catalogue.

For the 29-scale comparison use Sketchpad's `codex-doinua-library` branch.
Its `progressions.json` contains the reference score. Sketchpad's original
17-scale library lacks that file. Check for drift before regenerating it.
Run these commands from Doinua's root with the checkouts side by side.

```sh
node --test docs/labs/chord-library.test.cjs
node docs/labs/chord-catalogue.cjs ../Sketchpad
```

To inspect a candidate export without overwriting the reference, run
`node docs/labs/chord-catalogue.cjs --export`. The check compares the 29 scale definitions and Sketchpad's 18
eight-pad sets. There is no network dependency at playback time.

### Storage experiment for #263

The compact score test encodes IDs 52–123 in 911 bytes including names,
group offsets and step boundaries. It decodes each ID independently and
checks the resulting notes and labels in 24 keys. The first 52 entries
retain their existing representation. The experiment measures the table
alone. Measure the linked firmware with the decoder and browser in both
builds before adopting it. The lab IDs are independent of song storage.

On the #262 firmware at `e7022ae`, sharing the fourteen fixed chord shapes
cut Learn from 564,488 to 562,984 bytes. The existing 97% gate permits
564,117 bytes. That leaves 1,133 bytes, or just 222 after subtracting the
911-byte experimental table. This arithmetic excludes decoding, labels,
alignment and any wider step handling. It does not establish that the
library fits. Keep the 72 additions in the lab pending a measured build.

Run `node --test docs/labs/chord-pads.test.cjs docs/labs/chord-library.test.cjs`
for both the pad event tests and the catalogue tests. To compare the lab
with the firmware, choose F major and Pop I-V-vi-IV at 40 BPM with Rolled
feel. Play F3, G3, A3, AGAIN, NEXT and C4. The roots are F3, C4, D4, D4,
Bb3 and F4.
