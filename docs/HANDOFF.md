# Handoff 2026-11-30: where Claude stopped (read this first)

Branch **`fix-hw-1`** (draft PR "Fixes from the owner's first FM-1 test"): the owner's first hardware test, 2026-11-29.
Local `factory/check.sh` on its head: everything passes except **cpu** (Drums: Live 80 %, limit under 80 %, see D-142)
and the screens below that wait for the owner's approval. Done on the branch (see `docs/PLATFORM.md` D-139..D-142):
- D-139 MASTER fully down is silent (`KIT_POT_SILENT`, synth.c).
- D-140 no lag: the main loop takes the scan's edges; `lcd_flush` sends only changed rows (djb2 row checksums) in
  16-row strips with MIDI/player/seq polled between. Scenario field `"lcd_timed": true` runs the emulator with the
  panel's real SPI time (`FM1_LCD_TIMED`). The owner's hi-hat test: `companion_rec_taps_timed`.
- D-141 ARP (owner-approved model): tap on/off, the page stays; held 500 ms opens settings; with ARP on only the ARP
  sounds what the page plays; REC records what you hear (`live_on`/`live_off` in app.c, `arp.c`).
- R-459 PLAY never counts in (only REC does, R-148). R-460/R-461 help on every screen: `apps/companion/help.h` (31
  screens, one table), `help_id()` in app.c, gate `factory/unit/test_gfx_help.c` (widths, at most 10 lines).
- REC layer over Pads covers down to the keyboard.

**Next, in order** (the owner is short of budget: keep messages short, batch questions):
1. **D-142, option B (owner-approved)**: change `factory/cpu.py` to check interrupt instructions per second (fm1-live
   prints "= N M ISR instructions per second") against a fixed budget equal to today's 80 % line (derive it from the
   numbers on `main`: e.g. 80 % of the total instruction rate main measures; write how it was derived in D-142),
   same for the USB 82 % line. Then the full check on `fix-hw-1`. Gate change: say exactly what changed in the PR.
2. **The owner, 2026-11-30, on the REC layer**: "The REC layer could cover all screen ... now it says still chords play
   when u open it and can be confusing. Oct+ to delete a track is strange, i think it should be holding oct+."
   So: the layer covers the whole screen (its own top line, not the page's "CHORDS PLAY"), and clearing the track is
   OCT+ held (not tapped twice). This changes approved requirements R-144/R-145 (owner's say-so above: record it as a
   D-nnn, update the requirements with the owner's words, the scenarios `companion_rec_clear`, `companion_rec_layer*`,
   the help text in help.h `HP_REC`, MANUAL 2.2) and approved screens (re-approval).
3. **Screens waiting for the owner** (never approve them yourself; the owner says so in conversation, then run the
   Approve screens workflow WITH explicit scenario names): companion_help_every_screen (4), companion_fmini_factory_arp
   4300, companion_obervave_arp 4200, companion_settings_click 1200, companion_rec_layer_pads, companion_arp_pads,
   companion_arp_sound_edit, companion_arp 6080, companion_arp_drums 2400, companion_play_no_count_in (sound only).
   Requirements waiting: R-455, R-456, R-457 (Draft).
4. Then merge `fix-hw-1` (check + CI green), and give the owner the CI build (Artifacts "firmware-and-screens").
5. Open problems from the hardware test: TAKE crash with phone USB audio (not reproducible in the emulator: ask the
   owner whether it restarts or freezes, MONITOR setting); BS2 sounds (Acid Slide, Station Bass) have no Sound Edit;
   TAKE knobs on K2/K3 (owner: strange, move to K1/K2: screen change); PERFORM sensitivity, grid FX choice, lock;
   guided demo song timing (compare `companion` emulator WAV vs hardware); drum notes shown fewer than played in the
   sequencer (seen in journey J-1).
6. Journeys (owner: realistic usage tests as release gates): `factory/journeys/j1_song.py` (WIP, SEQ 1 done; SEQ 2:
   copy, remove hats, arpeggiated melody, still to do), then a "journeys" stage in check.sh and DONE.md.
7. PR #42 (ENV, API 52) waits for check + CI and merge; PR #43 web installer is a draft for later.

Board allocation stays: Claude D-126..D-149, R-448..R-519; Codex D-150..D-179, R-520..R-599.

# Handoff: getting started on Doinua (for a new agent)

Written 2026-11-23 by the agent that built Doinua so far, for whichever agent takes over. Read in this order:
`docs/ONBOARDING.md` (how we work: the loop, the gates, the recipes, what to ask), this file (state and backlog),
`docs/WORK_ORDER.md` (what to do until Thursday 26 November), `CLAUDE.md` (the rules: binding), then `docs/PLATFORM.md`
(the API and the decision log D-001..D-094).

## What this is

**Doinua** ("melody" in Basque, made in Donostia) is custom firmware for the **M-VAVE FM-1** (a small synth, JieLi
AC79 chip, 240x240 screen, 27 keys, 4 knobs + 3 encoders). The product is the **companion** app (`apps/companion/`): a
small studio that teaches music to children and beginners. Four tracks (CHORDS, BASS, MELODY, DRUMS), help levels
(play freely, in key, shown, played for you), a sequencer, songs kept over power-off, games (unicorn, train, Hiru
damatxo), guided lessons. `apps/hello/` is a small test app. Everything sits on **fm1kit** (`fm1kit/`), our platform
layer with two backends: the real FM-1 (`device.c`) and a PC simulator (`host.c`).

The project began as `fm1-scales` (a private repo, now the archive with the full history). Doinua (public) starts
from one commit of 2026-11-22. Code and docs still say "fm1-scales" in places.

**Owner**: `ekhve` (product owner, decides what the child sees/hears/learns, safety, licences, publishing). The agent is
the "factory lead": it writes code, keeps the backlog (issue #1 "Factory status"), merges its own PRs once
`factory/check.sh` and CI pass. Owner decisions are asked in the conversation and recorded as D-nnn.

## How to build and test

```sh
tools/setup.sh                 # JieLi toolchain + fm1-emu emulator (once; CI caches it)
python3 tools/build.py companion   # also: hello. -> build/companion/companion.fwsc (the package an FM-1 installs)
factory/check.sh               # every gate: reqlint, trace, build, unit tests, music oracle, safety, USB MIDI,
                               # CPU (cycle-modelled, < 80 %), and ~670 scenario checks on host AND emulated firmware
```

- Scenarios: `factory/scenarios/*.json` (format: docstring of `factory/run.py`). Key scripts: `T:C4@100`, `T:C4^`,
  `T:e6:+3` (encoder 6 = PRESETS), `T:mHEX` (MIDI into the DIN jack).
- Screens are compared with `factory/approved/*.png`. **Only the owner approves screens** (Actions > "Approve screens").
- `factory/cpu_timeline.py`: a tool (not a gate) charting CPU from power-on through a song.
- The firmware has **never run on a real FM-1**. Install notes: README "Installing on a real FM-1".
- The browser emulator: https://joakimeriksson.github.io/fm1-emu/ (drop a .fwsc on it).

## Rules that bite (from CLAUDE.md and experience)

- **Never weaken a gate**; never approve screens; never touch the safety parts (loader, update/UBOOT paths, boot
  guard in `device.c`, `factory/safety.py`, `tools/build.py` checks) without the owner.
- **No 64-bit multiplies in device code** (the CPU gets them wrong). Use 32-bit Q15 tricks (see `fxbus.c` `mulq15`).
- **Rounding**: `>> 15` floors negatives, so feedback loops keep a -1 for ever (a DC hum). Round to nearest or towards
  zero in loops (`q15z` in `synth.c`, `mulq15` in `fxbus.c`).
- Every `fm1kit.h` change bumps `FM1KIT_API` (now **36**) and gets a D-nnn.
- CI's compiler is newer than a typical local one: an implicit declaration is an **error** there. `engines.c` does
  not include `kit_internal.h`; declare what it calls next to its other prototypes.
- Flash: the companion is **~432 KB of 523 KB** allowed (90 % of the app area, `safety.py`). RAM pool ~51 KB free.
- CPU: heaviest sound **79 %** of the 80 % gate (`factory/cpu.py`). Any new engine/effect must be measured there.
- The emulator's emulated device starts notes ~25 ms after the host: pitch checks right at a note's start are
  fragile for slow-attack sounds.

## What is built (newest first; details in docs/PLATFORM.md)

| D | What |
|---|---|
| D-094 | Every engine's sound plays its preset's effects (owner's call). Reverb tails die out (q15z). |
| D-093 | **Effects bus** `fm1kit/src/fxbus.c` (API 36): per-track DRIVE, sends to CHORUS / DELAY (0.74 s) / REVERB. `kit_track_sends`, `kit_fx_bus`. FMini patches set the bus from their 12 FX values. |
| D-092 | Big fonts run-length coded: 64 KB of flash back. |
| D-091 | CPU gate 80 %; voice budget knows engine costs (FMini 9.2 %, Juno 9.8 % + 15 % a track); `KIT_CPU_LIMIT` 75. Juno: 5 voices. |
| D-090 | **Juno-106** engine (FM-106 port, GPL-3), 28 owner picks, `fm1kit/src/juno.c` (float, built for the AC79 FPU). |
| D-089 | Images LZ coded. |
| D-088 | **ARP** on every track (`apps/companion/arp.c`). |
| D-087 | **Sound Browser** (PRESETS opens a grouped list; `tools/gen_browser.py` from `assets/sounds/browser.json`). |
| D-086 | **FMini** engine (fmini-1 port, GPL-3), 66 owner picks. |
| D-085 | Song kept over power-off (`bank.c`, one song). |

Engines today: Basic, Analog, Phase, Lo-fi, Trio, Organ wheel, Noise, Drums (Felucca-Engines), FMini, Juno-106.
The owner picked **208 sounds** in an audition (`assets/sounds/browser.json`); 99 are playable now (the rest wait for
their engines).

## Backlog (owner's priority: the music side first)

Issue **#1 "Factory status"** is the live list. In order:

1. **K-WASUB audition (in progress).** K-WASUB (https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1, GPL-3.0) is
   a bass firmware: 121 presets (97 basses, 24 synths), 9 oscillator engines. Plan: record all presets, build an
   audition page, the owner picks, then port the engine part + the picks (~20-40 KB). Tools in `tools/audition/`:
   - build its WebAssembly: in its repo `source/`, run the `clang --target=wasm32 ...` line of
     `web/make_emulator.sh` (output `build/web/ksub.wasm`). (fm1-emu plays its .fwsc but gives **no audio**.)
   - `python3 tools/audition/plan_kw.py kw_all.json 0 121 <path to ksub_data.c>` writes the events
     (PRESETS +1 a slot, 13.5 s a slot, a bass phrase over MIDI); then
     `node tools/audition/kw_rec.mjs ksub.wasm kw_all.json kw_all.wav <ms from kw_all.json.slots.json> kw_all.shots.json`.
     A probe of 3 presets worked (sound in every slot). Next: record all 121, cut a clip per slot, check the names on
     the screen grabs, make the page (earlier rounds: one page, a clip per sound, the owner ticks favourites).
2. **More engines** for the owner's picks: Prophet (27, from Melodee), OberVave (19), BS2 (11), VA (9), the rest.
   Port like FMini/Juno: copy the engine with its licence, generate a bank of the picks, wire `engines.c`, add a
   unit test + hello scenario, measure CPU and flash, docs D-nnn, Draft requirements.
3. **FMini arpeggio patches** play through our ARP (each patch's arp settings, `fmini_x_t.arp[7]`).
4. **Sound editing + FX pages** after the Sound Edit Lab v3 (pages OSC FILTER F.ENV A.ENV VOICE LFO MOD; FX:
   PERFORM DELAY REVERB DIRT). Screens need the owner's approval; build them as the lab draws them (rule 10).
5. **Several songs** (save, load, name); today one song is kept (D-085, `kit_bank_*`, 16 KB).
6. **Drum kits from the owner's samples** (pipeline exists: `kits/user/`, `factory/userkit.py`, D-056). Waits for the
   samples (WAV mono 44.1 kHz, one hit a file, `NN-name.wav`, with a LICENSE).
7. Softer game sounds (unicorn, train were too strident for the owner; Hiru damatxo is fine).
8. Later: start-up logo (the owner checks it), the visual "just play" mode (Donostia bay; the Kursaal seen from the
   María Cristina bridge: the owner will send a sketch), sampler (Sampler Lab questions open), sampled piano (40-80 KB,
   owner to decide).

## Waiting on the owner

- Draft requirements R-307..R-315 to confirm (`docs/REQUIREMENTS.md`, Status "Draft").
- First test on a real FM-1 (play test: effects, Juno chords, CPU in use).
- K-WASUB picks (after the audition page).
- Drum samples; sampler answers; sampled piano yes/no; logo; Kursaal sketch.

## The labs (screen designs)

`docs/labs/` holds the interactive HTML mock-ups the owner shaped (index: `docs/labs/README.md`). **A lab is the
contract for its screen** (D-084). The next one to build is `sound-edit-lab.html`. The owner's earlier published
pages on claude.ai are private to the owner; everything an agent needs is in the repo.

## Where things are

`fm1kit/include/fm1kit.h` (the API) · `fm1kit/src/` (synth.c voices/mix/reverb, engines.c engine glue, fxbus.c,
juno.c, fmini/, juno/, bank.c, store.c, device.c, host.c) · `apps/companion/` (the product) · `factory/` (gates,
scenarios, approved screens) · `docs/` (PLATFORM decision log, REQUIREMENTS EARS, REQUIREMENTS-PLAYBOOK, USE_CASES,
STORIES, MANUAL, ARCHITECTURE, HAZARDS, TRACEABILITY generated) · `features/fm1-scales.feature` (Gherkin) ·
`tools/` (build, generators, audition).
