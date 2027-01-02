# Way of working

How an idea becomes firmware here: which documents exist, what each is for, how they link, and what is checked.
**Agreed with the owner on 2026-11-08**; `DONE.md` holds its checklists.

## 0. Decided (the owner, 2026-11-08)

1. **Requirements, mixed by what they say.** EARS (`When … the X shall …`) and Gherkin (`Given … When … Then …`) are
   close; we use each where it fits best. A **Gherkin scenario** states a behaviour a person does and sees, and once the
   owner approves it (tag `@approved:owner`, with its use case `@UC-nn`), it is the requirement: no EARS sentence
   repeats it. **EARS** states rules that must always hold: safety, timing, limits, theory equal to Sketchpad, and
   never-change rules. **Models** carry what neither says well: **states** (state diagrams of the modes and pages),
   **interactions** (sequence diagrams) and **interfaces** (INTERFACES.md), kept with the architecture.
2. **Concepts are exploratory**, not part of a release. The formal stories (`STORIES.md`), use cases (`USE_CASES.md`),
   requirements and scenarios are extracted from them when the owner agrees; the concept's step-by-step test scenarios
   are not maintained (the Gherkin scenarios are).
3. **arc42 as an index** over the existing files ([`arc42.md`](arc42.md)).
4. **A release is an increment ready to ship**: new features or fixes, merged, tagged, with the release checklist done.

## 1. What we do today

```mermaid
flowchart TD
    I["Owner's idea"] --> C["Concept (vX.Y): words, mock-ups, the HTML lab"]
    C --> ST["User stories ST-n"]
    C --> U["Usage scenarios U-n (no keys)"]
    C --> T["Test scenarios T-n (with keys)"]
    U -.->|"later"| UC["USE_CASES.md UC-nn"]
    ST --> R["Requirements R-nnn (EARS)"]
    T --> G["Gherkin scenarios (features/*.feature)"]
    R -->|"Verified by"| G
    G --> X["Executable checks: scenarios/*.json, unit tests, gates"]
    R --> D["Decisions D-nnn (PLATFORM.md)"]
    H["Hazards HAZ-nn"] --> R
    A["ARCHITECTURE.md, INTERFACES.md"] --- D
    X --> TR["TRACEABILITY.md (generated)"]
    R --> TR
    G --> TR
    M["MANUAL.md"] -.-> C
    DN["DONE.md: the gates"] --> X
```

**What is sound.** The chain from requirement to scenario to executable check is closed by machines: `trace.py`
fails when a link breaks, `reqlint.py` keeps the wording clean, and the traceability matrix is generated, so it is
never stale. Decisions record the why. Mock-ups and the HTML lab let the owner try an experience before code exists.
That is the right core for a safety-minded product built by agents.

**Where it is heavy or duplicated.**

| # | Issue | Effect |
|---|---|---|
| 1 | The same journey is written three times: T-n in the concept, a Gherkin scenario, and the scenario JSON | Three places to keep in step |
| 2 | Every behaviour gets an EARS requirement *and* a Gherkin scenario, which say nearly the same thing ("NEXT sounds the next chord" vs "When F5 is pressed, then Dm9 sounds") | Double writing, and reqlint waivers when the owner's wording is natural rather than EARS |
| 3 | Usage scenarios (U-n) live in the concept; `USE_CASES.md` has one old UC-00 | Two homes for the same level |
| 4 | Concepts keep growing after they are built; what is true now is spread over the concept, `MANUAL.md` and the requirements | Hard to know where the truth is |
| 5 | Architecture is in four files (ARCHITECTURE, INTERFACES, PLATFORM's API table and decisions, HAZARDS) with no common outline | Fine today; will not scale |

## 2. Proposal: one chain, each level with one job

```mermaid
flowchart LR
    subgraph Explore["Explore (owner + agent)"]
      C["Concept + mock-up / HTML lab"]
    end
    subgraph Agree["Agree (owner approves)"]
      ST["Story ST-n<br/>who, what, why"]
      U["Usage scenario UC-n<br/>the journey, no keys"]
      R["Rules R-nnn (EARS)<br/>only what must hold:<br/>safety, timing, theory,<br/>limits, never-change rules"]
    end
    subgraph Prove["Prove (agent, machines)"]
      G["Gherkin scenario<br/>the journey with keys:<br/>acceptance test, manual,<br/>video script"]
      X["Executable check<br/>JSON / unit / gate"]
    end
    subgraph Explain["Explain"]
      M["MANUAL.md<br/>what is built, for users"]
      A["arc42 docs<br/>how it is built, why"]
    end
    C --> ST --> U --> G --> X
    ST --> R --> G
    G --> M
    R --> A
```

1. **Concept and mock-ups** explore; they are not the truth once something is built. A concept is frozen when its
   stories are agreed; the next idea starts a new version. New visual features always get a mock-up (static frames,
   or the HTML lab for anything you play) before code. **Once tried, the lab is the contract for the screen
   (D-084):** the firmware draws what the lab draws (layout, names, places, colours, messages). Before screens go to
   the owner for approval, the agent puts each next to the lab in the same state and fixes what differs; what the
   FM-1 cannot do the same way is listed in the PR.
2. **Stories (ST-n)** say who wants what and why. The owner approves them. They live in the Story issues on the board,
   with a copy in the concept.
3. **Usage scenarios** are the journeys without keys, and they move to `USE_CASES.md` as **UC-nn** when agreed (the
   stakeholder-level requirements). The concept's U-n become UC-nn; no second copy.
4. **Gherkin scenarios** are the journeys with keys and screens, the **acceptance tests**. They replace the concept's
   T-n (no third copy): the concept links to the feature file. They double as the manual's "try this" and as scripts
   for instructional videos. Each is `@auto` (an executable check runs it) or `@manual` (the owner on a real FM-1, or a
   play test).
5. **Requirements R-nnn in EARS** keep the rules that must hold and that a scenario alone states weakly: safety
   (volume, update path, flash), timing and limits (latency, CPU, voices), theory equal to Sketchpad, and
   never-change rules (the recording is kept as played, settings never change notes). **Behaviour that a Gherkin
   scenario states completely does not also need an EARS sentence**: the scenario, approved by the owner, is the
   requirement. Each scenario still traces to a story; each rule to a scenario or a gate.
6. **Executable checks** stay as they are (scenario JSON on both targets, unit tests, gates).
7. **The manual** says what is built, for users; it is updated in the same PR as the feature.
8. **Architecture in arc42 shape** (one outline for what we already have), and decisions D-nnn as its section 9.

## 3. arc42, mapped onto what exists

| arc42 section | Where it is (or goes) |
|---|---|
| 1 Introduction and goals | README (what the firmware is), concept v0.5 §1, DONE.md's quality goals |
| 2 Constraints | PLATFORM.md (the FM-1, felucca-bsp, licences), CLAUDE.md rules 1–9 |
| 3 Context and scope | ARCHITECTURE §1 (context) |
| 4 Solution strategy | ARCHITECTURE §2 (layers: fm1kit API, two backends, the factory) |
| 5 Building block view | ARCHITECTURE §2, INTERFACES IF-01–IF-09 |
| 6 Runtime view | ARCHITECTURE §3 (a key press, the modes) |
| 7 Deployment view | ARCHITECTURE §4–5 (flash, build, install) |
| 8 Crosscutting concepts | the screen design (D-037), theory from Sketchpad (rule 7), the song engine (D-031) |
| 9 Architecture decisions | PLATFORM.md D-001… |
| 10 Quality requirements | the EARS rules (R-nnn) for timing, CPU, safety; DONE.md metrics |
| 11 Risks and technical debt | HAZARDS.md, PLATFORM "Known gaps" |
| 12 Glossary | REQUIREMENTS.md glossary |

Recommendation: **keep the files, add the arc42 outline as a one-page index (`docs/arc42.md`)** that points to them;
move content only when a file gets too long. Cheap, and anyone who knows arc42 finds their way.

## 4. An increment, step by step

```mermaid
sequenceDiagram
    participant O as Owner
    participant A as Agent (factory lead)
    participant F as Factory (gates, CI)
    O->>A: idea
    A->>O: concept draft + mock-up / HTML lab
    O->>A: feedback, answers (rounds)
    A->>O: stories + usage scenarios + rules to approve
    O->>A: approved
    A->>A: Gherkin scenarios, executable checks, code, manual
    A->>F: factory/check.sh, PR
    F->>A: green
    A->>O: PR: screens to approve, what to test on the FM-1
    A->>A: merge (rules 3, 4 and DoD-4 stay the owner's)
```

## 5. What DONE.md would hold (to agree)

**Every increment (a story's PR):**
- The story is approved; its usage scenario is in `USE_CASES.md`; new visual features had a mock-up the owner saw.
- Each `@auto` Gherkin scenario runs (scenario JSON, unit test or gate); rules R-nnn pass reqlint; trace is clean.
- `factory/check.sh` passes; CI is green.
- The manual describes what changed; decisions are recorded (D-nnn).
- The PR lists what needs the owner: screens to approve, tests on the FM-1, play tests.

**Every release (a firmware the owner installs):**
- Every screen approved; `@manual` scenarios done on a real FM-1; a play test where a child is the user.
- The update path tested both ways (install, back to stock); the version and the changelog written.
- Known gaps and hazards reviewed.

## 6. Answered

See section 0. The requirements already written in EARS stay; new behaviour from now on is written as approved Gherkin
where that says it completely.

## 6b. Agreed but not built yet (2026-11-13)

When a lab or a concept review agrees more than the next increment, its stories go to `STORIES.md` at once, their
requirements to `REQUIREMENTS-PLANNED.md` (the same EARS form, passing `reqlint`) and their Gherkin to
`features/planned.feature` (tagged `@planned` with the story and the use case). Nothing is lost between the review and
the build, and the owner reads it all in one place. When a story is built, its requirements move to `REQUIREMENTS.md`
and its scenarios to `fm1-scales.feature` with `@auto` and their executable checks: from then on the traceability
gate holds them. Decided by the agent (decide, then tell), on the owner's request "write all the stories, all
requirements, everything we discussed".

## 7. How the factory runs

Three parties: **the owner** (a person: what the product is and whether it is good), **the agent** (the factory lead:
designs, writes, decides what it may, merges) and **the factory** (machines: the gates on every change, CI on every PR).
GitHub holds the shared state: the board, the issues, the PRs.

```mermaid
flowchart TD
    subgraph OWNER["Owner (a person)"]
      O1["Idea, feedback, artists, taste"]
      O2{{"Approve: stories, use cases,<br/>child-facing rules and scenarios"}}
      O3{{"Approve screens<br/>(factory/approved)"}}
      O4{{"Real FM-1: install, back to stock,<br/>loudness, nothing sticks"}}
      O5{{"Play test with a child"}}
      O6{{"Safety parts, gates, releases,<br/>anything that leaves the repo"}}
    end
    subgraph AGENT["Agent (factory lead)"]
      A1["Concept, mock-up, HTML lab"]
      A2["Stories, use cases, rules: drafts"]
      A3["Gherkin, checks, code, manual,<br/>models, decisions D-nnn"]
      A4["PR: what changed, what needs the owner"]
      A5["Merge (stack order)"]
      A6["Problem reports, the backlog<br/>(Factory status issue)"]
    end
    subgraph FACTORY["Factory (machines)"]
      F1["reqlint · trace"]
      F2["build · safety · cpu · usb_midi"]
      F3["unit tests · music oracle vs Sketchpad"]
      F4["scenarios on the host and<br/>on the real firmware in the emulator"]
      F5["CI on the PR's head"]
    end
    O1 --> A1 --> O1
    A1 --> A2 --> O2
    O2 -->|approved| A3
    A3 --> F1 --> F2 --> F3 --> F4
    F4 -->|red| A3
    F4 -->|green| A4 --> F5
    F5 -->|red| A3
    F5 -->|green| A5
    A4 -.->|needs-you| O3
    A4 -.->|needs-you| O6
    A5 --> R["Release: an increment ready to ship"]
    R --> O4 --> O5 --> T["Tag vX.Y.Z, package, changelog"]
    O4 -.->|found a problem| A6 --> A3
    O5 -.->|findings| A6
```

### Who decides what (CLAUDE.md's tiers)

| Tier | Who | Examples |
|---|---|---|
| **Ask first** (the work waits) | the owner | what a child sees, hears or learns; learning content and styles; safety (update path, loader, flash, volume); breaking API changes, dependencies, licences; scope and priority; anything that leaves the repo (a release, an install, upstream); the gates themselves (thresholds, approvals, waivers) |
| **Low-level, from prior art** | the agent, then tells | flash layout, drivers, timing, formats: follows the most careful FM-1 firmware and cites it in a D-nnn |
| **Decide, then tell** | the agent | reversible technical choices within the approved spec (a D-nnn, listed in the PR) |
| **Just do it** | the agent | implementation, refactors that pass the gates unchanged, fixes that restore the spec |
| **Merge** | the agent that wrote the PR (Claude or Codex, D-264) | once `check.sh` and CI pass, in stack order; never a PR that touches the safety parts, approves screens, or changes what a child gets without the owner |

### What machines check, and what needs a person

| Checked by machines on every change | Needs the owner |
|---|---|
| Requirement wording, every link from story to check (reqlint, trace) | Whether the idea is right (concepts, stories) |
| The build fits flash and RAM; apps use only the API; the update path and the boot guard (build, safety) | That screens look right (approve references) |
| Every sound under the CPU budget with eight voices and four tracks (cpu) | Loudness in real ears, real keys' feel (a real FM-1) |
| MIDI in and out over the emulated USB cable (usb_midi) | That it installs on hardware and goes back to stock |
| Theory equal to Sketchpad, 14,823 answers (oracle) | Whether a child enjoys it and understands it (play test) |
| Every scenario on the host and on the real firmware in the emulator: sound, pitch, lights, timing, pixels (scenarios) | Safety parts, gates, releases |

### How we talk

| Channel | For |
|---|---|
| The conversation (this app) | ideas, questions with options and a recommendation, answers |
| Artifacts (pages like this one, the HTML labs) | mock-ups to play, documents to read |
| Issues: Story, Problem report, Decision, **Factory status** (the ordered backlog), label `needs-you` | the record of what was asked and decided, what waits for the owner |
| PRs ("Needs from the owner") and CI | what changed, what is verified, what the owner still has to do |
| Check-ins the agent schedules | merging when CI is green, picking work up again |

## 8. Is it a dark factory?

A dark factory runs with the lights off: no people on the floor. **This one is dim, not dark.**

- **Dark already:** from an approved story to a merged PR, no person is needed. The agent writes the scenarios, code,
  tests, manual and decisions; the factory checks every change on the real firmware in an emulator; the agent merges.
  Nights and weekends included.
- **Lit on purpose:** the owner decides *what* to build and whether it is *good*: the concept, the stories, the styles
  and taste, the screens, and anything a child gets. That is not a gap in the automation; it is the product's owner.
- **Lit because machines cannot reach it yet:** the real FM-1 (the emulator has no ROM update mode, no ears for
  loudness, no feel of the keys) and a child's reaction. These gates run at a release, not on every change.
- **What could dim it further:** a real FM-1 on a USB rig that the factory installs to and records (sound, lights,
  screen by camera) would move install, loudness and stuck-note checks to machines; the owner's taste written as rules
  (palette, type sizes, layout limits) would let a gate pre-check screens before the owner approves them.

The aim is not to remove the owner: it is that the owner spends their time only on what needs a person.

## 9. Lessons from the retrospectives (binding for every agent)

Collected from the retrospectives on PRs #16 to #134 (2026-12-03 to 2026-12-09). Each line is an instruction; the
PRs it came from are in brackets. A new lesson joins this list only through a PR the owner reviews (section 9.6).

### 9.1 Before the long run

1. **Scenarios first, full check last.** Build once, run the affected scenarios (`python3 factory/run.py <files>`),
   put every changed frame next to its lab and its approved reference in one sheet, and fix what differs. Only then
   start `factory/check.sh`; run it once, on the final integrated candidate. (#16, #60, #65, #134)
2. **Run `factory/reqlint.py` and `factory/trace.py` before the first full check.** (#90)
3. **Run `factory/cpu.py` early** when a change touches the engines, `smp.c`, `synth.c`, `drums.c` or anything the
   audio interrupt runs. Leave the audio interrupt's code alone in app work; code it runs every block is `KIT_HOT`.
   Main runs about 1 % under the budget and code layout alone moves a sound by up to 1.5 % (D-196). (#42, #74, #78,
   #103)
4. **A CPU failure is bisected, not guessed:** one sound, measured on main, on the branch and with each changed file
   alone, with a probe that reproduces CI exactly. (#42, #103)
5. **Hash the host renders of every affected sound before and after an engine change**: bit-exact needs no
   listening check. (#111; its script was never committed, so the next engine change adds one to `factory/`.)
6. **A new symbol in portable code: link every unit test** before the full run. (#115)
7. **Flash: look for duplicate tables in the size map before trimming code**, and check the vibe frame rate after any
   compiler-flag change (`-Oz` cost a frame a second). (#106, #127, #128)
8. **A new gate uses only the tools `tools/build.py` already finds**, and a new CPU measure is a whole number of audio
   periods long. (#106, #112)

### 9.2 The machine

9. **One full check at a time**, in the background with a 2-hour limit. **Delete `work/` in every worktree after
   each check** and look at the free disk before starting one: a full disk has killed three runs. (#70, #74, #97)
    The USB gates also run one after another: they share `work/usb_audio`. (#452)
10. **Rebuild the emulator in every worktree when `factory/patches/` changes** (`tools/setup.sh`): an old emulator
    reads every sound as "missing measurement". (#42, #112)
11. **Keep each stage's log** and note where the run got to before the CPU sweeps, so a reset does not lose the
    evidence. (#72)

### 9.3 Scenarios

12. **Walk the lab's usage scenario step by step** in a factory scenario before showing screens: every item, not
    only the first. (#101)
13. **Power-cycle and flash-write scenarios get 8 s on the emulator** from the start: its flash writes land later.
    (#88, #91)
14. **A silence check turns the click off** first (REC keeps it armed). (#90)
15. **A story that changes a global key converts the existing scripts with a tool kept in the repo.** (#88)
16. **What the emulator cannot reach** (USB audio in, flash timing) gets a unit test that pins the order, and a test
    build with readouts for the owner's FM-1. Measure lateness against the deadline, not only missed blocks. (#101,
    #115)

28. **Look at every new screen before counting a scenario as passed**, above all after a power-off: a screen without a
    reference only counts as new. (Proposed, #459)

29. **Before drawing a screen, write in one line what the player has to decide there**, draw only that, and show before
    and after with the first proposal. (Proposed, #463)

31. **Every "refused" or "left out" in a save path has a scenario of what the player sees**, and a limit on what can be
    kept is compared with the most the player can make. (Proposed, #466)
32. **A compiler flag for a whole sound file is measured on every sound** (`factory/cpu.py hello`) before it is
    pushed; one busy song shows too little. (Proposed, #470) An engine built smaller is measured in the stress scenes too
    (`factory/cpu_scenes.py`; scene 2, the vocoder, has the least room). (Proposed, #475)
33. **Before the first push, run the `checks` part of CI whole** (`FACTORY_PARTS="lint unit oracle safety usb smoke vibe"`),
    in the background: it would have caught two of the three failed CI runs. (Proposed, #470)

### 9.4 Screens and approval

17. **When a new dial or label lands on approved screens, list every affected screen in the PR up front.** (#79)
18. **Keep help lines with margin** before showing them. (#79)
19. **Stacked branches that change the same screens become one PR before approval**, so the owner approves the final
    screens once, not each step. (#134)
20. **The Approve screens workflow takes scenario names separated by spaces.** (#90, #91)
    Run it on the pushed branch before opening the PR, so CI runs once on the final screens. (Proposed, #456)
27. **Build the firmware for the FM-1, not only the simulator, before showing screens**: the device build has no
    floating point for the apps, and it is where size and RAM run out. (Proposed, #456)

### 9.5 Branches and merging

21. **Merge a small fix as soon as its screens are approved**, before a large PR lands; otherwise stack it on the open
    story branch. (#80, #89)
22. **Generated files are regenerated, never hand-merged**: on a conflict in `docs/TRACEABILITY.md`, take main's and
    run `factory/trace.py --write`. (#80, #89, #97)
23. **Merge main into the branch right before the final full check**, and check that main has not moved before
    merging. (#92)
24. **A PR whose CI fails at startup gets main merged in at once.** (#109)
25. **A draft PR is marked ready for review before merging.** (#97)

30. **Commit unrelated docs after the merge**: a push to a PR that waits on CI starts it again. (Proposed, #463)
34. **When a scenario's screen changes, read its title against the picture** before asking for approval: two vocoder
    scenarios showed a Grain sound for four days, approved. (Proposed, #473)

35. **Before the owner listens, play it as the app will**: the same height, level and rhythm, and with the FM-1's time
    measured. Three picks from an audition changed once they played in the games. (Proposed, #488)

36. **When main moves, read what it changed in the engines your story uses**, not only the files that conflict, and check
    by name every sound that code plays by number: TXISTU's data left main while two games began to play it, and no
    scenario failed. (Proposed, #491)

### 9.6 The retrospective

26. After each merge, the merging agent posts a short retrospective on the PR: what went well, what was hard, and
    **next time**. Each "next time" becomes a proposed line in this section (in a PR the owner reviews) or is dropped
    with its reason in the retrospective.
