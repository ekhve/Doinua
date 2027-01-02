# fm1-scales — Requirements

**Companions:** `REQUIREMENTS-PLAYBOOK.md` (how requirements are written and checked), `USE_CASES.md` (what people
do), `HAZARDS.md` (what could hurt a child or an FM-1), `../features/fm1-scales.feature` (how we check),
`PLATFORM.md` (decisions D-nnn: why), `ARCHITECTURE.md` and `INTERFACES.md` (how it is built),
`TRACEABILITY.md` (generated: every link in one table), `../DONE.md` (when it's finished).

**How to read this.** The requirements are grouped by **feature** (F-01 to F-21), in the order a player meets
them and the manual tells them. Each feature says **why** it exists, the **use cases** and **hazards** it serves, the
**manual** pages that explain it, and the **checks a person runs** for it (on a real FM-1, or a play test). Inside a
feature, the requirements keep the groups they were approved in.

Each requirement is one EARS statement with one `shall`, either true or false of the product. **Why** is its
rationale in one line. **Source** is what it came from: a use case (UC-nn), a hazard (HAZ-nn) or a decision (D-nnn,
which carries the full reasoning). **Mode** is how it is verified. **Status** is who approved it. **Verified by** is
the exact title of a scenario in `features/fm1-scales.feature`, or a note in parentheses for inspection. Its
**acceptance criteria** are that scenario's Given/When/Then steps; `TRACEABILITY.md` lists them under each
requirement, feature by feature, with the manual pages each feature has and lacks.

Two gates keep this table honest. `factory/reqlint.py` checks the wording against the playbook's rules.
`factory/trace.py` checks the links: every title exists, every scenario is cited, every automated scenario is run,
and every source exists.

**Verification modes:** **A** automated (Test: the factory, on the host simulator and the emulated firmware, or a
named gate); **H** on a real FM-1 (Demonstration); **K** a play test with a child (Demonstration); **I** inspection;
**J** judgement (a question a person answers, `DONE.md`).

**Approval** (playbook section 2): platform and technical requirements are approved by the factory lead (the agent)
on the owner's delegation of 2026-11-06. A requirement that changes what a child sees, hears or learns is approved
by the owner. A requirement stays **Draft** until then.

---

## Features

| Feature | Requirements | Use cases | Manual |
|---|---|---|---|
| [F-01 Platform: start, update and stay safe](#f-01-platform-start-update-and-stay-safe) | 11 | — | [ref-installing.md](manual/ref-installing.md) |
| [F-02 Fitting the hardware: CPU, memory, flash](#f-02-fitting-the-hardware-cpu-memory-flash) | 7 | UC-25 | [ref-installing.md](manual/ref-installing.md) |
| [F-03 Keys, lights, screen and sound](#f-03-keys-lights-screen-and-sound) | 32 | UC-07 | [02-concepts.md](manual/02-concepts.md) |
| [F-04 Music theory](#f-04-music-theory) | 9 | UC-08 | [02-concepts.md](manual/02-concepts.md) |
| [F-05 Getting around: pages, GLO, help and the top line](#f-05-getting-around-pages-glo-help-and-the-top-line) | 24 | UC-00, UC-04, UC-16, UC-17 | [ref-getting-around.md](manual/ref-getting-around.md), [03-templates.md](manual/03-templates.md) |
| [F-06 Chords](#f-06-chords) | 26 | UC-03, UC-08, UC-12 | [ref-chord-play.md](manual/ref-chord-play.md), [ref-chord-ideas.md](manual/ref-chord-ideas.md), [ref-chord-auto.md](manual/ref-chord-auto.md) |
| [F-07 Bass](#f-07-bass) | 3 | UC-01, UC-12 | [ref-bass.md](manual/ref-bass.md) |
| [F-08 Melody](#f-08-melody) | 19 | UC-02, UC-11 | [ref-melody.md](manual/ref-melody.md) |
| [F-09 Drums: kits, pads and EDIT](#f-09-drums-kits-pads-and-edit) | 75 | UC-01, UC-10, UC-14 | [ref-drums.md](manual/ref-drums.md) |
| [F-10 Sampler and MY KIT](#f-10-sampler-and-my-kit) | 45 | UC-14, UC-15, UC-21, UC-22 | [ref-drums.md](manual/ref-drums.md) |
| [F-11 Sounds: browser, Sound Edit and the engines](#f-11-sounds-browser-sound-edit-and-the-engines) | 101 | UC-07, UC-17 | [ref-sound-browser.md](manual/ref-sound-browser.md) |
| [F-12 Effects](#f-12-effects) | 32 | UC-07, UC-23 | [ref-sound-browser.md](manual/ref-sound-browser.md) |
| [F-13 Mixer](#f-13-mixer) | 35 | UC-23 | — (to write) |
| [F-14 Recording, undo and ARP](#f-14-recording-undo-and-arp) | 31 | UC-12, UC-13 | [ref-getting-around.md](manual/ref-getting-around.md), [ref-arp.md](manual/ref-arp.md) |
| [F-15 Sequencer: SONG, SEQUENCE, STEPS, MOTION](#f-15-sequencer-song-sequence-steps-motion) | 108 | UC-13, UC-20 | [ref-seq-song.md](manual/ref-seq-song.md), [ref-seq-sequence.md](manual/ref-seq-sequence.md), [ref-seq-steps.md](manual/ref-seq-steps.md) |
| [F-16 The song kept: saving, songs and settings](#f-16-the-song-kept-saving-songs-and-settings) | 24 | UC-00, UC-04 | [ref-song-kept.md](manual/ref-song-kept.md) |
| [F-17 Games](#f-17-games) | 86 | UC-06, UC-18 | [ref-game-unicorn.md](manual/ref-game-unicorn.md), [ref-game-damatxo.md](manual/ref-game-damatxo.md), [ref-game-aldapa.md](manual/ref-game-aldapa.md), [ref-game-train.md](manual/ref-game-train.md), [ref-game-ocarina.md](manual/ref-game-ocarina.md) |
| [F-18 Guided lessons](#f-18-guided-lessons) | 15 | UC-05, UC-19 | [ref-guided.md](manual/ref-guided.md) |
| [F-19 MIDI and USB](#f-19-midi-and-usb) | 17 | UC-09, UC-21 | [ref-midi.md](manual/ref-midi.md) |
| [F-20 Vibe scene](#f-20-vibe-scene) | 23 | UC-24 | — (to write) |
| [F-21 Editions and six tracks](#f-21-editions-and-six-tracks) | 19 | UC-00, UC-16, UC-25 | [01-what-is-doinua.md](manual/01-what-is-doinua.md) |

---

## F-01 Platform: start, update and stay safe

**Why.** An FM-1 must always be able to go back to its own firmware or take a new one. Nothing Doinua does may stand in the way of an update, so the update path, the loader and the boot guard are the safety parts (rule 3).

**Hazards:** HAZ-04. **Manual:** [ref-installing.md](manual/ref-installing.md).

**Checked by a person:** *A key held down does not keep the installer away* (FM-1); *A song played while no computer is connected keeps its time* (FM-1); *It installs on a real FM-1 and goes back to stock* (FM-1)

**Staying updatable** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-011 | When the installer's handshake arrives over USB-MIDI, the firmware shall answer it within 20 ms. | The installer must reach the firmware at once, or an update fails (HAZ-04). | D-006, HAZ-04 | A | Approved (agent) | The installer can always replace the firmware |
| R-031 | When the UBOOT soft key arrives over USB-MIDI, the firmware shall enter update mode within 200 ms. | The installer can always ask for update mode, whatever the app is doing (HAZ-04). | D-006, HAZ-04 | A | Approved (agent) | The installer can always replace the firmware |
| R-012 | When OCT- and OCT+ have been held together for 5 s, the firmware shall enter update mode. | A way into update mode that needs no computer software, if the app ever misbehaves (HAZ-04). | D-018, HAZ-04 | A | Approved (agent) | Holding OCT- and OCT+ for 5 seconds enters update mode, and not sooner |
| R-032 | While OCT- and OCT+ have been held together for less than 5 s, the firmware shall keep running the app. | A short press of both octave keys is ordinary playing and must not start an update. | D-018, HAZ-04 | A | Approved (agent) | Holding OCT- and OCT+ for 5 seconds enters update mode, and not sooner |
| R-013 | Each package shall contain the update loader whose SHA-256 is pinned in `factory/loader.sha256`. | The loader is what updates the FM-1; only the known good one may ship (HAZ-04). | D-011, HAZ-04 | A | Approved (agent) | Every build carries the pinned update loader |
| R-014 | When the package is installed on a real FM-1 with the felucca-bsp installer, the firmware shall start. | A build that does not start on a real FM-1 is useless, whatever the emulator says. | D-006 | H | Approved (agent) | It installs on a real FM-1 and goes back to stock |
| R-033 | When the official firmware is installed over the firmware, the FM-1 shall run the official firmware. | The owner can always go back to the stock firmware. | D-006 | H | Approved (agent) | It installs on a real FM-1 and goes back to stock |

**Fitting the hardware** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-036 | If two boots in a row end before the firmware has run for 2 s, then the firmware shall enter update mode. | A firmware that crashes at boot would otherwise lock the owner out; two short boots fall back to update mode (HAZ-04). | HAZ-04, D-006 | A | Approved (agent) | A firmware that crashes at boot drops into update mode |
| R-687 | While a key, button or encoder has been in use within the last 500 ms, the firmware shall postpone its USB start attempt. | Starting USB while a key moves made keys start late (#201); USB waits for a quiet moment instead. | D-262, #201, HAZ-04 | A | Approved (owner) | A key played while no computer is connected starts on time |
| R-688 | If a key or button stays held unchanged for 10 s, then the firmware shall resume its USB start attempts. | A key stuck down must not keep USB, and so the installer, away for ever (HAZ-04). | D-262, #201, HAZ-04 | H | Approved (owner) | A key held down does not keep the installer away |
| R-689 | While a voice sounds, a song plays or a sequence plays, the firmware shall postpone its USB start attempt. | USB starts between notes, so it never breaks the music. | D-262, #201, HAZ-04 | H | Draft | A song played while no computer is connected keeps its time |

---

## F-02 Fitting the hardware: CPU, memory, flash

**Why.** Doinua runs on a small CPU with little RAM and flash, next to the stock firmware's data. Budgets with margins keep the audio from breaking up and keep every build installable.

**Use cases:** UC-25. **Manual:** [ref-installing.md](manual/ref-installing.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Fitting the hardware** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-015 | While eight voices sound, the firmware shall spend less than 80 % of the CPU time in interrupts. | The audio runs in interrupts; past 80 % the rest of the app starves and the sound breaks up. | D-016, D-091, HAZ-01 | A | Approved (agent) | Every sound with eight voices fits the CPU |
| R-058 | While four tracks sound eight voices together, the firmware shall spend less than 80 % of the CPU time in interrupts. | The same margin must hold with all four tracks sounding, the busiest normal case. | D-029, D-016, D-091 | A | Approved (agent) | Every sound with eight voices fits the CPU |
| R-016 | The firmware image shall occupy at most 90 % of the app area. | Room left in the app area keeps every next feature and fix installable. | D-001 | A | Approved (agent) | The firmware fits the flash and the RAM |
| R-037 | While the flash is busy, the firmware shall output silence. | The CPU stalls while the flash writes; silence is better than a loud buzz (HAZ-07). | HAZ-07, D-019 | I | Approved (agent) | *(audio_silence before every erase and write, fm1kit/src/device.c)* |
| R-034 | The firmware's RAM sections shall fit their memory regions. | A build whose RAM does not fit fails at start on the FM-1. | D-001 | A | Approved (agent) | The firmware fits the flash and the RAM |
| R-019 | The firmware shall write flash only in the update staging area and in the store's region. | Writing flash anywhere else could break the update path or another firmware's data (HAZ-04, HAZ-05). | D-012, D-022, HAZ-04, HAZ-05 | I | Approved (agent) | *(FM1_FLASH_WRITE_REGIONS in fm1kit/src/device.c; the BSP's flash driver refuses the rest)* |
| R-018 | Each app shall reach the hardware only through `fm1kit.h`. | Apps that touch the hardware directly could break updates and cannot be checked on the host (rule 1). | D-001 | I | Approved (agent) | *(factory/safety.py checks the files in apps/)* |

---

## F-03 Keys, lights, screen and sound

**Why.** The basics a player trusts without thinking: a key sounds its note at once and in tune, lets go cleanly, the lights show the scale, the screen matches what the firmware draws.

**Use cases:** UC-07. **Hazards:** HAZ-02, HAZ-08. **Manual:** [02-concepts.md](manual/02-concepts.md).

**Checked by a person:** *Velocity feels right on a real FM-1* (FM-1)

**Playing and seeing** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-001 | When a piano key is pressed, the FM-1 shall sound the key's note within 15 cents of its equal-tempered pitch. | A key out of tune teaches a wrong note (HAZ-08) and sounds wrong next to other instruments. | D-004, HAZ-08 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-021 | When a piano key is released, the FM-1 shall silence the key's note within 200 ms. | A note that hangs on is a drone a child cannot stop (HAZ-02). | D-004, HAZ-02 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-002 | The firmware shall draw the same pixels as the host simulator for the same input script, compared at the same millisecond. | The factory checks screens on the host; this is what lets a host screen stand for the FM-1's. | D-004 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-003 | While a scale is selected, the hello app shall light the keys of that scale at the dim level. | The lights show which keys belong to the scale, so a player finds the right notes without reading. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-022 | While a scale is selected, the hello app shall light the keys of its tonic at the breathing level. | The tonic is home: a breathing light tells it apart from the rest of the scale. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-023 | While a piano key is held, the hello app shall light that key at the full level. | A player sees which key they are holding. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-024 | When the key changes, the hello app shall light the keys of the new scale within 300 ms. | The lights must follow a key change quickly enough to be trusted while playing. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-004 | While an engine preset is selected, when a piano key is pressed, the FM-1 shall sound the pitch listed for that preset and key in `docs/PLATFORM.md` within 25 cents. | Each preset's pitch table is the reference the oracle and players rely on. | D-014 | A | Approved (agent) | Every engine's first preset plays its note |
| R-054 | The FM-1 shall sound notes on four tracks at once, each track with its own engine and preset. | A song needs chords, bass, melody and drums sounding together, each with its own sound. | D-029 | A | Approved (agent) | Four tracks sound at once with their own sounds |
| R-055 | When the eight voices are in use, the FM-1 shall take a voice of the chords track for a new bass, melody or drums note. | With eight voices, the chords give way first: a missing chord note is heard less than a missing bass or drum hit. | D-029 | A | Approved (agent) | The four tracks share eight voices, chords first |
| R-056 | When the eight voices are in use, the FM-1 shall keep the voices of the bass, melody and drums tracks for them. | The bass, melody and drums carry the song's line and beat; they must not be cut. | D-029 | A | Approved (agent) | The four tracks share eight voices, chords first |
| R-057 | When a note arrives on the drums track, the FM-1 shall play a kick, a snare or a hi-hat by the note's pitch class. | Any note sent to the drums track makes a drum sound, so MIDI and auto parts always play something. | D-029 | A | Approved (agent) | Four tracks sound at once with their own sounds |
| R-044 | When the player starts a sequence, the player shall start each note one step after the previous one, within 2 ms. | Even steps are what make a pattern sound in time. | D-025 | A | Approved (agent) | The player keeps time and note length |
| R-045 | The player shall sound each note for 92 % of a step. | A short gap between steps lets each note be heard on its own. | D-025 | A | Approved (agent) | The player keeps time and note length |
| R-046 | When PLAY is pressed, the hello app shall play its scale over one octave in the selected pattern, looping, at the selected tempo. | The first app shows the scale played; it proves sound, lights and timing together. | D-025 | A | Approved (agent) | PLAY plays the scale up at the tempo |
| R-047 | When PLAY is pressed during playback, the hello app shall stop the playback within 100 ms. | PLAY must stop at once, the way a player expects (HAZ-02). | D-025, HAZ-02 | A | Approved (agent) | PLAY again stops the playing |
| R-048 | While the hello app plays, the hello app shall light the key of the sounding note at the full level. | A player sees which note is sounding. | D-025 | A | Approved (agent) | PLAY plays the scale up at the tempo |
| R-049 | When OCT- or OCT+ is pressed, the hello app shall move the keys down or up one octave, at most two octaves from the start. | The keyboard is two octaves; the octave keys reach the rest without going out of the instrument's range. | D-025 | A | Approved (agent) | OCT- and OCT+ move the keys at most two octaves |
| R-050 | When KNOB1 is turned, the hello app shall select the next pattern in the turn's direction. | A knob turns through the patterns in the direction it turns. | D-025 | A | Approved (agent) | The patterns change the order |
| R-051 | When KNOB2 is turned, the hello app shall change the tempo by 5 BPM per click, within 40 to 240 BPM. | Tempo in 5 BPM steps covers slow practice to fast dance music quickly. | D-025, D-048 | A | Approved (agent) | The patterns change the order |
| R-052 | When an app draws an image from its assets, the firmware shall draw the image's pixels at the given position and scale, leaving its transparent pixels unchanged. | Screens are drawn from images; transparency lets them sit over any background. | D-028 | A | Approved (agent) | The firmware draws the concept's game and study screens |
| R-053 | The firmware shall draw an image only inside the screen, whatever its position. | A drawing outside the screen must never write over other memory. | D-028 | A | Approved (agent) | The firmware draws images inside the screen only |
| R-234 | While a synth track's sound has a glide time above zero, when a key is pressed while another key on that track is held, the FM-1 shall slide the pitch from the held note to the new one over the glide time. | Glide is part of many synth sounds; without it they do not sound like their originals. | D-073, UC-07, ST-46 | A | Approved (owner) | A key pressed while another is held slides there over the glide time |
| R-235 | While a synth track's sound is set to mono, the FM-1 shall sound at most one note at a time on that track: the last key pressed. | Mono sounds (basses, leads) play one note, the last pressed, as on the instruments they copy. | D-073, UC-07, ST-46 | A | Approved (owner) | A mono track sounds the last key, and goes back to the key still held |
| R-236 | When a held key is released on a mono track while another key is still held, the FM-1 shall go back to the note still held. | Going back to the held note is how mono synths are played legato. | D-073, UC-07, ST-46 | A | Approved (owner) | A mono track sounds the last key, and goes back to the key still held |

**Input** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-005 | When a key in the range F3 to C5 is pressed, the FM-1 shall set the level of its note in proportion to the press velocity, within 10 %. | Playing harder or softer is how a player shapes a phrase. | D-017 | A | Approved (agent) | Velocity comes from how hard a key is pressed |
| R-006 | When a key in the range F3 to C5 is pressed harder, the FM-1 shall play its note at a higher level. | A harder press must always sound louder, or velocity cannot be trusted. | D-017 | H | Approved (agent) | Velocity feels right on a real FM-1 |

**Fitting the hardware** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-035 | The firmware shall keep its audio output at or below −6 dBFS. | Headroom keeps the sound clean and limits loudness in headphones (HAZ-01). | HAZ-01, D-008 | A | Approved (agent) | The output stays at or below −6 dBFS |
| R-455 | While MASTER is turned fully down, the firmware shall output silence. | MASTER fully down must mean silence, for a child's ears and for the people around (HAZ-01). | HAZ-01, D-139 | A | Draft | MASTER turned fully down is silent |
| R-458 | When a key or a button is tapped, the firmware shall act on the tap, however short it was. | A child taps quickly; a short tap must count, or the FM-1 feels broken. | D-140 | A | Approved (agent) | Quick taps record on time while the screen is busy |
| R-522 | When the player records 16 sixteenth-note hi-hat hits at 90 BPM, the companion app shall play back 16 hits on the following bar. | Fast hi-hats are the hardest timing case; if 16 come back as 16, the timing holds. | D-140 | A | Approved (owner) | Sixteenth-note hi-hats record and play back on time |
| R-038 | Each app shall flash the whole screen fewer than 3 times in a 1 s interval. | Fast flashing can cause seizures (HAZ-03). | HAZ-03 | I | Approved (agent) | *(review of each app; WCAG 2.3.1 three flashes)* |

---

## F-04 Music theory

**Why.** Every helper (scales, chords, keys found, progressions) rests on the same music theory, ported from Sketchpad and checked against it by the oracle, so what Doinua teaches is correct.

**Use cases:** UC-08. **Manual:** [02-concepts.md](manual/02-concepts.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Music theory** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-017 | The music functions shall return Sketchpad's note names, key spellings and scales for the 24 keys and the 17 scales. | Wrong note names or scales would teach wrong music (HAZ-08); Sketchpad is the reference. | D-005, HAZ-08 | A | Approved (agent) | Note names and scales match Sketchpad in every key |
| R-043 | The music functions shall return Sketchpad's run order for up, down, up and down, and random with a seed. | The arpeggio orders must be the ones Sketchpad teaches. | D-024 | A | Approved (agent) | Run orders and tempo match Sketchpad |
| R-059 | The music functions shall return Sketchpad's triads, with their roots, qualities and Roman numerals, for the seven-note scales in the 12 keys. | The chord pads and the help rest on these triads and their Roman numerals. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-060 | The music functions shall return Sketchpad's root position and two inversions of each triad. | Inversions keep chord changes smooth, as Sketchpad shows them. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-061 | The music functions shall return Sketchpad's judgement of whether a progression's chords belong to a key, and of the key that holds more of them. | Telling whether a progression fits a key is how the help knows what to suggest. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-062 | The music functions shall return Sketchpad's ranking of the keys that played notes could be in, with its verdict on whether they are ambiguous. | Key finding from what was played is the heart of "start anywhere" (UC-00). | D-030, D-027 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-083 | The music functions shall return Sketchpad's notes and chord symbol for each colour chord of a triad in five voicings. | Colour chords (7ths, sus, add9) must be spelled as Sketchpad spells them. | D-033 | A | Approved (agent) | Colour chords, voicings and the next chord match Sketchpad |
| R-084 | The music functions shall return Sketchpad's likely next chord after each chord of a key. | Suggesting the next chord is what makes the chord help useful. | D-033 | A | Approved (agent) | Colour chords, voicings and the next chord match Sketchpad |
| R-095 | The music functions shall return Sketchpad's name for the chord that played notes form. | Naming what is played (UC-08) must give the right chord name. | D-035 | A | Approved (agent) | Names of played chords match Sketchpad |

---

## F-05 Getting around: pages, GLO, help and the top line

**Why.** A player must always know where they are and how to get back: one way to reach the song's settings, the modes, help on every screen and explanations when wanted. Getting lost ends a session.

**Use cases:** UC-00, UC-04, UC-16, UC-17. **Hazards:** HAZ-02. **Manual:** [ref-getting-around.md](manual/ref-getting-around.md), [03-templates.md](manual/03-templates.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Help on every screen (D-034)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-081 | When GLO is held, the firmware shall show help for the current screen. | Help is one hold away on every screen, so no one is stuck. | D-034 | A | Approved (owner) | Holding GLO shows help for the screen |
| R-461 | When GLO is held on a Producer screen, the companion app shall show that screen's own help. | Help about the screen in front of the player answers the question they have now. | D-034 | A | Approved (owner) | Every screen has its own help: the ARP, the REC layer, the sequencer, the kit |
| R-460 | The companion app shall show each screen's help in at most 10 lines, each within the screen's width. | Help that does not fit is not read; ten short lines fit the screen and the attention. | D-034 | A | Approved (owner) | Every help fits the screen |

**The song page and the modes** (concept v0.5 §2.4–2.5, the owner's direction and answers of 2026-11-08 as CV-R4 to CV-R11).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-097 | When K1 turns on the song page, the firmware shall step through AUTO and the 24 keys. | The key is chosen on the song page, AUTO first, then any of the 24 keys. | D-038, D-032 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-098 | When the key or the tempo changes on the song page, the song shall keep its recorded notes. | Changing key or tempo never loses what was played (UC-04). | D-038, D-032 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-463 | When K2 turns on the song page, the companion app shall change the song's tempo by 1 BPM per click, within 40 to 240 BPM. | Tempo in 1 BPM steps on the song page, for matching another song or instrument. | D-181 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-099 | When HOME is held, the firmware shall show the mode picker with Producer, Guided and Game. | The modes are one hold away, from anywhere. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-100 | When a mode is chosen, the firmware shall show that mode's home and colour the screen's top line in the mode's colour. | The colour of the top line tells which mode the player is in. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-102 | When the mode changes, the firmware shall keep the song. | Changing mode must not lose the song. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-103 | When a different mode is chosen in the mode picker, the firmware shall ask for a confirmation before it switches. | A mode change by accident would lose the player's place, so it asks first. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-240 | While the song page shows, when ALGORITHM, PRESETS, OCT- or OCT+ is used, the companion app shall close the song page before it acts. | Song-page settings close before a track control acts, so the player sees what they changed. | D-071 | A | Approved (owner) | The song page closes when the track's sound or octave changes |
| R-241 | When HOME is tapped in Producer mode, the companion app shall close the song page, the REC layer and the open question. | HOME always leads back to the track page, whatever is open. | D-071 | A | Approved (owner) | HOME tapped closes the song page, the REC layer and a question |
| R-242 | While a question waits for its answer, the companion app shall ignore the knobs and newly pressed keys. | A question must be answered with its own keys; a knob or key must not answer it by accident (HAZ-02). | D-071, HAZ-02 | A | Approved (owner) | A question takes the knobs and new keys until it is answered |
| R-243 | When SAVE is tapped on a track page, the companion app shall show HOLD, instead of undoing. | A single tap must not undo; the player sees that undo needs SAVE held. | D-071, R-147 | A | Approved (owner) | SAVE tapped says how to undo and keeps the take |
| R-829 | While the song page shows, when SCL is pressed, the companion app shall show the next of TRACKS, SONG, SETUP's MIDI, SETUP's SYSTEM and SETUP's USB AUDIO, and TRACKS after USB AUDIO. | SCL steps through the song's pages in a fixed order and comes back round, so nothing is more than a few taps away; TRACKS first, where the owner goes most (D-372). | D-301, D-372 | A | Approved (owner) | SCL steps the song pages: TRACKS, SONG, then SETUP's MIDI, SYSTEM and USB AUDIO |
| R-831 | When K4 turns on the song page, the companion app shall tune the FM-1 from -50 to +50 cents. | Tuning the FM-1 lets it play along with acoustic instruments and records. | D-301 | A | Approved (owner) | SONG tunes the FM-1 and SYSTEM darkens the screen when nothing is played; a key wakes it and does nothing else |
| R-244 | When a key is let go while the mode picker shows, the companion app shall stop that key's note. | A key let go must stop its note even when the mode picker is open (HAZ-02). | D-071, HAZ-02 | A | Approved (owner) | A key let go while the modes show stops its note |

**Explanations** (story ST-43; D-052. Moved here from `REQUIREMENTS-PLANNED.md` when built.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-151 | When a knob turns while explanations are on, the companion app shall show what the new value does. | Explanations say what a knob does in words, for players learning the controls. | D-052, UC-00, ST-43 | A | Approved (owner) | A knob explains its value, unless explanations are off |
| R-152 | While explanations are off, the companion app shall show no explanation when a knob turns. | A player who knows the controls is not interrupted. | D-052, UC-00, ST-43 | A | Approved (owner) | A knob explains its value, unless explanations are off |
| R-245 | When the companion app starts without kept settings, the companion app shall have explanations off. | Explanations are on demand; the screen stays clean by default. | D-072 | A | Approved (owner) | A knob explains its value, unless explanations are off |

**Styles on every template** (story ST-48; D-057.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-156 | The companion app shall offer the styles reggae, afrobeats, shatta, reggaeton and drum and bass on the drums, the chord pad, the bass and the melody. | The styles a player wants to make songs in, the same on every track so a song stays in one style (UC-17). | D-057, UC-17, ST-48 | A | Approved (owner) | A style is on every template |

**The low battery icon (D-270)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-700 | While the smoothed FM-1 battery divider reading is between 1 and 560 inclusive, the companion app shall show a low battery icon in the top line where the line has room. | A low battery is shown before the FM-1 stops. | D-270 | A | Approved (owner) | The top line warns only while the battery reading is low |
| R-701 | While the FM-1 battery reading is unavailable or at least 561 after smoothing, the companion app shall hide the low battery icon. | No icon when the battery is fine or cannot be read. | D-270 | A | Approved (owner) | The top line warns only while the battery reading is low |
| R-1063 | While the battery reading is low and the top line has no room, the companion app shall show the low battery icon in the place of the line's last word for 2 s, 6 s apart. | On a busy page the icon hung under the line, over the page. | D-474, R-700, the owner 2026-12-30 ("Could easily show up on top of oct or bpm sometimes") | A | Approved (owner) | On a full top line the low battery icon takes turns with the octave |

**Changing a track's template (#86)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-501 | While TRACKS asks whether to change the template of a track with notes, when that track's knob turns, the companion app shall show the next or previous template in the question. | Changing a track's template with notes on it asks first; the knob shows the choice inside the question. | D-188, #86 | A | Approved (owner) | On TRACKS, a track with notes can be turned past the next template before SAVE |

---

## F-06 Chords

**Why.** Chords are where most songs start and where most people get stuck. The pads play only chords that fit the key, and the help, ideas and auto pages teach progressions while they sound good.

**Use cases:** UC-03, UC-08, UC-12. **Manual:** [ref-chord-play.md](manual/ref-chord-play.md), [ref-chord-ideas.md](manual/ref-chord-ideas.md), [ref-chord-auto.md](manual/ref-chord-auto.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The chords' HELP steps (ST-79)** (D-075; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-246 | While the CHORDS track's PLAY page shows, when K1 turns, the companion app shall step HELP through Free, Key, Shapes and Pads. | The amount of chord help is the player's choice, from none to one-key pads. | D-075, ST-79 | A | Approved (owner) | The chords' HELP steps from Free to Pads |
| R-247 | While HELP is Key, the companion app shall light the key's notes dim and its tonic at half light. | Lighting the key shows which notes make the key's chords. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-248 | While HELP is Key, when one key is held, the companion app shall light the other notes of a chord of the key that holds the held note, with the colour set on K3. | Holding one note shows a whole chord to complete: chords are learned by shape. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-249 | While HELP is Key and a chord is suggested, when SELECT turns, the companion app shall suggest the next chord of the key that holds the notes held. | Turning SELECT offers other chords that hold the note, to explore. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-250 | While HELP is Key, the companion app shall show the key's seven chords and light the chord held. | The seven chords of the key, shown together, are the map of the song's harmony. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-251 | While HELP is Free or Key, when K2 TRANSPOSE is set to whites, the companion app shall shift the keys so that the white keys play the notes of the song's key. | With the whites set to the key, any key's chords are played like C major's. | D-075, ST-79 | A | Approved (owner) | TRANSPOSE whites plays the key on the white keys |
| R-252 | While HELP is Shapes, the companion app shall light the keys of the progression's chord at full light and the keys of its next chord at half light. | Seeing the next chord ahead makes a progression playable on time. | D-075, ST-79 | A | Approved (owner) | Shapes lights the chord to play and the next one |
| R-253 | While HELP is Shapes, when SELECT turns, the companion app shall move to the next chord of the progression in the turn's direction. | Stepping through the progression by hand lets the player practise each change. | D-075, ST-79 | A | Approved (owner) | Shapes lights the chord to play and the next one |

**The chord pads and the progressions (ST-80)** (D-076; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-254 | While HELP is Pads, the companion app shall play on the white keys C to B the chords of the key's degrees I to vii, in each octave of the keyboard. | One key, one chord: the degrees I to vii on C to B make every key's chords playable at once. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-538 | While HELP is Pads, the companion app shall voice the roots of the diatonic chord pads in ascending pitch from left to right, with each repeated degree one octave higher. | Pads that rise left to right match the keyboard, so a progression's shape is felt by hand. | D-161, ST-80 | A | Approved (owner) | Adjacent chord pad roots rise across the keyboard |
| R-708 | While HELP is Pads with a fixed progression selected, the companion app shall assign distinct chords in first-occurrence order from F3 and F4 with compatible alternatives on spare keys, using a single run for more than seven distinct chords. | A player can reorder the progression and try compatible chords without building each voicing by hand. | D-274, D-317, ST-80 | A | Approved (owner) | Pads play progression steps and jump between groups |
| R-709 | When a progression pad is played, the companion app shall advance NEXT from the selected occurrence in the original sequence, preserving its position on suggestions and AGAIN. | A player can improvise and then rejoin the written sequence at the expected step. | D-274, D-317, ST-80 | A | Approved (owner) | Pads play progression steps and jump between groups |
| R-710 | While the progression browser is open, the companion app shall use K1 to select a progression group. | A group jump reaches a style without scrolling through each progression. | D-274, ST-80 | A | Approved (owner) | Pads play progression steps and jump between groups |
| R-255 | While HELP is Pads, when a black key is held with a pad, the companion app shall add the black key's colour to the chord. | A black key adds colour (7th, sus, add9) without new shapes to learn. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-256 | While HELP is Pads, the companion app shall draw the FM-1's 27 keys with the chord or the colour each key plays. | The drawn keyboard shows what each key plays before it is pressed. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-257 | When PROGRESSION turns, the companion app shall show the numbered list of progressions with each one's style and numerals. | Progressions are chosen by style and numerals, so a player learns that songs share them. | D-076, ST-80 | A | Approved (owner) | PROGRESSION opens a numbered menu |
| R-258 | While HELP is Pads, when F5 is pressed, the companion app shall play the progression's next chord in the octave of the last pad. | F5 plays the next chord of the progression: a song with one finger. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-259 | The companion app shall list None, Mine, Follow bass and Follow melody before the styles' progressions. | Own chords and following the bass or melody come first, ahead of the styles' progressions. | D-076, ST-80 | A | Approved (owner) | PROGRESSION opens a numbered menu |

**How the pads play a chord (ST-81)** (D-077; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-260 | While HELP is Pads, the companion app shall play each chord with the note timing and velocities of the FEEL chosen on K4. | The feel turns block chords into a strum or a groove, so pads sound played. | D-077, ST-81 | A | Approved (owner) | FEEL pianist plays the bass first and the inner notes softer |

**Chord ideas (ST-82)** (D-079; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-261 | The companion app shall make each chord idea 2 bars or 4 bars long. | Two or four bars is the length of real progressions and fits the loop. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-262 | While an idea plays, the companion app shall light the keys of the chord now at full light and the keys of the next chord at half light from the bar before it. | Lighting the coming chord a bar early gives time to move the hand. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-263 | While IDEAS shows, when SELECT turns, the companion app shall move to the idea's next chord in the turn's direction and light its keys. | Stepping through an idea's chords lets the player learn it at their own pace. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-264 | When the IDEAS page closes, the companion app shall set SPEED back to full speed. | Leaving IDEAS restores full speed, so the song never stays slow by accident. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |

**Chord auto: song parts (ST-83)** (D-080; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-265 | While the CHORDS track's AUTO page shows, the companion app shall play the style's intro, verse, pre-chorus, chorus, bridge, break and outro calm on the white keys F3 to E4 and with energy on the white keys F4 to E5. | Song parts on the keys, calm low and energetic high, let a player arrange a song live. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-266 | While a part plays on AUTO, when another part's key is pressed, the companion app shall start that part on the next bar. | Changing part on the next bar keeps the music in time. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-267 | While nothing plays, when a part's key is pressed on AUTO, the companion app shall play that part on its own. | Pressing a part's key when nothing plays starts that part, so it can be heard alone. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-268 | While a black key is held on AUTO, the companion app shall apply the black key's move to the part playing. | Black keys vary the part playing (a fill, a stop), as a band does. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-269 | The companion app shall lay out each AUTO part in 2 bars or 4 bars. | Parts of 2 or 4 bars fit the song's loop and its sections. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-270 | While FOLLOW is set to bass or melody, the companion app shall play the AUTO part on the chord of the key that fits the recorded bass or melody at that moment. | Following the recorded bass or melody makes the chords fit what was played first (UC-01, UC-02). | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-1007 | While a chords track's page shows, the companion app shall draw the loop's line under the top line, with the chords recorded on the track and, while the song plays, the playhead. | Every track page shows where the song is in the loop; the chords' pages had lost it (the owner, 2026-12-25: "we should have it there as well"). | D-390, UC-23 | A | Draft | The chords' pages show where the song is in the loop |

---

## F-07 Bass

**Why.** The bass joins the drums to the chords. The track helps from free play to a whole bassline from one finger, always in the song's key.

**Use cases:** UC-01, UC-12. **Manual:** [ref-bass.md](manual/ref-bass.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The bass track** (concept v0.5 BASS.md; its behaviour is in the approved Gherkin scenarios of "Feature: The bass track", per the way of working; the rule that always holds is here).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-104 | The companion app shall keep each note of a bass idea or pattern within the bass's selected scale on the song's key. | A bass idea that leaves the scale would teach a wrong note; it stays in the key. | D-040, D-039 | A | Approved (owner) | The bass keeps its ideas and patterns inside the scale |

**One pattern for the tracks (ST-84)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-271 | While the BASS track's IDEAS page shows, when K3 turns, the companion app shall set the song's speed from half speed to full speed. | Practising a bassline slowly before playing it at full speed (UC-12). | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |
| R-272 | While the BASS track's PLAY page shows, the companion app shall add the octave or the fifth to each note that K4 PLUS names. | Octaves and fifths make a simple bassline sound full with one finger. | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |


**AUTO grooves with the drums; new lines (bass lab v2, D-310).** Why: the bass and the kick together make the groove, and a bass player's fills make it move; the owner asked for funk, electro and a heavier shatta line (2026-12-20).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-853 | While BASS AUTO shows, when K4 turns, the companion app shall choose FOLLOW among off, chords, + kick and + fills. | More following, more groove, on the one knob the child already knows. | D-310 | A | Approved (owner) | AUTO's FOLLOW + fills plays the pattern with a note into each chord change |
| R-854 | While AUTO's FOLLOW is + kick or + fills, the companion app shall move each note of the pattern that lies within an eighth of a recorded kick onto that kick. | A bass on the kick locks with the drums. | D-310 | A | Approved (owner) | The bass locks onto the recorded kick, with fills |
| R-855 | While AUTO's FOLLOW is + kick or + fills, the companion app shall play the chord's root on each recorded kick that holds no note of the pattern. | Every kick gets its bass, as a player would. | D-310 | A | Approved (owner) | The bass locks onto the recorded kick, with fills |
| R-856 | While AUTO's FOLLOW is + fills, when the next bar's chord root differs, the companion app shall play a note a step below that root on the bar's last eighth, held into the next bar. | A note leading into the chord change, sliding on a gliding sound, carries the song forward. | D-310 | A | Approved (owner) | AUTO's FOLLOW + fills plays the pattern with a note into each chord change |
| R-857 | While AUTO's FOLLOW is + fills, the companion app shall play the root an octave up on the "and" of beat 2 when no note of the bar lies within a sixteenth of it. | An octave pop is the funk bass's signature. | D-310 | A | Approved (owner) | The bass locks onto the recorded kick, with fills |
| R-858 | While AUTO's FOLLOW is + fills, the companion app shall play a soft root a sixteenth before each of the first two notes on a kick that have a free sixteenth before them. | Ghost notes give the line its bounce. | D-310 | A | Approved (owner) | The bass locks onto the recorded kick, with fills |
| R-859 | While BASS AUTO shows, the companion app shall mark on the bar's row each note, each ghost note dimmed, each octave pop with an 8, each note into the next chord with a slash mark, and each recorded kick under the row. | The child sees how the bass fits the kick and what each fill is. | D-310 | A | Approved (owner) | AUTO's FOLLOW + fills plays the pattern with a note into each chord change |
| R-860 | While BASS IDEAS or AUTO shows, when K1 turns, the companion app shall offer the styles Electro funk, Soft funk and Electro after Drum & bass. | Funk and electro basslines to learn and play with, as the owner asked. | D-310 | A | Approved (owner) | New bass lines: Electro funk, Soft funk, Electro and Shatta's Wine |
| R-861 | While Shatta is the bass style, the companion app shall offer the line Wine after Bounce and Stab. | A heavier, rolling shatta line, as the owner asked. | D-310 | A | Approved (owner) | New bass lines: Electro funk, Soft funk, Electro and Shatta's Wine |

---

## F-08 Melody

**Why.** A tune over the chords is what makes a song one's own. The melody track shows how each note sits on the chord and offers figures to learn.

**Use cases:** UC-02, UC-11. **Manual:** [ref-melody.md](manual/ref-melody.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The melody track** (stories ST-26 to ST-29, ST-44, ST-49 and ST-50; D-050. Moved here from `REQUIREMENTS-PLANNED.md` when they were built.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-105 | When a melody track opens, the companion app shall start on its PLAY page. | A melody track opens where the player plays, not in a menu. | D-050, UC-11, ST-50 | A | Approved (owner) | Every template opens on PLAY |
| R-106 | The companion app shall offer the song key's pentatonic as the melody's first scale. | The pentatonic has no wrong notes over the key's chords: the safest first scale. | D-050, UC-11, ST-26 | A | Approved (owner) | The melody starts on the key's pentatonic |
| R-107 | While a melody track's HELP is Chord and a chord sounds, the companion app shall light the keys of that chord's notes at the full level. | Lighting the chord's notes shows the safest notes to land on. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-108 | While a melody track's HELP is Chord and a chord sounds, the companion app shall light the keys of the scale's other notes at the half level. | The rest of the scale, dimmer, shows the notes that pass between the chord's notes. | D-050, D-240, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-109 | While a melody track's HELP is Chord, the companion app shall show a played note in green when it is a note of the chord sounding. | Green says "this note is in the chord": the player hears and sees why it sounds settled. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-110 | While a melody track's HELP is Chord, the companion app shall show a played note in amber when it is outside the scale. | Amber says "outside the scale": allowed, but the player knows it is a colour, not a mistake by chance. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-111 | While notes are held on a melody track's PLAY page, the companion app shall show the names of the held notes without their octave. | Naming the notes held teaches their names while playing. | D-050, UC-11, ST-26 | A | Approved (owner) | The melody page shows the notes held, and the chord they make |
| R-112 | While three or more held notes on a melody track form a chord, the companion app shall show the chord's name. | Naming the chord the notes make teaches chords by ear and eye (UC-08). | D-050, UC-11, ST-26 | A | Approved (owner) | The melody page shows the notes held, and the chord they make |
| R-113 | While a track's HELP is Free, the companion app shall show the SCALE and OUTSIDE settings greyed. | Greyed settings show they do nothing while HELP is Free, so no one turns them in vain. | D-050, UC-00, ST-44 | A | Approved (owner) | With HELP Free, the scale's settings are greyed |
| R-114 | While a melody track's HELP is Free, the companion app shall light only the keys being played. | Free means free: the keyboard shows only what is played. | D-050, UC-11, ST-44 | A | Approved (owner) | With HELP Free, the scale's settings are greyed |
| R-115 | When PLUS is 3rd and a key is played, the companion app shall also play the note a third above it in the song's key. | A third above is the simplest harmony; one finger plays a duet. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-116 | When PLUS is 6th and a key is played, the companion app shall also play the note a sixth above it in the song's key. | A sixth above is the other sweet harmony, for variety. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-117 | When PLUS is echo and a key is played, the companion app shall repeat the note twice, softer, a dotted eighth apart. | An echo makes a simple tune sound produced. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-118 | When SCALE turns while chords are recorded, the companion app shall name, for each scale listed, the chord notes it lacks, or show that it fits. | Choosing a scale that fits the recorded chords is how a melody avoids clashes; naming the missing notes teaches why. | D-050, UC-11, ST-49 | A | Approved (owner) | The scale list says which scales fit the chords and what the others lack |
| R-119 | While a melody track is on IDEAS, the companion app shall show the idea's notes falling onto the keys they belong to. | Falling notes show what to play and when, the way rhythm games teach. | D-050, UC-12, ST-27 | A | Approved (owner) | A melody idea falls onto its keys, in versions |
| R-120 | When SELECT turns on a melody track's IDEAS page, the companion app shall play another version of the idea with the same rhythm. | Another version with the same rhythm shows how a figure can change and stay recognisable. | D-050, UC-12, ST-27 | A | Approved (owner) | A melody idea falls onto its keys, in versions |
| R-121 | While a melody pad is held on AUTO, the companion app shall play the style's phrase over that pad's chord, its first bar and its answer in turn. | A phrase and its answer over the chord is how melodies are built; one pad plays it. | D-050, UC-11, ST-28 | A | Approved (owner) | Holding a pad plays a phrase in a style, call and answer |
| R-122 | The companion app shall keep each note of a melody phrase within the melody's selected scale. | An auto phrase must never play a note outside the scale chosen. | D-050, UC-11, ST-28 | A | Approved (owner) | Holding a pad plays a phrase in a style, call and answer |

**HELP Key on the melody (D-240)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-638 | While a melody track's PLAY page shows HELP Key, the companion app shall light the scale's keys at the half level and its tonic at the full level. | HELP Key on the melody shows the scale and its home note, as on the chords. | D-240 | A | Approved (owner) | The melody starts on the key's pentatonic |

---

## F-09 Drums: kits, pads and EDIT

**Why.** A beat that grooves is the floor of every song. Kits, pads, feel, tuning and the EDIT pages give the control of a drum machine without its menus.

**Use cases:** UC-01, UC-10, UC-14. **Manual:** [ref-drums.md](manual/ref-drums.md).

**Checked by a person:** *Tuned drums sound like a drum machine's on the FM-1* (FM-1)

**The drums: the kits and the pads** (stories ST-30, ST-38 and ST-39; D-053. Moved here from `REQUIREMENTS-PLANNED.md` when built.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-124 | The companion app shall give each of the 27 keys its own sound in each drum kit. | Twenty-seven keys, twenty-seven sounds: a whole kit under the hands, like a drum machine's pads. | D-053, UC-10, ST-30 | A | Approved (owner) | Every key is its own drum sound, named on the screen |
| R-125 | When a key is played on a drums track, the companion app shall show the name of its sound. | The sound's name teaches what each key is and helps find the one wanted. | D-053, UC-10, ST-30 | A | Approved (owner) | Every key is its own drum sound, named on the screen |
| R-126 | When PRESETS turns on a drums track, the companion app shall change the track's kit. | Changing the whole kit at once is the quickest way to change a beat's character. | D-053, UC-10, ST-30 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-127 | When PRESETS turns while a key is held on a drums track, the companion app shall change that key's sound to the next of the four kits' sounds. | Swapping one key's sound builds a personal kit (UC-14). | D-053, UC-14, ST-39 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-128 | While a drums track has a key whose sound was changed, the companion app shall name the kit My kit on the top line. | The top line shows the kit is no longer the factory one. | D-053, UC-14, ST-39 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-131 | When a pitched drum sound is tuned, the companion app shall show the note it sounds. | A tuned drum plays a note; showing it lets toms and 808s fit the song's key. | D-053, UC-14, ST-38 | A | Approved (owner) | A tuned pitched drum names its note |

**The drums: AUTO, IDEAS and the feel drawn** (stories ST-31, ST-32 and ST-33; D-054.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-132 | While a drums AUTO pad is held, the companion app shall play its beat of the selected style: main, busy, fill, break or drop. | Holding a pad plays a whole beat in the style, in its main, busy, fill, break or drop version (UC-10). | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-133 | While FILLS is 4 or 8 bars and the main pad is held, the companion app shall play the style's fill in the last bar of each 4 or 8 bars. | A fill at the end of each phrase is what makes an auto beat sound played. | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-134 | While GHOSTS is off, the companion app shall leave the ghost notes out of a drum style's beats. | Ghost notes can be left out for a cleaner, simpler beat. | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-135 | While a drums track is on IDEAS, the companion app shall show the beat's hits falling onto the keys of their sounds. | Falling hits show which drum plays when, so a beat is learned by watching (UC-12). | D-054, UC-12, ST-33 | A | Approved (owner) | A drum beat falls onto its keys to learn |
| R-143 | While a drums track plays with a feel, the companion app shall draw each hit where the feel places it, with a line from its grid position. | Drawing where the feel moves each hit makes swing visible. | D-054, UC-10, ST-31 | A | Approved (owner) | The screen draws where the feel puts each hit |

**The user kit** (story ST-35; D-056.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-137 | When the firmware is built with sound files in `kits/user/`, the build shall put each file on the key its number names and show the rest of its name. | A builder adds their own sounds to the user kit with nothing but files. | D-056, UC-14, ST-35 | A | Approved (owner) | The user kit comes from numbered sound files with a licence |
| R-138 | If `kits/user/` holds sound files without a `LICENSE` file, then the build shall stop. | Every sound shipped must be licensed for sharing; the build refuses sounds without a licence. | D-056, UC-14, ST-35 | A | Approved (owner) | The user kit comes from numbered sound files with a licence |

**One pattern for the tracks (ST-84)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-273 | While the DRUMS track's AUTO page shows, the companion app shall set the feel with K3 and the ghost notes with K4. | Feel and ghost notes are what make an auto beat groove. | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |

**Sample FILTER, EQ and STEREO (#189)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-702 | While EDIT shows a sampled key, the companion app shall offer FILTER after TRIM with type (off, low pass, high pass, band pass), cutoff, resonance and signed amplitude envelope depth. | FILTER on a sampled key shapes its tone, as on an MPC. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |
| R-703 | While EDIT shows a sampled key, the companion app shall offer EQ after FILTER with low, mid and high gains of ±12 dB and a mid frequency from 200 Hz to 8 kHz. | EQ on a sampled key fixes its tone. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |
| R-1061 | When an EQ band of a sampled key is set to a cut, the firmware shall play the inverse of the frequency curve of the same boost. | At -12 dB, LOW took 4 dB off at 100 Hz, and a bump stayed between LOW and MID. | D-473, R-703, the owner 2026-12-30 ("between them there was still a bump") | A | Approved (owner) | An EQ cut takes off what the same boost adds |
| R-1062 | While EDIT shows EQ, the companion app shall draw the frequency curve that the key plays. | The drawing was a sketch that did not match the sound. | D-473, R-703, the owner 2026-12-30 ("at least more elegant") | A | Approved (owner) | An EQ cut takes off what the same boost adds |
| R-704 | While EDIT shows a sampled key, the companion app shall offer STEREO before PAD FX with width, delay, detune and mix and keep the three pages with the song, defaulting to bypass for older songs. | STEREO widens a sampled key; older songs stay as they were. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |

**The DRUMS track's PLAY knobs and EDIT pages (ST-96)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-739 | When K1 turns on a drums key's LEVEL, the companion app shall change the level by 1 a click from 0 to 100, with 80 as loud as level 8 was. | Level steps of 1 from 0 to 100, with old songs sounding the same. | D-267, ST-96 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-995 | When a drums key's VELOCITY, REVERB or a PAD FX send, a kit effect's COMP, CLIP, TAPE, LOFI, DRIVE, CRUSH, FEEDBACK or SIZE, a GLITCH AMOUNT, DEPTH or MIX, or a sequence's STRENGTH turns by one click, the companion app shall change it by 1 from 0 to 100. | Small steps let a player set what they hear (#225, the owner: "there is no point in having so big jumps"). | D-374, #225 | A | Approved (owner) | A knob of 100 steps moves 1 a click |
| R-997 | When a song or a kit saved with an amount of 0 to 10 is read, the companion app shall play that amount as ten times its value. | Songs and kits saved before the finer steps sound as they did. | D-374, #225 | A | Approved (owner) | A knob of 100 steps moves 1 a click |
| R-367 | While a drums track's PLAY page shows, when K1 turns, the companion app shall change the level of the key played last. | Level of the last key played, on a knob: balancing a kit without a menu. | D-121, replaces R-129, ST-96 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-378 | When EDIT is tapped on a drums track, the companion app shall show the KIT, SOUND, TRIM and PAD FX pages in turn. | EDIT on drums steps through its pages, the same way every time. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-379 | While EDIT KIT shows, when PRESETS turns, the companion app shall give the key played last the next sound of the list of the kits' sounds. | On EDIT KIT, PRESETS changes the sound of the key being edited. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-381 | When a key gets a new sound, the companion app shall set that key's settings to their defaults. | A new sound starts clean, without the old sound's settings. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-382 | While EDIT KIT shows, when K2 turns, the companion app shall set how much the key's level follows the velocity, from fixed to 100. | Velocity sensitivity per key: a steady kick, an expressive hat; in 100 steps since #225 (the owner: "there is no point in having so big jumps"). | D-121, ST-96, D-374 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-384 | While EDIT SOUND shows, when a knob turns, the companion app shall leave the key silent. | Turning a knob on EDIT SOUND must not play the key unasked. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-385 | While EDIT SOUND shows, when SELECT turns, the companion app shall set the key's mute group to off, A, B, C or D. | Mute groups (an open hat cut by a closed one) are how drum machines make hats sound real. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-386 | When a key of a mute group sounds, the companion app shall stop the other keys of that group within 10 ms. | A cut within 10 ms is heard as a choke, not as two sounds. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |

**The drums PLAY page (#216)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-752 | While a drums track's PLAY page shows, when K3 turns, the companion app shall change the decay of the key played last. | K3 sets the decay of the key last played, on the PLAY page. | #216, ST-96, replaces R-369 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-753 | While a drums track's PLAY page shows, when K4 turns, the companion app shall change the reverb send of the key played last. | K4 sets the reverb send of the key last played. | #216, ST-96, replaces R-370 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-754 | While a drums track's PLAY page shows and the sequence plays, the companion app shall keep the key played last by hand as the key shown. | The key shown stays the one played by hand, not the one the sequence plays. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY keeps the key played by hand while the beat plays |
| R-755 | While a drums track's PLAY page shows a kit other than SAMPLE, the companion app shall draw the kit's keyboard in the sounds' family colours, with the key played last marked and a pink dot on each key that plays a sample. | The kit's keyboard in family colours shows the kit at a glance. | #216, ST-96, replaces R-373 | A | Approved (owner) | DRUMS PLAY shows the sound played last and a keyboard of the kit |
| R-756 | While a drums track's PLAY page shows, the companion app shall show the name of the key played last, its key, and whether it plays ONE SHOT or NOTE ON, with its mute group and REVERSE when they are set. | The key's name and how it plays, at a glance. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY shows the sound played last and a keyboard of the kit |
| R-757 | While a drums track's PLAY page shows the SAMPLE kit, the companion app shall draw the whole take with its slice boundaries, the slice of the key played last lit and each slice's key under it. | The SAMPLE kit shows its take with the slices on it. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY on the SAMPLE kit shows the take and its slices |

**The drum map v2** (story ST-95; D-121, D-122.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-363 | The companion app shall play the 12 drum sounds AUTO and IDEAS use on the keys F3 to E4 of each kit, in the drum map's order: F3 kick, F#3 hat, G3 snare, G#3 open hat, A3 clap, A#3 shaker, B3 rim, C4 tom 1, C#4 ghost, D4 tom 2, D#4 perc, E4 tom 3. | The same 12 roles on the same keys in every kit, so AUTO, IDEAS and the player's hands always find the kick on F3. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-364 | When a key from F3 to E4 is played on a drums track, the companion app shall show the key's drum map role. | The role name (kick, snare...) is what a beginner needs to know. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-365 | When a key from F4 to G5 is played on a drums track, the companion app shall show the name of its sound. | The upper keys hold extra sounds, named by what they are. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-366 | While a drums track plays AUTO or IDEAS, the companion app shall play each drum part on its drum map key. | Auto beats and ideas play through the drum map, so they work with any kit. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-1069 | While a drums track's IDEAS or AUTO page shows, the companion app shall colour on its keyboard the keys the beat plays. | A player who knows the key of a part can put the sound they want there. | D-479, #462, UC-10, the owner 2026-12-31 ("highlight the keys that are used") | A | Approved (owner) | AUTO and IDEAS light the keys the beat plays |
| R-1070 | While a drums track's IDEAS page shows and the song is stopped, the companion app shall list the key and the name of each part of the beat. | The names say what each key is for; while IDEAS plays, its falling hits need the room. | D-479, #462, UC-10 | A | Approved (owner) | AUTO and IDEAS light the keys the beat plays |
| R-1071 | While help shows on a drums track's IDEAS or AUTO page, the companion app shall list the key of each of the 12 drum parts. | Someone building a kit needs every part's key, also those this beat leaves out. | D-479, #462, UC-10, the owner 2026-12-31 ("And the help screen too") | A | Approved (owner) | AUTO and IDEAS light the keys the beat plays |
| R-1072 | While a drums track's IDEAS or AUTO page shows, the companion app shall mark with a pink dot each key of the beat that holds a recorded sound. | The player sees which of their own sounds the beat uses. | D-479, #462, UC-10 | A | Approved (owner) | AUTO and IDEAS light the keys the beat plays |
| R-1073 | While a drums track's IDEAS or AUTO page shows, the companion app shall light at the full level the keys the beat plays, except the key of the next hit on IDEAS. | The player finds on the keys themselves which sounds the beat uses, to change them on PLAY. | D-479, #462, UC-10, the owner 2026-12-31 ("putting light in the keys that we use is a good idea") | A | Approved (owner) | AUTO and IDEAS light the keys the beat plays |
| R-1108 | While CHOP shows with SLICES on random, when PRESETS turns, the companion app shall cut the take again into at most 16 slices, each starting on a 16th of the take's tempo. | Uneven cuts make another beat of the same take; on the beat they still fit the song. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | CHOP cuts at random places on the beat, and again with PRESETS |
| R-1109 | When a slice plays, the companion app shall fade it in over at least 2 ms and, with DECAY on full, out over its last 8 ms. | A cut in the middle of a wave clicks (the owner, 2026-12-31: "i dont want clipping so each slice needs a small fade in/out"). | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear |
| R-1110 | While a drums track's SHUFFLE page plays, the companion app shall play only the lit keys: at first the slices of SAMPLE or the sounds recorded on MY KIT. | The lit keys say what goes into the shuffle, the same on every kit. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear |
| R-1111 | While SHUFFLE shows, when a key has been held for 500 ms, the companion app shall put its sound into the shuffle or take it out. | One slice out changes the beat at once, live. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE mixes the keys you choose on any kit, and keeps the knobs over power-off |
| R-1112 | While SHUFFLE plays, when PRESETS turns, the companion app shall play another order from the next bar line. | A new order that starts on the bar stays in time. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear |
| R-1113 | While SHUFFLE plays with REC on, the companion app shall write each slice it plays into the sequence in place of the earlier notes of the shuffled keys. | What is heard is what is kept; a pass replaces the one before, and the other drums stay. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear |
| R-1114 | When REC goes off on SHUFFLE, the companion app shall play the recorded notes alone until PRESETS or a knob turns. | The beat is not heard twice. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear |
| R-1115 | When the song plays a drums note recorded backwards or an octave up, the song player shall play that key's slice backwards or an octave up. | The tricks heard live are in the recording. | D-498, #472, UC-10, the owner 2027-01-01 ("About the shuffle, yes!") | A | Approved (owner) | A recorded slice keeps its direction and its octave |
| R-1116 | When a key is pressed twice on PUT with K4 on kit, the companion app shall make 12 sounds from the chosen slice on F3 to E4 of the MY KIT chosen. | A clap or a door becomes a whole kit. | D-499, #475, UC-10, the owner 2027-01-01 ("Sounds amazing. Worth trying.") | A | Approved (owner) | One slice becomes a kit of 12 sounds, and each can be made again |
| R-1117 | If one of the keys F3 to E4 of that MY KIT holds a sample, then the companion app shall ask before it makes the kit. | A recorded sound is not lost by a key press. | D-499, #475, UC-10, the owner 2027-01-01 ("Sounds amazing. Worth trying.") | A | Approved (owner) | The player's own sounds are asked about before a kit replaces them |
| R-1118 | When PRESETS turns on ONE SOUND while a made key is held, the companion app shall make another version of that key's sound alone. | One weak drum is changed without losing the others. | D-499, #475, UC-10, the owner 2027-01-01 ("Sounds amazing. Worth trying.") | A | Approved (owner) | One slice becomes a kit of 12 sounds, and each can be made again |
| R-1119 | When PRESETS turns back on ONE SOUND with the knobs unchanged, the companion app shall make the sound it had before. | A good one turned past is not gone. | D-499, #475, UC-10, the owner 2027-01-01 ("Sounds amazing. Worth trying.") | A | Approved (owner) | One slice becomes a kit of 12 sounds, and each can be made again |
| R-1120 | When PRESETS turns on ONE SOUND with no made key held, the companion app shall make the 12 sounds anew. | Many kits come from one sound. | D-499, #475, UC-10, the owner 2027-01-01 ("Sounds amazing. Worth trying.") | A | Approved (owner) | One slice becomes a kit of 12 sounds, and each can be made again |
| R-1121 | The companion app shall tune the two notes and the bass of the kit to the song's tonic, or to its fifth or octave. | They are in tune with the other tracks. | D-499, #475, UC-10, the owner 2027-01-01 ("In tune is good.") | A | Approved (owner) | The notes and the bass made from a sound are in tune |

**Drum tuning (D-265)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-720 | While a drums track's PLAY page shows, when K2 turns, the companion app shall change the tuning of the key played last. | Tuning the last key played, on a knob, as on a drum machine. | D-265, replaces R-368 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-721 | When TUNE turns on a drums key, the companion app shall tune that key from 24 semitones down to 24 semitones up. | Two octaves each way covers a deep 808 to a high tom. | D-265 | A | Approved (owner) | A synthesized drum tunes two octaves each way, as a drum machine does |
| R-722 | When a synthesized drum sound with a tone is tuned, the firmware shall move its tone by the whole tuning and its noise by half of it. | Tone and noise tuned apart keep a tuned drum sounding like a drum, not a sped-up recording. | D-265 | A | Approved (owner) | A synthesized drum tunes two octaves each way, as a drum machine does |
| R-723 | When a synthesized drum sound is tuned down, the firmware shall lengthen its decay by a factor that doubles at 24 semitones down. | Lower drums ring longer on real drum machines; the decay follows. | D-265 | H | Approved (owner) | Tuned drums sound like a drum machine's on the FM-1 |
| R-724 | When a noise drum sound is tuned down, the firmware shall darken it with a low-pass filter that falls with the tuning. | A lowered noise drum must sound darker, as a bigger cymbal or shaker would. | D-265 | H | Approved (owner) | Tuned drums sound like a drum machine's on the FM-1 |

**What a take holds: note, key, tempo (ST-101)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-445 | While EDIT SOUND shows a pitched sound, when K1 turns, the companion app shall tune it to the nearest note first and then a semitone a step. | Tuning a sample snaps to the nearest note first, then moves in semitones, so it lands in tune. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |

**The sampler: TAKE, CHOP and MY KIT (ST-99)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-426 | While EDIT SOUND shows a sample, the companion app shall limit its GAIN to the gain that brings its peak to 0 dBFS. | Gain stops where the sample's peak reaches full scale, so it cannot distort. | D-121, ST-99, D-215 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |
| R-427 | While a sample's take is gone, the companion app shall limit its START and END to the part kept. | When a take is gone, START and END stay within what remains. | D-121, ST-99 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |

**A drum sound played as notes and chords: ENV (ST-100)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-428 | When ENV is pressed on a drums track page, the companion app shall show NOTES for the key played last. | ENV on drums plays the key's sound melodically: a sample becomes an instrument. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-429 | While NOTES or CHORDS shows, when ENV is pressed, the companion app shall show the other of the two. | ENV switches between notes and chords with one button. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-430 | While NOTES shows 16 LEVELS on velocity, the companion app shall play the key's sound on the 16 white keys from 6 % to 100 % of its level. | Sixteen levels of one sound, as on an MPC, for finger drumming with dynamics. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-431 | While NOTES shows 16 LEVELS on tune, the companion app shall play the key's sound on the 16 white keys from 7 semitones down to 8 semitones up. | Sixteen pitches of one sound, as on an MPC, to play a sample as a melody. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-432 | While NOTES shows FREE or KEY, the companion app shall play the key's sound at each key's own note. | FREE and KEY play the sound at each key's own note, like a piano. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-433 | While NOTES shows KEY, the companion app shall light the keys of the song's scale and its tonic in full. | KEY lights the song's scale so the sampled melody stays in key. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-434 | While NOTES shows WHITES, the companion app shall play the song's scale on the white keys from its tonic. | WHITES puts the song's scale on the white keys: no wrong notes. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-435 | While CHORDS shows, when a white key is played, the companion app shall play the song key's chord on that key's letter with the key's sound. | A sample played as the song's chords, one key per chord (UC-22). | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-436 | While CHORDS shows and a black key is held, the companion app shall add that black key's colour to the chords played. | Black keys add colour to the sampled chords, as on the CHORDS track. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-437 | While CHORDS shows, when F5 is played, the companion app shall play the progression's next chord. | F5 plays the next chord of the progression with the sample. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-438 | While CHORDS shows, when G5 is played, the companion app shall play the last chord again. | G5 repeats the last chord, for rhythm. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-439 | While CHORDS shows, when F#5 is played, the companion app shall keep the colour held on the chords played. | F#5 keeps the colour held, so it need not be held down. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-440 | While REC records on NOTES or CHORDS, the companion app shall record each note on the drums track with its pitch. | What is played on NOTES or CHORDS is recorded with its pitch, so it plays back as played. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |

**Drum EDIT like an MPC (#121)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-628 | While EDIT TRIM shows, the companion app shall set the key's START, END, ATTACK and DECAY with K1, K2, K3 and K4. | TRIM sets where a sample starts and ends and how it fades in and out, as on a sampler. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-629 | While EDIT SOUND shows, the companion app shall set the key's TUNE, GAIN, REVERSE and PLAY (ONE SHOT or NOTE ON) with K1, K2, K3 and K4. | SOUND sets the sample's pitch, level, direction and how it plays. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-630 | While a key plays ONE SHOT with DECAY FROM START, when it sounds, the companion app shall fade it to silence over its DECAY from the end of its ATTACK. | A one-shot fades from the end of its attack: the classic drum-machine decay. | D-215, D-242, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-631 | While a key plays NOTE ON, when it is released, the companion app shall fade it to silence over its DECAY. | NOTE ON samples fade after the key is released, like a held instrument. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-632 | While a key's DECAY is FULL, the companion app shall play it without a fade (ONE SHOT to its END; NOTE ON until it is released). | FULL plays the sample untouched. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-633 | While EDIT SOUND shows, the companion app shall name SELECT's setting MUTE GROUP. | SELECT's setting is named on the screen, so the player knows what it does. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-634 | While EDIT KIT shows, when PRESETS turns, the companion app shall open the drum sound list over the page, for the key played last. | The sound list opens over EDIT KIT for the key being edited. | D-215, #121 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-635 | While EDIT shows a key with a kit sound, the companion app shall show START, END, GAIN and REVERSE as not used. | Settings that do not apply to a kit sound are shown as not used, so no one turns them in vain. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-636 | While the drum sound list shows, when K1 turns, the companion app shall go to the next kit, to the sound it was left on. | K1 jumps between kits and returns to where each was left. | D-215, #121 | A | Approved (owner) | A held key's PRESETS opens the drum sound list, as the sound browser |
| R-637 | While a drums key is held, when PRESETS turns, the companion app shall open the drum sound list for that key. | Holding a key and turning PRESETS opens the list for that key from any page. | D-215, #121 | A | Approved (owner) | A held key's PRESETS opens the drum sound list, as the sound browser |

**Added with #292**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-851 | While REVERSE is on for a key holding a sample, the companion app shall draw that key's wave back to front. | REVERSE is heard backwards, so it should also look backwards. | #292 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |

**Added with #293**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-852 | When K3 turns on EDIT TRIM, the companion app shall set the key's ATTACK from 0 ms to 2 s. | Slow swells (pads, bowed sounds) need attacks longer than 100 ms. | #293 | A | Approved (owner) | A key's ATTACK reaches 2 s |

**DECAY FROM (D-242)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-640 | While a key plays ONE SHOT with DECAY FROM END, when it sounds, the companion app shall fade it to silence over its DECAY so that the fade ends where the sound ends. | Decay from the end shapes a sample's tail without cutting its beginning. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-641 | While EDIT TRIM shows, when SELECT turns, the companion app shall switch the key's DECAY FROM between END and START. | SELECT switches where the decay is measured from. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-642 | When a key gets a new sound, the companion app shall set its DECAY FROM to END. | A new sound starts with decay from its end, the safe default. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-643 | The companion app shall step DECAY by 5 ms up to 100 ms, by 25 ms up to 500 ms and by 100 ms up to 3 s, with FULL as the last step to the right. | Small steps where small changes are heard, big steps where they are not. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-1060 | While a key plays ONE SHOT with DECAY FROM END, when its DECAY knob turns left from FULL, the companion app shall lengthen the fade step by step from 5 ms until it covers the sound. | A slice's end is cleaned with a click or two, and the fade grows towards its start as the knob turns. | D-472, R-640, R-643, the owner 2026-12-30 ("fix the end a bit and add more and more towards the left") | A | Approved (owner) | DECAY FROM END grows from the sound's end as K4 turns left |
| R-644 | When a song saved before DECAY FROM loads, the companion app shall give each of its keys the DECAY it was saved with, FROM START. | Old songs sound as they did before DECAY FROM existed. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-645 | While EDIT TRIM shows, the companion app shall draw the key's fade as straight lines from silence at its start: up over ATTACK, full, then down to silence where its DECAY ends. | The fade drawn shows what ATTACK and DECAY do before it is heard. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |

---

## F-10 Sampler and MY KIT

**Why.** Recording one's own sounds and playing them as drums, notes or chords turns the FM-1 into the player's own instrument. Takes and MY KITs are kept safely in flash.

**Use cases:** UC-14, UC-15, UC-21, UC-22. **Hazards:** HAZ-05, HAZ-06. **Manual:** [ref-drums.md](manual/ref-drums.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Added with D-303**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-844 | While PUT shows in the sampler of Studio, when K4 turns, the companion app shall choose one, each or GRAIN. | The child can turn their own recording into a Grain cloud without leaving the sampler. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-845 | While PUT is GRAIN, when G5 is pressed twice, the companion app shall put the slice chosen on G5 of the MY KIT chosen. | The same double press as PUT one, so there is nothing new to learn. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |

**The DRUMS track's PLAY knobs and EDIT pages (ST-96)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-389 | When SAVE is held on the save panel, the companion app shall store the kit's keys in the MY KIT K1 chose. | Saving the kit keeps a player's own kit for every song (UC-14). | D-121, ST-96 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |

**The sampler: TAKE, CHOP and MY KIT (ST-99)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-405 | When LFO is tapped on a drums track, the companion app shall show the TAKE and CHOP pages in turn. | LFO on drums opens the sampler: TAKE records, CHOP cuts. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-406 | While TAKE shows and no take records, the companion app shall draw the input's level with its peak and two marks, at -6 dBFS and -1 dBFS. | The level meter with marks shows when the input is too quiet or about to clip. | D-121, ST-99, D-204 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-407 | While TAKE shows with START on sound, when REC is tapped, the companion app shall start recording when the input passes -34 dBFS. | Starting on sound catches the first hit without a silent gap. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-462 | While TAKE shows, the companion app shall set the input's level with K1 and START with K2. | Input level and START at hand on TAKE, where they are needed. | D-143, ST-99 | A | Approved (owner) | TAKE's knobs are the first two: K1 the input's level, K2 START |
| R-408 | While a take records, when REC is tapped, the companion app shall stop recording. | REC stops the take, as it started it. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-409 | When a take reaches 9.6 s, the companion app shall stop recording. | A take ends at the space the SAMPLE kit has. | D-121, D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-410 | If REC is tapped on TAKE while the SAMPLE kit has been played or chopped, then the companion app shall ask before replacing its take. | A take that was played with or chopped is work; replacing it asks first. | D-121, D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-411 | The firmware shall record a take into the SAMPLE kit's flash as 4-bit IMA ADPCM at 22050 Hz. | ADPCM at 22 kHz fits seconds of sound in the flash and sounds good enough for samples. | D-121, D-132, ST-99 | I | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-448 | When a take ends, the companion app shall put the whole take on F3 of the SAMPLE kit as one slice. | The whole take on F3 can be played at once after recording. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-449 | When a take ends, the companion app shall set CHOP's SLICES to 1. | A new take starts unchopped. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-450 | While the SAMPLE kit is the drums track's kit, the companion app shall play the take's slices on the keys from F3 up, in order. | The slices play on the keys in order, so the take is playable straight away. | D-132, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-451 | The companion app shall keep the SAMPLE kit's take and its slices over power-off. | A take survives power-off, like the song. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-412 | While CHOP shows, when K4 turns, the companion app shall cut the take into 1, 2, 4, 8 or 16 equal slices or at its hits. | Equal slices or slices at the hits: the two ways samplers chop. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-413 | While CHOP shows, when a key is played, the companion app shall play the slice whose number the key's position gives. | Each key plays its slice, so the chop is heard at once. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-414 | While CHOP shows, when SELECT turns, the companion app shall choose the next slice and play it. | SELECT steps through the slices, playing each. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-415 | While CHOP shows, when OCT+ is pressed, the companion app shall split the slice chosen at the play line, or in its middle while it is silent. | Splitting at the play line places a cut where it was heard. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-416 | While CHOP shows, when OCT- is pressed, the companion app shall join the slice chosen to the slice before it. | Joining undoes a cut too many. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-417 | The companion app shall cut a take into 27 slices at most. | Twenty-seven slices: one per key. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-418 | While CHOP shows, when REC is tapped, the companion app shall switch the put mode on or off. | REC switches to putting slices on a kit's keys. | D-121, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-419 | While CHOP's put mode is on, when a key is pressed twice, the companion app shall copy the slice chosen onto that key of the MY KIT that PRESETS chose. | Pressing twice puts the slice, so one press can preview the key first. | D-121, D-132, D-470, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-420 | While CHOP's put mode is on, when a key is pressed, the companion app shall show the key and play what that key of the MY KIT has now. | Hearing what a key holds before replacing it avoids overwriting a sound by mistake. | D-121, ST-99, D-214 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-421 | While CHOP's put mode is on with K4 PUT on each, when a key is pressed twice, the companion app shall copy each slice onto the keys from that key up of the MY KIT that PRESETS chose. | Putting each slice on consecutive keys lays a whole chop out at once. | D-121, D-132, D-470, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-423 | If a slice would take a MY KIT past 7 s of sound, then the companion app shall keep the kit as it was and show that it is full. | A full kit is never left half changed; the player is told. | D-121, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-424 | The firmware shall keep MY KIT 1 (7 s), MY KIT 2 (7 s) and the SAMPLE kit (9.6 s) in the flash from 0x9F000 to 0xE0000. | The samples' flash region is fixed, away from the update path and other firmwares' data (HAZ-04, HAZ-05). | D-121, D-132, ST-99 | I | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-452 | When SAVE is held on an EDIT page of a drums track, the companion app shall show MY KIT 1 and 2 to save the kit to. | SAVE held on EDIT saves the kit to one of the two MY KITs. | D-132, replaces R-388, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-453 | The companion app shall keep MY KIT 1 and 2 over power-off. | MY KITs survive power-off. | D-132, replaces R-390, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-454 | When PRESETS turns on a drums track's PLAY page, the companion app shall step through the built-in kits, then MY KIT 1, MY KIT 2 and SAMPLE. | PRESETS reaches the player's kits after the built-in ones. | D-132, replaces R-391, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |

**What a take holds: note, key, tempo (ST-101)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-441 | When a take with one pitch is recorded, the companion app shall show its note and its cents from that note. | The note and cents show whether a sampled note is in tune. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-442 | When a take of 1.5 s or more without one pitch is recorded, the companion app shall show its key when one of the 24 keys fits it. | A sampled phrase's key tells which song it fits. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-443 | When a take of 1.5 s or more without one pitch is recorded, the companion app shall show its tempo when one from 70 BPM to 180 BPM fits it. | A sampled loop's tempo tells how to match the song. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-444 | While TAKE shows a key, when SELECT turns, the companion app shall ask to make it the song's key. | A sampled phrase can set the song's key in one step. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-446 | While FIT is speed, when a slice is put on a key, the companion app shall tune that key so the take's tempo matches the song's. | FIT speed tunes the slice so the loop plays at the song's tempo. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-447 | While FIT is slices, when each slice is put on keys, the companion app shall offer to write the take's first bar as notes at the song's tempo. | FIT slices writes the loop's rhythm as notes, so the slices replay the loop at any tempo. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |

**Sampler fixes (#102, #114, #117, #118, #129)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-619 | When a take ends, the firmware shall mute the FM-1's sound until the take is saved. | Muting until the take is saved avoids feedback and noise while the flash writes (HAZ-07). | D-203, #102 | A | Approved (agent) | A take records at once, and is saved with the sound muted after it ends |
| R-621 | When a key of MY KIT 1 or 2 changes on a drums track, the companion app shall keep that change in that MY KIT. | A change to a MY KIT key is kept in that kit at once, so it is never lost (#117). | D-205, #117 | A | Approved (owner) | A MY KIT key's change is kept at once, and a kit change asks first on a track with notes |
| R-622 | While a drums track has notes, when PRESETS turns with no key held, the companion app shall ask before it changes the kit. | Changing the kit under recorded notes changes the song's sound; it asks first. | D-205, #117 | A | Approved (owner) | A MY KIT key's change is kept at once, and a kit change asks first on a track with notes |
| R-623 | When a slice is put on a drum key, the companion app shall name that key SLICE. | A key holding a slice is named SLICE so it is recognisable. | D-210, #118 | A | Approved (owner) | A key keeps its role name until a slice is put on it, then it is named SLICE |
| R-624 | When a slice is put on a full MY KIT, the companion app shall ask whether to clear that kit's samples. | When a MY KIT is full, the player can clear its samples to make room. | D-211, #129 | A | Approved (owner) | A full MY KIT asks to be cleared, and once cleared takes slices again |
| R-625 | When the clear is confirmed, the companion app shall give each key of that MY KIT that held a slice its kit sound. | Cleared keys go back to their kit sounds, never to silence. | D-211, #129 | A | Approved (owner) | A full MY KIT asks to be cleared, and once cleared takes slices again |
| R-626 | When a slice is put on a full MY KIT, the companion app shall first free the space of the slices that no key holds. | Unused slices are freed first, so a kit is full only when it really is. | D-212, #129 | A | Approved (owner) | A slice taken off a MY KIT key gives its space back when the kit needs it |
| R-627 | While CHOP's put mode is on, the companion app shall mark with a dot each key of the chosen MY KIT that holds a slice. | Dots show which keys already hold slices before putting another. | D-214, #114 | A | Approved (owner) | PUT marks your slices and plays the key you select |
| R-1056 | When the sampler closes with no slice put and no kit chosen since it opened, the companion app shall load on a drums track that played MY KIT 1 or 2 that MY KIT again. | Hearing or taking a sample must not change the kit a player's beat uses. | D-469, D-214, ST-99, the owner 2026-12-30 ("I expected to go back to my kit") | A | Approved (owner) | Leaving the sampler gives the drums their MY KIT again |
| R-1057 | While CHOP's put mode is on, when PRESETS turns, the companion app shall choose MY KIT 1 or 2 as the kit slices go to. | PRESETS picks the kit everywhere else, and it must not change the kit the beat plays by accident here. | D-470, ST-99, the owner 2026-12-30 ("Yes do it") | A | Approved (owner) | PUT takes the MY KIT from PRESETS, and K1 still moves the slice's start |
| R-1058 | While CHOP's put mode is on, when K1 turns, the companion app shall move the start of the slice chosen. | A slice can be trimmed right before it is stored, with the knobs CHOP already uses. | D-470, ST-99, the owner 2026-12-30 ("Yes do it") | A | Approved (owner) | PUT takes the MY KIT from PRESETS, and K1 still moves the slice's start |
| R-620 | While a take records, the companion app shall draw the take's wave as it comes in, below the screen's rows that hold the take. | Drawing the wave while recording shows the take is coming in. | D-203, D-204 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |

**SILENCE (#315)** (D-320; the owner, 2026-12-21: "One thing to add to sound edit maybe is the ability to create silence ... Pick start, end, and silence it with an are u sure ... Only for samples. The silence has a decay and attack so it avoids clipping", and on silence-lab v1: "Feels right. With the option to manually fine edit the silences". Studio only. Draft: the owner's OK is asked in the PR.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-884 | While the firmware is Studio and the key played last holds a slice, when EDIT is tapped on TRIM, the companion app shall show SILENCE. | SILENCE sits after TRIM, where the part a key plays is chosen. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-885 | While SILENCE shows, when K1 or K2 turns, the companion app shall move FROM or TO by 5 ms a click and show half a second of the wave round the edge that moves. | A pause is cut by ear and by eye, to the edge of a word. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-886 | While SILENCE shows, when K3 turns, the companion app shall set FADE to the next of 2, 5, 10 and 20 ms. | A fade out before and in after the silence avoids clicks. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-887 | While SILENCE shows, when K4 turns, the companion app shall set FROM and TO to the next part of the key's sample that stays below a twentieth of its loudest for 0.12 s or more. | The pauses of a phone recording are found for the player, then fine-tuned with K1 and K2. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-888 | While SILENCE shows, when SELECT turns, the companion app shall ask before it silences the part. | Silencing cannot be undone. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-889 | While SILENCE asks, when PLAY is pressed, the companion app shall silence the key's sample from FROM to TO, fading out over FADE before FROM and in over FADE after TO. | Background noise in a voice's pauses goes, without a click. | D-320, #315 | A | Draft | SILENCE silences the part chosen, with fades |
| R-890 | While SILENCE asks, when a button other than PLAY is pressed, the companion app shall keep the sample as it was. | Anything but yes is no. | D-320, #315 | A | Draft | HOME keeps the sample as it was |
| R-891 | When a part of a sample is silenced, the firmware shall keep the sample after the fade in as it was. | The rest of the sample and the keys that play it sound as before. | D-320, #315 | A | Draft | A silenced part lands back on the sample exactly |
| R-892 | While the firmware is Learn, the companion app shall leave SILENCE out of the EDIT pages. | Learn keeps its flash; its EDIT pages are as before. | D-320, #315 | A | Draft | Learn has no SILENCE page |

**RESAMPLE (#329)** (D-336; the owner, 2026-12-23: "do and explore resample while u work in samples ... So we can reuse the 10 sec sample recording from our own audio with fx? The cpu is the limit so worth checking", and on sampler-lab v17: "Build it". The lab put FROM on K1; the firmware's TAKE knobs start at K1 (D-143), so FROM is K4, and the lab follows.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-935 | While TAKE shows and no take records, when K4 turns, the companion app shall set FROM to the USB input or to Doinua. | One knob chooses what the take hears: the phone or Doinua's own sound. | D-336, #329 | A | Approved (agent) | A take of Doinua's own sound plays back as loud as it played |
| R-936 | While FROM is Doinua, the firmware shall take into the take the song's mix after the track effects, the delay and the reverb, without the click, the sound effects and the USB input. | Doinua's sounds with their effects become a sample; the click and the phone never do. | D-336, #329 | A | Approved (agent) | A take from Doinua leaves the USB input out |
| R-937 | While FROM is Doinua, the companion app shall draw the level of Doinua's mix on TAKE's meter. | The meter shows what REC would take. | D-336, #329 | A | Approved (agent) | A take of Doinua's own sound plays back as loud as it played |
| R-938 | The firmware shall take Doinua's mix into a take at the level it plays, so that the take played on a key at full velocity sounds as loud as the sound did. | A resampled sound is as loud as it was, not 8 dB quieter. | D-336, #329 | A | Approved (agent) | A take of Doinua's own sound plays back as loud as it played |
| R-939 | While the song plays with START on next bar, when REC is tapped, the companion app shall start the take on the next bar line. | A loop taken on the bar chops cleanly. | D-336, #329 | A | Approved (agent) | A take from Doinua starts on the next bar, without the click |
| R-940 | While FROM is Doinua and the song is stopped, when REC is tapped, the companion app shall start the song from its top and the take on the song's first beat. | Most people press REC and expect to hear the song and get it from the start (the owner: option A). | D-336, #329 | A | Approved (agent) | With the song stopped, REC plays the song and takes it from its first beat |
| R-941 | When a take that REC started the song for ends, the companion app shall stop the song. | REC again stops both, as it started both. | D-336, #329 | A | Approved (agent) | With the song stopped, REC plays the song and takes it from its first beat |

---

## F-11 Sounds: browser, Sound Edit and the engines

**Why.** Finding a sound quickly, then shaping it with pages that show what each knob does, for every engine. A player keeps their own sounds as USER presets.

**Use cases:** UC-07, UC-17. **Manual:** [ref-sound-browser.md](manual/ref-sound-browser.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Sound Edit for every engine (#141)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1041 | When a player opens Sound Edit on a Tine sound in Studio, the companion app shall show Tone and Motion as the first two pages. | Players can shape electric keys by ear with four knobs per page. | D-441, #415, UC-07 | A | Approved (owner) | Tine plays a chord and edits Tone and Motion |
| R-1043 | When a player recalls a Tine USER preset in Studio after restart, the companion app shall restore the eight native controls. | A saved keyboard sound keeps its touch and movement. | D-441, #415, UC-07 | A | Approved (owner) | A USER Tine keeps both edit pages after restart |
| R-705 | While Sound Edit shows a supported pitched engine, the companion app shall offer LFO with rate, depth, target and wave. | An LFO on every engine that supports it. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-706 | While Sound Edit shows a supported pitched engine, the companion app shall offer two signed mod wheel routes. | Mod wheel routes for expression. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-707 | When a USER sound is recalled, the companion app shall restore the saved LFO and MOD settings. | USER sounds keep their LFO and MOD. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-1064 | While Sound Edit shows LFO, the companion app shall offer on RATE the note lengths `4 BARS`, `2 BARS`, `1 BAR`, `1/2`, `1/4`, `1/8`, `1/8T`, `1/16` and `1/16T`, then the speeds in Hz. | A wobble in time comes first, and a speed can still be set by hand. | D-475, #454, UC-07, the owner 2026-12-30 ("Perfect") | A | Approved (owner) | Rolling Wah's own LFO follows the song's tempo |
| R-1065 | While an LFO's RATE is a note length, the firmware shall run that LFO at that length at the song's tempo. | The wobble sits in the song, also after the tempo turns. | D-475, #454, UC-07, the owner 2026-12-30 | A | Approved (owner) | Rolling Wah's own LFO follows the song's tempo |
| R-1066 | While the song plays and an LFO's RATE is a note length, the firmware shall start that LFO's cycle on the song's grid. | A wah at the right speed but between the beats still sounds wrong. | D-475, #454, UC-07, the owner 2026-12-31 ("Ok") | A | Approved (owner) | Rolling Wah's own LFO follows the song's tempo |
| R-1067 | While a track plays a Juno-106 sound, when LFO is pressed, the companion app shall show the sound's own LFO and the added LFO 2 in turn. | A sound's own wobble could be heard but not changed. | D-475, #454, UC-07, the owner 2026-12-31 ("Yes build it.") | A | Approved (owner) | Rolling Wah's own LFO follows the song's tempo |
| R-1068 | When a Juno-106 sound is saved in USER, the companion app shall keep its own LFO's RATE, PITCH, CUTOFF and DELAY with it. | A saved sound keeps all its settings. | D-475, #454, ST-46, the owner 2026-12-31 ("Ok") | A | Approved (owner) | A Juno saved in USER keeps its own LFO |
| R-690 | When Sound Edit opens on a Phase sound, the companion app shall show its PHASE and LINE pages, each with its picture. | Phase sounds' own pages, with pictures. | D-263, #141 | A | Approved (owner) | Init Phase shows its own pages, drawn as the lab draws them |
| R-691 | When Sound Edit opens on a Lo-fi sound, the companion app shall show its CHIP and MOTION pages, each with its picture. | Lo-fi sounds' own pages, with pictures. | D-263, #141 | A | Approved (owner) | Init Lo-fi shows its own pages, drawn as the lab draws them |
| R-692 | When Sound Edit opens on a Trio sound, the companion app shall show its OSC and TONE pages, each with its picture. | Trio sounds' own pages, with pictures. | D-263, #141 | A | Approved (owner) | Init Trio shows its own pages, drawn as the lab draws them |
| R-693 | When Sound Edit opens on a Organ Wheel sound, the companion app shall show its BARS and TONE pages, each with its picture. | Organ sounds' drawbars, with pictures. | D-263, #141 | A | Approved (owner) | Init Organ Wheel shows its own pages, drawn as the lab draws them |
| R-694 | When Sound Edit opens on a Noise sound, the companion app shall show its SOURCE and MOVE pages, each with its picture. | Noise sounds' own pages, with pictures. | D-263, #141 | A | Approved (owner) | Init Noise shows its own pages, drawn as the lab draws them |
| R-695 | When A.ENV is edited on a Felucca engine's sound, the firmware shall shape that sound's level with the edited attack, decay, sustain and release. | The amp envelope edited is the one heard. | D-263, #141 | A | Approved (owner) | A Felucca sound's A.ENV edit is kept in the saved sound |
| R-696 | When a Felucca engine's sound with an edited A.ENV is saved, the companion app shall keep that A.ENV in the saved sound. | A saved sound keeps its envelope. | D-263, #141 | A | Approved (owner) | A Felucca sound's A.ENV edit is kept in the saved sound |

**fmini-1's Minimoog engine (ST-70)** (D-086; drafts for the owner: the owner asked for the sounds on 2026-11-21, "So you can implement all sounds".)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-307 | When an FMini sound plays a note, the firmware shall sound the note within 15 cents of its pitch. | Every engine must play in tune with the others. | D-086, ST-70 | A | Draft | An FMini sound plays its note in tune and stops when released |
| R-308 | While a track plays an FMini sound, the firmware shall sound at most four of the track's notes at once. | Four notes per FMini track keeps the eight voices shared fairly between tracks. | D-086, ST-70 | A | Draft | FMini plays the owner's 66 picks, four notes at most a track |

**ST-92, Bass Something 2 (Draft, work order of 2026-11-23).**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-316 | When a Bass Something 2 sound is chosen, the companion app shall select its matching factory patch. | Each sound name plays the factory patch it names, as on the original synth. | D-095, ST-92, UC-07 | A | Draft | The Sound Browser selects each picked Bass Something 2 patch |
| R-317 | While a track plays a Bass Something 2 sound, the firmware shall sound at most one of the track's notes at once. | Bass Something 2 is a mono bass synth; one note at a time is how it sounds right. | D-095, ST-92, UC-07 | A | Draft | Bass Something 2 plays one voice per track |
| R-318 | When Square Solo plays C4, the firmware shall sound the note within 15 cents of its pitch. | Every preset must play in tune. | D-095, ST-92, UC-07 | A | Draft | Square Solo plays the selected note and releases it |
| R-319 | When a note is played with Sync Lead selected, the firmware shall sound OberVave Sync Lead. | A preset's name must bring the sound it names. | D-096, ST-72, UC-07 | A | Draft | OberVave Sync Lead sounds when played |
| R-320 | When Shadow Arp is selected, the firmware shall enable the track arpeggiator with the factory settings. | Shadow Arp is an arpeggio sound; it plays as one when chosen. | D-097, ST-72, UC-07 | A | Draft | Selecting Shadow Arp enables the track arpeggiator |

**CoralFlower VA (ST-73, Draft)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-321 | When a note is played with Punch Bass selected, the firmware shall sound CoralFlower Punch Bass. | A preset's name must bring the sound it names. | D-098, ST-73, UC-07 | A | Draft | CoralFlower Punch Bass sounds when played |
| R-322 | When a CoralFlower VA sound is chosen, the companion app shall select its matching factory patch. | Each sound name plays the factory patch it names. | D-098, ST-73, UC-07 | A | Draft | The Sound Browser selects each picked CoralFlower VA patch |
| R-1107 | When a sound is chosen in the Sound Browser, the companion app shall set the track's reverb send to the value the sound's list entry gives. | A sound starts dry or nearly so and the child adds reverb; basses start with none (the owner, 2026-12-31: "I can always add, but i prefer to start from dry"). | D-497, UC-07, the owner 2026-12-31 | A | Draft | A sound from the Sound Browser starts with its list's reverb |
| R-1140 | When a sound whose list entry gives a bend range is chosen in the Sound Browser, the companion app shall set the track's bend range to that value. | A whistle lead is played by bending it a whole octave, so it comes ready for that (the owner, 2027-01-01: "Whistle: sure!"). | D-506, UC-07, the owner 2027-01-01 | A | Draft | WHISTLE LEAD bends a whole octave, and the next sound two semitones |
| R-1141 | When a sound whose list entry gives no bend range is chosen after one whose entry does, the companion app shall set the track's bend range to 2 semitones. | The octave belongs to the whistle: another sound must not jump an octave by surprise. | D-506, UC-07 | A | Draft | WHISTLE LEAD bends a whole octave, and the next sound two semitones |

**FMini factory arpeggios (ST-77, Draft)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-323 | When a chosen FMini patch has its factory arpeggiator enabled, the companion app shall play that pattern using the track's arpeggiator. | FMini patches that came with arpeggios play them, as on the original. | D-099, ST-77, UC-07 | A | Draft | FMini Pluck Arp plays through the track arpeggiator |

**Clean Punch (ST-94, Draft).**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-326 | When Clean Punch plays C3, the firmware shall sound the note within 15 cents of its pitch. | Every preset must play in tune. | D-101, ST-94, UC-07 | A | Draft | Clean Punch plays low notes in tune and releases them |
| R-327 | When a Clean Punch note is released, the firmware shall return its output to silence within 400 milliseconds. | A note must end cleanly when released. | D-101, ST-94, UC-07 | A | Draft | Clean Punch plays low notes in tune and releases them |

**Sub Bass and Bass Guitar (#209)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-804 | When Sub Bass plays C3, the firmware shall sound the note within 15 cents of its pitch. | The two bass presets must be in tune with the rest of the song. | D-288, #209, UC-07 | A | Approved (owner) | Sub Bass plays low notes in tune and releases them |
| R-805 | When a Sub Bass note is released, the firmware shall return its output to silence within 400 milliseconds. | A bass note must end cleanly, or it muddies the next one. | D-288, #209, UC-07 | A | Approved (owner) | Sub Bass plays low notes in tune and releases them |
| R-806 | When Bass Guitar plays C3, the firmware shall sound the note within 15 cents of its pitch. | The two bass presets must be in tune with the rest of the song. | D-288, #209, UC-07 | A | Approved (owner) | Bass Guitar plays low notes in tune and releases them |
| R-807 | When a Bass Guitar note is released, the firmware shall return its output to silence within 400 milliseconds. | A bass note must end cleanly, or it muddies the next one. | D-288, #209, UC-07 | A | Approved (owner) | Bass Guitar plays low notes in tune and releases them |

**Moog Bass, a preset from the owner's recording (#170)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-909 | When Moog Bass plays C3, the firmware shall sound the note within 15 cents of its pitch. | A preset matched to a recording must still be in tune with the song. | D-326, #170, UC-07 | A | Draft | Moog Bass plays in tune, sounds on its lowest notes and releases them |
| R-910 | When Moog Bass plays E1, the firmware shall sound the note. | The owner asked that the bass stays good on its lowest notes, where basses often fail. | D-326, #170, UC-07 | A | Draft | Moog Bass plays in tune, sounds on its lowest notes and releases them |
| R-911 | When a Moog Bass note is released, the firmware shall return its output to silence within 400 milliseconds. | A bass note must end cleanly, or it muddies the next one. | D-326, #170, UC-07 | A | Draft | Moog Bass plays in tune, sounds on its lowest notes and releases them |

**Sub 37-style sounds after AMBER37 (D-344)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-951 | When Taurus Pedal plays C2, the firmware shall sound the note within 15 cents of its pitch. | A sound matched to a recording must still be in tune with the song. | D-344, UC-07 | A | Draft | Taurus Pedal plays in tune and releases |
| R-953 | When Tribe plays F2, the firmware shall sound the note within 15 cents of its pitch. | A sound matched to a recording must still be in tune with the song. | D-344, UC-07 | A | Draft | Tribe plays in tune and releases |
| R-954 | When a Taurus Pedal, Duo Lead or Tribe note is released, the firmware shall return its output to silence within 2.6 seconds, its delay and reverb tails included. | A held sound must end, or it muddies what follows. | D-344, UC-07 | A | Draft | Taurus Pedal plays in tune and releases |

**Sounds kept from the owner's audition (#383, D-402, D-404)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1024 | When a sound kept from the owner's audition (#383) plays a held note at velocity 100, the firmware shall keep the sound's peak below 60000 of the mix's full scale. | A factory sound must leave room in the mix and never clip on its own. | #383, D-402, D-404, UC-07 | A | Draft | Every sound kept from the owner's audition sounds, stays below the clip and ends |
| R-1025 | When a note of a sound kept from the owner's audition (#383) is released, the firmware shall end the note within 10 seconds. | A note let go must end, or the voices run out. | #383, D-402, D-404, UC-07 | A | Draft | Every sound kept from the owner's audition sounds, stays below the clip and ends |
| R-1030 | When the player confirms a new USB preset with HOME and the computer remains connected, the firmware shall save the preset in a free USER slot. | A copy keeps other sounds intact. | #325, D-413, UC-07 | A | Draft | HOME saves a new USB sound and another button cancels its replacement |
| R-1031 | If the player cancels a USB preset replacement with another button, then the firmware shall keep the selected USER sound unchanged. | The player decides on the instrument. | #325, D-413, UC-07 | A | Draft | HOME saves a new USB sound and another button cancels its replacement |

**Explore a loop several ways (D-331, #330)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-927 | While CHORDS PLAY is in Pads, the companion app shall offer Smooth after Wide on K3. | Shared notes stay in one octave across the pad row and AGAIN repeats the voicing. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Smooth |
| R-928 | While Pads follows bass, when SELECT turns right, the companion app shall play a diatonic seventh on the recorded bass note at NEXT. | Turn left to restore the plain chord. Letter pads stay available. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Follow2 |
| R-929 | While Pads follows melody, when SELECT turns right, the companion app shall play a diatonic seventh containing the recorded scale note at NEXT. | Turn left to restore the original harmony without changing the melody. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Follow3 |
| R-930 | While CHORDS AUTO shows, the companion app shall offer Bass 7 and Mel 7 on K4 independently of Pads. | The same song can have a plain verse and a richer live accompaniment. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Auto7 |
| R-931 | While CHORDS AUTO shows, the companion app shall append Trance, Ambient, Disco, House, E-Funk and Chill to K1 STYLE. | The existing part keys and bar transitions work across more styles. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Trance |
| R-932 | While CHORDS AUTO plays Ambient in C maj with FOLLOW off, the companion app shall start the verse on Csus2. | A suspended opening leaves space for a melody. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Ambient |
| R-933 | While ARP shows, the companion app shall offer Hat Lift, Brush Snare, Ride Bell, Conga Talk, Rim Skip and Shaker Air at positions 23 to 28 on each track. | Existing DRUMS patterns keep their stored numbers and leftward shortcuts. | D-331, #330, UC-07 | A | Approved (owner) | Pocket HatLift |
| R-934 | While ARP plays Hat Lift at the same rate on MELODY and DRUMS, the companion app shall use the same attack times and accents on both tracks. | Move a rhythm to a synth without changing STEPS or FEEL. | D-331, #330, UC-07 | A | Approved (owner) | Pocket Pluck |

**The trap kit: the TRAP drum kit and Trap 808 (D-328)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-914 | When the TRAP kit's F3 key is struck, the firmware shall return its output to silence within 2 seconds. | A kick that rings on muddies the next beat. | D-328, UC-07 | A | Draft | The TRAP kit plays its 808 kick and a log drum on the tom keys |
| R-917 | While the Doinua kit is there, the firmware shall offer TRAP after Doinua in the drum track's PRESETS. | Songs keep the kit number they saved; the new kit comes last. | D-328, UC-07 | A | Draft | The TRAP kit plays its 808 kick and a log drum on the tom keys |
| R-918 | When the TRAP kit's C4, D4 or E4 key is struck, the firmware shall play a log drum that is silent within 1.2 seconds. | The log drum on three close notes plays a figure without a melody track. | D-328, UC-07 | A | Draft | The TRAP kit plays its 808 kick and a log drum on the tom keys |
| R-915 | When Trap 808 plays the C4 key, the firmware shall sound C3 within 15 cents. | The 808 carries the bass line, so it must be in tune with the song. | D-328, UC-07 | A | Draft | Trap 808 plays in tune and sounds on its low notes |
| R-916 | When Trap 808 plays the E2 key, the firmware shall sound the note. | Trap 808s sit at the bottom of the range, where basses often fail. | D-328, UC-07 | A | Draft | Trap 808 plays in tune and sounds on its low notes |

**Bigger basses: Punch Plus, Sub Bass Plus and Bass Guitar Plus (D-348)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-955 | When Punch Plus plays C3, the firmware shall sound the note within 15 cents of its pitch. | The bigger bass must stay in tune with the song. | D-348, UC-07 | A | Draft | Punch Plus plays low notes in tune and releases them |
| R-956 | When a Punch Plus note is released, the firmware shall return its output to silence within 400 milliseconds. | A bass note must end cleanly, or it muddies the next one. | D-348, UC-07 | A | Draft | Punch Plus plays low notes in tune and releases them |
| R-957 | When Sub Bass Plus plays C3, the firmware shall sound the note within 15 cents of its pitch. | The bigger bass must stay in tune with the song. | D-348, UC-07 | A | Draft | Sub Bass Plus plays low notes in tune and releases them |
| R-958 | When a Sub Bass Plus note is released, the firmware shall return its output to silence within 400 milliseconds. | A bass note must end cleanly, or it muddies the next one. | D-348, UC-07 | A | Draft | Sub Bass Plus plays low notes in tune and releases them |

**The Grain engine (#142, Draft).** (D-300; the owner, 2026-12-19: "the idea is the presets and at least a couple of melodic samples that we can ship to get the people started", each Grain sound with its own sample, a simple animation, no SOURCE knob; the lab: Sound Edit lab, engine Grain.) Why: a sample turned into pads, textures and voices that move; the first sounds work before anything is recorded. Studio only (Learn has no room for the samples). Putting a MY KIT slice to GRAIN and saving it with a USER sound are the next story.

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-818 | When a key plays a Grain sound, the firmware shall sound the note as overlapping grains read from the sound's sample. | Grains read from a sample turn any recording into a pad or texture. | D-300, #142, UC-07 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-819 | When a key plays a Grain sound, the firmware shall shift its grains' pitch by the key's interval from C4. | Grain sounds play in tune across the keyboard. | D-300, #142, UC-07 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-820 | While a Grain note is held, the firmware shall sound no more than four of its grains at once. | Four grains at once keeps the engine within its CPU share. | D-300, #142 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-821 | When a factory Grain sound is chosen, the firmware shall play the factory sample that sound names. | Each factory Grain sound brings its own sample. | D-300, D-424, #142, UC-07 | A | Draft | Both Grain sounds play the one sample that ships |
| R-822 | When Init Grain is chosen, the firmware shall keep the track's Grain sample. | Init Grain keeps the sample chosen, so editing starts from what is there. | D-300, #142, UC-07 | A | Draft | Both Grain sounds play the one sample that ships |
| R-823 | When a factory Grain sample plays, the firmware shall move it by the semitones that bring its strongest pitch class to the key's. | Factory samples are moved to the song's key, so they fit without tuning by hand. | D-300, #142, UC-07 | A | Draft | Both Grain sounds play the one sample that ships |
| R-824 | While the firmware is Learn, the companion app shall list no Grain sound. | Learn has no room for the Grain engine; it lists no sound it cannot play. | D-300, D-251, #142 | A | Draft | Learn lists no Grain sound |
| R-1034 | While the firmware is Studio, the companion app shall list the Grain sounds in their own group, GRAIN, after FX and before VOCODER. | Grain sounds play a sample, not a synth; a group of their own says so and points to your own samples. | D-424, #142 | A | Draft | The Grain sounds have their own group, before VOCODER |
| R-1037 | While the firmware is Studio TEST, when K3 turns on SETUP SYSTEM, the companion app shall play the busy scene shown on the six tracks until power-off. | One session on the FM-1 hears the same busy songs the CPU gate measures (D-432). | #407, D-434 | A | Approved (owner) | The TEST firmware plays a busy scene and counts the budget, and leaves the kept song alone |
| R-1038 | While a TEST scene plays, the companion app shall not keep the song. | The owner's own song in flash is never replaced by a test scene. | #407, D-434 | A | Approved (owner) | The TEST firmware plays a busy scene and counts the budget, and leaves the kept song alone |
| R-1039 | While the firmware is Studio TEST and SETUP SYSTEM shows, the companion app shall show the voices sounding, the notes the budget lost, the audio halves finished late and the budget's estimate of the mix. | What the voices' budget does on the real FM-1 is seen while it plays. | #407, D-434 | A | Approved (owner) | The TEST firmware plays a busy scene and counts the budget, and leaves the kept song alone |
| R-1040 | While the firmware is Studio TEST and SETUP SYSTEM shows, the companion app shall show in the Cores row the KB of the data cache the FM-1 took as RAM at power-on. | Whether an FM-1 lends its cache as RAM, the room for the audio code (#418), is seen on the FM-1 itself. | #418, D-436 | A | Approved (owner) | The TEST firmware shows the cache it lent as RAM |
| R-825 | While the GRAIN page shows, the companion app shall draw the sample's outline with the grain window at POSITION, as wide as SIZE is of the sample. | Seeing the grain window on the sample shows what POSITION and SIZE do. | D-300, #142 | A | Draft | The GRAIN and MOTION pages draw the sample and the grain window |
| R-826 | While the MOTION page shows, the companion app shall draw the path SCAN moves the grains along and the band SCATTER spreads them over. | Drawing the SCAN path and the SCATTER band shows what the motion does. | D-300, #142 | A | Draft | The GRAIN and MOTION pages draw the sample and the grain window |
| R-827 | While a Grain note sounds and its GRAIN or MOTION page shows, the companion app shall draw each grain sounding where it reads, as tall as its envelope. | Seeing each grain sound makes granular synthesis understandable. | D-300, #142 | A | Draft | The grains move over the sample while a note sounds |
| R-828 | While a Grain note sounds and its GRAIN or MOTION page shows, the companion app shall draw a ring over each grain that sounds an octave up. | Rings mark the grains an octave up, so the shimmer is seen. | D-300, #142 | A | Draft | The grains move over the sample while a note sounds |
| R-846 | When PUT GRAIN stores a slice on a MY KIT's G5, the firmware shall play that slice on the tracks whose sound is a Grain sound. | A recorded slice is what Grain should play, not a factory sample. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-847 | While a track's Grain sample is its sound's own, the firmware shall play the factory sample its Grain sound names. | A Grain sound plays as designed until the child gives it their own sample. | D-303, #286, UC-07 | A | Approved (owner) | The GRAIN and MOTION pages draw the sample and the grain window |
| R-848 | While the GRAIN page shows, the companion app shall name the sample Grain plays, the MY KIT and its key or the factory sample's name, over the outline's top right. | The child can see which sample the cloud is made of. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-849 | While Grain's SAMPLE page shows, when K1 turns, the companion app shall choose the track's Grain sample among the factory samples and the MY KITs holding a slice. | Any slice from any MY KIT can feed Grain, not only the last one put. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-850 | While Grain's SAMPLE page shows a MY KIT, when K2 turns, the companion app shall choose the key of that MY KIT whose slice Grain plays, among the keys holding one. | The child picks the exact slice by key, as they put it. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-1035 | While Grain's SAMPLE page shows a MY KIT, when K3 turns, the companion app shall choose the last key of the span Grain plays, from the K2 key up through the keys whose slices go on in the same take. | A take chopped and put on keys can be played whole again by Grain, its slices end to end. | #401, UC-07 | A | Approved (owner) | Grain plays a span of MY KIT keys as one sample |
| R-1036 | While a track's Grain span reaches past its key, the firmware shall play the slices from the key to the span's last key as one sample. | The cloud is made of the whole phrase, not of one slice. | #401, UC-07 | A | Approved (owner) | Grain plays a span of MY KIT keys as one sample |

**FM-106's Juno-106 engine (ST-71b)** (D-090; drafts for the owner, from "Let's go with the other engines!", 2026-11-22.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-312 | When a Juno-106 sound plays a note, the firmware shall sound the note within 15 cents of its pitch. | Every engine must play in tune with the others. | D-090, ST-71b | A | Draft | A Juno-106 sound plays its note in tune and stops when released |
| R-313 | While a track plays a Juno-106 sound, the firmware shall sound at most five of the track's notes at once. | Five notes for the Juno matches its sound's chords within the shared voices. | D-090, ST-71b | A | Draft | The Juno-106 plays the owner's 28 picks, five notes at most a track |

**Editing a sound while it plays (ST-69)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-342 | When an FMini sound's cutoff is edited during a held note, the firmware shall apply the edited cutoff to that note. | An edit is heard on the note held, so a sound is shaped by ear. | D-108, ST-69, UC-07 | A | Draft | FMini cutoff edits affect a held note |

**Sound Edit pages (ST-46)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-344 | While an FMini track is on its playing page, when EDIT is tapped, the companion app shall show OSC. | EDIT on an FMini track opens its first sound page. | D-072, ST-46, UC-07 | A | Draft | EDIT opens the native FMini oscillator and filter |
| R-345 | While the FMini FILTER page shows, when K1 is turned, the companion app shall update the same cutoff shown by PERFORM FILTER. | The filter's cutoff is one value, whichever page shows it. | D-110, ST-46, UC-07 | A | Draft | EDIT opens the native FMini oscillator and filter |
| R-346 | While an FMini oscillator sounds, when its waveform is edited, the firmware shall apply the waveform to the held note. | A waveform change is heard on the note held. | D-110, ST-46, UC-07 | A | Draft | FMini oscillator edits affect a held note |
| R-347 | When ENV is pressed from F.ENV on a Producer sound track, the companion app shall show A.ENV. | ENV steps from the filter envelope to the amp envelope. | D-072, ST-46, UC-07 | A | Draft | ENV opens the native FMini contours |
| R-348 | When the release of an FMini amp envelope is edited, the firmware shall apply its selected time to the note's release. | The release set is the release heard. | D-111, ST-46, UC-07 | A | Draft | FMini envelope edits change the amp release |
| R-349 | While VOICE shows for a supported sound, when K4 is turned, the companion app shall change the track's pitch bend range. | The bend range is set where the voice is set. | D-112, ST-46, UC-07 | A | Draft | VOICE changes the track bend range |
| R-350 | While a supported track's bend range is 12 semitones, when pitch bend reaches its upper endpoint, the firmware shall raise the sounding note by one octave. | A 12-semitone range bends a full octave, as players expect. | D-112, ST-46, UC-07 | A | Draft | VOICE changes the track bend range |
| R-351 | When LFO is pressed on a Producer sound track, the companion app shall open LFO. | LFO opens the modulation page on sound tracks. | D-072, ST-46, UC-07 | A | Draft | LFO opens the editable FMini modulation |
| R-352 | While a note is held on an FMini track, when the LFO adds volume modulation, the firmware shall vary the note's level. | LFO to volume makes tremolo. | D-113, ST-46, UC-07 | A | Draft | FMini LFO changes a held sound |
| R-353 | While an FMini MOD route targets cutoff with negative amount, when the modulation wheel is raised, the companion app shall lower the active cutoff. | A negative route lowers the cutoff as the wheel rises, as on the original. | D-114, ST-46, UC-07 | A | Draft | MOD applies a signed cutoff route |
| R-354 | While the modulation wheel offsets the track's effects, the firmware shall retain the base effect sends. | The wheel's effect offsets go back to the sends set. | D-114, ST-46, UC-07 | A | Draft | Wheel offsets preserve base FX sends |
| R-355 | While FMini FILTER shows, the companion app shall display the selected track's live spectrum. | A live spectrum shows what the filter does to the sound. | D-115, ST-46, UC-07 | A | Draft | FILTER shows the FMini spectrum while playing |
| R-356 | While a C4 sine sounds on the selected FMini track, the firmware shall report the largest spectrum value in the band nearest its fundamental. | The spectrum must show the note where it is. | D-115, ST-46, UC-07 | A | Draft | Spectrum measures the selected FMini track |
| R-357 | While an FMini note sounds on the selected track, the companion app shall display its envelope marker on the selected envelope page. | A marker on the envelope shows where the note is in it. | D-116, ST-46, UC-07 | A | Draft | Sound Edit plots the sounding note's markers |
| R-358 | While an FMini note is releasing, the firmware shall report the falling envelope level. | The marker must fall with the release. | D-116, ST-46, UC-07 | A | Draft | FMini motion reports live contour and phase |
| R-359 | While EDIT FILTER shows on a Juno-106 track, when K1 is turned, the companion app shall change the same cutoff shown on PERFORM FILTER. | The filter's cutoff is one value, whichever page shows it. | D-117, ST-46, UC-07 | A | Draft | Juno EDIT FILTER shares the active cutoff |
| R-360 | While a selected Juno-106 note sounds, the firmware shall publish its energy in the selected track spectrum. | The spectrum works for the Juno too. | D-117, ST-46, UC-07 | A | Draft | Juno native filter edits affect a held note |
| R-361 | While ENV shows on a Juno-106 track, when an envelope knob is turned, the companion app shall edit the native ADSR shared by the filter and amplifier. | The Juno has one envelope for filter and amp; the page edits that one. | D-118, ST-46, UC-07 | A | Draft | Juno edits its shared ADSR on one ENV page |
| R-362 | While the selected Juno-106 voice is releasing, the firmware shall report its native envelope level. | The envelope marker follows the Juno's envelope. | D-118, ST-46, UC-07 | A | Draft | Juno reports its shared native envelope |
| R-525 | While a factory preset label is visible in the Sound Browser or Sound Edit, the companion app shall display it in title case with established acronyms capitalized. | Preset names are spelled consistently, in title case with known acronyms in capitals. | ST-46, UC-07 | A | Draft | Factory preset labels use title case |
| R-526 | While FILTER is open for a VA preset, when a filter knob is turned, the companion app shall edit that knob's native VA parameter. | The filter knobs edit the sound's filter. | ST-46, UC-07 | A | Draft | Init VA opens the native filter |
| R-527 | While A.ENV or F.ENV is open for a VA preset, when a knob is turned, the companion app shall adjust the corresponding native envelope stage. | The envelope knobs edit the sound's envelopes. | ST-46, UC-07 | A | Draft | Init VA has independent amplifier and filter envelopes |
| R-646 | While a track plays a Juno-106 sound, when EDIT opens, the companion app shall show the pages DCO, SUB, FILTER, ENV, VOICE and LFO, starting on DCO. | The Juno's pages follow its front panel, so its sounds are edited as on the original. | D-243, ST-46; LFO: D-475, #454, the owner 2026-12-31 ("Yes build it.") | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-647 | While EDIT DCO shows a Juno-106 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's RANGE (16', 8', 4'), WAVE (SAW, PULSE, SAW+PULSE), PWM or PWM BY (MANUAL, LFO). | DCO is the Juno's oscillator section. | D-243, ST-46 | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-648 | While EDIT SUB shows a Juno-106 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SUB, NOISE, HPF (BASS +, FLAT, LOW CUT, MORE CUT) or CHORUS (OFF, I, II, I+II). | SUB holds the sub oscillator, noise, high-pass and the famous chorus. | D-243, ST-46 | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-649 | While a track plays a Juno-106 sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to the BEND range set on its VOICE page. | Bend range per sound, as set on VOICE. | D-243, ST-46 | A | Approved (owner) | Juno pitch bend follows the BEND range and moves the cutoff by BEND CUT |
| R-650 | While a Juno-106 sound is bent, the companion app shall move the sound's cutoff with the bend by the BEND CUT amount set on its VOICE page. | Moving the cutoff with the bend is part of the Juno's playing style. | D-243, ST-46 | A | Approved (owner) | Juno pitch bend follows the BEND range and moves the cutoff by BEND CUT |
| R-651 | When a Juno-106 sound is saved in USER, the companion app shall keep its DCO, SUB, BEND and BEND CUT settings with it. | A saved Juno sound keeps all its settings. | D-243, ST-46 | A | Approved (owner) | A Juno saved in USER keeps its DCO, SUB and VOICE settings |
| R-659 | While a track plays an OberVave sound, when EDIT opens, the companion app shall show the pages OSC 1, OSC 2, SYNC, FILTER, F.ENV, A.ENV, VOICE and ANALOG, starting on OSC 1. | OberVave's pages follow its panel. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-660 | While EDIT OSC 1 or OSC 2 shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set that oscillator's WAVE (OFF, SAW, PULSE, SAW+PLS), PW, LEVEL and, on OSC 1, NOISE or, on OSC 2, SEMI (-24..+24 st). | Each oscillator's wave, width and level, as on the original. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-661 | While EDIT SYNC shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SYNC (OFF, ON), XMOD, ENV>OSC2 or FINE. | Sync and cross-modulation are OberVave's signature sounds. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-662 | While EDIT ANALOG shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's BEND (1..12 st), VINTAGE, SPREAD or DRIVE. | ANALOG adds the drift and drive of an old synth. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-663 | While a track plays an OberVave sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to the BEND range set on its ANALOG page. | Bend range per sound, as set on ANALOG. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-664 | When an OberVave sound is saved in USER, the companion app shall keep its OSC 1, OSC 2, SYNC and ANALOG settings with it. | A saved OberVave sound keeps all its settings. | D-255, ST-46 | A | Approved (owner) | An OberVave saved in USER keeps its OSC, SYNC and ANALOG settings |
| R-665 | While a track plays a CoralFlower VA sound, when EDIT opens, the companion app shall show the pages OSC 1, OSC 2, OSC 3, OSC 4, MIX, FILTER, F.ENV, A.ENV and VOICE, starting on OSC 1. | CoralFlower's four oscillators each get a page. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-666 | While EDIT OSC 1, OSC 2, OSC 3 or OSC 4 shows a CoralFlower VA sound, when K1, K2, K3 or K4 turns, the companion app shall set that oscillator's WAVE (SAW, SQR, TRI, SIN, PWM, MORPH, NOISE, BROWN, VINYL), SHAPE, LEVEL or PITCH (-24..+24 st). | Each oscillator's wave and its controls. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-667 | While EDIT OSC 1, OSC 2, OSC 3 or OSC 4 shows a CoralFlower VA sound, the companion app shall name K2 for what SHAPE does on that oscillator's WAVE (SHAPE, WIDTH, FOLD, PWM, MORPH, TONE, CRACKLE) and hide K2 on TRI and NOISE. | K2 is named for what it does on each wave; a knob that does nothing is hidden. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-668 | While EDIT MIX shows a CoralFlower VA sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SYNC 2>1 (OFF, ON), RING 4x3 (OFF, ON), DETUNE or SPREAD. | MIX holds sync, ring and detune between the oscillators. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-669 | When a CoralFlower VA sound is saved in USER, the companion app shall keep its OSC 1, OSC 2, OSC 3, OSC 4 and MIX settings with it. | A saved CoralFlower sound keeps all its settings. | D-257, ST-46 | A | Approved (owner) | A CoralFlower VA saved in USER keeps its OSC and MIX settings |
| R-670 | While EDIT VOICE shows a sound's BEND RANGE, the companion app shall draw each note of the picture bending up and down by that range. | The picture shows how far a bend goes before it is played. | D-257, ST-46 | A | Approved (owner) | VOICE draws how far BEND RANGE bends |
| R-671 | While a track plays a Bass Something 2 sound, when EDIT opens, the companion app shall show the pages OSC MIX, OSC 1, OSC 2, FILTER, F.ENV, A.ENV and VOICE, starting on OSC MIX. | Bass Something 2's pages, from its mix to its voice. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-672 | While EDIT VOICE shows a Bass Something 2 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's MODE (MONO, LEGATO), GLIDE, SLIDE or BEND RANGE (1..12 st). | Mono or legato, glide and slide make a bassline move. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-673 | While a track plays a Bass Something 2 sound with SLIDE LEGATO, when a note starts while no other key of the track is held, the companion app shall start the note at its own pitch. | A legato slide starts a fresh note at its own pitch, without sliding in from nowhere. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-674 | While a track plays a Bass Something 2 sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to its BEND RANGE. | Bend range per sound. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-675 | When a Bass Something 2 sound is saved in USER, the companion app shall keep its VOICE MODE, SLIDE and BEND RANGE with it. | A saved Bass Something 2 sound keeps its voice settings. | D-258, ST-46 | A | Approved (owner) | A Bass Something 2 saved in USER keeps its VOICE settings |

**Saving and starting sounds (D-119, D-150)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-520 | While Sound Edit is open for a pitched track, when SAVE is pressed, the Companion app shall show the preset save options with Cancel selected. | Saving a sound asks where, with Cancel first so nothing is overwritten by a stray press. | D-119, UC-07 | A | Approved (owner) | Sound Edit opens the preset save panel |
| R-521 | When a modified INIT sound is saved as a user preset, the Companion app shall restore the edited sound when its user preset is selected after restart. | A sound built from INIT is kept as edited and comes back after a restart. | D-119, D-150, UC-07 | A | Approved (owner) | An edited INIT patch can be saved as a user preset |
| R-814 | When Overwrite is confirmed for a USER sound, the Companion app shall keep the edited sound in place of the saved one. | Overwrite replaces the USER sound with the edit. | D-119, #9, UC-07 | A | Approved (owner) | Overwrite keeps the new edit in the USER sound |
| R-815 | When Cancel is confirmed in the preset save options, the Companion app shall leave the saved USER sounds unchanged. | Cancel leaves the USER sounds as they were. | D-119, #9, UC-07 | A | Approved (owner) | Cancel leaves the saved USER sound as it was |
| R-524 | When Init VA is selected from the INIT group, the companion app shall load the VA starting patch. | Init VA gives a plain starting patch to build from. | D-150, UC-07 | A | Draft | Init VA sounds from the INIT group |
| R-813 | When an Init sound is chosen again in PRESETS, the companion app shall load that sound's starting values. | Choosing an Init sound again starts over from its plain values. | D-150, #10, UC-07 | A | Approved (owner) | Choosing an Init sound again brings back its starting values |

**The reverb stays clean on synths (#345)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-962 | When a held tone is sent to the reverb, the firmware shall keep the reverb's return above 5 kHz at least 50 dB under the return. | The owner heard the reverb grainy on every synth: D-289's half-rate input folded the synths' highs back in. | #345, D-350, UC-07 | A | Draft | A sine through the reverb comes back without grain |
**The track effects count in the CPU limit (#347)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-963 | While VOCODER is on a track, the firmware shall count VOCODER's CPU in the voice guard's CPU limit. | The owner's FM-1 broke up with VOCODER on HAZE, drums and a bass: the guard counted the voices and the buses but not VOCODER's quarter of the budget. | #347, D-352, UC-07 | A | Draft | The voice guard counts VOCODER while it is on |

**A Juno track without its chorus counts as it costs (#351)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-965 | While a Juno track's chorus is off, the firmware shall leave the chorus's CPU out of that track's cost in the voice guard. | The owner's four-track song lost notes: the guard counted Rolling Wah, chorus off, as if its chorus ran, 10 M ISR instructions a second too much. | #351, D-356, UC-07 | A | Draft | The voice guard counts a Juno's chorus only while it is on |

**A USER sound plays without another sound's ARP (#358)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-979 | When a USER sound is chosen, the companion app shall give the track the factory ARP of the sound the USER sound was made from, or none. | A held key plays the saved sound, not an arpeggio left by the sound browsed before it. | #358, UC-07 | A | Draft | A USER sound plays without the ARP of the sound browsed before it |

**The vocoder sings the factory AHHH (#355)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-967 | When the factory AHHH is chosen as the vocoder's voice, the firmware shall make the track's synth sing AHHH without a MY KIT slice. | Factory vocoder sounds must sing out of the box: a preset can't ship with a sample in USER (the owner, 2026-12-24). | #355, D-358, UC-07 | A | Draft | The vocoder sings the factory AHHH without a sample |
| R-1000 | The firmware shall make the factory voice the syllables RO, BO and TI, made without a recording. | One held vowel did not show what a vocoder does; words do. Made by code, it costs 256 bytes and no one's voice (the owner picked it by ear, 2026-12-25). | D-380, #355 | A | Draft | The factory voice says RO-BO-TI |
| R-1001 | The companion app shall offer in the VOCODER group exactly Saw Chords (SAW WALL), Pulse Chords (MELLOW PULSE) and Talking Bass (MINI BASS), in that order. | The owner's picks from the vocoder audition with their voice (2026-12-25): "I just like the ones from the last audition... The rest we can remove and iterate for the future". | D-380, #355 | A | Draft | The owner's picked vocoder sounds sing |

**TRACKS names a drum track's kit as it plays (#353)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-966 | While TRACKS is shown, the companion app shall name each drum track by the kit it plays, MY KIT 1, MY KIT 2 or SAMPLE included. | The owner's drums played MY KIT and TRACKS said Dusty. | #353, UC-09 | A | Draft | TRACKS names a drum track's kit as it plays |

**VOCODER is a sound (#355)** (D-360; the owner, 2026-12-24: "So we provide presets for vocoder. Then we also give the option to save it as a preset", "I still want to be able to edit all the other options of the synth and fx for that track", from the Vocoder and Scratch Lab. Studio only.)

Why: a vocoder is chosen like any sound, sings out of the box with the factory AHHH, and keeps the track's template, its synth's pages and its effects. This supersedes R-875, R-877 and R-881 (VOCODER as an FX page) and R-893 (SCRATCH after VOCODER in FX) with R-968 to R-978.

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-968 | While the firmware is Studio and a CHORDS, BASS or MELODY track shows the Sound Browser, the companion app shall list a VOCODER group after FX, its factory sounds by name. | The vocoder is a sound the child finds where the sounds are, as the lab draws it. | #355, D-360, UC-07 | A | Draft | A vocoder is a sound in the Sound Browser |
| R-969 | When a VOCODER sound is chosen on a track, the companion app shall make the track's synth sing the factory AHHH with that sound's synth and TONE. | It sings at once: no sample is needed. | #355, D-360, UC-07 | A | Draft | A vocoder is a sound in the Sound Browser |
| R-970 | While a VOCODER sound is selected in the Sound Browser, the companion app shall show the name of its synth and the name of its sample. | Synth: and Sample: say what sings and with what voice (the owner, 2026-12-25). | #355, D-360, UC-07 | A | Draft | A vocoder is a sound in the Sound Browser |
| R-971 | While a track sings with the vocoder, when EDIT is pressed, the companion app shall show VOCODER VOICE, then VOCODER TONE, before the synth's own pages. | One extra page in front; the synth's pages and FX stay as they are (the owner). | #355, D-360, UC-07 | A | Draft | A vocoder is a sound in the Sound Browser |
| R-972 | While VOCODER VOICE shows, when K1 turns, the companion app shall set the track's voice to the next of AHHH and the MY KIT keys that hold a slice. | The factory voice first, then the player's own takes. | #355, D-360, UC-07 | A | Draft | The track's synth sings a MY KIT slice |
| R-973 | While VOCODER VOICE shows, when K4 turns, the companion app shall make the next synth of the SYNTH list the track's singing synth. | Another synth sings the same words, one knob away. | #355, D-360, UC-07 | A | Draft | A vocoder is a sound in the Sound Browser |
| R-974 | When a sound outside the VOCODER group is chosen on the singing track, the companion app shall let the vocoder go. | Any other sound plays as itself. | #355, D-360, UC-07 | A | Draft | Another sound lets the vocoder go |
| R-975 | When a singing track's sound is saved in USER, the companion app shall store its voice, PLAY, START and TONE with the sound. | SAVE keeps the vocoder as the child made it (the owner). | #355, D-360, UC-07 | A | Draft | A vocoder sound saved in USER sings again |
| R-976 | When a USER sound saved with its vocoder is chosen, the companion app shall make the track sing with the stored voice, PLAY, START and TONE. | The saved sound sings again after power-off. | #355, D-360, UC-07 | A | Draft | A vocoder sound saved in USER sings again |
| R-978 | While the firmware is Learn, the companion app shall leave the VOCODER group out of the Sound Browser. | Learn has no vocoder. | #355, D-360, UC-07 | A | Draft | Learn has no VOCODER sounds |

**VOCODER words (D-376)** (the owner, 2026-12-25: "I use the keys for the melody or chords in pad. I was thinking in having some slots in the vocoder selected from samples, and a knob or some keys select those while i play the melody", then "Yes do it" to four slots, a WORD knob, MOTION and NEXT, as the Vocoder and Scratch Lab v6 draws it. Studio only.)

Why: one vocoder track sings several words ("yeah", "get down to it") while the keys stay free for the melody. A slot only names a MY KIT key, so it costs no sample memory. This supersedes R-971 and R-972 with R-998 and R-999; R-906 and R-907 still hold while one slot holds a voice.

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-998 | While a track sings with the vocoder, when EDIT is pressed, the companion app shall show VOCODER VOICE, then VOCODER WORDS, then VOCODER TONE, before the synth's own pages. | The word slots get a page of their own between the voice and its tone. | D-376, UC-07 | A | Draft | Four word slots: a knob changes the word while the keys play the melody |
| R-999 | While VOCODER WORDS shows, when K1, K2, K3 or K4 turns, the companion app shall set that knob's word slot to the next of the factory AHHH and the MY KIT keys that hold a slice. | Each slot names a word the player chopped onto a MY KIT key. | D-376, UC-07 | A | Draft | Four word slots: a knob changes the word while the keys play the melody |
| R-546 | While VOCODER WORDS shows, when K2, K3 or K4 turns below the factory AHHH, the companion app shall leave that knob's word slot empty. | Slot 1 always sings; the others are used only when the player fills them. | D-376, UC-07 | A | Draft | Four word slots: a knob changes the word while the keys play the melody |
| R-547 | While VOCODER VOICE shows, when K1 turns, the companion app shall make the next word slot that holds a voice the one that sings. | One knob changes the word while the keys play the melody (the owner). | D-376, UC-07 | A | Draft | Four word slots: a knob changes the word while the keys play the melody |
| R-548 | While PLAY is NEXT and two or more word slots hold a voice, when the track's voice stops after a pause, the companion app shall make the next word slot that holds a voice the one that sings. | Each new phrase sings the next word, hands free. | D-376, UC-07 | A | Draft | Four word slots: a knob changes the word while the keys play the melody |
| R-549 | While a track sings with the vocoder, the companion app shall offer WORD among the targets MOTION records. | A song changes words by itself, recorded like any knob (the owner). | D-376, ST-88, UC-07 | A | Draft | WORD is recorded in MOTION |
| R-550 | When a singing track's sound is saved in USER, the companion app shall store its word slots and the word that sings with the sound. | SAVE keeps the words as the child set them. | D-376, UC-07 | A | Draft | A vocoder sound saved in USER keeps its words |

**SCRATCH is a template (#355)** (D-370; the owner, 2026-12-25: "one where you set it up and the other one where you can perform it", "the knob spins it ... and then have the key ... because we don't have a crossfader", from the Vocoder and Scratch Lab v5. Studio only.)

Why: a turntable is a kind of track, chosen where the tracks are, with a screen to set it up and one to play it by hand. This supersedes R-894, R-897, R-899, R-901, R-903, R-904 (SCRATCH as an FX page) and R-977 with R-982 to R-992.

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-982 | While the firmware is Studio and TRACKS shows, when K2 turns, the companion app shall offer SCRATCH after DRUMS as the track's template. | The turntable is chosen like DRUMS, as the lab draws it. | #355, D-370, UC-07 | A | Draft | SCRATCH is a template: TRACKS makes a track a turntable, its SET UP screen plays patterns |
| R-983 | While TRACKS shows a SCRATCH track, the companion app shall show the name of its sample after "Sample:". | The row says what the turntable plays, in the owner's word. | #355, D-370, UC-07 | A | Draft | SCRATCH is a template: TRACKS makes a track a turntable, its SET UP screen plays patterns |
| R-984 | While a SCRATCH track shows, when SELECT turns, the companion app shall switch between SET UP and PERFORM. | Two play screens that stay where the player puts them (the owner). | #355, D-370, UC-07 | A | Draft | PERFORM: the knob spins the record and a held key is the crossfader |
| R-985 | While SET UP shows, when K1 or PRESETS turns, the companion app shall make the track's sample the next of the factory AHHH and the MY KIT keys that hold a slice. | The sample is a sound of ours or the player's own take; nobody else's recording ships in the firmware. | #355, D-370, UC-07 | A | Draft | A MY KIT slice is the record, and the vocoder takes the turntable over |
| R-986 | While SET UP shows, the companion app shall draw the record, the hand over the pattern, the sample's name, the pattern's name and an octave of keys labelled with what each key does. | The player sees what each key does and where the hand is. | #355, D-370, UC-07 | A | Draft | SCRATCH is a template: TRACKS makes a track a turntable, its SET UP screen plays patterns |
| R-987 | While PERFORM shows, when K1 or PRESETS turns, the companion app shall turn the record forward for a right turn and back for a left turn, by the turn's detents. | The knob is the hand on the record, as fast as the player turns it (the owner). | #355, D-370, UC-07 | A | Draft | PERFORM: the knob spins the record and a held key is the crossfader |
| R-988 | While PERFORM shows, the firmware shall sound the SCRATCH track's record only while one of its keys is held. | The FM-1 has no crossfader: a held key opens the sound (the owner). | #355, D-370, UC-07 | A | Draft | PERFORM: the knob spins the record and a held key is the crossfader |
| R-989 | While PERFORM shows, the companion app shall draw the record, the direction of the last turn and whether the sound is on. | Only the record, its direction and the fader, as the lab v5 draws it. | #355, D-370, UC-07 | A | Draft | PERFORM: the knob spins the record and a held key is the crossfader |
| R-990 | While a SCRATCH track shows, when EDIT is pressed, the companion app shall show FEEL with SWING, HUMAN, HAND and PATTERN, and the pattern as written and as it plays. | The feel's knobs, with a picture of what each one changes (the owner). | #355, D-370, UC-07 | A | Draft | SCRATCH's EDIT is FEEL: swing, human, hand and the pattern shown, as written and as it plays |
| R-991 | When a VOCODER sound is chosen on another track, the companion app shall silence the SCRATCH track's turntable. | One of VOCODER and SCRATCH at a time: they share the memory. | #355, D-370, UC-07 | A | Draft | A MY KIT slice is the record, and the vocoder takes the turntable over |
| R-992 | While the firmware is Studio, when FX is tapped on GLITCH, the companion app shall show PERFORM. | FX keeps five pages: PERFORM, DELAY, REVERB, DIRT and GLITCH. | #355, D-370, UC-07 | A | Draft | FX has five pages in Studio |

**Whole tracks on the second core (D-362)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-981 | While the second core runs, the firmware shall count, in the voices' budget, the tracks as the render shares them out between the cores. | A note that both cores have time for plays instead of being dropped. | D-364, the owner 2026-12-25 | A | Draft | The voices' budget counts both cores |
| R-1053 | While the TRACKS page shows, the companion app shall show as CPU the time the busiest audio block of the last second took, as a percentage of that block's time. | The number is what the FM-1 really spends, so a player sees how close a song is to breaking up (100 %), on this FM-1 or a faster one. | #418, D-454, the owner 2026-12-30 ("Yes, 1") | A | Approved (owner) | TRACKS shows the CPU the FM-1 measures, the busiest block of the last second |
| R-1052 | When the voices' budget must take a sounding voice from another track, the firmware shall take it from a song track before a played one, from a track other than the drums before the drums, and then from the track whose voice costs the most. | When the FM-1 runs out of time, the beat and the part being played hold, and the dropped voice frees the most time. | #418, D-452, the owner 2026-12-29 (step 1) | A | Approved (owner) | The voices' budget takes the heaviest song voice and leaves the drums for last |
| R-1054 | While an audio half has come late in the last second, when a note starts, the firmware shall first take one sounding voice in the voices' budget's order. | The estimate can let in more than the FM-1 can play; a late half is heard as a click, so the FM-1 counts as full until a second passes on time (fewer clicks, a few more notes dropped at the busiest moments). | #418, D-458, R-1052, the owner 2026-12-30 ("1") | A | Approved (owner) | After a late audio half a note takes a voice first |
| R-980 | While the second core runs, the firmware shall render whole tracks on it, each with its effects, to the same samples as on the first core. | More tracks play and record before the FM-1 runs out of time, and the sound does not change. | D-362, the owner 2026-12-25 | A | Draft | The tracks on two cores sound the same as on one |

**ARP and Pads, from the owner's FM-1 (#363, #364)** (the owner, 2026-12-25)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-993 | While ARP is on and its page is closed, when a knob turns, the companion app shall set the control the page shown gives that knob. | The ARP's settings are on its page; on Pads the knobs stay the progression and the voicing (the owner). | #363, UC-07 | A | Draft | With ARP on, the Pads page's knobs stay the page's |
| R-994 | While HELP is Pads and a black key is held, the companion app shall draw each white key with the chord it plays without the colour. | A held colour renamed every key and the keyboard got messy; the chord played shows big (the owner). | #364, UC-07 | A | Draft | Holding a colour on Pads keeps the keys' names |

**Unison sounds play within the CPU limit (#343)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-961 | When an OberVave unison note exceeds the CPU limit at its full unison count, the firmware shall start the note with the largest unison count that fits the CPU limit, at least one voice. | UNISON LD played nothing: the voice guard dropped its whole six-voice note. | #343, UC-07 | A | Draft | Unison LD sounds when a key is played |

**The Sound Browser (ST-68)** (D-087; drafts for the owner, from the Sound Browser Lab approved on 2026-11-21.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-309 | When PRESETS is turned on a synth track's page, the companion app shall show the sound list on the group of the track's sound. | The sound list opens on the group of the current sound, so nearby sounds are one turn away. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |
| R-310 | While the sound list shows, when K1 is turned, the companion app shall choose the next group's sound. | K1 jumps between groups, so any sound is a few turns away. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |
| R-311 | When 2 s pass with no turn and no key held, the companion app shall close the sound list. | The list closes by itself, so playing goes on without another press. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |

---

## F-12 Effects

**Why.** Effects make a sketch sound finished. They are shared buses, sent from each track or key, so they cost the CPU once and sound the same as the engines' originals.

**Use cases:** UC-07, UC-23. **Manual:** [ref-sound-browser.md](manual/ref-sound-browser.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The effects bus (ST-69)** (D-093; drafts for the owner, from "implement ... the fx in our fx so they sound the same", 2026-11-22.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-314 | When a track sends to the delay, the firmware shall repeat the track's sound after the delay's time. | The delay repeats what the track plays, in time with the song. | D-093, ST-69 | A | Draft | The effects bus delays, drives and choruses a track's sound by its sends, and ends |
| R-315 | When an FMini sound is chosen for a track, the firmware shall set the track's effect sends from the sound's patch. | An FMini patch brings its own effect sends, so it sounds as designed. | D-093, ST-69 | A | Draft | An FMini sound plays its note in tune and stops when released |
| R-328 | When DELAY TONE is lowered, the firmware shall soften a short impulse in the delayed signal. | A darker delay sits behind the music instead of competing with it. | D-102, ST-69, UC-07 | A | Draft | Delay tone softens the echo |
| R-329 | When FX is tapped on a synth track's playing page, the companion app shall show the PERFORM page. | FX opens the performance effects, for playing the sound live. | D-072, ST-69, UC-07 | A | Draft | FX opens a live performance page and delay |
| R-330 | While DELAY shows, when K3 is turned, the companion app shall change the selected track's delay send. | The delay send per track, on a knob. | D-072, ST-69, UC-07 | A | Draft | FX opens a live performance page and delay |
| R-331 | When room pre-delay is set to 100 ms, the firmware shall delay the wet signal by an additional 100 ms. | Pre-delay keeps a voice clear in front of its reverb. | D-103, ST-69, UC-07 | A | Draft | Room pre-delay delays only the wet onset |
| R-332 | While REVERB shows, when K2 is turned, the companion app shall change the selected track's reverb send. | The reverb send per track, on a knob. | D-072, ST-69, UC-07 | A | Draft | FX opens a live reverb page |
| R-333 | While DIRT MIX is zero, the firmware shall pass the track's samples through the dirt processor unchanged. | DIRT at zero must leave the sound untouched. | D-104, ST-69, UC-07 | A | Draft | Dirt crushes on one track with a dry bypass |
| R-334 | While DIRT shows, when K2 is turned, the companion app shall change crush for the selected track. | Crush on a knob for lo-fi texture. | D-072, ST-69, UC-07 | A | Draft | FX opens the track dirt page |
| R-335 | While PERFORM shows, when SELECT is turned, the companion app shall move to the next or previous performance pair. | SELECT steps through the performance pairs. | D-072, ST-69, UC-07 | A | Draft | PERFORM switches live effect pairs |
| R-336 | While a DUB performance overlay is applied, the firmware shall retain the base delay settings. | A DUB move returns to the delay set, so playing with it never loses the settings. | D-105, ST-69, UC-07 | A | Draft | Performance pairs preserve the track settings |
| R-540 | When DUB Y changes during a sustained tone, the firmware shall slew the delay position across audio samples. | Moving the delay smoothly avoids clicks and gives the tape-like pitch bend of dub. | D-166, ST-69, UC-07 | A | Draft | DUB time sweeps continuously during a held tone |
| R-541 | When WAH or SPACE crosses its bypass threshold during a sustained tone, the firmware shall crossfade its processed output with the dry signal. | Crossfading on bypass avoids clicks. | D-162, ST-69, UC-07 | A | Draft | PERFORM bypass transitions stay continuous |
| R-337 | When WAH is set near 1 kHz, the firmware shall attenuate a 100 Hz test tone more than a 1 kHz tone. | WAH must act as a band-pass, as on a pedal. | D-106, ST-69, UC-07 | A | Draft | WAH emphasizes its sweep band |
| R-338 | While the DUB pair shows, when SELECT is turned one step back, the companion app shall show WAH. | SELECT reaches WAH from DUB. | D-072, ST-69, UC-07 | A | Draft | PERFORM opens WAH one step before DUB |
| R-339 | While WOBBLE DEPTH is above minimum, the firmware shall sweep the track's low-pass cutoff at the selected SPEED. | Wobble sweeps the filter in time, the classic bass wobble. | D-107, ST-69, UC-07 | A | Draft | Wobble sweeps cutoff on one track |
| R-340 | While WOBBLE DEPTH is zero, the firmware shall pass the track's samples through the Wobble overlay unchanged. | Wobble at zero must leave the sound untouched. | D-107, ST-69, UC-07 | A | Draft | Wobble sweeps cutoff on one track |
| R-341 | While the PERFORM DIRT pair shows, when SELECT is turned one step forward, the companion app shall show WOBBLE. | SELECT reaches WOBBLE from DIRT. | D-072, ST-69, UC-07 | A | Draft | PERFORM opens WOBBLE after DIRT |
| R-343 | While PERFORM FILTER shows for an FMini sound, when K3 or K4 is turned, the companion app shall adjust the sound's cutoff or resonance respectively. | Cutoff and resonance on the performance page, for filter sweeps while playing. | D-072, ST-69, UC-07 | A | Draft | PERFORM FILTER edits the current FMini sound |

**Drum effects: FX and PAD FX (ST-97)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-392 | When FX is tapped on a drums track, the companion app shall show the PUNCH, COLOR and SPACE pages in turn. | FX on drums steps through its three effect pages. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-393 | While FX PUNCH shows, the companion app shall set the compressor amount, its speed, the clipper amount and its shape with K1, K2, K3 and K4. | PUNCH (compressor and clipper) makes drums hit harder. | D-121, replaces R-136, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-394 | While FX COLOR shows, the companion app shall set the tape, lofi, drive and crush amounts with K1, K2, K3 and K4. | COLOR adds tape, lofi, drive and crush for character. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-395 | While FX SPACE shows, the companion app shall set the delay time, the delay feedback, the reverb type and the reverb size with K1, K2, K3 and K4. | SPACE puts the drums in a room or an echo. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-396 | While EDIT PAD FX shows, the companion app shall set the key's sends to PUNCH, COLOR, DELAY and REVERB with K1, K2, K3 and K4. | Each key chooses how much of each effect it gets, as on an MPC. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-397 | The firmware shall run each of a drums track's four effects once, fed by the sends of its keys. | Each effect runs once for the whole track, so the cost stays the same however many keys send to it. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-398 | While an effect's amounts are 0 on FX, the companion app shall show that effect as off on EDIT PAD FX. | A send to an effect that is off shows as off, so no one wonders why nothing changes. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-399 | While a drums track sends to its four effects with eight keys sounding, the firmware shall keep the audio work under 80 % of the CPU. | A busy kit through all four effects must leave room for the other tracks. | D-121, D-091, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |

**PUNCH defaults and PAD FX on all keys (#172)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-808 | When a sample is put on a drums key, the companion app shall set that key's PUNCH send to 0. | Samples come already mixed; PUNCH off by default keeps them as recorded. | D-294, #172, ST-97 | A | Approved (owner) | A sample starts without PUNCH and a kit sound with it |
| R-809 | When SELECT turns while EDIT PAD FX shows, the companion app shall switch the page between the sends of the key played last and the sends of the track's keys together. | Switching between one key and all keys edits a whole kit's sends at once. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-810 | While EDIT PAD FX shows the track's keys together, the companion app shall move the send of K1, K2, K3 or K4 on each key of the track by the knob's turn, each send held between 0 and 10. | Moving all keys together keeps the kit's balance. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-811 | While EDIT PAD FX shows the track's keys together, the companion app shall show each send's lowest and highest value over the track's keys. | The range shows how the keys differ before moving them all. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-812 | When EDIT is left, the companion app shall show the key played last the next time EDIT PAD FX shows. | EDIT PAD FX opens on the key last played, where the player is. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX shows the key again when EDIT is left |

**GLITCH (#307)** (D-313; the owner, 2026-12-20, on the glitch lab v4: "This is so fun! Love it ... Otherwise go ahead and build!". Studio only.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-862 | While the firmware is Studio, when FX is tapped on DIRT, the companion app shall show GLITCH. | GLITCH is the fifth FX page, after DIRT. | D-313, #307 | A | Approved (owner) | A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off |
| R-863 | While the firmware is Learn, the companion app shall leave GLITCH out of the FX pages. | Learn keeps its flash and pool; FX turns from DIRT back to PERFORM. | D-313, #307 | A | Approved (owner) | Learn has no GLITCH page |
| R-864 | While GLITCH shows with no step key held, when SELECT turns, the companion app shall switch between the PATTERN and PLAY views. | One page, two ways to glitch: a pattern that plays by itself, or keys held live. | D-313, #307 | A | Approved (owner) | Held GLITCH keys play over the song and let it go when released |
| R-865 | While GLITCH PATTERN shows, when SELECT turns with step keys held, the companion app shall change the move of each held step. | Any step's move is set by hand, several at once. | D-313, #307 | A | Approved (owner) | A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off |
| R-866 | While GLITCH PATTERN shows, when K2 turns, the companion app shall step through OFF, the named patterns, and then a new dice pattern a click. | Patterns that work come first, then the dice for surprises (the owner: "presets ... not only random"). | D-313, #307 | A | Approved (owner) | A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off |
| R-867 | While a GLITCH pattern has moves, the firmware shall play each step's move on the GLITCH's tracks, in time with the song, in the bars K4 WHERE chooses. | The glitch lands on the grid: fills, turnarounds and stutters in time. | D-313, #307 | A | Approved (owner) | A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off |
| R-868 | While GLITCH PATTERN is OFF and no GLITCH key is held, the firmware shall play the song as written. | Nothing changes the song until it is asked for. | D-313, #307 | A | Approved (owner) | A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off |
| R-869 | While GLITCH PLAY shows, when white keys are held, the firmware shall play the newest held move with the held tone effects on the GLITCH's tracks until each is let go. | Punch-ins as on a performance effect box: hold for the effect, let go for the song. | D-313, #307 | A | Approved (owner) | Held GLITCH keys play over the song and let it go when released |
| R-870 | While GLITCH shows, when one of the first six black keys is tapped, the companion app shall switch that track in or out of the GLITCH. | Any mix of tracks (the owner: "Can I apply it to several tracks?"). | D-313, #307 | A | Approved (owner) | A black key takes a track out of the GLITCH |
| R-871 | While GLITCH shows, when K3 turns, the companion app shall set the GLITCH's tracks to the next of its six sets of tracks, named on the knob. | The common sets in one turn: every track, the drums, all but the drums, the bass, the chords, drums and bass. | D-313, #307 | A | Approved (owner) | A black key takes a track out of the GLITCH |

**One delay and one reverb for the song, said on screen** (D-314; the owner, 2026-12-20, after a drum key's delay changed with the melody's DELAY: "If we cannot have per track coz its expensive, then we have only one i assume.")

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-872 | While DELAY shows, the companion app shall name the knobs the tracks share. | The delay is one for the song: turning TIME on a melody changes the drums' echo too, and the page says so. | D-314 | A | Approved (owner) | FX opens a live performance page and delay |
| R-873 | While REVERB shows, the companion app shall name the knobs the tracks share. | The reverb is one for the song, and the page says so. | D-314 | A | Approved (owner) | FX opens a live reverb page |
| R-874 | While a drums track's FX SPACE shows, the companion app shall show its delay and reverb as shared by the tracks. | SPACE sets the same delay and reverb as the synth tracks' FX pages. | D-314 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |

**VOCODER (#310)** (D-319; the owner, 2026-12-21: "I want to preserve the rich harmonics of the sample with the fun of the fm1! Implement". Studio only. Draft: the owner's OK is asked in the PR.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-876 | While the firmware is Learn, the companion app shall leave VOCODER out of the FX pages. | Learn keeps its flash and RAM; FX turns from DIRT back to PERFORM. | D-319, #310 | A | Draft | Learn has no VOCODER page |
| R-878 | While a track's voice is a MY KIT key, when a note starts on that track, the firmware shall make the track's sound sing the key's slice from START. | The FM-1's own synths are the carrier: the fun of the FM-1 with the sample's words. | D-319, #310 | A | Draft | The track's synth sings a MY KIT slice |
| R-879 | While VOCODER's PLAY is ONCE, when the voice's slice ends, the firmware shall keep the singing track silent until its next note. | ONCE sings the words one time, like a sample played once. | D-319, #310 | A | Draft | ONCE: the voice ends with its slice; LOOP plays it again |
| R-880 | While VOCODER's PLAY is LOOP and the singing track sounds, when the voice's slice ends, the firmware shall play the slice again from START. | A long vocal follows the song's chords for as long as they play. | D-319, #310 | A | Draft | ONCE: the voice ends with its slice; LOOP plays it again |
| R-882 | While VOCODER shows, when SELECT turns, the companion app shall switch between the VOICE and TONE views. | Eight controls on four knobs, as GLITCH's two views. | D-319, #310 | A | Draft | The track's synth sings a MY KIT slice |
| R-883 | While a track sings its voice and VOCODER shows, the companion app shall draw the voice's 16 band levels and the place the voice reads. | The player sees the words move through the bands. | D-319, #310 | A | Draft | The track's synth sings a MY KIT slice |
| R-905 | While the VOCODER page shows its VOICE view, the companion app shall offer ONCE, LOOP and NEXT on K3 PLAY, in that order. | NEXT is the third way to play the voice (#313). | D-324, #313 | A | Draft | NEXT: each note after a pause sings the following slice of the take |
| R-906 | While PLAY is NEXT, when the track's voice stops after a pause, the companion app shall make the following MY KIT key holding a slice of the same take the voice. | A long voice chopped in slices sings phrase by phrase over the chords (the owner, 2026-12-21). | D-324, #313 | A | Draft | NEXT: each note after a pause sings the following slice of the take |
| R-907 | While PLAY is NEXT and the voice is the take's last slice on MY KIT, when the voice stops after a pause, the companion app shall make the take's first slice on MY KIT the voice. | The phrase starts again, so the child can keep playing. | D-324, #313 | A | Draft | NEXT: each note after a pause sings the following slice of the take |
| R-908 | While PLAY is NEXT and the VOCODER page shows a voice, the companion app shall show the MY KIT key of the slice that comes next. | The child sees which piece of the phrase the next chord sings. | D-324, #313 | A | Draft | NEXT: each note after a pause sings the following slice of the take |
| R-895 | While a track has a record, when a white key is held on it, the companion app shall scratch the record in that key's pattern in time with the song. | Each white key of an octave holds a pattern, from the baby scratch's levels to CALL and CHIRP. | D-321, #314 | A | Draft | A SCRATCH track scratches the factory AHHH with patterns and a push |
| R-896 | While a track has a record, when a black key is held on it, the companion app shall push the record forward by a hand that slows into the end and pull it back to the cue once the key is let go. | A push and its return are the basic stroke; further up the octave is longer and a harder key is faster. | D-321, #314 | A | Draft | A SCRATCH track scratches the factory AHHH with patterns and a push |
| R-898 | While a track has a record and nothing moves it, the companion app shall keep the track silent. | A record standing still makes no sound. | D-321, #314 | A | Draft | A SCRATCH track scratches the factory AHHH with patterns and a push |
| R-900 | When a record is put on a track while VOCODER sings, the companion app shall let VOCODER go, and the other way round. | The two share their working memory, so one of them runs at a time. | D-321, #314 | A | Draft | A MY KIT slice is the record, and the vocoder takes the turntable over |
| R-902 | While the firmware is Learn, the companion app shall leave SCRATCH out of the FX pages. | Learn keeps its flash; its FX pages are as before. | D-321, #314 | A | Draft | Learn has no SCRATCH page |

---

## F-13 Mixer

**Why.** Mixing and performing the song: volumes, pans, sends, mutes and solos at hand, without clicks.

**Use cases:** UC-23. **Hazards:** HAZ-02. **Manual:** [ref-mixer.md](manual/ref-mixer.md).

**Checked by a person:** *Volume, mute and solo changes ramp without a click on a real FM-1* (FM-1)

**The mixer (ST-102)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-464 | While a producer track's page shows, when GLO is tapped, the companion app shall show the mixer page. | GLO tapped on a track opens the mixer, one tap from playing. | UC-23, ST-102, D-182 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-465 | While the mixer page shows, when GLO is tapped, the companion app shall show the song page's TRACKS. | GLO steps from the mixer to the song pages, TRACKS first: the owner goes there most (D-372). | UC-23, ST-102, D-182, D-372, replaces R-096 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-466 | While the song page shows, when GLO is tapped, the companion app shall show the mixer page. | GLO steps from the song page back to the mixer. | UC-23, ST-102, D-182, replaces R-096 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-467 | While the mixer page shows, when HOME is tapped, the companion app shall show the page of the track ALGORITHM picked. | HOME goes to the track being mixed. | UC-23, ST-102, D-182 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-468 | When the mixer page opens from a track's page, the companion app shall show its VOLUMES view with that track picked. | The mixer opens on the track the player came from. | UC-23, ST-102, D-182, D-217 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-469 | While the mixer page shows, when SCL is tapped, the companion app shall show the next of the VOLUMES, TRACK, CUSTOM and FX CHAIN views. | SCL steps through the mixer's four views (FX CHAIN added by D-342). | UC-23, ST-102, D-182, D-217, D-342 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-470 | While the mixer page shows without EDIT held, when ALGORITHM turns, the companion app shall pick the next or previous of the four tracks. | ALGORITHM picks the track, as elsewhere. | UC-23, ST-102, D-182 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-472 | While the VOLUMES view shows, when K1, K2, K3 or K4 turns, the companion app shall change the volume of CHORDS, BASS, MELODY or DRUMS. | All four volumes on four knobs at once. | UC-23, ST-102, D-182 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-473 | While the CUSTOM view shows without EDIT held, when a knob turns, the companion app shall change the parameter assigned to that knob on the track assigned to it. | CUSTOM puts any four controls on the knobs, for performing. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-474 | While the CUSTOM view shows with EDIT held, when a knob turns, the companion app shall step that knob's parameter through VOLUME, REVERB, DELAY, CHORUS and DRIVE. | EDIT held chooses what each CUSTOM knob does. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-475 | While the CUSTOM view shows with EDIT held, when ALGORITHM turns, the companion app shall change the track of the knob turned last. | EDIT held with ALGORITHM chooses each CUSTOM knob's track. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-476 | When a track's volume turns one click, the companion app shall change it by 1 dB within OFF to +6 dB, with OFF one click below -40 dB. | One dB per click is fine enough for mixing; OFF just below -40 dB. | UC-23, ST-102, D-183 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-477 | When a track's volume changes, the companion app shall change the level of the notes that track is sounding within 20 ms. | A volume change is heard within 20 ms, as on a mixing desk. | UC-23, ST-102, D-183 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-478 | While the mixer page shows, the companion app shall show on each track's strip its volume in dB and the level it plays at, updated at least 10 times a second. | Meters ten times a second show what each track plays. | UC-23, ST-102, D-187 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-481 | While the mixer keys are set, when a mute or solo key held for 400 ms or more is released, the companion app shall set that mute or solo back to what it was before the key was pressed. | Holding a mute or solo key makes it momentary, for drops and breaks. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-482 | While a track is solo, the companion app shall silence each track that is not solo. | Solo means only the solo tracks sound. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-483 | While a muted track is solo, the companion app shall sound that track. | Solo wins over mute, as on mixing desks. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-484 | While the mixer keys are set, the companion app shall light each mute key at ON while its track is unmuted and at DIM while it is muted. | The mute keys' light shows which tracks are on. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-485 | While the mixer keys are set, the companion app shall light each solo key at DIM while its track is not solo and at ON while it is solo. | The solo keys' light shows which tracks are solo. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-486 | While the mixer keys are set, the companion app shall switch off the lights of the 19 keys other than the eight mixer keys. | Only the mixer keys light up, so they are found at once. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-487 | While the mixer page shows a view other than FX CHAIN, when SELECT turns, the companion app shall switch the keys between the mixer keys and the play keys. | SELECT switches the keys between mixing and playing; on FX CHAIN it picks the group (D-342). | UC-23, ST-102, D-182, D-342 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-488 | While the play keys are set, when a key is played, the companion app shall play it on the picked track as that track's page plays it. | Playing from the mixer plays the picked track as its own page does. | UC-23, ST-102, D-182 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-489 | While the play keys are set and REC records, the companion app shall record what the keys play onto the picked track. | Recording works from the mixer, so a part can be added while mixing. | UC-23, ST-102, D-182 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-490 | When a song is saved, the companion app shall store each track's volume, its sends and CUSTOM's four assignments with it. | The mix is part of the song and is kept with it. | UC-23, ST-102, D-186 | A | Approved (owner) | The mix is kept with the song, and the mutes and solos are not |
| R-491 | When a song is loaded, the companion app shall start it with no track muted or solo. | A song always starts with every track heard. | UC-23, ST-102, D-186 | A | Approved (owner) | The mix is kept with the song, and the mutes and solos are not |
| R-492 | When GLO is held on the mixer page, the companion app shall show the mixer's help with the eight mixer keys drawn. | The mixer's help shows its keys, which are not printed on the FM-1. | UC-23, ST-102, D-182, R-461 | A | Approved (owner) | GLO held on MIX shows its help with the eight mixer keys |
| R-493 | When a track's volume, mute or solo changes, the companion app shall ramp the track to its new level over 5 ms to 20 ms. | A short ramp avoids clicks (H test: ramps without a click on a real FM-1). | UC-23, ST-102, D-183 | H | Approved (owner) | Volume, mute and solo changes ramp without a click on a real FM-1 |

**The mixer: pans and the TRACK view (ST-103)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-509 | While the TRACK view shows, when K1, K2 or K3 turns, the companion app shall change the picked track's volume, reverb send or delay send. | Volume and sends of one track on the TRACK view. | UC-23, ST-103, D-190, replaces R-471 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-494 | While the TRACK view shows, when K4 turns, the companion app shall pan the picked track by 2 steps a click within L50 to R50. | Pan in steps of two from L50 to R50 places each track. | UC-23, ST-103, D-182, D-190 | A | Approved (owner) | K4 pans the picked track, and the strip shows where |
| R-1023 | While the mixer page shows, the companion app shall show a track's pan on its strip as L or R and the steps while the track is panned, and nothing while it is centred. | A panned track stands out, and a packed screen loses what says nothing (the owner, 2026-12-26: "do as you recommend", of hiding C). | UC-23, ST-103, D-400, replaces R-495 | A | Draft | MIX shows a track's pan only when it is panned |
| R-496 | When a CUSTOM knob is assigned, the companion app shall offer PAN among its parameters. | PAN is one of the CUSTOM controls. | UC-23, ST-103, D-190 | A | Approved (owner) | In CUSTOM, a knob can be given PAN |
| R-497 | While four tracks play with their sends and pans, the firmware shall keep the audio path within the CPU gate's budget. | Panning and sends on all tracks must stay within the CPU budget. | UC-23, ST-103, D-190 | A | Approved (owner) | Four panned tracks with their sends stay within the CPU budget |
| R-942 | While the mixer page shows the CUSTOM view, when SCL is tapped, the companion app shall show the FX CHAIN view. | FX CHAIN is MIX's fourth view, after CUSTOM (the chain lab v5); R-469 reworded with it (D-342). | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-943 | While FX CHAIN shows, the companion app shall show for each track the pedals DRV, CRU, FLT, PAN, GLT, CHO, DLY, REV and DCK in that order, with the amount of each pedal that is on. | Every track's effects, in the order the sound goes, at a glance. | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-944 | While FX CHAIN shows, when SELECT turns, the companion app shall pick the next or previous of the INSERTS, GLITCH + SENDS and DUCK groups. | Any pedal two turns away at most (the owner on v4); R-487 reworded with it (D-342). | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-945 | While FX CHAIN shows, when K1, K2, K3 or K4 turns, the companion app shall change the picked track's pedal of the picked group under that knob. | The knobs turn the pedals the map frames. | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-946 | While FX CHAIN shows the DUCK group, when K2 turns, the companion app shall pick the next or previous source DUCK listens to: another track, or one of a drums track's twelve keys. | DUCK listens to a whole track, or to one drum, such as the kick. | UC-23, D-340 | A | Approved (owner) | In FX CHAIN's DUCK group, K1 sets how deep and K2 what it listens to |
| R-947 | While FX CHAIN shows, when the black key of a pedal is tapped, the companion app shall switch that pedal of the picked track on or off, keeping its amount while it is off. | An effect switched off comes back as it was. | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-948 | While FX CHAIN shows, the companion app shall light the black key of each of the picked track's pedals that is on and dim the black key of each that is off. | The keys show what is on, as the map does. | UC-23, D-340 | A | Approved (owner) | FX CHAIN shows every track's pedals and switches them on the black keys |
| R-949 | While a track's DUCK is on, when its source plays a note, the firmware shall lower the track's level by up to 20 dB at DUCK 100 and return it to within 2 dB of its level within 500 ms. | The kick pushes the bass down and lets it back in time (side-chain). | UC-23, D-340 | A | Approved (owner) | DUCK dips a track when its source's key plays, and only then |
| R-950 | When a song is kept, the companion app shall keep with it each track's switched-off pedals with their amounts and its DUCK. | A mix comes back as it was left. | UC-23, D-340 | A | Approved (owner) | FX CHAIN's switches and DUCK come back with the song |
| R-510 | When a song is saved, the companion app shall store each track's pan with it. | Pan is part of the mix and is kept with the song. | UC-23, ST-103, D-190 | A | Approved (owner) | The pans are kept with the song |

**The mixer keys (#247)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1002 | While the mixer keys are set, when F3, A3, C4 or E4 is tapped, the companion app shall switch the mute of CHORDS, BASS, MELODY or DRUMS. | A pair of keys a track, mute then solo, side by side with no key unused between (the owner, 2026-12-25). | UC-23, D-388, replaces R-816 | A | Draft | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-1003 | While the mixer keys are set, when G3, B3, D4 or F4 is tapped, the companion app shall switch the solo of CHORDS, BASS, MELODY or DRUMS. | The solo key sits just right of its track's mute key (the owner, 2026-12-25). | UC-23, D-388, replaces R-817 | A | Draft | The mute and solo keys switch on a tap, last only while held, and solo beats mute |

---

## F-14 Recording, undo and ARP

**Why.** What is played is kept as played. One REC layer works the same on every track; a mistake is undone with SAVE held; the arpeggiator plays and records like a player would.

**Use cases:** UC-12, UC-13. **Manual:** [ref-getting-around.md](manual/ref-getting-around.md), [ref-arp.md](manual/ref-arp.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The GLO tidy (D-301)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-830 | While the REC layer is open, when K3 turns, the companion app shall set the click to off or to a level from 1 to 10. | The click's level belongs with recording, where it is needed; off is always one turn away. | D-301 | A | Approved (owner) | K3 in the REC layer sets the click and its level |

**Recording, the same on every track** (stories ST-40 to ST-42, and ST-31's feel; D-051. Moved here from `REQUIREMENTS-PLANNED.md` when they were built.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-139 | When REC is held, the companion app shall open the track's REC layer with GRID, FEEL, CLICK and COUNT-IN on the knobs. | The REC layer puts recording's settings on the knobs while REC is held. | D-051, UC-13, ST-40 | A | Approved (owner) | Holding REC opens the track's REC layer |
| R-144 | When OCT+ is pressed for less than half a second in the REC layer, the companion app shall keep the track's notes. | A short press keeps the notes: a stray touch never erases a track. | D-051, D-152, UC-13, ST-40 | A | Approved (owner) | Holding OCT+ in the REC layer clears the track |
| R-145 | When OCT+ is held for half a second in the REC layer, the companion app shall remove the track's notes. | Holding to erase is deliberate. | D-051, D-152, UC-13, ST-40 | A | Approved (owner) | Holding OCT+ in the REC layer clears the track |
| R-147 | When SAVE is held, the companion app shall undo the last recording, erase or clear. | SAVE held undoes the last change: mistakes cost nothing (UC-13). | D-051, UC-13, ST-41 | A | Approved (owner) | SAVE held undoes the last change |
| R-536 | When the player starts the companion app without kept settings, the companion app shall set CLICK to On. | The click is on at first, so a first recording is in time. | D-160, ST-40 | A | Approved (owner) | CLICK defaults to On and keeps a saved choice |
| R-537 | When the player changes CLICK in the REC layer, the companion app shall retain that choice over power-off. | The click setting is remembered. | D-160, ST-40 | A | Approved (owner) | CLICK defaults to On and keeps a saved choice |
| R-530 | When REC is tapped on a stopped track or STEPS page, the companion app shall keep the transport stopped. | Arming REC does not start the song by surprise. | #55, UC-13, ST-40 | A | Approved (owner) | With REC armed, PLAY counts in before recording |
| R-531 | When PLAY is pressed on a stopped track or STEPS page with REC armed and COUNT-IN on, the companion app shall play the count-in before starting transport. | A count-in gives time to get ready before recording. | #55, UC-13, ST-40 | A | Approved (owner) | With REC armed, PLAY counts in before recording |
| R-532 | When PLAY is pressed on a stopped track or STEPS page with REC off, the companion app shall start transport immediately. | Without REC, PLAY starts at once. | #55, UC-13, ST-40 | A | Approved (owner) | PLAY starts immediately with REC off |
| R-533 | When PLAY is pressed during the count-in, the companion app shall stop the count-in. | PLAY during the count-in stops it, for a false start. | D-160, UC-13, ST-40 | A | Approved (owner) | PLAY cancels a two-bar count-in |
| R-149 | While a track is on IDEAS with SPEED below 100 %, the companion app shall play the song at that share of its tempo. | Practising slower is how a hard part is learned (UC-12). | D-051, UC-12, ST-42 | A | Approved (owner) | SPEED slows the whole song while practising |
| R-150 | The companion app shall record notes played at a practice speed at their place in the song's tempo. | What is played slowly lands in the right place at full speed. | D-051, UC-12, ST-42 | A | Approved (owner) | SPEED slows the whole song while practising |

Owner decision [#55](https://github.com/ekhve/Doinua/issues/55) supersedes R-148 and R-459 with R-530 through R-532.

**ARP on every track (ST-77, ST-78)** (D-088; approved by the owner on 2026-11-19, from the Arp Lab.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-302 | When ARP is tapped, the companion app shall switch the track's arpeggiator on or off. | One tap turns the arpeggiator on or off. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-303 | When ARP is tapped twice within 350 ms, the companion app shall switch latch on or off. | A double tap latches, so the arpeggio plays on without holding keys. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-304 | While ARP is on, the companion app shall play the notes held in the order K1 MODE sets, at K2 RATE, over K3 OCTAVES, with K4 GATE, in the rhythm SELECT chooses. | Order, rate, range, gate and rhythm are the arpeggiator's controls, as on hardware. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-305 | While ARP is on the DRUMS track, the companion app shall repeat the sound held at K2 RATE with the velocity K1 RAMP sets and the pitch K3 PITCH sets. | On drums, the arpeggiator becomes a note repeat, as on an MPC. | D-088, ST-78 | A | Approved (owner) | ARP on the drums repeats a hat at the rate |
| R-306 | While the ARP page shows, when SELECT turns, the companion app shall show the numbered list of rhythms, each drawn as its 16 steps with their accents, notes, ghosts and rests. | Rhythms drawn as steps show what each one plays before it is chosen. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-456 | When ARP is held for 500 ms, the companion app shall show the arpeggiator's settings. | Holding ARP opens its settings without leaving the page. | D-141, ST-77 | A | Draft | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-457 | While ARP is on a melodic track, the companion app shall sound the notes its page plays only through the arpeggiator. | With ARP on, the keys feed the arpeggiator only, so no stray notes sound. | D-141, ST-77 | A | Draft | With ARP on, the page plays the notes and only the ARP sounds them |
| R-523 | When a player records with ARP on, the companion app shall store the generated notes in the armed track. | The arpeggio is recorded as heard. | D-141, ST-77 | A | Approved (owner) | ARP notes stay in the loop when ARP is turned off |

**The DRUMS track's PLAY knobs and EDIT pages (ST-96)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-371 | While REC records with a GRID set, the companion app shall record each note at the nearest position of that grid. | The grid puts each note on time while recording, for those who want it. | D-121, replaces R-140 and R-141, ST-96 | A | Approved (owner) | GRID places notes as they are recorded, and FEEL moves them afterwards |
| R-372 | While a track's FEEL is set, the companion app shall move each recorded note that lies on an off-sixteenth by that feel's swing. | The feel swings the off-beats, so recordings groove. | D-121, replaces R-142, ST-96 | A | Approved (owner) | GRID places notes as they are recorded, and FEEL moves them afterwards |
| R-374 | While REC is on and the song plays, when EDIT and a key are held, the companion app shall remove that key's notes of the track as the playhead passes them. | Holding EDIT with a key erases that key's notes as they pass, like a drum machine's erase. | D-121, replaces R-146, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-375 | If EDIT and a key are held while REC is off, then the companion app shall show that erasing needs REC on. | Erasing needs REC; the screen says so instead of doing nothing. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-376 | When SAVE is tapped once on a page where holding it undoes, the companion app shall show HOLD: UNDO. | A tap on SAVE says how to undo. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-377 | When SAVE is tapped twice within 400 ms after an undo, the companion app shall redo the change undone. | A double tap after undo redoes it. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |

**A new song (ST-105)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-502 | While the TRACKS page shows and no new song can be undone, when SAVE is held for 500 ms, the companion app shall clear the notes of each track in each sequence. | A new song clears the notes but keeps the sounds, ready to start again (UC-04). | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |

**ARP from every page (ST-77)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-676 | When ARP is tapped while SEQ or the SONG page shows, the companion app shall switch the track's arpeggiator on or off. | ARP works from SEQ and the SONG page too. | D-259, ST-77 | A | Approved (owner) | ARP plays from SEQUENCE and the SONG page |
| R-677 | While ARP is on and SEQ shows SEQUENCE or the SONG page shows, when keys are held, the companion app shall play the track's notes they play through the arpeggiator. | The arpeggiator plays from SEQ and SONG as on the track's page. | D-259, ST-77 | A | Approved (owner) | ARP plays from SEQUENCE and the SONG page |
| R-678 | While ARP is on and ENV shows on the DRUMS track, when keys are held, the companion app shall play the notes they play on ENV in turn at K2 RATE, with K4 GATE, in the rhythm SELECT chooses. | ARP on ENV arpeggiates sampled notes. | D-259, ST-77 | A | Approved (owner) | ARP arpeggiates ENV's notes and chords on the drums |

---

## F-15 Sequencer: SONG, SEQUENCE, STEPS, MOTION

**Why.** From a loop to a whole song: sequences in an order, steps to fix a note, motion over the notes and variations, without losing what was played.

**Use cases:** UC-13, UC-20. **Manual:** [ref-seq-song.md](manual/ref-seq-song.md), [ref-seq-sequence.md](manual/ref-seq-sequence.md), [ref-seq-steps.md](manual/ref-seq-steps.md).

**Checked by a person:** *A selection on STEPS is dropped by a key and by 5 seconds of nothing* (FM-1); *A sequence copied while the song plays, and with no sequence empty* (FM-1)

**The song: notes, key, tempo and length (D-031, D-032)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-063 | The song shall keep each recorded note's start, length and velocity as played. | What was played is kept as played (UC-00): timing, length and touch are the music. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-064 | While a track is armed and the song plays, the recorder shall add each note played on that track to it. | Recording adds to the track while the song loops, the way loop recorders work. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-065 | When a chord is step-entered at a bar, the song shall hold the chord's notes for that whole bar. | Step-entered chords fill their bar, the simplest way to write a progression. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-066 | While the song plays, the song player shall play the notes of the four tracks at their ticks, at the song's tempo, looping at the song's length. | The song is the four tracks playing together in time, looping. | D-031 | A | Approved (agent) | A song plays its four tracks, looping, and stops |
| R-067 | While the song loops, the song player shall start loop n within one main-loop pass of n loop lengths after the song started. | Loops must not drift: a long session stays in time. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-068 | The song shall keep its key as AUTO or locked, its tempo, and its length of 1 to 8 bars of four beats. | These are the song's settings that every track and helper reads. | D-031, D-027 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-069 | When the song player stops, the song player shall release the notes sounding. | Stopping must silence everything (HAZ-02). | D-031, HAZ-02 | A | Approved (agent) | A song plays its four tracks, looping, and stops |
| R-070 | While the song's key is AUTO, the song shall report the key that the notes of its bass, melody and chords tracks rank first, and whether that ranking is ambiguous. | The key is worked out from what was played, so the player never has to know it first (UC-00). | D-032, D-030 | A | Approved (agent) | The song's settings never change what was played |
| R-071 | When the song's key is locked or set back to AUTO, the song shall keep its notes unchanged. | Choosing or freeing the key only changes the help, never what was played. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-072 | When the song is transposed, the song shall move the notes of its chords, bass and melody tracks and its locked key by the same interval. | Transposing moves everything together, so the song stays the same song. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-073 | When the tempo changes while the song plays, the song player shall continue from the same point of the loop at the new tempo. | Changing the tempo while playing must not jump or restart the loop. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-074 | When the song is shortened, the song shall keep the notes beyond its new end without playing them. | Shortening is undoable by lengthening again: nothing played is lost. | D-032 | A | Approved (agent) | The song's settings never change what was played |

**The sequencer: SONG (ST-85)** (D-081; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-274 | The companion app shall hold 16 sequences, each a section of the four tracks. | Sixteen sequences are enough sections for a whole song (UC-20). | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-275 | While SONG shows and the song is stopped, when a lit sequence key is pressed, the companion app shall add that sequence to the song after the cursor's block. | Pressing a sequence's key while stopped writes it into the song's order: arranging with one hand. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-276 | While the song plays on SONG, when a lit sequence key is pressed, the companion app shall play that sequence from the next bar. | While playing, a sequence key cues that section on the next bar, for live arranging. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-277 | While a lit sequence key is held, when a dark sequence key is pressed, the companion app shall copy the held sequence to the dark key. | Copying a section is the start of a variation. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-278 | When EDIT and a lit sequence key are pressed, the companion app shall ask whether to delete that sequence. | Deleting a section asks first. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-279 | While the delete question shows, when EDIT and the same sequence key are pressed within 3 s, the companion app shall delete the sequence and its blocks. | Confirming with the same keys within 3 s makes a delete deliberate. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-280 | While SONG shows, the companion app shall light the keys of the sequences that hold notes and leave the keys of the empty ones dark. | Lit keys show which sequences hold music. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-281 | While SONG shows, the companion app shall draw a repeated block as the sequence followed by a dashed copy for each repeat. | Dashed copies show repeats without crowding the screen. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-282 | When a new song is made, the companion app shall start it with sequence 1, empty, as its only block. | A new song starts with one empty section. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-1012 | While the REC layer shows, when SELECT is turned, the companion app shall set TAKE to SEQ when turned left and to SONG when turned right. | One take records the sequence it is in, the other straight through the song (the owner, 2026-12-25: "REC: SEQ / SONG with sequence by default"). | D-396, UC-20, #375 | A | Draft | REC: SONG records a solo through the song, each block in its own copy |
| R-1013 | When the companion app starts, the companion app shall set TAKE to SEQ. | Recording a sequence over and over is the usual way of working; SONG is chosen for a long take (the owner, 2026-12-25: "REC: SEQ / SONG with sequence by default"). | D-396, UC-20, #375 | A | Draft | REC: SEQ is the take when the FM-1 starts |
| R-1014 | While TAKE is SONG and REC is on, when PLAY is pressed, the companion app shall play the song's blocks in order from the SONG cursor's block, whatever page shows. | A solo can be played on the track's own page while the whole song goes by (the owner, 2026-12-25: "it loops sequences so i cant record over sequences"). | D-396, UC-20, #375 | A | Draft | REC: SONG records a solo through the song, each block in its own copy |
| R-1015 | While a SONG take plays, when the first note of a pass of a block is recorded, the companion app shall record that pass into a new copy of the block's sequence on a free sequence key. | The sequences made before stay as they were, a repeated block and a sequence used elsewhere in the song included: the solo lives only where it was played. | D-396, UC-20, #375 | A | Draft | REC: SONG records a solo through the song, each block in its own copy |
| R-1016 | While a SONG take plays, when the first note of a pass is recorded with no sequence key free, the companion app shall record the pass into the block's own sequence and say that no sequence is free. | Nothing played is lost when the 16 sequences are used, and the player knows why no copy was made. | D-396, UC-20, #375 | A | Draft | REC: SONG with every sequence used records into the block's own sequence |
| R-1017 | When SAVE is held after a SONG take, the companion app shall put the song's blocks back as they were before the take and empty the take's copies. | One hold undoes the whole take, however many blocks it went through (R-147). | D-396, UC-20, #375 | A | Draft | REC: SONG records a solo through the song, each block in its own copy |

**The sequencer: SEQUENCE (ST-86)** (D-082; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-283 | While REC records on SEQUENCE, the companion app shall keep each note's start, length and velocity as played. | What is recorded on SEQUENCE is kept as played. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-284 | When K1 QUANTIZE turns, the companion app shall play the track's notes moved toward the chosen grid by the K3 STRENGTH amount, without changing the recorded notes. | Quantize is heard but never destroys the original timing: it can always be undone by turning back. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-285 | When SAVE is held after a take, the companion app shall remove that take. | SAVE held removes the last take (UC-13). | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-286 | When EDIT and REC are pressed, the companion app shall clear the track's notes and motion in the sequence. | EDIT and REC clear a track in the sequence to start the part again. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-1059 | When EDIT and REC are pressed, the companion app shall keep the page shown and the song's blocks. | Clearing a part to play it again must not lead away from the page or take a block out of the song. | D-471, R-286, ST-86, the owner 2026-12-30 ("i always go to the REC layer") | A | Approved (agent) | EDIT and REC clear the track and stay on the page |
| R-287 | When SAVE is held after a track was cleared, the companion app shall restore the track. | A clear can be undone. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-679 | If a note is played less than two thirds of a 16th before the loop ends, then the companion app shall record the note on the loop's first step. | A note played just before the loop's end belongs to the next loop's first beat, where the player meant it. | D-260, replaces R-288, ST-86, #196 | A | Approved (owner) | A note played just before the loop's end plays on its first step |
| R-680 | While REC is armed and the song is stopped or counting in, when a note is played at most an 8th before recording starts, the companion app shall record the note on the loop's first step. | A note played a little early, just before recording starts, lands on the first step. | D-260, ST-86, #196 | A | Approved (owner) | A note played just before PLAY plays on the first step |
| R-681 | While REC is armed and the song is stopped, when PLAY is pressed while a key is held, the companion app shall record the key's note on the loop's first step. | A key held when PLAY is pressed records on the first step, as the player intends. | D-260, ST-86, #196 | A | Approved (owner) | A key held when PLAY is pressed plays on the first step |

**The sequencer: STEPS (ST-87)** (D-083; approved by the owner on 2026-11-19.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-290 | While STEPS shows and REC is off, the companion app shall play the keys without writing notes. | With REC off, STEPS lets the player try notes without writing them. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-534 | While STEPS is stopped with REC armed, when keys are pressed, the companion app shall write their notes at the cursor. | Stopped with REC armed, keys write notes at the cursor: step entry. | D-160, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-535 | While STEPS is playing with REC armed, when keys are pressed, the companion app shall record their notes at the playhead. | Playing with REC armed, keys record live at the playhead. | D-160, ST-87 | A | Approved (owner) | STEPS records in time when REC is armed during playback |
| R-292 | While STEPS shows, when EDIT and a key are pressed, the companion app shall remove that key's note at the cursor. | EDIT and a key remove that note at the cursor. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-293 | While STEPS shows, the companion app shall light the keys of the notes at the cursor. | The lit keys show which notes are at the cursor. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |

**The sequencer: STEPS fixes one note (#217)** (lab v8; approved by the owner on 2026-12-17.) Why: a wrong note in a take should be fixed without playing the take again. STEPS opens where the music is, so you find it by ear (journey 38). One note is changed at a time, so fixing a chord's third leaves the rest of the chord alone (journey 39). EDIT tapped clears the whole step, to take out a chord at once (the owner).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-758 | While the transport plays, when STEPS opens, the companion app shall show the bar playing with the cursor on its first step. | STEPS opens at the bar playing, where the player is listening. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-759 | While STEPS shows the bar playing and nothing has been edited, when the next bar plays, the companion app shall show that bar. | The view follows the song while nothing is being edited. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-760 | While STEPS shows, when a note is written, removed or changed or a knob is turned, the companion app shall keep the cursor and the bar shown while the transport plays. | While editing, the view stays put so the edit is not lost from sight. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-761 | While the transport is stopped, when STEPS opens, the companion app shall show the cursor where it was last left. | Stopped, STEPS opens where it was left. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-762 | While STEPS shows, when ALGORITHM is turned, the companion app shall show the next track's STEPS at the same place in time. | Switching track keeps the place in time, to compare parts. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-763 | While STEPS shows, when ALGORITHM is turned, the companion app shall restore the grid, the octave and the key played last of the track shown. | Each track keeps its own grid, octave and last key. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-764 | While STEPS shows, the companion app shall show the cursor's place as bar, beat and part of the beat of the grid. | Bar, beat and part of a beat tell exactly where the cursor is. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-765 | While STEPS shows, when K2 STEP is turned, the companion app shall move the cursor by one step of the grid without writing a note. | K2 moves the cursor without writing, to get to a place. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-766 | While STEPS is stopped with REC armed, when the last of the keys held together is let go, the companion app shall move the cursor on by one step. | Letting go of a chord moves the cursor on, for fast step entry. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-767 | While STEPS shows, when K1 GRID is turned, the companion app shall keep the timing of the notes recorded. | Changing the grid only changes the view, never the notes' timing. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-768 | While STEPS shows, the companion app shall select the note at the cursor of the key played last, or else the first note at the cursor. | The note that will change is chosen predictably. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-769 | While STEPS shows, when K3 LENGTH or K4 VELOCITY is turned, the companion app shall change the selected note alone. | Length and velocity change one note at a time. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-770 | While STEPS shows, the companion app shall show the selected note's length on K3 and its velocity on K4. | The knobs show the selected note's values. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-771 | While STEPS shows, the companion app shall outline the selected note. | The outline shows which note the knobs change. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-772 | While STEPS shows a drums track, the companion app shall show the drum rows in keyboard order. | Drum rows follow the keyboard, so a row is found by its key. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-773 | While STEPS shows, when EDIT is tapped, the companion app shall remove the notes at the cursor. | EDIT tapped clears the cursor's step. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |

**The sequencer: MOTION over the notes (#222, #44)** (lab v10, the owner's design of 2026-12-17; D-280, D-281; R-294..R-296 approved with ST-88, the rest drafts for the owner.) Why: a filter sweep or a reverb throw can be part of the song and seen against the notes it shapes; the FM-1 is a sketchpad, so each track has four knobs to move and the song a few hundred moves, not a DAW's automation, and a sound swapped keeps what still makes sense (the owner, 2026-12-17).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-294 | While REC records and the song plays, when a knob turns, the companion app shall record the knob's value into the sequence playing. | Turning a knob while recording records the move, so a filter sweep becomes part of the song. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-295 | While MOTION shows, the companion app shall list the track's recorded lanes with their values in their own units. | MOTION lists what was recorded, in real units. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-296 | When EDIT is tapped on a MOTION lane, the companion app shall clear that lane. | EDIT clears a lane of motion. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-774 | While a track's sequence page or STEPS shows, when SCL is pressed, the companion app shall show MOTION over the track's notes. | SCL shows the motion over the notes. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-775 | While MOTION shows, when SCL is pressed, the companion app shall show the track's notes without MOTION. | SCL again hides it. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-776 | While MOTION shows, when K1, K2, K3 or K4 turns, the companion app shall change the target that knob holds. | K1 to K4 choose which targets are shown and edited. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-777 | While MOTION shows and EDIT is held, when a knob turns, the companion app shall list the targets the track's sound provides with that knob's target marked and the targets that hold motion dotted. | EDIT held lists the targets the sound has, so motion can be pointed at any of them. | #222, ST-88, D-281 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-778 | While MOTION shows, the companion app shall draw the motion of the four knobs' targets as lines in the knobs' colours over the dimmed notes. | The motion drawn in the knobs' colours over the notes shows what moves and when. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-779 | While MOTION shows, the companion app shall show the number of moves the song has left. | The moves left tell how much motion the song can still hold. | #222, ST-88, D-280 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-780 | While the transport plays, the companion app shall set each target that holds motion to the value recorded at each 16th. | Playback sets each target every 16th, as recorded. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-781 | While REC records and the song plays, when a knob turns over a 16th that holds a move, the companion app shall replace that move. | Recording over a move replaces it, as overdubbing does. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-782 | If the song holds 500 moves, then the companion app shall keep a knob's turn in the sound without recording it. | A full song keeps the knob's effect in the sound but records no more moves. | #222, ST-88, D-280 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-783 | When SAVE is held after a take, the companion app shall remove the take's moves and bring back the moves the take replaced. | Undoing a take restores the motion it replaced. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-784 | When a track's sound changes, the companion app shall keep the motion of the targets the new sound provides. | Changing the sound keeps the motion that still has a target. | #222, D-281 | A | Approved (owner) | A drums track's CUTOFF filters the beat on its mix |
| R-785 | If a track's sound has no filter of its own, then the companion app shall move a filter on the track's mix for CUTOFF and RESONANCE. | Sounds without a filter still get CUTOFF and RESONANCE motion from a mix filter. | #222, D-280, D-281 | A | Approved (owner) | A drums track's CUTOFF filters the beat on its mix |

**The sequencer: Variations (#219, ST-85)** (D-282, the owner's choice of 2026-12-17 in Decision #251; approved by the owner on 2026-12-17.) Why: one good loop turns into an intro, a fill, a breakdown and an ending in minutes by copying it and changing a part, without a clip matrix or a timeline (the owner: left out).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-786 | When a sequence is copied, the companion app shall copy its motion with its notes. | Copying a sequence copies its motion too. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-787 | While the song is stopped, when a sequence is copied, the companion app shall select the copy. | The copy is selected, ready to change. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-788 | While the song plays, when a sequence is copied, the companion app shall play the copy from the next bar. | While playing, the copy plays from the next bar, so it is heard at once. | ST-85, D-282 | H | Approved (owner) | A sequence copied while the song plays, and with no sequence empty |
| R-789 | While SEQUENCE shows, when SEQ is pressed with EDIT held, the companion app shall copy the sequence shown to the first empty sequence. | EDIT and SEQ copy the shown sequence to the first empty one. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-790 | While SEQUENCE shows and no sequence is empty, when SEQ is pressed with EDIT held, the companion app shall say that no sequence is empty. | With no empty sequence, the player is told instead of losing one. | ST-85, D-282 | H | Approved (owner) | A sequence copied while the song plays, and with no sequence empty |
| R-791 | When LENGTH settles at a whole multiple of the length it had before it was turned, the companion app shall repeat the old bars' notes and motion into the new bars of each track with nothing past the old end. | Doubling the length repeats the bars, the quickest way from a 1-bar loop to a 4-bar section. | ST-85, D-282 | A | Approved (owner) | LENGTH doubled repeats the bars, and SAVE held undoes it |
| R-792 | When SAVE is held after the bars were repeated, the companion app shall remove the repeated notes and motion and restore the earlier length. | Undoing removes the repeated bars and the length. | ST-85, D-282 | A | Approved (owner) | LENGTH doubled repeats the bars, and SAVE held undoes it |

**The sequencer: STEPS, select then erase, move or copy (#253, #148, ST-87)** (D-283, the owner's choice of option A on 2026-12-17; approved by the owner on 2026-12-17.) Why: a fill that went wrong, a snare half a beat late or a riff to repeat is fixed in a few turns, without playing it again; one way to choose steps and three actions known from the other pages (the owner, 2026-12-17).

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-793 | While STEPS shows, when K2 turns with EDIT held, the companion app shall select the steps from the step where the turn began to the cursor. | EDIT held with K2 selects a range of steps. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-794 | While STEPS shows and no step is selected, when EDIT is let go after a hold without a turn, the companion app shall select the cursor's step. | A hold without a turn selects the step at the cursor. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-795 | While steps are selected on STEPS, when K2 turns, the companion app shall move the selected notes and their motion by the steps turned, replacing the notes they land on. | K2 moves the selection, replacing what it lands on. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-796 | While steps are selected on STEPS, when EDIT is tapped, the companion app shall clear the selected steps. | EDIT tapped clears the selection. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-797 | While steps are selected on STEPS, when SEQ is pressed with EDIT held, the companion app shall copy the selected notes and their motion to the steps right after the selection. | EDIT and SEQ copy the selection right after itself: repeating a figure. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-798 | When steps are copied on STEPS, the companion app shall select the copy. | The copy is selected, so it can be moved on. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-799 | When SAVE is held after a selection on STEPS was moved, cleared or copied, the companion app shall undo that change. | Moves, clears and copies can be undone. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-800 | While steps are selected on STEPS, when a key is pressed, the companion app shall drop the selection. | Playing a key drops the selection, so playing goes back to normal. | ST-87, D-283 | H | Approved (owner) | A selection on STEPS is dropped by a key and by 5 seconds of nothing |
| R-801 | While steps are selected on STEPS, when 5 seconds pass with no change, the companion app shall drop the selection. | A selection left alone is dropped after 5 s. | ST-87, D-283 | H | Approved (owner) | A selection on STEPS is dropped by a key and by 5 seconds of nothing |

**The sequencer: a track's sequence, SEQ tapped and held (ST-86, ST-87)** (D-266; the owner agreed the design on 2026-12-13 and approved these on 2026-12-14.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-725 | While a track's page shows, when SEQ is tapped, the companion app shall show the track's sequence page. | SEQ tapped on a track opens its sequence. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-726 | While a track's sequence page shows, when SEQ is tapped, the companion app shall show STEPS. | SEQ again opens STEPS. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-727 | While STEPS shows, when SEQ is tapped, the companion app shall show the track's sequence page. | SEQ again goes back to the sequence: a two-page loop. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-728 | While a track's page, its sequence page or STEPS shows, when SEQ is held, the companion app shall show SEQUENCE. | SEQ held opens SEQUENCE, the whole section. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-729 | While SEQUENCE shows, when SEQ is tapped, the companion app shall show SONG. | SEQ tapped steps to SONG. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-730 | While SONG shows, when SEQ is tapped, the companion app shall show SEQUENCE. | SEQ tapped steps back to SEQUENCE. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-731 | While SEQUENCE or SONG shows, when SEQ is held, the companion app shall show the sequence page of the track picked. | SEQ held returns to the track picked. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-732 | While a drums track's sequence page shows, the companion app shall draw the DRUMS PLAY page with the sequence's number on the top line. | The drums sequence page looks like the PLAY page, with the sequence's number. | D-266, ST-86 | A | Approved (owner) | A drums sequence is the DRUMS PLAY page with the sequence's name, LEVEL, TUNE, QUANTIZE and LENGTH |
| R-733 | While a drums track's sequence page shows, the companion app shall draw a pink dot by the row of each key that plays a sample. | A pink dot marks rows that play samples. | D-266, ST-86 | A | Approved (owner) | A drums sequence marks the keys that play a sample with a pink dot |
| R-734 | While a drums track's sequence page shows, the companion app shall give K1 the LEVEL and K2 the TUNE of the key played last, K3 QUANTIZE and K4 LENGTH. | The knobs give the drum key's level and tune and the sequence's quantize and length. | D-266, ST-86 | A | Approved (owner) | A drums sequence is the DRUMS PLAY page with the sequence's name, LEVEL, TUNE, QUANTIZE and LENGTH |
| R-735 | While a chords, bass or melody track's sequence page shows, the companion app shall draw the sequence's notes across one piano down the left with its C keys named. | A piano roll with named Cs shows pitched notes. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-736 | While a chords, bass or melody track's sequence page shows, when a key is played outside the piano shown, the companion app shall scroll the piano to the key's note. | The piano scrolls to the key played. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-737 | While a chords, bass or melody track's sequence page shows, when OCT changes, the companion app shall move the piano by an octave. | OCT moves the piano by an octave. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-1009 | While a track's sound is in the sound list's Bass group, or is the BASS template's SQR BASS, the companion app shall play each key and the track's recorded and generated notes an octave lower than the same keys and notes play with a sound outside the Bass group. | A bass sound sits where a bass belongs on any track, so Moog Bass on a melody track is useful; every other sound starts at the same octave on every template (the owner, 2026-12-25: "B is good"). | D-394, UC-07 | A | Draft | A bass sound plays an octave down on any track |
| R-1010 | When OCT- or OCT+ is pressed on a chords, bass or melody track, the companion app shall move the keys an octave down or up, at most three octaves from the start. | Three octaves each way reach a deep bass and a high lead from the same start on every track (D-394). | D-394, UC-07 | A | Draft | OCT goes from -3 to +3 on every track |
| R-1011 | While a bass or melody track's sequence page shows, when a key is held, the companion app shall light the piano row of the note that key plays. | The lit key and the recorded note sit on the same row, so what the child sees is what was recorded (the owner's FM-1 test, 2026-12-25: "when i record it puts the notes lower"). | D-394, D-266 | A | Draft | On the BASS template's sequence the key held lights the row its note is recorded on |
| R-738 | While a chords, bass or melody track's sequence page shows, the companion app shall give K1 SWING, K2 STRENGTH, K3 QUANTIZE and K4 LENGTH. | The knobs give swing, strength, quantize and length. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-740 | While SEQUENCE shows, the companion app shall draw a row for each track with its name, its note count or MUTED, and its notes as long as they play. | Each track's row shows its notes and whether it is muted. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-741 | While SEQUENCE shows, when SCL is pressed, the companion app shall mute or unmute the track picked, as MIX does. | SCL mutes the track picked, as on the mixer. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-742 | While SEQUENCE shows, when K4 turns, the companion app shall move the cursor a beat a click. | K4 moves the cursor a beat at a time. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-743 | While SEQUENCE shows and the sequence is stopped, when PLAY is pressed without a count-in, the companion app shall play from the cursor. | Playing from the cursor lets a section be heard from the middle. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-744 | While a track's sequence page or SEQUENCE shows, the companion app shall show the bar playing and the sequence's bars. | The bar playing and the bars of the section. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-745 | While the sequence page of a muted chords, bass or melody track shows, the companion app shall show MUTED under the knobs. | MUTED shows why a track is silent. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-746 | While a drums track's sequence page shows, the companion app shall draw one row for each key the sequence uses, in keyboard order, named in its family's colour. | Only the keys used get rows, in keyboard order and family colours. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |
| R-747 | While a drums track's sequence page shows, the companion app shall draw each row at least 8 pixels high. | Rows at least 8 pixels high stay readable. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |
| R-748 | While a drums track's sequence page shows more keys than fit, when a key is played by hand, the companion app shall scroll the rows so that the key's row shows. | Rows scroll to the key played by hand. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-749 | While a drums track's sequence page shows more keys than fit, the companion app shall show how many rows are out of sight above and below. | Counts show rows out of sight. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-750 | While a drums track's sequence page shows and the sequence plays, the companion app shall keep the rows scrolled where they are. | Rows stay still while the sequence plays, so they can be read. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-751 | While a drums track's sequence page shows a track with no notes, the companion app shall say how to record live and how to open STEPS. | An empty track says how to record, so no one is stuck. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |

**The sequencer (ST-86)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-639 | While a track's SWING on SEQUENCE is 50 %, the companion app shall show SWING as off. | SWING at 50 % means none; the screen says off. | D-241, ST-86 | A | Approved (owner) | SWING reads off when it is straight |

---

## F-16 The song kept: saving, songs and settings

**Why.** Switching off must never lose a song. The store writes whole records, rarely, and never over another firmware's data.

**Use cases:** UC-00, UC-04. **Hazards:** HAZ-05, HAZ-06, HAZ-07. **Manual:** [ref-song-kept.md](manual/ref-song-kept.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**Remembering** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-009 | When the FM-1 starts, the store shall return the record that the app saved last. | A player switches on to the song they left. | D-019, HAZ-06 | A | Approved (agent) | Settings survive a power-off |
| R-010 | If the power fails during a save, then the store shall keep a whole record. | A power cut mid-save must never leave a broken record (HAZ-06). | D-019, HAZ-06 | A | Approved (agent) | A power cut during a save keeps a whole record |
| R-020 | The store shall erase only blank sectors and sectors that start with its marker. | The store never erases flash it does not own, such as another firmware's data (HAZ-05). | D-022, HAZ-05 | A | Approved (agent) | The store never erases another firmware's data |
| R-030 | If no candidate sector is free, then the store shall refuse the save without changing the flash. | With no free sector, refusing is safer than overwriting anything. | D-022, HAZ-05 | A | Approved (agent) | The store never erases another firmware's data |
| R-039 | When an app saves a record, the store shall write it to flash no sooner than 2 s after that app's last save. | Waiting after the last change saves once for a burst of changes, sparing the flash. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-040 | The store shall leave at least 60 s between two flash writes. | At most one flash write a minute keeps the flash alive for years. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-041 | While a key is held or a voice sounds, the store shall postpone its flash write. | Flash writes stall the CPU; they wait until nothing plays (HAZ-07). | HAZ-07, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-042 | If a saved record equals the stored record, then the store shall skip the flash write. | An unchanged song is not written again. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-682 | The sounds record shall erase only blank sectors and sectors that start with its own marker. | The sounds record keeps to its own sectors too (HAZ-05). | D-261, #186, HAZ-05 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-683 | If the power fails during a save of the USER sounds, then the sounds record shall keep a whole record. | A power cut while saving sounds must not lose them (HAZ-06). | D-261, #186, HAZ-06 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-684 | The store shall leave bytes 0xF00 to 0xF07 of each of its sectors erased, for both of its records. | Those bytes stay erased because the stock loader reads them (HAZ-04). | D-261, HAZ-04 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-685 | When the Companion app starts with USER sounds kept in the settings record, the Companion app shall move them to the sounds record. | USER sounds kept the old way move to their own record without being lost. | D-261, #186, HAZ-06 | A | Approved (owner) | USER sounds saved by an older firmware move to their own record |
| R-686 | The Companion app shall keep at least 30 fully edited USER sounds. | Thirty sounds is room for a player's own library. | D-261, #186 | A | Approved (owner) | At least 30 fully edited USER sounds fit |

**The song kept over power-off (ST-89)** (D-085; approved by the owner on 2026-11-19, where it lives on 2026-11-20 in Decision #115.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-297 | When the FM-1 is switched on, the companion app shall load the song it held when it was switched off. | Switching off and on brings the song back as it was. | D-085, ST-89 | A | Approved (owner) | The song is there after a power-off |
| R-1074 | When the FM-1 is switched on, the companion app shall restore the changes made to each track's sound in the song it held when it was switched off. | A sound shaped inside a song belongs to the song; the player need not save it in USER first. | #464, D-480, UC-04, the owner 2026-12-31 ("we definitely need to store also the adjusted ... parameters for each part") | A | Approved (owner) | A song keeps the changes made to its sounds |
| R-1075 | While the TRACKS page shows, the companion app shall show whether the song is saved and how full it is, not saved yet, or full and not saved. | The player sees when it is safe to switch off, and that the room runs out before it does. | #464, D-480, UC-04, the owner 2026-12-31 | A | Approved (owner) | TRACKS says whether the song is saved |
| R-1076 | When the song grows too big to be kept or stops while it is, the companion app shall show for 4 s that the song is full and not saved. | Nothing new is kept from then on, and the player must know before switching off. | #464, D-480, UC-04, the owner 2026-12-31 | A | Approved (owner) | A song too big for the FM-1 says so |
| R-1077 | The companion app shall keep over power-off a song of at least 1,800 notes whose drum keys are untouched. | 740 notes, the most before, was less than a song of a few full sequences. | #464, D-480, UC-04, the owner 2026-12-31 | A | Approved (owner) | A song of 1,800 notes is there after a power-off |
| R-1078 | The companion app shall keep over power-off a song of 16 full sequences (7,680 notes) whose drum keys are untouched, played on the grid or by hand. | "If we provide more than we can save, then it makes no sense": every song the FM-1 can make is kept. | #465, D-481, UC-04, the owner 2026-12-31 | A | Draft | A full song is there after a power-off |
| R-1079 | If the power goes during a save of the song, then the companion app shall load each sequence at the next power-on as it was before that save or as it is after it. | A cut costs at most the last change, never a sequence. | #465, D-481, HAZ-06, the owner 2026-12-31 | A | Draft | A power cut while the song is saved breaks no sequence |
| R-1080 | When the FM-1 is switched on after an update, the companion app shall load the song kept by the firmware before the update. | An update never costs a song. | #465, D-481, HAZ-06, the owner 2026-12-31 | A | Draft | A song kept by the firmware before still loads |
| R-1081 | The firmware shall keep the song in the flash from 0x97000 to 0x9F000 and from 0xFC000 to 0xFE000, writing over the data other custom firmwares left there. | The owner, 2026-12-31: "if we install doinua i dont expect to keep felucca or other firmware data in flash, only for doinua and to go back to stock firmware". Neither range is used by the stock firmware. | #465, D-481, HAZ-04, HAZ-05 | A | Approved (owner) | The song is kept over what another firmware left |

**Names, lengths, levels and notes let go (D-510 to D-512)**

Why: the owner, 2027-01-01: "Fix all 5 issues. You can also search for more bugs with normal use cases and corner cases, and add reqs and tests where we have this missing if needed".

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1150 | While ENV's CHORDS page shows a chord played, the companion app shall name it by the notes that sound. | A C major 7th named C7 teaches the wrong chord. | D-510, UC-22, the owner 2027-01-01 | A | Approved (owner) | ENV CHORDS names the chord it plays |
| R-1151 | While a drums track's PLAY page shows a slice, the companion app shall show the length of that slice. | Each slice showed the whole recording's length. | D-510, UC-21, the owner 2027-01-01 | A | Approved (owner) | DRUMS PLAY on the SAMPLE kit shows the take and its slices |
| R-1152 | While TAKE shows and the input is silent, the companion app shall leave out the words too quiet. | A song that has ended on the phone is not a fault of the level. | D-510, UC-21, the owner 2027-01-01 | A | Approved (owner) | TAKE says too quiet only while something plays |
| R-1153 | While a take records, the companion app shall show the four knobs' values. | The recording's wave covered them. | D-510, UC-21, the owner 2027-01-01 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-1155 | When OCT+ splits a slice on CHOP, the companion app shall choose the second of the two new slices. | OCT- then joins the same two back, as the sampler lab does. | D-510, D-084, UC-21 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-1157 | When a key is let go on CHORDS PLAY, the companion app shall stop the note that key started. | OCT or another sound turned while a key was held left its note playing. | D-511, UC-07 | A | Approved (owner) | A note stops when its key is let go, whatever page opened meanwhile |
| R-1158 | If ARP starts or another page takes the keys while a key is held, then the companion app shall sound no note of that key once the key is let go. | A note nobody holds cannot be stopped by the player. | D-511, UC-07 | A | Approved (owner) | A note stops when its key is let go, whatever page opened meanwhile |
| R-1159 | While ARP is on without latch on a drums track, when the last key held is let go, the companion app shall stop the repeats. | The pad repeated on when ENV, LFO or SEQ was pressed meanwhile. | D-511, UC-07 | A | Approved (owner) | A note stops when its key is let go, whatever page opened meanwhile |
| R-1160 | The companion app shall draw the song's key and a chord's name within the screen and apart from the words beside them. | Long names ran off the screen and over other words. | D-512, UC-07 | A | Approved (owner) | Long names stay on the screen and off each other |
| R-1156 | The factory shall fail when the companion app reads or writes outside its memory while the fixed random players play it. | Three such faults were in the code and no test saw them. | D-511 | A | Approved (owner) | Random playing finds no memory error |

**A new song (ST-105)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-503 | When a new song starts, the companion app shall stop the song and make its order sequence 1 alone. | A new song starts stopped, with one sequence. | UC-04, ST-105, D-189 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-504 | When a new song starts, the companion app shall keep each track's sound and template, the tempo, the key and the mix. | The sounds, the tempo, the key and the mix stay, so a new song starts from a familiar place. | UC-04, ST-105, D-189 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-505 | While the TRACKS page shows after a new song, when SAVE is held for 500 ms, the companion app shall bring back the notes and the order of the song before it. | A new song can be taken back while still on TRACKS. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | SAVE held again on TRACKS brings the old song back |
| R-506 | While the TRACKS page shows after a new song, the companion app shall keep the song before it as the song kept over power-off. | The old song stays kept until the new one is accepted. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | Until TRACKS is left, the song before the new one is the one kept |
| R-507 | When the TRACKS page is left after a new song, the companion app shall keep the new song as the song kept over power-off. | Leaving TRACKS accepts the new song. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | A new song is kept once TRACKS is left |
| R-508 | While the TRACKS page shows, the companion app shall show what SAVE held does there: a new song, or the old one back. | The screen says what SAVE held will do before it is held. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |

---

## F-17 Games

**Why.** Games let a child who may not read yet play music and hear what works, with nothing to get wrong.

**Use cases:** UC-06, UC-18. **Hazards:** HAZ-01, HAZ-03. **Manual:** [ref-game-unicorn.md](manual/ref-game-unicorn.md), [ref-game-damatxo.md](manual/ref-game-damatxo.md), [ref-game-aldapa.md](manual/ref-game-aldapa.md), [ref-game-train.md](manual/ref-game-train.md), [ref-game-ocarina.md](manual/ref-game-ocarina.md).

**Checked by a person:** *A taught song's pad and bass follow its key* (FM-1); *The night line's life and sounds, in a play test* (play test)

**The game: Unicorn Jump** (story ST-51; D-059. Approved by the owner, 2026-11-14: "For requirements and screens works good. Approved.")

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-157 | When the Game mode opens, the companion app shall show the unicorn waiting in a night meadow with the 27 keys breathing. | The game invites play at once: a picture and breathing keys, no words needed. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-158 | When a key is played while the game waits, the companion app shall start the unicorn running towards fences that each carry a note of the selected song. | Any key starts the run, so a child who cannot read can begin. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-162 | While the next fence has not been played, the companion app shall stop the unicorn in front of it. | The unicorn waits for the note, so the child sets the pace and never fails. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-169 | While K1 is Easy, the companion app shall take a key played as the next fence's note. | Easy mode accepts any key: every child succeeds and hears the song. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-160 | When the next fence's note is played while the fence is on the screen, the companion app shall make the unicorn jump the fence and play the fence's note. | Playing the fence's note makes the jump and the song's note: music and action are one. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-170 | When the next fence's note is played before the unicorn reaches the fence, the companion app shall make the unicorn dash to the fence. | Playing ahead makes the unicorn hurry, rewarding a confident child. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-171 | When the unicorn jumps a fence, the companion app shall keep the unicorn's speed until it lands beyond the fence. | The jump keeps its speed so it looks and feels right. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-159 | While K1 is Key, the companion app shall light the key of the next fence's note. | Key mode lights the note to find, teaching the keyboard. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-161 | When a wrong key is played in Key mode, the companion app shall make the unicorn bump the fence and wait on. | A wrong key is a gentle bump, never a loss. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-163 | When two wrong keys are played in a row, the companion app shall make the unicorn poop with a low buzz and a plop and count the poop on the top line. | Two wrong keys make a funny poop: mistakes are fun, not failures. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-165 | When the unicorn clears eight fences in a row in Key mode, the companion app shall show WINGS! and keep the wings until the song ends. | Eight in a row earns wings, a reward for accuracy. | D-059, UC-18, ST-51 | A | Approved (owner) | Eight good jumps in Key mode earn the wings, and the unicorn flies when the song ends |
| R-166 | While K1 is Key, the companion app shall show each fence's note as its letter in the note's colour. | Notes as coloured letters link the key, the name and the colour. | D-059, UC-18, ST-51 | A | Approved (owner) | Eight good jumps in Key mode earn the wings, and the unicorn flies when the song ends |
| R-164 | When a poop leaves the screen behind the unicorn, the companion app shall bring it back ahead of the unicorn in the place of a fence. | Poops come back as obstacles, part of the fun. | D-059, UC-18, ST-51 | A | Approved (owner) | A poop comes round again and any key hops it |
| R-168 | When a key is played while a poop is the next thing ahead, the companion app shall make the unicorn hop it. | Any key hops a poop, so it never blocks the child. | D-059, UC-18, ST-51 | A | Approved (owner) | A poop comes round again and any key hops it |
| R-167 | The companion app shall keep the game running with no end and no loss. | No end and no loss: a child plays as long as they like (UC-18). | D-059, UC-18, ST-51 | A | Approved (owner) | The song never ends |
| R-172 | While K4 is on in the game, the companion app shall play a pad chord and a bass note that hold the last fence's note, with reverb. | The pad and bass under the melody make a tune sound like music. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | With the music on, a pad and a bass play under the bells, and K4 turns them off |
| R-173 | While K4 is off in the game, the companion app shall play the bells and the game's sounds without the pad, the bass and the reverb. | Music off leaves the bells alone, for quiet play. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | With the music on, a pad and a bass play under the bells, and K4 turns them off |
| R-174 | While K1 is Easy, the companion app shall draw the fences without notes. | Easy fences carry no notes, so there is nothing to read. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-175 | When the last fence of the song is jumped in Easy mode or with wings, the companion app shall fly the unicorn away to the moon, once round it and back, drawn smaller the further away it is, with a rainbow trail. | Finishing the song is celebrated with a flight to the moon. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-190 | While the unicorn flies, the companion app shall hold the song's next round until the unicorn lands. | The song waits for the unicorn to land. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-191 | While the unicorn runs, the companion app shall draw no rainbow behind it. | No rainbow while running keeps the screen calm (HAZ-03). | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-192 | When SELECT is turned in the Game mode, the companion app shall show the next game of Unicorn Jump, Hiru Damatxo, Aldapeko Sagarra, the Night Train and Ocarina. | SELECT changes game: five games, one control. | D-062, D-064, D-504, UC-18, ST-53, ST-55, ST-112 | A | Approved (owner) | SELECT turns from one game to the next |
| R-193 | When a key is played in Hiru Damatxo, the companion app shall play the song's next note and make its dancer jump. | Each key plays the next note: the child plays the whole song with any rhythm. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a key dances the next note |
| R-194 | When a wrong key is played in Key mode in Hiru Damatxo, the companion app shall show the note's dancer sitting down while the other two giggle. | A wrong key makes a dancer sit down, gently. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a wrong key sits a dancer down, and two bring the seagull |
| R-195 | When two wrong keys are played in a row in Hiru Damatxo, the companion app shall show a seagull pooping on the dancer's head. | Two wrong keys bring a funny seagull, not a failure. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a wrong key sits a dancer down, and two bring the seagull |
| R-196 | When PLAY is pressed in Hiru Damatxo, the companion app shall play the song and dance it. | PLAY demonstrates the song and the dance. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo PLAY plays the song, danced, and its end brings fireworks |
| R-197 | When the song's last note is played in Hiru Damatxo, the companion app shall show the three dancers turning with fireworks and ZORIONAK!. | The end of the song is celebrated. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo PLAY plays the song, danced, and its end brings fireworks |
| R-198 | When a key is played in Aldapeko Sagarra, the companion app shall play the song's next note with the robin singing it, an octave higher on the bird whistle. | The robin sings the child's notes; its whistle is as high as a bird's. | D-063, D-507, UC-18, ST-54, ST-113 | A | Approved (owner) | In Aldapeko Sagarra the robin sings each note in the voice K2 picks, the bird whistle an octave up |
| R-203 | When K2 is turned in Aldapeko Sagarra, the companion app shall change the robin's voice among an organ, a txistu and a bird whistle. | Three voices for the robin, to choose a favourite. | D-063, D-507, UC-18, ST-54, ST-113 | A | Approved (owner) | In Aldapeko Sagarra the robin sings each note in the voice K2 picks, the bird whistle an octave up |
| R-199 | When a wrong key is played in Key mode in Aldapeko Sagarra, the companion app shall drop an apple on a sheep's head. | A wrong key drops an apple, gently. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra a wrong key drops an apple on a sheep, and two make it poop |
| R-200 | When two wrong keys are played in a row in Aldapeko Sagarra, the companion app shall show that sheep pooping with the robin hiding its eyes. | Two wrong keys bring a funny moment. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra a wrong key drops an apple on a sheep, and two make it poop |
| R-201 | When PLAY is pressed in Aldapeko Sagarra, the companion app shall play the song with the sheep dancing its last part. | PLAY demonstrates the song. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra PLAY plays the song, the sheep dance its end, and TXIRULIRULI! |
| R-202 | When the song's last note is played in Aldapeko Sagarra, the companion app shall show TXIRULIRULI! with the baserri's windows lit. | The end of the song is celebrated. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra PLAY plays the song, the sheep dance its end, and TXIRULIRULI! |
| R-176 | When the unicorn has waited 8 s with no key, the companion app shall play a neigh. | A neigh after a wait invites the child back. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | A unicorn left waiting neighs, then falls asleep until a key |
| R-177 | When the unicorn has waited 20 s with no key, the companion app shall show the unicorn asleep until a key is played. | The unicorn sleeps after a long wait, until the child plays again. | D-059, UC-18, ST-51 | A | Approved (owner) | A unicorn left waiting neighs, then falls asleep until a key |
| R-178 | The companion app shall offer the Unicorn Song, written for the game, as a song of the game. | A song written for the game. | D-059, UC-18, ST-51 | A | Approved (owner) | The unicorn has its own song |
| R-179 | The companion app shall offer four taught songs, MY SONG 1 to MY SONG 4, after the built-in songs of the game. | Children can teach the unicorn their own songs. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-180 | When REC is pressed on a MY SONG, the companion app shall show the unicorn listening without fences until SAVE or REC is pressed. | REC starts teaching: the unicorn listens. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-181 | While the unicorn listens, the companion app shall add each note played on the keys or received over MIDI to the song being taught. | Notes come from the keys or another instrument over MIDI. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-182 | While the unicorn listens, the companion app shall move a note outside F3 to G5 into F3 to G5 by octaves. | Notes out of range are folded in, so any tune can be taught. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-183 | When a note is added while the unicorn listens, the companion app shall show the unicorn dancing a step and the note floating up to it. | The unicorn dances each note in, so the child sees the song grow. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-184 | When K1 is turned back while the unicorn listens, the companion app shall take back the last note taught. | K1 back takes back a wrong note. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-185 | When SAVE or REC is pressed while the unicorn listens, the companion app shall keep the song taught, up to 120 notes, over power-off. | A taught song is kept over power-off. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-186 | While a MY SONG has no notes, the companion app shall show TEACH ME and run no fences. | An empty MY SONG asks to be taught. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-187 | When REC is pressed on a built-in song, the companion app shall leave the song unchanged. | Built-in songs cannot be changed by accident. | D-061, UC-18, ST-52 | A | Approved (owner) | The built-in songs cannot be taught over, and leaving while teaching keeps nothing |
| R-188 | When the game is left while the unicorn listens, the companion app shall keep the MY SONG as it was. | Leaving while teaching keeps the old song. | D-061, UC-18, ST-52 | A | Approved (owner) | The built-in songs cannot be taught over, and leaving while teaching keeps nothing |
| R-189 | While a MY SONG plays, the companion app shall play the pad and the bass in the song's key worked out from its notes. | A taught song gets pad and bass in its own key. | D-061, UC-18, ST-52 | H | Approved (owner) | A taught song's pad and bass follow its key |

**The game: the Night Train** (story ST-55; D-064. Approved by the owner, 2026-11-15: "Approve all the train and implement in firmware"; R-192 amended to reach it, Decision #90.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-204 | When the Night Train opens, the companion app shall show Old Number 7 waiting on the line in a desert night under a huge moon, its lamp lit. | The Night Train's opening scene sets the mood without words. | D-064, UC-18, ST-55 | A | Approved (owner) | The train waits under the moon, and a key is a chuff |
| R-205 | When a key is played in the Night Train, the companion app shall play the song's next note and move the engine on with a chuff and a puff of smoke in the note's colour. | Each key moves the train and plays the next note. | D-064, UC-18, ST-55 | A | Approved (owner) | The train waits under the moon, and a key is a chuff |
| R-206 | When K3 is turned in the Night Train, the companion app shall change the song between I've Been Working on the Railroad and Funiculì, funiculà. | Two songs to choose from on K3. | D-064, UC-18, ST-55 | A | Approved (owner) | K3 changes the train's song to Funiculì, funiculà |
| R-207 | When a wrong key is played in Key mode in the Night Train, the companion app shall make the engine cough black smoke. | A wrong key makes black smoke, gently. | D-064, UC-18, ST-55 | A | Approved (owner) | In the train game a wrong key is a cough, and two in a row are a sneeze |
| R-208 | When two wrong keys are played in a row in the Night Train, the companion app shall make the engine sneeze with its front rearing up, the puppy barking and the driver cross. | Two wrong keys make a funny sneeze. | D-064, UC-18, ST-55 | A | Approved (owner) | In the train game a wrong key is a cough, and two in a row are a sneeze |
| R-209 | When eight right notes are played in a row in Key mode in the Night Train, the companion app shall turn the engine into the golden super train for six seconds. | Eight right notes earn the golden train. | D-064, UC-18, ST-55 | A | Approved (owner) | Eight right notes in a row in Key mode make the golden super train |
| R-210 | When PLAY is pressed in the Night Train, the companion app shall play the song with the train running it. | PLAY demonstrates the song. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-211 | When the song's last note is played in the Night Train, the companion app shall run the golden super train and then stop the train at Star Station. | The end of the song is a ride to Star Station. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-212 | When the train stops at Star Station, the companion app shall add a star to the train's tender. | A star for each song played through. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-213 | The companion app shall keep the train's stars over power-off. | Stars are kept, so progress is remembered (HAZ-06). | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-214 | When a line of the song ends in the Night Train, the companion app shall blow the whistle and ring the engine's bell. | The whistle marks the end of each line of the song. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |
| R-215 | While the train runs in the Night Train, the companion app shall show the line's life: telegraph poles and an owl, a ranch, a camp, a longhorn, prairie dogs, a jackrabbit and now and then a canyon on a trestle. | The line's life makes each ride different. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |
| R-216 | While the last part of the song plays in the Night Train, the companion app shall open a flower on each cactus the lamp lights. | Flowers open for the song's last part. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |

**The game: Ocarina** (story ST-112, #480; D-504. The look is the owner's, 2027-01-01: "I like Saria watercolor now with hands up and down", "Hands are good but she should cover the holes no?". Approved by the owner, 2027-01-01, with R-192 amended to reach it: "I love Izars game! But we need another name! Hahah Ocarina :)")

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1122 | When Ocarina opens, the companion app shall show a girl with her ocarina in a forest drawn as a pale pencil sketch. | The picture asks to be coloured, with no words. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1123 | While Ocarina waits for a note, the companion app shall show the song's next notes in a row over the girl, the one to play the biggest. | The child sees which note comes, without reading. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1124 | While K1 is Easy in Ocarina, the companion app shall take a key played as the song's next note. | A child of four always succeeds and hears the song. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1125 | When the song's next note is taken in Ocarina, the companion app shall play that note on a flute. | Each key plays the tune: the song is hers. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1126 | While a note sounds in Ocarina, the companion app shall show one of the girl's fingers lifted off its hole of the ocarina. | She plays as on a real ocarina (the owner: "she should cover the holes"). | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1127 | When a note of the song is taken in Ocarina, the companion app shall spread watercolour further into the forest. | Every note gives something back. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note |
| R-1128 | While K1 is Key in Ocarina, the companion app shall light only the key of the song's next note. | Key mode shows where the note is on the keys. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | In Key mode the next note's key lights; a wrong key makes Argi cross, and two in a row something silly |
| R-1129 | While K1 is Key in Ocarina, the companion app shall write each note's letter in the note. | The letter, the colour and the key go together (the owner: "the letters need to be bigger"). | D-504, #480, UC-18, ST-112 | A | Approved (owner) | In Key mode the next note's key lights; a wrong key makes Argi cross, and two in a row something silly |
| R-1130 | When a wrong key is played in Key mode in Ocarina, the companion app shall show Argi, the light beside her, red with "Nuh-uh!". | A wrong key is a gentle no, and the song waits. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | In Key mode the next note's key lights; a wrong key makes Argi cross, and two in a row something silly |
| R-1131 | When two wrong keys are played in a row in Key mode in Ocarina, the companion app shall show a sneeze, a bubble or an acorn on her head, in turn. | A mistake is funny, not a failure. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | In Key mode the next note's key lights; a wrong key makes Argi cross, and two in a row something silly |
| R-1132 | When PLAY is pressed in Ocarina, the companion app shall play the selected song with its rhythm. | The child hears the song before playing it. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | In Ocarina PLAY plays the song with its rhythm, each note's key lit |
| R-1133 | When the song's last note is played in Ocarina, the companion app shall show the whole forest painted with stars in it. | The end of the song is celebrated. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | The song's end paints Ocarina's whole forest |
| R-1134 | When K3 is turned in Ocarina, the companion app shall change the song among Ocarina Song, Twinkle Twinkle, Frere Jacques, Row Your Boat, Ode to Joy and MY SONG 1 to MY SONG 4. | Known songs, one of her own, and the family's. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | A parent teaches Ocarina a song with its rhythm, and the unicorn knows it too |
| R-1135 | When REC is pressed on a MY SONG in Ocarina, the companion app shall add each note played to the song being taught until SAVE or REC is pressed. | A parent teaches a song by playing it. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | A parent teaches Ocarina a song with its rhythm, and the unicorn knows it too |
| R-1136 | When a song taught in Ocarina is kept, the companion app shall keep each note's length with it over power-off. | PLAY gives the song back with its rhythm. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | A parent teaches Ocarina a song with its rhythm, and the unicorn knows it too |
| R-1137 | The companion app shall offer the same MY SONG 1 to MY SONG 4 in Ocarina and in Unicorn Jump. | A song is taught once for both games. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | A parent teaches Ocarina a song with its rhythm, and the unicorn knows it too |
| R-1138 | While a taught song is longer than eight bars, the companion app shall play it to its last note on PLAY in Ocarina. | A long song is not cut. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | A taught song longer than eight bars plays to its end |
| R-1139 | When the girl in Ocarina has waited 20 s with no key, the companion app shall show her asleep until a key is played. | The game rests when the child leaves. | D-504, #480, UC-18, ST-112 | A | Approved (owner) | Left waiting, the girl falls asleep until a key |

**The games' sounds** (story ST-113, #489; D-507. Picked by the owner by ear, 2027-01-01: "Damatxo: Without them, The Night Train: Louder plucks, Aldapeko Sagarra: Village dance", "Aldapeko, organ: As in the clip, Aldapeko, txistu: As in the clip. For the train, the organ one doesnt sound much, the first 2 is enough". R-198 and R-203 amended with them.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-1142 | While K4 is on in Aldapeko Sagarra, the companion app shall play a short bass under each note and a plucked chord an eighth after each note longer than an eighth. | A village dance under the tune makes it a party.  | D-507, #489, UC-18, ST-113 | A | Approved (owner) | In Aldapeko Sagarra a village dance plays under the tune |
| R-1143 | While K4 is on in Hiru Damatxo, the companion app shall play a soft low drum under each odd-numbered note of the song. | The txistu and its danbolin belong together.  | D-507, #489, UC-18, ST-113 | A | Approved (owner) | In Hiru Damatxo a soft drum marks every other note |
| R-1144 | While K4 is on in the Night Train, the companion app shall strum the chord halfway through each note of two sixteenths or longer. | The strum answers the bass, as a train's wheels do.  | D-507, #489, UC-18, ST-113 | A | Approved (owner) | In the Night Train a strum answers each long note |
| R-1145 | When K2 is turned in the Night Train, the companion app shall change the tune's voice between a marimba and a pluck. | Two voices that are both loud enough to hear.  | D-507, #489, UC-18, ST-113 | A | Approved (owner) | K2 changes the train's voice between a marimba and a pluck |

**The games: PLAY lights the keys** (story ST-56; D-065. Draft: the owner approves before it merges, DoD-4.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-217 | When PLAY is pressed in Unicorn Jump, the companion app shall run the unicorn through the song by itself, jumping each fence as its note sounds. | PLAY lets the unicorn play the song alone, as a demonstration. | D-065, UC-18, ST-56 | A | Approved (owner) | In Unicorn Jump PLAY runs the song by itself, each fence's key lit as its note sounds |
| R-218 | While a game plays its song on PLAY, the companion app shall light the key of each note as the note sounds. | Lit keys follow the song, so the child sees how it is played. | D-065, UC-18, ST-56 | A | Approved (owner) | While a game plays its song on PLAY, each note's key lights as the note sounds |

**Softer game sounds (ST-93, Draft)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-324 | When Unicorn Jump plays the first three notes of Twinkle Twinkle in Listen mode, the companion app shall keep the mix peak at or below −10 dBFS. | Game sounds stay soft for a child's ears (HAZ-01). | D-100, UC-18, ST-93 | A | Draft | In Unicorn Jump PLAY runs the song by itself, each fence's key lit as its note sounds |
| R-325 | When the Night Train whistles and plays the first note of Funiculì with music off, the companion app shall keep the mix peak at or below −20 dBFS. | The train's whistle stays soft for a child's ears (HAZ-01). | D-100, UC-18, ST-93 | A | Draft | K3 changes the train's song to Funiculì, funiculà |

---

## F-18 Guided lessons

**Why.** A beginner is led step by step to their first beat and song.

**Use cases:** UC-05, UC-19. **Manual:** [ref-guided.md](manual/ref-guided.md).

**Checked by a person:** *Lesson 1, played through by a grown-up who never made a beat* (play test)

**Lesson 1 (ST-57)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-219 | While the companion app is in Guided mode, the guided mode shall show the lesson's number and title, the step's number, the step's words and what to do next. | A lesson shows where the learner is and what to do, every moment. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |
| R-220 | When the action a step asks for is done, the guided mode shall show a green tick and sound a two-note chime. | A tick and a chime say "done", so the learner knows they succeeded. | D-068, UC-19, ST-57 | A | Approved (owner) | A step done shows a green tick and sounds a chime |
| R-221 | When SELECT is turned one click clockwise, the guided mode shall go to the next step. | SELECT moves on at the learner's pace. | D-068, UC-19, ST-57 | A | Approved (owner) | SELECT turns the guided mode's steps |
| R-222 | When SELECT is turned one click anticlockwise, the guided mode shall go back one step. | SELECT back repeats a step. | D-068, UC-19, ST-57 | A | Approved (owner) | SELECT turns the guided mode's steps |
| R-223 | When HOME is tapped in Guided mode, the guided mode shall show the list of the lessons with each lesson's number of steps. | HOME lists the lessons. | D-068, UC-19, ST-57 | A | Approved (owner) | HOME tapped shows the lessons, and HOME opens the chosen one |
| R-224 | While the list of the lessons shows, when HOME is tapped, the guided mode shall open the chosen lesson at its first step. | HOME again opens the chosen lesson. | D-068, UC-19, ST-57 | A | Approved (owner) | HOME tapped shows the lessons, and HOME opens the chosen one |
| R-225 | While a lesson's song plays, the guided mode shall set the levels of the drums, the bass, the chords and the melody with K1 to K4, from 0 to 10. | K1 to K4 set each part's level, so the learner hears each part. | D-068, UC-19, ST-57 | A | Approved (owner) | K1 to K4 are the guided mode's mixer |
| R-226 | While the companion app is in Guided mode, the guided mode shall show a 16-step sequencer of the kick, the snare, the hats, the bass, the chords and the melody, with the step's rows lit and the others dimmed. | A 16-step grid shows the beat being built. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |
| R-227 | While a step names keys to play, the guided mode shall light those keys. | Lit keys show exactly what to press. | D-068, UC-19, ST-57 | A | Approved (owner) | A key outside the key is named and said not to be in the key |
| R-228 | When C4, D4 or E4 is pressed on the step that teaches the drums, the guided mode shall play the kick, the snare or the hat on its own. | Each drum is heard alone before it is combined. | D-068, UC-19, ST-57 | A | Approved (owner) | The three drum keys play the kick, the snare and the hat on their own |
| R-229 | If REC is pressed in lesson 1, then the guided mode shall show that REC comes in lesson 2. | REC comes later; pressing it early explains instead of confusing. | D-068, UC-19, ST-57 | A | Approved (owner) | REC in lesson 1 says that REC comes in lesson 2 |
| R-230 | If a key outside the song's key is pressed on a step that lights the key's notes, then the guided mode shall name the note and show that it is not in the key. | A key outside the key is named and explained, not refused. | D-068, UC-19, ST-57 | A | Approved (owner) | A key outside the key is named and said not to be in the key |
| R-231 | The guided mode shall give lesson 1 the 14 steps of ST-57. | Lesson 1 has the 14 steps agreed in ST-57. | D-068, UC-19, ST-57 | K | Approved (owner) | Lesson 1, played through by a grown-up who never made a beat |
| R-232 | When Guided mode opens after a power-off, the guided mode shall open the lesson and step it was on. | A lesson resumes where it was left. | D-068, UC-19, ST-57 | A | Approved (owner) | The guided mode opens on the lesson and step it was on, over power-off |
| R-233 | While the companion app is in Guided mode, the guided mode shall show what to do next in the 24-pixel font on one line, or in the 16-pixel font on at most two lines. | What to do next is always readable in one line. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |

---

## F-19 MIDI and USB

**Why.** The FM-1 plays with other gear and computers: MIDI in and out, and USB audio both ways for recording and sampling.

**Use cases:** UC-09, UC-21. **Hazards:** HAZ-02. **Manual:** [ref-midi.md](manual/ref-midi.md).

**Checked by a person:** *The FM-1 is a USB audio device both ways* (FM-1)

**Input** (the platform requirements, numbered first)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-007 | When a note-on message arrives on the TRS MIDI input, the FM-1 shall sound that note within 15 cents of its equal-tempered pitch. | Another keyboard or computer plays the FM-1 in tune (UC-09). | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-025 | When a note-off message arrives on the TRS MIDI input, the FM-1 shall silence that note within 200 ms. | A MIDI note-off must stop its note, or it drones (HAZ-02). | D-020, HAZ-02 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-026 | The FM-1 shall apply MIDI running status to data bytes that arrive without a status byte. | Running status is how many MIDI devices save bytes; without it notes go missing. | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-027 | If a byte in the range 0xF8 to 0xFF arrives between the bytes of a MIDI message, then the FM-1 shall complete the MIDI message as if that byte were absent. | Clock bytes can arrive in the middle of a message; they must not break it. | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-008 | When a piano key is pressed, the FM-1 shall send a note-on message carrying the press velocity over USB-MIDI within 20 ms. | The FM-1's keys play a computer's instruments with their velocity. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |
| R-028 | When a piano key is released, the FM-1 shall send a note-off message over USB-MIDI within 20 ms. | Releases reach the computer quickly, so its notes stop on time. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |
| R-029 | When a note-on message arrives on the USB-MIDI input, the firmware shall deliver a MIDI note event to the app. | A computer's notes reach the app. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |

**USB audio (ST-98)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-400 | While the FM-1 is connected by USB, the firmware shall send the FM-1's stereo output to the USB host as audio. | The FM-1 records straight into a computer over one cable. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-401 | While the FM-1 is connected by USB, the firmware shall receive the USB host's audio as the input. | A computer's sound can be sampled. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-402 | While GLO USB AUDIO's MONITOR is when sampling, the firmware shall play the input through the FM-1 only while TAKE or CHOP shows. | Monitoring only while sampling avoids hearing the input during normal play. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-403 | While GLO USB AUDIO's MONITOR is on, the firmware shall play the input through the FM-1. | MONITOR on lets the player hear the input at all times. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-404 | While GLO USB AUDIO shows, when K3 turns, the companion app shall set the input level from -12 dB to +24 dB. | The input level matches quiet and loud sources. | D-121, ST-98 | A | Approved (owner) | GLO USB AUDIO shows the input's monitor and level, and the FM-1 is recorded over USB |

**Recording the FM-1 over USB (ST-108)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-614 | While GLO USB AUDIO shows, when K4 turns, the companion app shall set SPEAKER to on or off. | SPEAKER off silences the FM-1 while the computer records it. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-615 | While SPEAKER is off and a computer records the FM-1 over USB, the firmware shall keep the FM-1's own output silent. | Recording over USB at night without waking the house. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-616 | While a computer records the FM-1 over USB, the firmware shall send it the same audio whether SPEAKER is on or off. | What the computer records does not depend on SPEAKER. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-617 | While the input is monitored, the firmware shall play it at a level that follows MASTER. | MASTER turns the monitored input down too, for safe levels (HAZ-01). | UC-21, ST-108, D-195 | A | Approved (owner) | MASTER sets how loud the monitored input is heard |
| R-618 | When a song is saved, the companion app shall store SPEAKER with it. | SPEAKER is part of the song's setup. | UC-21, ST-108, D-195 | I | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-1008 | While SPEAKER is off, when the USB cable is pulled out, the firmware shall play the FM-1's own output again within 200 ms. | Unplugged, nothing records any more: the FM-1 plays again without a trip to SETUP, and SPEAKER stays as it was set (the owner, 2026-12-25: "It should go back to the previous settings"). | UC-21, D-392, ST-108 | H | Draft | Pull the USB cable while recording with SPEAKER off |
| R-1018 | While LIMIT is on, the companion app shall keep the output's peaks after MASTER at or under -1 dB of full scale by turning the output down. | A loud mix is turned down smoothly instead of crackling as it clips (the owner, 2026-12-26: "Both, with the limiter on by default"). | D-398, UC-04, #379 | A | Draft | LIMIT turns a loud mix down and MIX shows OVER |
| R-1019 | The companion app shall start with LIMIT on unless LIMIT was turned off and kept. | On by default (the owner, 2026-12-26: "Both, with the limiter on by default"); a kept choice stays. | D-398, UC-04, #379 | A | Draft | LIMIT is on at first, SETUP SYSTEM K4 turns it off, and it is kept |
| R-1020 | While SETUP SYSTEM shows, when K4 is turned, the companion app shall set LIMIT on when turned right and off when turned left, and keep it over power-off. | Who wants the raw clipped sound can have it. | D-398, UC-04, #379 | A | Draft | LIMIT is on at first, SETUP SYSTEM K4 turns it off, and it is kept |
| R-1021 | While MIX shows a view other than FX CHAIN, the companion app shall show OVER in the top line for 2 s after the output went over, in amber when the limiter turned it down and in red when, with LIMIT off, it clipped. | The owner asked to see when the mix goes over (2026-12-26: "any way ... to see if a track goes over and clips?"), on a packed screen (2026-12-26: "do as you recommend", a word and not a level bar; the owner: "the red dot looks very similar to the red dot of recording", D-400). | D-398, D-400, UC-04, #379 | A | Draft | LIMIT turns a loud mix down and MIX shows OVER |
| R-1022 | While MIX shows a view other than FX CHAIN, the companion app shall draw a red mark at the top of a track's strip for 2 s after that track reached full scale. | The track that is too loud on its own is the one to turn down. | D-398, UC-04, #379 | A | Draft | LIMIT turns a loud mix down and MIX shows OVER |
| R-1026 | While an OberVave sound plays with its SPREAD above 0, the companion app shall play its voices across the left and right outputs, with their sum as before. | The owner asked for stereo per sound; the knob already says SPREAD, and the mono sum keeps every song's level. | D-408, UC-23 | A | Draft | An OberVave sound with SPREAD plays its voices across left and right, and SPREAD at 0 plays it in mono |
| R-1027 | While a CoralFlower sound plays with its SPREAD above 0, the companion app shall play its voices across the left and right outputs, with their sum as before. | The owner asked for stereo per sound; CoralFlower's SPREAD already sets its two filters apart, one lower and one higher, and summed them; now they sit left and right, and the mono sum keeps every song's level. | D-414, UC-23 | A | Draft | A CoralFlower sound with SPREAD plays its voices across left and right, and SPREAD at 0 plays it in mono |
| R-1028 | While a synth track's WIDTH is above 0, the companion app shall play each of its notes placed between the left and right outputs by its pitch, with their sum as before. | Stereo per sound for the engines without a SPREAD of their own: low notes to the left and high to the right, as a piano, so a chord opens up and one note stays near the middle; the mono sum keeps every song's level. | D-416, UC-23 | A | Draft | WIDTH spreads a track's notes across left and right, and the song keeps it |


**MY KIT from the computer (#324, D-332)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-919 | When a computer asks over USB to load MY KIT 1 or MY KIT 2, the companion app shall show "Load MY KIT n?" and leave that MY KIT unchanged until HOME is pressed. | A web page never replaces sounds without the player saying yes (#324, part 3). | #324, D-332 | A | Approved (agent) | The computer loads MY KIT 1 after the FM-1 asks |
| R-920 | While "Load MY KIT n?" shows, when a button or key other than HOME is pressed, the companion app shall answer no to the computer and keep MY KIT n as it was. | Any other press is a no, as the mode switch reads it, so nothing is replaced by accident. | #324, D-332 | A | Approved (agent) | A no on the FM-1 keeps MY KIT as it was |
| R-921 | When HOME answers yes to "Load MY KIT n?", the firmware shall erase MY KIT n's samples and take the computer's data into them, showing how much has arrived. | The player sees the load go and keeps the cable in until it ends. | #324, D-332 | A | Approved (agent) | The computer loads MY KIT 1 after the FM-1 asks |
| R-922 | When a load ends and the CRC-32 read back from the flash equals the computer's, the firmware shall put the computer's sounds on the keys it names. | Only sounds that arrived whole are played. | #324, D-332 | A | Approved (agent) | The computer loads MY KIT 1 after the FM-1 asks |
| R-926 | If the CRC-32 read back from the flash differs from the computer's at the end of a load, then the firmware shall leave MY KIT n with no sounds on its keys and show "Load stopped". | A broken load gives an empty kit, never a wrong one. | #324, D-332 | A | Approved (agent) | A load that arrives broken is refused |
| R-923 | If no message arrives from the computer for 5 s during a load, then the companion app shall show "Load stopped" and give MY KIT n's keys their kit sounds. | A pulled cable leaves an empty kit and says so, never a half-loaded one. | #324, D-332 | A | Approved (agent) | A load cut off leaves MY KIT empty, never wrong |
| R-924 | While the FM-1 is connected by USB, the firmware shall answer a computer's read of MY KIT 1, MY KIT 2 or SAMPLE with its bytes and its keys. | The page shows what is on the FM-1 and can save it. | #324, D-332 | A | Approved (agent) | The computer loads MY KIT 1 after the FM-1 asks |
| R-925 | The firmware shall refuse a computer's write to SAMPLE. | SAMPLE is the FM-1's own take; the page loads MY KIT 1 and 2 only. | #324, D-332 | A | Approved (agent) | A no on the FM-1 keeps MY KIT as it was |

---

## F-20 Vibe scene

**Why.** A scene that moves with the music, to play over and to show the song to others.

**Use cases:** UC-24. **Manual:** [ref-vibe.md](manual/ref-vibe.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The Vibe scene (ST-107)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-511 | While a track page or the mixer page shows, when SCL is held for 500 ms, the companion app shall show the Vibe scene. | SCL held opens the Vibe scene from where the player is. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-512 | While the Vibe scene shows, when SCL or HOME is tapped, the companion app shall show the page Vibe was opened from. | SCL or HOME goes back where Vibe was opened. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page |
| R-513 | While the Vibe scene shows, when EDIT, FX, GLO, LFO or PRESETS is pressed, the companion app shall leave Vibe and act as on the page Vibe was opened from. | The edit buttons leave Vibe and do their job, so nothing is blocked. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page |
| R-514 | While the Vibe scene shows, when a key, a knob, ALGORITHM, SELECT, PLAY, REC, ARP or OCT is used, the companion app shall act as on the page Vibe was opened from. | Keys and knobs keep playing the page underneath: Vibe is for playing over. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-515 | While the Vibe scene shows, the companion app shall light SCL. | SCL lit shows Vibe is on. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-516 | While the Vibe scene shows, the companion app shall draw the owner's Kursaal sketch as its background. | The owner's own sketch is the scene. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-610 | While the Vibe scene shows, the companion app shall change only the Kursaal, the houses' windows, the lamps, the water, the bus and the sky's marks, and draw the rest of the sketch unchanged. | Only some parts move, so the scene stays calm (HAZ-03). | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-517 | While the Vibe scene shows, the companion app shall set the Kursaal's colours and speed from the music's energy (tempo, notes a second, drums) and brightness (the key's mode). | The scene follows the music's energy. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-518 | While the Vibe scene shows, when 8 bars have passed, the companion app shall fade the Kursaal's pattern to the next one of the music's feeling within 2 s. | The pattern changes every 8 bars, with the music's phrases. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-519 | While the Vibe scene shows from a track page, the companion app shall include the sound's waveform among the Kursaal's patterns. | The sound's waveform appears in the scene. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-611 | While the Vibe scene shows, the companion app shall light the Kursaal's side at half the brightness of the front's right edge. | The side is dimmer than the front, as light falls. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-600 | While the Vibe scene shows and the drums play, the companion app shall brighten lamps 1, 3 and 5 on the kick and lamps 2 and 4 on the snare. | Lamps pulse with the kick and snare. | UC-24, ST-107, D-191 | A | Approved (owner) | The lamps follow the kick and the snare, and the notes when the drums are silent |
| R-601 | While the Vibe scene shows and the drums are silent, the companion app shall brighten a lamp on each note played. | Without drums, lamps follow the notes. | UC-24, ST-107, D-191 | A | Approved (owner) | The lamps follow the kick and the snare, and the notes when the drums are silent |
| R-612 | While the Vibe scene shows, the companion app shall light more of the houses' windows when the music is brighter. | Brighter music lights more windows. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-613 | While the Vibe scene shows, when a melody note plays, the companion app shall brighten one of the houses' windows. | Melody notes light windows. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-602 | While the Vibe scene shows, the companion app shall draw the water's reflections in the Kursaal's colours with drifting dots under them. | Reflections in the water mirror the colours. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-603 | While the Vibe scene shows, when 8 bars have passed, the companion app shall drive a bus across the bridge behind the lamp posts. | A bus every 8 bars marks the phrases. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-604 | While the Vibe scene shows with info, the companion app shall move the moon across the sky once a loop. | The moon crossing shows the loop's progress. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-605 | While the Vibe scene shows with info and a chord plays, the companion app shall show the chord's name and its notes in the stars. | The chord and its notes are shown in the stars, for learning while playing. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-606 | While the Vibe scene shows with info, when a knob turns, the companion app shall show its name and value in the water until 1 s after the last turn. | A knob's value appears for a moment. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-607 | While VIBE is set to SCENE ONLY, the companion app shall show the Vibe scene without the moon, the chord and the knob's value. | SCENE ONLY shows just the picture, for an audience. | UC-24, ST-107, D-191 | A | Approved (owner) | SCENE ONLY hides the info and is kept after power-off |
| R-608 | The companion app shall keep the VIBE setting across power-off. | The VIBE setting is remembered. | UC-24, ST-107, D-191 | A | Approved (owner) | SCENE ONLY hides the info and is kept after power-off |
| R-609 | While the Vibe scene shows, the companion app shall redraw the scene at least 10 times a second with one sound playing and at least 6 times a second with the four-track song of `factory/cpu_timeline.py`. | At least 10 (6) frames a second keeps the scene smooth while it plays. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene keeps its frame rate while a song plays |

---

## F-21 Editions and six tracks

**Why.** One factory, two editions: Studio for producing (six tracks, all engines) and Learn for learning (four tracks, guided and games), each checked on every change and able to read the other's songs.

**Use cases:** UC-00, UC-16, UC-25. **Manual:** [01-what-is-doinua.md](manual/01-what-is-doinua.md).

**Checked by a person:** nothing yet beyond the factory's checks.

**The editions (ST-120)**

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-652 | The factory shall build each firmware variant from the variability model in `variants/`. | One model describes what each edition contains, so the factory builds both the same way. | D-248, ST-120 | I | Approved (owner) | *(tools/variants.py reads `variants/features.json`; tools/build.py builds `companion` (Studio) and `companion-learn` (Learn) from it)* |
| R-653 | Where the firmware is Studio, the mode picker shall offer Producer only. | Studio is for producing; it opens straight into Producer. | D-248, ST-120, UC-23 | A | Approved (owner) | Studio offers Producer only; Learn offers the three modes |
| R-654 | Where the firmware is Learn, the mode picker shall offer Producer, Guided and Game. | Learn offers all three ways in: Producer, Guided and Game. | D-248, ST-120, UC-00 | A | Approved (owner) | Studio offers Producer only; Learn offers the three modes |
| R-655 | When an FM-1 starts with a variant other than the one that saved its data, the FM-1 shall keep the songs, MY KITs, samples and settings it finds, including the parts the running variant does not use. | Moving between editions never loses songs, kits or settings. | D-248, ST-120 | A | Approved (owner) | Switching between Studio and Learn keeps the songs, kits, samples and the lesson place |
| R-656 | When a song uses a sound whose engine the running variant lacks, the FM-1 shall play that track with a Basic sound and show the sound's name with "not in this build". | A song from Studio still plays on Learn, with a Basic sound standing in and the missing sound named. | D-248, ST-120, UC-23 | A | Approved (owner) | A song with a sound the build lacks plays with a Basic sound and says so |
| R-657 | Where the firmware is Studio, GLO › SYSTEM shall show "Studio" and the version; where it is Learn, "Learn" and the version. | The edition and version are shown, for support and updates. | D-248, ST-120, UC-25 | A | Approved (owner) | SYSTEM names the variant |
| R-658 | The factory shall check, for each variant, the build, the flash and RAM limits, the update path and the `@smoke` scenarios on every change. | Each edition is checked on every change, so neither breaks unseen. | D-248, D-249, ST-120 | I | Approved (owner) | *(factory/check.sh: both variants' build and safety gate, and the `@smoke` scenarios on each (docs/VERIFICATION.md))* |

**Six tracks (#166)** (D-302; approved by the owner on 2026-12-20, from the six-tracks lab version 2. Studio only: Learn keeps four. Tracks 1-4's mute and solo keys are R-1002 and R-1003 since D-388.)

| ID | Requirement | Why | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|---|
| R-832 | While the firmware is Studio, the companion app shall play, record and show six tracks. | Studio plays six tracks: room for two more parts (#166). | D-302, #166 | A | Approved (owner) | Studio has six tracks and ALGORITHM picks each in turn |
| R-833 | While the firmware is Studio, the companion app shall start tracks 5 and 6 with the MELODY and DRUMS templates. | Tracks 5 and 6 start as a second melody and drums, the most asked-for extra parts. | D-302, #166 | A | Approved (owner) | Studio has six tracks and ALGORITHM picks each in turn |
| R-964 | While MIX VOLUMES shows six tracks, when K1, K2, K3 or K4 turns, the companion app shall set the volume of the first, second, third or fourth track of the picked track's page: tracks 1 to 4, or tracks 5 and 6. | The picked track 5 is always K1 (the owner: "simply use algorithm to select the first 4 or the last 2"). | D-354, #349, #166 | A | Approved (owner) | ALGORITHM shows MIX VOLUMES' tracks 1 to 4 or 5 and 6 |
| R-835 | While TRACKS shows six tracks, when K1 turns, the companion app shall pick the track whose template K2 sets. | TRACKS picks one track at a time, so six fit on four knobs. | D-302, #166 | A | Approved (owner) | TRACKS picks a track with K1 and sets its template with K2 |
| R-836 | While TRACKS shows six tracks, when K2 turns, the companion app shall change the picked track's template. | K2 sets the picked track's template. | D-302, #166 | A | Approved (owner) | TRACKS picks a track with K1 and sets its template with K2 |
| R-1004 | While the mixer keys are set with six tracks, when G4 or B4 is tapped, the companion app shall switch the mute of track 5 or track 6. | Tracks 5 and 6's pairs follow the first four's with no key between (the owner, 2026-12-25). | D-388, #166, replaces R-837 | A | Draft | The mute and solo keys of tracks 5 and 6 follow the other four |
| R-1005 | While the mixer keys are set with six tracks, when A4 or C5 is tapped, the companion app shall switch the solo of track 5 or track 6. | Each solo key sits just right of its mute key (the owner, 2026-12-25). | D-388, #166, replaces R-838 | A | Draft | The mute and solo keys of tracks 5 and 6 follow the other four |
| R-1006 | While MIX VOLUMES shows six tracks, when ALGORITHM turns right or left, the companion app shall pick track 5 or track 1. | One click moves the knobs between tracks 1 to 4 and tracks 5 and 6 (the owner, 2026-12-25: "the white line selects the first 4 tracks, or the last 2 tracks"). | D-388, D-354, #166 | A | Draft | ALGORITHM jumps MIX VOLUMES between tracks 1 to 4 and tracks 5 and 6 |
| R-1029 | While a Juno sound's CHORUS is on, the companion app shall play the chorus's two sides on the left and right outputs, with their sum as before. | The Juno's chorus is its stereo, as on the instrument; the mono sum keeps every song's level. | D-420, UC-23 | A | Draft | A Juno sound with its chorus on plays its chorus across left and right, and with the chorus off in mono |
| R-1032 | While a track plays a stereo sound through its DRIVE, DIRT, mix filter or PERFORM, the companion app shall keep the sound across the left and right outputs, with their sum as before. | The owner needs stereo sounds and the FX CHAIN together for the release (2026-12-27); the side follows the effects' level and the filter, so nothing jumps to mono when a pedal goes on. | D-428, UC-23 | A | Approved (owner) | A stereo sound stays stereo through its track's DRIVE and mix filter, with its sum as before |
| R-1033 | While a stereo sound plays through its own LFO or MOTION filter or level, the companion app shall keep the sound across the left and right outputs, with their sum as before. | A moving filter on a wide pad is a common sound; it had played mono. | D-428, UC-23 | A | Approved (owner) | A stereo sound stays stereo through its own LFO on the cutoff, with its sum as before |
| R-839 | The companion app shall keep tracks 5 and 6's notes, sounds and settings with the song across power-off. | Tracks 5 and 6 are kept with the song like the others. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-840 | When a song kept with four tracks is opened with six tracks, the companion app shall open it with tracks 5 and 6 empty. | Older songs open with two empty extra tracks. | D-302, #166 | A | Approved (owner) | A song kept with four tracks opens with tracks 5 and 6 empty |
| R-841 | When a song kept with six tracks is opened by an app with four tracks, the companion app shall open tracks 1 to 4 as kept. | Learn opens Studio songs' first four tracks as they were. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-842 | The companion app shall keep each of the six tracks' template and MIDI channel across power-off. | Each track's template and MIDI channel are kept. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-843 | While the firmware is Studio, the companion app shall show a row or lane for each of the six tracks on SETUP MIDI, SEQUENCE and SONG. | Every page with a row per track shows all six. | D-302, #166 | A | Approved (owner) | SETUP MIDI, SEQUENCE and SONG show six tracks |

---

## Glossary

Terms used in requirements. A **subject** may stand before `shall` (reqlint R3); the others are defined terms.

| Term | Kind | Meaning |
|---|---|---|
| **the FM-1** | subject | An M-VAVE FM-1 running the firmware: what a person hears and sees |
| **the firmware** | subject | This repository's firmware: fm1kit and an app, as one image |
| **the hello app** | subject | `apps/hello`, the platform's demonstration app |
| **the companion app** | subject | `apps/companion`, the product firmware (D-034) |
| **the mode picker** | subject | The companion app's list of modes, opened by holding HOME (Producer, Guided, Game; R-653, R-654) |
| **GLO › SYSTEM** | subject | The companion app's SYSTEM settings page (GLO twice, then SCL to SETUP's SYSTEM group) |
| **the factory** | subject | `factory/check.sh` and the gates it runs (CLAUDE.md, docs/VERIFICATION.md) |
| **the chord pad** | subject | The CHORDS track's AUTO page (called PAD until D-042) of the companion app (`apps/companion`, D-034): the key's chords on the white keys, colours on the black keys |
| **the manual page** | subject | (Retired by ST-82, #108; its requirements are in REQUIREMENTS-RETIRED.md.) The CHORDS track's IDEAS page (called MANUAL until D-042) of the companion app (`apps/companion`, D-036): the knobs build a chord, the keys and the screen show it, you play it |
| **the guided mode** | subject | The companion app's Guided mode (`apps/companion/guided.c`, D-068): lessons for a grown-up who never made a beat, a step at a time, on layout E |
| **the chord play page** | subject | The CHORDS track's PLAY page of the companion app (`apps/companion`, D-042): it names the chord of the notes held |
| **the player** | subject | fm1kit's sequence player (`kit_play_*`, `fm1kit/src/player.c`) |
| **drum map** | term | The fixed place of each drum sound on the 27 keys, the same on every kit: the 12 sounds AUTO and IDEAS play on F3-E4 (F3 kick, F#3 hat, G3 snare ...), F4-G5 free (D-121, replacing D-053's order once built). A sample placed on a key plays as that key's drum |
| **the song** | subject | fm1kit's song: key, tempo, bars and four tracks of notes (`kit_song_t`, `fm1kit/src/seq.c`) |
| **the recorder** | subject | fm1kit's recording into an armed track (`kit_seq_record`, `kit_seq_note_on/off`) |
| **the song player** | subject | fm1kit's looped playback of a song (`kit_seq_play`, `kit_seq_stop`) |
| **the store** | subject | fm1kit's record that survives power-off (`kit_store_*`) |
| **the sounds record** | subject | fm1kit's second record that survives power-off, for the USER sounds (`kit_sounds_*`, D-261) |
| **each package** | subject | Each `.fwsc` file the build produces |
| **the build** | subject | `tools/build.py` and the generators it runs (`tools/gen_*.py`), making an app's firmware from this repository (D-056) |
| **each app** | subject | Each folder in `apps/` |
| **the music functions** | subject | fm1kit's `kit_pc` … `kit_scale_degree` (`fm1kit/src/music.c`) |
| **the firmware image** | subject | The app binary placed in the app area |
| **the firmware's RAM sections** | subject | `.data`, `.bss` and `.pool` of the image |
| the 24 keys | term | The 12 major and the 12 natural minor keys, one on each pitch class |
| equal-tempered pitch | term | 440 Hz × 2^((n − 69) / 12) for MIDI note n |
| tick | term | A 24th of a beat (`KIT_TICKS_PER_BEAT`); a bar of 4/4 is 96 |
| step | term | The time from one note's start to the next one's: 60000 / tempo ms, the tempo in BPM |
| piano key | term | One of the 27 note keys, F3 to G5 with no octave shift |
| level | term | The note's amplitude; for lights, one of off, dim, breathing, full |
| note-off message | term | A MIDI note-off, or a note-on with velocity 0 |
| whole record | term | Exactly the bytes of one completed save |
| update mode | term | The FM-1 off USB-MIDI and in its update path (the ROM's UBOOT, or the installer's loader) |
| candidate sector | term | One of the store's four 4 KiB sectors at 0x93000–0x96FFF |
| app area | term | Flash 0x4120 to 0x920DC, where the image goes |
| the installer | term | felucca-bsp `tools/fm1_install.py`, or any installer that speaks M-VAVE's update protocol |
