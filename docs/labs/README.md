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
| `glitch-lab.html` | GLITCH, the fifth FX page (v4, 2026-12-20): PATTERN (16 steps, 14 named patterns then the dice, WHERE) and PLAY (16 held punch-ins); the black keys choose the tracks | D-313, #307 (Studio) |
| `sound-edit-lab.html` | sound editing and FX pages (v3: OSC FILTER ENV LFO MOD; FX PERFORM DELAY REVERB DIRT) | **next** (D-072 navigation) |
| `sampler-lab.html` | the sampler | v11: the DRUMS track as a mini MPC: sampler, kit and pad FX, ENV (16 levels, notes, chords pads), HOLD key; D-121, issue #22 |
| `beat-guide-lab.html`, `guide-lab.html`, `guide-screens.html` | guided lessons | D-07x guided mode, lesson 1 built |
| `controls-map.html` | every screen, button and way out | audit |
| `unicorn-lab.html`, `train-*.html`, `damatxo-lab.html`, `aldapa-lab.html` | the games | built (the owner found the unicorn and train sounds too strident) |
| `visual-lab.html`, `stillworlds-lab.html`, `stillworlds-studies.html` | the "just play" visual mode | later (Donostia bay; the Kursaal from the María Cristina bridge) |

Not here: the sound audition page (171 MB of recordings, too big for the repo). The owner's 208 picks from it are
`assets/sounds/browser.json`; the recording tools are `tools/audition/`.
