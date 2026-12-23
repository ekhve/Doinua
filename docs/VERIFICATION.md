# Verification strategy

How Doinua makes sure the firmware does what was agreed, and how much of that runs for a given change. The owner
asked for it on 2026-12-10 (D-249): "Use a clever verification strategy to reduce the verification and document it.
Also, good to define the general verification strategy in a md file."

What is checked comes from the requirements and scenarios (`REQUIREMENTS.md`, `features/fm1-scales.feature`); when a
change counts as done is in `DONE.md`. This file says **how** each kind of evidence is produced, **where** it runs, and
**which part** of it a change has to run.

## 1. Principles

1. **One executable source of truth.** Every automated requirement has a scenario or gate that runs
   (`factory/trace.py` checks the links). Nothing is "tested" by a description.
2. **The cheapest level that can show the fault.** A theory mistake is found by the oracle, a logic mistake by a unit
   test, a behaviour by a scenario on the host, a timing or hardware-model mistake on the emulated firmware, the ear and
   the hand on a real FM-1.
3. **Two targets for behaviour.** A scenario runs on the host simulator and on the real firmware in the cycle-modelled
   emulator, and the screens must agree (DoD-12). The host is fast and exact; the emulator runs the bytes that ship.
4. **Run what a change can break, and nothing is skipped silently.** The selection of what runs (section 4) is
   conservative: when the impact of a change is not known, everything runs. What did not run is said in the PR.
5. **Gates are never weakened to get green** (CLAUDE.md rule 5). Narrowing what runs for a change is not weakening:
   the same checks, with the same thresholds, run whenever the code they guard changes, and all of them before a
   release.

## 2. Levels

| Level | What | Tool | Catches |
|---|---|---|---|
| L0 Static | Requirement wording, trace links, apps use only `fm1kit.h`, no register addresses, the update path pinned, no text using a character the fonts leave out (D-338) | `reqlint.py`, `trace.py`, `safety.py`, `glyphs.py` | Untraced work, unsafe code, a broken update path, text drawn with gaps |
| L1 Unit | The portable fm1kit code on the host (engines, sequencer, store, samples, music) | `factory/unit/test_*.c` | Logic and arithmetic, bit-exact engine output |
| L2 Oracle | Music theory against Sketchpad, every key | `factory/oracle/check.py` | Wrong notes, chords, scales |
| L3 Scenarios | Gherkin scenarios as key scripts with sound, pitch, light and screen checks, on host and emulated firmware | `factory/run.py` | Behaviour, screens (against approved references), device vs host |
| L4 Interfaces | USB MIDI out/in, USB audio, emulated | `usb_midi.py`, `usb_audio.py`; MY KIT over USB: the `usb_send` scenarios and `factory/web/test_smx.mjs` (the Samples page against the host simulator, D-332) | Timing and format on the wire |
| L5 Performance | Audio-interrupt load for every sound (budget D-142/D-201) and a dense six-synth song with every effect (D-296, with Studio's sweep only), Vibe frame rate (R-609); measures: per-page timing | `cpu.py`, `cpu_six.py`, `vibe_fps.py`, `page_timing.py` | Clicks, dropouts, slow screens, late notes |
| L6 Hardware | Install and go back to stock, loudness, nothing sticks, velocity, real MIDI | The owner (DONE.md E) | What no model shows |
| L7 Play test | A child or a new player, unaided | The owner (DONE.md F) | Whether it is understood and enjoyed |

L0–L5 are `factory/check.sh` and CI; L6–L7 are labelled `needs-you`.

## 3. Variants (D-248)

The firmware is made in two variants from one variability model (`variants/`): **Studio** and **Learn**. Most of the
code is shared; a feature is in one variant, the other, or both. The owner (2026-12-10): "I dont think u need to test
both builds, double the time. Testing the main music parts (engines, sampler, sound edit) in studio is good enough for
both. Then games and learning in Learn obviously, but only when those features are affected."

So each feature is verified **once, in its reference variant**:

| Feature | Reference variant | Why it holds for the other |
|---|---|---|
| Shared core: play pages, sequencer and song, mixer, FX, MIDI, USB, store, bank | Studio | The same sources; Learn compiles them with the same flags |
| Engines | Studio (it has them all) | An engine's code does not depend on the variant |
| Sampler, Sound Edit | Studio | As above |
| Lessons, games, guided play, explain | Learn (only there) | — |

What makes "verified in one, holds for the other" true, and is itself checked:

- **Variation points only at feature boundaries.** A feature switch (`FM1_FEAT_*`) may include or leave out a
  feature's files, its menu entry and its engine table rows; it may not change how shared code behaves. A switch inside
  shared code needs its own decision and runs that code's scenarios in both variants.
- **The same compiler flags for shared code** in both variants: `tools/build.py` gives the variant's switches to the app's code only (D-250). The one exception is the engines a variant leaves out (D-252): their mask reaches the kit's engine files and only removes whole engines.
- **Per-variant evidence that is cheap always runs for both** (seconds, not hours): the build, the flash and RAM
  limits, `safety.py` (the update path and boot guard: a variant that cannot be updated is an S1), and a **smoke set**
  of scenarios tagged `@smoke` (boot, a note on each page the variant has, save and load, the update handshake). This
  is where a broken link, a missing table entry or an overflow in one variant shows.
- **The CPU gate in Learn** runs only for the engines Learn has and only when its sources or the audio path change
  (section 4); Studio's sweep covers the same code.
- **Before a release, both variants run everything** (section 5), because both get installed.

## 4. What a change runs (impact-based selection)

Each feature in the model lists its sources, assets, scenarios and requirements. The changed files of a branch
(against `main`) map to features, and the features to what runs:

| Changed | Runs |
|---|---|
| Docs only (`docs/`, `*.md`), not the feature file | L0 |
| A feature's own files (a page, a game, an engine) | L0, L1 for its module, its scenarios in its reference variant, the smoke set in both, L5 for an engine (its sounds) |
| Shared code (`fm1kit/src`, `apps/*/app.c` core, `fm1kit.h`), the audio path (`synth.c`, `fxbus.c`, the device's interrupts) | Everything in the reference variant (Studio); smoke set and per-variant cheap checks in Learn; the CPU sweep in full |
| The factory's tools, the build, the BSP or the emulator | Everything, both variants |
| Anything the map does not know | Everything, both variants |

Rules for the selection:

- It is decided by a script from the model (`factory/impact.py`, with the variants story), not by hand, and printed at
  the top of the run so the PR can quote it.
- A file that belongs to no feature counts as shared.
- A scenario that covers two features (a song that uses a game sound) belongs to both and runs when either changes.
- `factory/check.sh` with no arguments still runs everything; the selection is `factory/check.sh --changed`.
- The selection is for the agent's own runs, where the time goes. CI keeps running everything for every build on each
  push (D-250), as the net under it; a failure there stops the next merge until it is fixed.
- CI runs that everything as four jobs side by side (D-291): `FACTORY_PARTS` picks `check.sh`'s parts (the general
  checks; the scenarios; the CPU sweep on Studio; on hello, in two halves by `FACTORY_CPU_SHARD`), and together they are the whole check. It runs on each pull
  request and each push to main, and a newer push to a pull request cancels the older run. Every job must pass.

## 5. Before a release

Everything, both variants: L0–L5 in full, then L6 on the owner's FM-1 for each variant that ships (DONE.md E: install
and go back to stock, loudness, nothing sticks) and L7 for Learn (DONE.md F). The release notes list each variant's
check run.

## 6. Making the long checks short

- **Cheap first, long last.** `check.sh` runs L0–L4 and the scenarios before the CPU sweep; the first failure stops it.
- **Parallel runs**: the CPU sweep runs its sounds in parallel (`cpu.py`); the scenarios run one after another
  today, and running them in parallel is the next saving (they are independent).
- **Screens reviewed before long runs.** For a screen change, run the affected scenario files first
  (`python3 factory/run.py factory/scenarios/<name>.json`), compare them with the lab (rule 10), then the full check.
- **Bit-exact refactors** of an engine are shown by comparing its output, sample for sample, on the host for every
  sound of that engine (and on the emulator where key timing is the same), instead of by listening.

## 7. Evidence in the PR

The PR's "Gates" section says what ran (the selection's printout, or "everything"), the result, and anything not run
with the reason. Screens to approve, hardware tests and play tests are listed under "Needs from the owner".
