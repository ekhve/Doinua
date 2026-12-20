# fm1-scales — Requirements

**Companions:** `REQUIREMENTS-PLAYBOOK.md` (how requirements are written and checked), `USE_CASES.md` (what people
do), `HAZARDS.md` (what could hurt a child or an FM-1), `../features/fm1-scales.feature` (how we check),
`PLATFORM.md` (decisions D-nnn: why), `ARCHITECTURE.md` and `INTERFACES.md` (how it is built),
`TRACEABILITY.md` (generated: every link in one table), `../DONE.md` (when it's finished).

**How to read this.** Each requirement is one EARS statement with one `shall`, either true or false of the
product. **Source** is what it came from: a use case (UC-nn), a hazard (HAZ-nn) or a decision (D-nnn, which
carries the rationale). **Mode** is how it is verified. **Status** is who approved it. **Verified by** is the exact
title of a scenario in `features/fm1-scales.feature`, or a note in parentheses for inspection.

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

## 1. Playing and seeing

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-001 | When a piano key is pressed, the FM-1 shall sound the key's note within 15 cents of its equal-tempered pitch. | D-004, HAZ-08 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-021 | When a piano key is released, the FM-1 shall silence the key's note within 200 ms. | D-004, HAZ-02 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-002 | The firmware shall draw the same pixels as the host simulator for the same input script, compared at the same millisecond. | D-004 | A | Approved (agent) | A key plays its note in tune and the screen names it |
| R-003 | While a scale is selected, the hello app shall light the keys of that scale at the dim level. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-022 | While a scale is selected, the hello app shall light the keys of its tonic at the breathing level. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-023 | While a piano key is held, the hello app shall light that key at the full level. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-024 | When the key changes, the hello app shall light the keys of the new scale within 300 ms. | D-004 | A | Approved (agent) | The keys of the scale glow, the tonic breathes, and they follow the key |
| R-004 | While an engine preset is selected, when a piano key is pressed, the FM-1 shall sound the pitch listed for that preset and key in `docs/PLATFORM.md` within 25 cents. | D-014 | A | Approved (agent) | Every engine's first preset plays its note |
| R-054 | The FM-1 shall sound notes on four tracks at once, each track with its own engine and preset. | D-029 | A | Approved (agent) | Four tracks sound at once with their own sounds |
| R-055 | When the eight voices are in use, the FM-1 shall take a voice of the chords track for a new bass, melody or drums note. | D-029 | A | Approved (agent) | The four tracks share eight voices, chords first |
| R-056 | When the eight voices are in use, the FM-1 shall keep the voices of the bass, melody and drums tracks for them. | D-029 | A | Approved (agent) | The four tracks share eight voices, chords first |
| R-057 | When a note arrives on the drums track, the FM-1 shall play a kick, a snare or a hi-hat by the note's pitch class. | D-029 | A | Approved (agent) | Four tracks sound at once with their own sounds |
| R-063 | The song shall keep each recorded note's start, length and velocity as played. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-064 | While a track is armed and the song plays, the recorder shall add each note played on that track to it. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-065 | When a chord is step-entered at a bar, the song shall hold the chord's notes for that whole bar. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-066 | While the song plays, the song player shall play the notes of the four tracks at their ticks, at the song's tempo, looping at the song's length. | D-031 | A | Approved (agent) | A song plays its four tracks, looping, and stops |
| R-067 | While the song loops, the song player shall start loop n within one main-loop pass of n loop lengths after the song started. | D-031 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-068 | The song shall keep its key as AUTO or locked, its tempo, and its length of 1 to 8 bars of four beats. | D-031, D-027 | A | Approved (agent) | A recorded performance plays back as it was played |
| R-069 | When the song player stops, the song player shall release the notes sounding. | D-031, HAZ-02 | A | Approved (agent) | A song plays its four tracks, looping, and stops |
| R-070 | While the song's key is AUTO, the song shall report the key that the notes of its bass, melody and chords tracks rank first, and whether that ranking is ambiguous. | D-032, D-030 | A | Approved (agent) | The song's settings never change what was played |
| R-071 | When the song's key is locked or set back to AUTO, the song shall keep its notes unchanged. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-072 | When the song is transposed, the song shall move the notes of its chords, bass and melody tracks and its locked key by the same interval. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-073 | When the tempo changes while the song plays, the song player shall continue from the same point of the loop at the new tempo. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-074 | When the song is shortened, the song shall keep the notes beyond its new end without playing them. | D-032 | A | Approved (agent) | The song's settings never change what was played |
| R-044 | When the player starts a sequence, the player shall start each note one step after the previous one, within 2 ms. | D-025 | A | Approved (agent) | The player keeps time and note length |
| R-045 | The player shall sound each note for 92 % of a step. | D-025 | A | Approved (agent) | The player keeps time and note length |
| R-046 | When PLAY is pressed, the hello app shall play its scale over one octave in the selected pattern, looping, at the selected tempo. | D-025 | A | Approved (agent) | PLAY plays the scale up at the tempo |
| R-047 | When PLAY is pressed during playback, the hello app shall stop the playback within 100 ms. | D-025, HAZ-02 | A | Approved (agent) | PLAY again stops the playing |
| R-048 | While the hello app plays, the hello app shall light the key of the sounding note at the full level. | D-025 | A | Approved (agent) | PLAY plays the scale up at the tempo |
| R-049 | When OCT- or OCT+ is pressed, the hello app shall move the keys down or up one octave, at most two octaves from the start. | D-025 | A | Approved (agent) | OCT- and OCT+ move the keys at most two octaves |
| R-050 | When KNOB1 is turned, the hello app shall select the next pattern in the turn's direction. | D-025 | A | Approved (agent) | The patterns change the order |
| R-051 | When KNOB2 is turned, the hello app shall change the tempo by 5 BPM per click, within 40 to 240 BPM. | D-025, D-048 | A | Approved (agent) | The patterns change the order |
| R-052 | When an app draws an image from its assets, the firmware shall draw the image's pixels at the given position and scale, leaving its transparent pixels unchanged. | D-028 | A | Approved (agent) | The firmware draws the concept's game and study screens |
| R-053 | The firmware shall draw an image only inside the screen, whatever its position. | D-028 | A | Approved (agent) | The firmware draws images inside the screen only |
| R-234 | While a synth track's sound has a glide time above zero, when a key is pressed while another key on that track is held, the FM-1 shall slide the pitch from the held note to the new one over the glide time. | D-073, UC-07, ST-46 | A | Approved (owner) | A key pressed while another is held slides there over the glide time |
| R-235 | While a synth track's sound is set to mono, the FM-1 shall sound at most one note at a time on that track: the last key pressed. | D-073, UC-07, ST-46 | A | Approved (owner) | A mono track sounds the last key, and goes back to the key still held |
| R-236 | When a held key is released on a mono track while another key is still held, the FM-1 shall go back to the note still held. | D-073, UC-07, ST-46 | A | Approved (owner) | A mono track sounds the last key, and goes back to the key still held |

## 2. Input

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-005 | When a key in the range F3 to C5 is pressed, the FM-1 shall set the level of its note in proportion to the press velocity, within 10 %. | D-017 | A | Approved (agent) | Velocity comes from how hard a key is pressed |
| R-006 | When a key in the range F3 to C5 is pressed harder, the FM-1 shall play its note at a higher level. | D-017 | H | Approved (agent) | Velocity feels right on a real FM-1 |
| R-007 | When a note-on message arrives on the TRS MIDI input, the FM-1 shall sound that note within 15 cents of its equal-tempered pitch. | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-025 | When a note-off message arrives on the TRS MIDI input, the FM-1 shall silence that note within 200 ms. | D-020, HAZ-02 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-026 | The FM-1 shall apply MIDI running status to data bytes that arrive without a status byte. | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-027 | If a byte in the range 0xF8 to 0xFF arrives between the bytes of a MIDI message, then the FM-1 shall complete the MIDI message as if that byte were absent. | D-020 | A | Approved (agent) | Notes from a MIDI keyboard on the TRS jack play and stop |
| R-008 | When a piano key is pressed, the FM-1 shall send a note-on message carrying the press velocity over USB-MIDI within 20 ms. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |
| R-028 | When a piano key is released, the FM-1 shall send a note-off message over USB-MIDI within 20 ms. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |
| R-029 | When a note-on message arrives on the USB-MIDI input, the firmware shall deliver a MIDI note event to the app. | D-020 | A | Approved (agent) | Keys go out over USB-MIDI and notes from a computer come in |

## 3. Remembering

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-009 | When the FM-1 starts, the store shall return the record that the app saved last. | D-019, HAZ-06 | A | Approved (agent) | Settings survive a power-off |
| R-010 | If the power fails during a save, then the store shall keep a whole record. | D-019, HAZ-06 | A | Approved (agent) | A power cut during a save keeps a whole record |
| R-020 | The store shall erase only blank sectors and sectors that start with its marker. | D-022, HAZ-05 | A | Approved (agent) | The store never erases another firmware's data |
| R-030 | If no candidate sector is free, then the store shall refuse the save without changing the flash. | D-022, HAZ-05 | A | Approved (agent) | The store never erases another firmware's data |
| R-039 | When an app saves a record, the store shall write it to flash no sooner than 2 s after that app's last save. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-040 | The store shall leave at least 60 s between two flash writes. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-041 | While a key is held or a voice sounds, the store shall postpone its flash write. | HAZ-07, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-042 | If a saved record equals the stored record, then the store shall skip the flash write. | HAZ-06, D-023 | A | Approved (agent) | The store paces its flash writes |
| R-682 | The sounds record shall erase only blank sectors and sectors that start with its own marker. | D-261, #186, HAZ-05 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-683 | If the power fails during a save of the USER sounds, then the sounds record shall keep a whole record. | D-261, #186, HAZ-06 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-684 | The store shall leave bytes 0xF00 to 0xF07 of each of its sectors erased, for both of its records. | D-261, HAZ-04 | A | Approved (owner) | The sounds and the settings keep to their own records |
| R-685 | When the Companion app starts with USER sounds kept in the settings record, the Companion app shall move them to the sounds record. | D-261, #186, HAZ-06 | A | Approved (owner) | USER sounds saved by an older firmware move to their own record |
| R-686 | The Companion app shall keep at least 30 fully edited USER sounds. | D-261, #186 | A | Approved (owner) | At least 30 fully edited USER sounds fit |

## 4. Staying updatable

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-011 | When the installer's handshake arrives over USB-MIDI, the firmware shall answer it within 20 ms. | D-006, HAZ-04 | A | Approved (agent) | The installer can always replace the firmware |
| R-031 | When the UBOOT soft key arrives over USB-MIDI, the firmware shall enter update mode within 200 ms. | D-006, HAZ-04 | A | Approved (agent) | The installer can always replace the firmware |
| R-012 | When OCT- and OCT+ have been held together for 5 s, the firmware shall enter update mode. | D-018, HAZ-04 | A | Approved (agent) | Holding OCT- and OCT+ for 5 seconds enters update mode, and not sooner |
| R-032 | While OCT- and OCT+ have been held together for less than 5 s, the firmware shall keep running the app. | D-018, HAZ-04 | A | Approved (agent) | Holding OCT- and OCT+ for 5 seconds enters update mode, and not sooner |
| R-013 | Each package shall contain the update loader whose SHA-256 is pinned in `factory/loader.sha256`. | D-011, HAZ-04 | A | Approved (agent) | Every build carries the pinned update loader |
| R-014 | When the package is installed on a real FM-1 with the felucca-bsp installer, the firmware shall start. | D-006 | H | Approved (agent) | It installs on a real FM-1 and goes back to stock |
| R-033 | When the official firmware is installed over the firmware, the FM-1 shall run the official firmware. | D-006 | H | Approved (agent) | It installs on a real FM-1 and goes back to stock |

## 5. Fitting the hardware

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-015 | While eight voices sound, the firmware shall spend less than 80 % of the CPU time in interrupts. | D-016, D-091, HAZ-01 | A | Approved (agent) | Every sound with eight voices fits the CPU |
| R-058 | While four tracks sound eight voices together, the firmware shall spend less than 80 % of the CPU time in interrupts. | D-029, D-016, D-091 | A | Approved (agent) | Every sound with eight voices fits the CPU |
| R-016 | The firmware image shall occupy at most 90 % of the app area. | D-001 | A | Approved (agent) | The firmware fits the flash and the RAM |
| R-035 | The firmware shall keep its audio output at or below −6 dBFS. | HAZ-01, D-008 | A | Approved (agent) | The output stays at or below −6 dBFS |
| R-036 | If two boots in a row end before the firmware has run for 2 s, then the firmware shall enter update mode. | HAZ-04, D-006 | A | Approved (agent) | A firmware that crashes at boot drops into update mode |
| R-037 | While the flash is busy, the firmware shall output silence. | HAZ-07, D-019 | I | Approved (agent) | *(audio_silence before every erase and write, fm1kit/src/device.c)* |
| R-455 | While MASTER is turned fully down, the firmware shall output silence. | HAZ-01, D-139 | A | Draft | MASTER turned fully down is silent |
| R-458 | When a key or a button is tapped, the firmware shall act on the tap, however short it was. | D-140 | A | Approved (agent) | Quick taps record on time while the screen is busy |
| R-522 | When the player records 16 sixteenth-note hi-hat hits at 90 BPM, the companion app shall play back 16 hits on the following bar. | D-140 | A | Approved (owner) | Sixteenth-note hi-hats record and play back on time |
| R-038 | Each app shall flash the whole screen fewer than 3 times in a 1 s interval. | HAZ-03 | I | Approved (agent) | *(review of each app; WCAG 2.3.1 three flashes)* |
| R-034 | The firmware's RAM sections shall fit their memory regions. | D-001 | A | Approved (agent) | The firmware fits the flash and the RAM |
| R-019 | The firmware shall write flash only in the update staging area and in the store's region. | D-012, D-022, HAZ-04, HAZ-05 | I | Approved (agent) | *(FM1_FLASH_WRITE_REGIONS in fm1kit/src/device.c; the BSP's flash driver refuses the rest)* |
| R-687 | While a key, button or encoder has been in use within the last 500 ms, the firmware shall postpone its USB start attempt. | D-262, #201, HAZ-04 | A | Approved (owner) | A key played while no computer is connected starts on time |
| R-688 | If a key or button stays held unchanged for 10 s, then the firmware shall resume its USB start attempts. | D-262, #201, HAZ-04 | H | Approved (owner) | A key held down does not keep the installer away |
| R-689 | While a voice sounds, a song plays or a sequence plays, the firmware shall postpone its USB start attempt. | D-262, #201, HAZ-04 | H | Draft | A song played while no computer is connected keeps its time |
| R-018 | Each app shall reach the hardware only through `fm1kit.h`. | D-001 | I | Approved (agent) | *(factory/safety.py checks the files in apps/)* |

## 6. Music theory

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-017 | The music functions shall return Sketchpad's note names, key spellings and scales for the 24 keys and the 17 scales. | D-005, HAZ-08 | A | Approved (agent) | Note names and scales match Sketchpad in every key |
| R-043 | The music functions shall return Sketchpad's run order for up, down, up and down, and random with a seed. | D-024 | A | Approved (agent) | Run orders and tempo match Sketchpad |
| R-059 | The music functions shall return Sketchpad's triads, with their roots, qualities and Roman numerals, for the seven-note scales in the 12 keys. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-060 | The music functions shall return Sketchpad's root position and two inversions of each triad. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-061 | The music functions shall return Sketchpad's judgement of whether a progression's chords belong to a key, and of the key that holds more of them. | D-030 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-062 | The music functions shall return Sketchpad's ranking of the keys that played notes could be in, with its verdict on whether they are ambiguous. | D-030, D-027 | A | Approved (agent) | Chords, voicings and key analysis match Sketchpad |
| R-083 | The music functions shall return Sketchpad's notes and chord symbol for each colour chord of a triad in five voicings. | D-033 | A | Approved (agent) | Colour chords, voicings and the next chord match Sketchpad |
| R-084 | The music functions shall return Sketchpad's likely next chord after each chord of a key. | D-033 | A | Approved (agent) | Colour chords, voicings and the next chord match Sketchpad |
| R-095 | The music functions shall return Sketchpad's name for the chord that played notes form. | D-035 | A | Approved (agent) | Names of played chords match Sketchpad |

## 7. Product (the learning app)

Requirements that change what a child sees, hears or learns, approved by the owner, story by story (#4).

**The chord pad** (concept v0.4, `concepts/v0.4/CHORD_PAD.md`, approved by the owner on 2026-11-07 as CP-R1 to CP-R6,
CP-R10 and CP-R11; how to use it: `MANUAL.md`).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-081 | When GLO is held, the firmware shall show help for the current screen. | D-034 | A | Approved (owner) | Holding GLO shows help for the screen |
| R-461 | When GLO is held on a Producer screen, the companion app shall show that screen's own help. | D-034 | A | Approved (owner) | Every screen has its own help: the ARP, the REC layer, the sequencer, the kit |
| R-460 | The companion app shall show each screen's help in at most 10 lines, each within the screen's width. | D-034 | A | Approved (owner) | Every help fits the screen |

**Manual chords** (concept v0.4, `concepts/v0.4/CHORD_PAD.md` §2, approved by the owner on 2026-11-07 as MC-R1 to MC-R10;
how to use it: `MANUAL.md`).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|

**The song page and the modes** (concept v0.5 §2.4–2.5, the owner's direction and answers of 2026-11-08 as CV-R4 to
CV-R11).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-097 | When K1 turns on the song page, the firmware shall step through AUTO and the 24 keys. | D-038, D-032 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-098 | When the key or the tempo changes on the song page, the song shall keep its recorded notes. | D-038, D-032 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-463 | When K2 turns on the song page, the companion app shall change the song's tempo by 1 BPM per click, within 40 to 240 BPM. | D-181 | A | Approved (owner) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |
| R-099 | When HOME is held, the firmware shall show the mode picker with Producer, Guided and Game. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-100 | When a mode is chosen, the firmware shall show that mode's home and colour the screen's top line in the mode's colour. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-102 | When the mode changes, the firmware shall keep the song. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-103 | When a different mode is chosen in the mode picker, the firmware shall ask for a confirmation before it switches. | D-038 | A | Approved (owner) | Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song |
| R-240 | While the song page shows, when ALGORITHM, PRESETS, OCT- or OCT+ is used, the companion app shall close the song page before it acts. | D-071 | A | Approved (owner) | The song page closes when the track's sound or octave changes |
| R-241 | When HOME is tapped in Producer mode, the companion app shall close the song page, the REC layer and the open question. | D-071 | A | Approved (owner) | HOME tapped closes the song page, the REC layer and a question |
| R-242 | While a question waits for its answer, the companion app shall ignore the knobs and newly pressed keys. | D-071, HAZ-02 | A | Approved (owner) | A question takes the knobs and new keys until it is answered |
| R-243 | When SAVE is tapped on a track page, the companion app shall show HOLD, instead of undoing. | D-071, R-147 | A | Approved (owner) | SAVE tapped says how to undo and keeps the take |
| R-829 | While the song page shows, when SCL is pressed, the companion app shall show the next of SONG, TRACKS, SETUP's MIDI, SETUP's SYSTEM and SETUP's USB AUDIO, and SONG after USB AUDIO. | D-301 | A | Approved (owner) | SCL steps the song pages: SONG, TRACKS, then SETUP's MIDI, SYSTEM and USB AUDIO |
| R-830 | While the REC layer is open, when K3 turns, the companion app shall set the click to off or to a level from 1 to 10. | D-301 | A | Approved (owner) | K3 in the REC layer sets the click and its level |
| R-831 | When K4 turns on the song page, the companion app shall tune the FM-1 from -50 to +50 cents. | D-301 | A | Approved (owner) | SONG tunes the FM-1 and SYSTEM darkens the screen when nothing is played; a key wakes it and does nothing else |
| R-244 | When a key is let go while the mode picker shows, the companion app shall stop that key's note. | D-071, HAZ-02 | A | Approved (owner) | A key let go while the modes show stops its note |

**The bass track** (concept v0.5 BASS.md; its behaviour is in the approved Gherkin scenarios of "Feature: The bass
track", per the way of working; the rule that always holds is here).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-104 | The companion app shall keep each note of a bass idea or pattern within the bass's selected scale on the song's key. | D-040, D-039 | A | Approved (owner) | The bass keeps its ideas and patterns inside the scale |

**The melody track** (stories ST-26 to ST-29, ST-44, ST-49 and ST-50; D-050. Moved here from
`REQUIREMENTS-PLANNED.md` when they were built.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-105 | When a melody track opens, the companion app shall start on its PLAY page. | D-050, UC-11, ST-50 | A | Approved (owner) | Every template opens on PLAY |
| R-106 | The companion app shall offer the song key's pentatonic as the melody's first scale. | D-050, UC-11, ST-26 | A | Approved (owner) | The melody starts on the key's pentatonic |
| R-107 | While a melody track's HELP is Chord and a chord sounds, the companion app shall light the keys of that chord's notes at the full level. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-108 | While a melody track's HELP is Chord and a chord sounds, the companion app shall light the keys of the scale's other notes at the half level. | D-050, D-240, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-109 | While a melody track's HELP is Chord, the companion app shall show a played note in green when it is a note of the chord sounding. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-110 | While a melody track's HELP is Chord, the companion app shall show a played note in amber when it is outside the scale. | D-050, UC-11, ST-26 | A | Approved (owner) | HELP Chord lights the chord now and colours the note played |
| R-111 | While notes are held on a melody track's PLAY page, the companion app shall show the names of the held notes without their octave. | D-050, UC-11, ST-26 | A | Approved (owner) | The melody page shows the notes held, and the chord they make |
| R-112 | While three or more held notes on a melody track form a chord, the companion app shall show the chord's name. | D-050, UC-11, ST-26 | A | Approved (owner) | The melody page shows the notes held, and the chord they make |
| R-113 | While a track's HELP is Free, the companion app shall show the SCALE and OUTSIDE settings greyed. | D-050, UC-00, ST-44 | A | Approved (owner) | With HELP Free, the scale's settings are greyed |
| R-114 | While a melody track's HELP is Free, the companion app shall light only the keys being played. | D-050, UC-11, ST-44 | A | Approved (owner) | With HELP Free, the scale's settings are greyed |
| R-115 | When PLUS is 3rd and a key is played, the companion app shall also play the note a third above it in the song's key. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-116 | When PLUS is 6th and a key is played, the companion app shall also play the note a sixth above it in the song's key. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-117 | When PLUS is echo and a key is played, the companion app shall repeat the note twice, softer, a dotted eighth apart. | D-050, UC-11, ST-29 | A | Approved (owner) | PLUS adds a voice in the key, or an echo |
| R-118 | When SCALE turns while chords are recorded, the companion app shall name, for each scale listed, the chord notes it lacks, or show that it fits. | D-050, UC-11, ST-49 | A | Approved (owner) | The scale list says which scales fit the chords and what the others lack |
| R-119 | While a melody track is on IDEAS, the companion app shall show the idea's notes falling onto the keys they belong to. | D-050, UC-12, ST-27 | A | Approved (owner) | A melody idea falls onto its keys, in versions |
| R-120 | When SELECT turns on a melody track's IDEAS page, the companion app shall play another version of the idea with the same rhythm. | D-050, UC-12, ST-27 | A | Approved (owner) | A melody idea falls onto its keys, in versions |
| R-121 | While a melody pad is held on AUTO, the companion app shall play the style's phrase over that pad's chord, its first bar and its answer in turn. | D-050, UC-11, ST-28 | A | Approved (owner) | Holding a pad plays a phrase in a style, call and answer |
| R-122 | The companion app shall keep each note of a melody phrase within the melody's selected scale. | D-050, UC-11, ST-28 | A | Approved (owner) | Holding a pad plays a phrase in a style, call and answer |

**Recording, the same on every track** (stories ST-40 to ST-42, and ST-31's feel; D-051. Moved here from
`REQUIREMENTS-PLANNED.md` when they were built.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-139 | When REC is held, the companion app shall open the track's REC layer with GRID, FEEL, CLICK and COUNT-IN on the knobs. | D-051, UC-13, ST-40 | A | Approved (owner) | Holding REC opens the track's REC layer |
| R-144 | When OCT+ is pressed for less than half a second in the REC layer, the companion app shall keep the track's notes. | D-051, D-152, UC-13, ST-40 | A | Approved (owner) | Holding OCT+ in the REC layer clears the track |
| R-145 | When OCT+ is held for half a second in the REC layer, the companion app shall remove the track's notes. | D-051, D-152, UC-13, ST-40 | A | Approved (owner) | Holding OCT+ in the REC layer clears the track |
| R-147 | When SAVE is held, the companion app shall undo the last recording, erase or clear. | D-051, UC-13, ST-41 | A | Approved (owner) | SAVE held undoes the last change |
| R-536 | When the player starts the companion app without kept settings, the companion app shall set CLICK to On. | D-160, ST-40 | A | Approved (owner) | CLICK defaults to On and keeps a saved choice |
| R-537 | When the player changes CLICK in the REC layer, the companion app shall retain that choice over power-off. | D-160, ST-40 | A | Approved (owner) | CLICK defaults to On and keeps a saved choice |
| R-530 | When REC is tapped on a stopped track or STEPS page, the companion app shall keep the transport stopped. | #55, UC-13, ST-40 | A | Approved (owner) | With REC armed, PLAY counts in before recording |
| R-531 | When PLAY is pressed on a stopped track or STEPS page with REC armed and COUNT-IN on, the companion app shall play the count-in before starting transport. | #55, UC-13, ST-40 | A | Approved (owner) | With REC armed, PLAY counts in before recording |
| R-532 | When PLAY is pressed on a stopped track or STEPS page with REC off, the companion app shall start transport immediately. | #55, UC-13, ST-40 | A | Approved (owner) | PLAY starts immediately with REC off |
| R-533 | When PLAY is pressed during the count-in, the companion app shall stop the count-in. | D-160, UC-13, ST-40 | A | Approved (owner) | PLAY cancels a two-bar count-in |
| R-149 | While a track is on IDEAS with SPEED below 100 %, the companion app shall play the song at that share of its tempo. | D-051, UC-12, ST-42 | A | Approved (owner) | SPEED slows the whole song while practising |
| R-150 | The companion app shall record notes played at a practice speed at their place in the song's tempo. | D-051, UC-12, ST-42 | A | Approved (owner) | SPEED slows the whole song while practising |

Owner decision [#55](https://github.com/ekhve/Doinua/issues/55) supersedes R-148 and R-459 with R-530 through R-532.

**Explanations** (story ST-43; D-052. Moved here from `REQUIREMENTS-PLANNED.md` when built.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-151 | When a knob turns while explanations are on, the companion app shall show what the new value does. | D-052, UC-00, ST-43 | A | Approved (owner) | A knob explains its value, unless explanations are off |
| R-152 | While explanations are off, the companion app shall show no explanation when a knob turns. | D-052, UC-00, ST-43 | A | Approved (owner) | A knob explains its value, unless explanations are off |
| R-245 | When the companion app starts without kept settings, the companion app shall have explanations off. | D-072 | A | Approved (owner) | A knob explains its value, unless explanations are off |

**The drums: the kits and the pads** (stories ST-30, ST-38 and ST-39; D-053. Moved here from
`REQUIREMENTS-PLANNED.md` when built.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-124 | The companion app shall give each of the 27 keys its own sound in each drum kit. | D-053, UC-10, ST-30 | A | Approved (owner) | Every key is its own drum sound, named on the screen |
| R-125 | When a key is played on a drums track, the companion app shall show the name of its sound. | D-053, UC-10, ST-30 | A | Approved (owner) | Every key is its own drum sound, named on the screen |
| R-126 | When PRESETS turns on a drums track, the companion app shall change the track's kit. | D-053, UC-10, ST-30 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-127 | When PRESETS turns while a key is held on a drums track, the companion app shall change that key's sound to the next of the four kits' sounds. | D-053, UC-14, ST-39 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-128 | While a drums track has a key whose sound was changed, the companion app shall name the kit My kit on the top line. | D-053, UC-14, ST-39 | A | Approved (owner) | PRESETS changes the kit; a held key and PRESETS change that key's sound |
| R-131 | When a pitched drum sound is tuned, the companion app shall show the note it sounds. | D-053, UC-14, ST-38 | A | Approved (owner) | A tuned pitched drum names its note |

**The drums: AUTO, IDEAS and the feel drawn** (stories ST-31, ST-32 and ST-33; D-054.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-132 | While a drums AUTO pad is held, the companion app shall play its beat of the selected style: main, busy, fill, break or drop. | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-133 | While FILLS is 4 or 8 bars and the main pad is held, the companion app shall play the style's fill in the last bar of each 4 or 8 bars. | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-134 | While GHOSTS is off, the companion app shall leave the ghost notes out of a drum style's beats. | D-054, UC-10, ST-32 | A | Approved (owner) | Holding a pad plays a style's beat, with fills and ghost notes |
| R-135 | While a drums track is on IDEAS, the companion app shall show the beat's hits falling onto the keys of their sounds. | D-054, UC-12, ST-33 | A | Approved (owner) | A drum beat falls onto its keys to learn |
| R-143 | While a drums track plays with a feel, the companion app shall draw each hit where the feel places it, with a line from its grid position. | D-054, UC-10, ST-31 | A | Approved (owner) | The screen draws where the feel puts each hit |

**The user kit** (story ST-35; D-056.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-137 | When the firmware is built with sound files in `kits/user/`, the build shall put each file on the key its number names and show the rest of its name. | D-056, UC-14, ST-35 | A | Approved (owner) | The user kit comes from numbered sound files with a licence |
| R-138 | If `kits/user/` holds sound files without a `LICENSE` file, then the build shall stop. | D-056, UC-14, ST-35 | A | Approved (owner) | The user kit comes from numbered sound files with a licence |

**Styles on every template** (story ST-48; D-057.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-156 | The companion app shall offer the styles reggae, afrobeats, shatta, reggaeton and drum and bass on the drums, the chord pad, the bass and the melody. | D-057, UC-17, ST-48 | A | Approved (owner) | A style is on every template |

**The game: Unicorn Jump** (story ST-51; D-059. Approved by the owner, 2026-11-14: "For requirements and screens works good. Approved.")

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-157 | When the Game mode opens, the companion app shall show the unicorn waiting in a night meadow with the 27 keys breathing. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-158 | When a key is played while the game waits, the companion app shall start the unicorn running towards fences that each carry a note of the selected song. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-162 | While the next fence has not been played, the companion app shall stop the unicorn in front of it. | D-059, UC-18, ST-51 | A | Approved (owner) | The game waits for a key, then the unicorn runs to the first fence and waits there |
| R-169 | While K1 is Easy, the companion app shall take a key played as the next fence's note. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-160 | When the next fence's note is played while the fence is on the screen, the companion app shall make the unicorn jump the fence and play the fence's note. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-170 | When the next fence's note is played before the unicorn reaches the fence, the companion app shall make the unicorn dash to the fence. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-171 | When the unicorn jumps a fence, the companion app shall keep the unicorn's speed until it lands beyond the fence. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode any key jumps the fence and plays its note |
| R-159 | While K1 is Key, the companion app shall light the key of the next fence's note. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-161 | When a wrong key is played in Key mode, the companion app shall make the unicorn bump the fence and wait on. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-163 | When two wrong keys are played in a row, the companion app shall make the unicorn poop with a low buzz and a plop and count the poop on the top line. | D-059, UC-18, ST-51 | A | Approved (owner) | In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop |
| R-165 | When the unicorn clears eight fences in a row in Key mode, the companion app shall show WINGS! and keep the wings until the song ends. | D-059, UC-18, ST-51 | A | Approved (owner) | Eight good jumps in Key mode earn the wings, and the unicorn flies when the song ends |
| R-166 | While K1 is Key, the companion app shall show each fence's note as its letter in the note's colour. | D-059, UC-18, ST-51 | A | Approved (owner) | Eight good jumps in Key mode earn the wings, and the unicorn flies when the song ends |
| R-164 | When a poop leaves the screen behind the unicorn, the companion app shall bring it back ahead of the unicorn in the place of a fence. | D-059, UC-18, ST-51 | A | Approved (owner) | A poop comes round again and any key hops it |
| R-168 | When a key is played while a poop is the next thing ahead, the companion app shall make the unicorn hop it. | D-059, UC-18, ST-51 | A | Approved (owner) | A poop comes round again and any key hops it |
| R-167 | The companion app shall keep the game running with no end and no loss. | D-059, UC-18, ST-51 | A | Approved (owner) | The song never ends |
| R-172 | While K4 is on in the game, the companion app shall play a pad chord and a bass note that hold the last fence's note, with reverb. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | With the music on, a pad and a bass play under the bells, and K4 turns them off |
| R-173 | While K4 is off in the game, the companion app shall play the bells and the game's sounds without the pad, the bass and the reverb. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | With the music on, a pad and a bass play under the bells, and K4 turns them off |
| R-174 | While K1 is Easy, the companion app shall draw the fences without notes. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-175 | When the last fence of the song is jumped in Easy mode or with wings, the companion app shall fly the unicorn away to the moon, once round it and back, drawn smaller the further away it is, with a rainbow trail. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-190 | While the unicorn flies, the companion app shall hold the song's next round until the unicorn lands. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-191 | While the unicorn runs, the companion app shall draw no rainbow behind it. | D-059, UC-18, ST-51 | A | Approved (owner) | In Easy mode the fences are plain and the unicorn flies when the song ends |
| R-192 | When SELECT is turned in the Game mode, the companion app shall show the next game of Unicorn Jump, Hiru Damatxo, Aldapeko Sagarra and the Night Train. | D-062, D-064, UC-18, ST-53, ST-55 | A | Approved (owner) | SELECT turns from one game to the next |
| R-193 | When a key is played in Hiru Damatxo, the companion app shall play the song's next note and make its dancer jump. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a key dances the next note |
| R-194 | When a wrong key is played in Key mode in Hiru Damatxo, the companion app shall show the note's dancer sitting down while the other two giggle. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a wrong key sits a dancer down, and two bring the seagull |
| R-195 | When two wrong keys are played in a row in Hiru Damatxo, the companion app shall show a seagull pooping on the dancer's head. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo a wrong key sits a dancer down, and two bring the seagull |
| R-196 | When PLAY is pressed in Hiru Damatxo, the companion app shall play the song and dance it. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo PLAY plays the song, danced, and its end brings fireworks |
| R-197 | When the song's last note is played in Hiru Damatxo, the companion app shall show the three dancers turning with fireworks and ZORIONAK!. | D-062, UC-18, ST-53 | A | Approved (owner) | In Hiru Damatxo PLAY plays the song, danced, and its end brings fireworks |
| R-198 | When a key is played in Aldapeko Sagarra, the companion app shall play the song's next note an octave higher with the robin singing it. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra the robin sings each note an octave up, in the voice K2 picks |
| R-203 | When K2 is turned in Aldapeko Sagarra, the companion app shall change the robin's voice among a flute, a music box and a bird whistle. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra the robin sings each note an octave up, in the voice K2 picks |
| R-199 | When a wrong key is played in Key mode in Aldapeko Sagarra, the companion app shall drop an apple on a sheep's head. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra a wrong key drops an apple on a sheep, and two make it poop |
| R-200 | When two wrong keys are played in a row in Aldapeko Sagarra, the companion app shall show that sheep pooping with the robin hiding its eyes. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra a wrong key drops an apple on a sheep, and two make it poop |
| R-201 | When PLAY is pressed in Aldapeko Sagarra, the companion app shall play the song with the sheep dancing its last part. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra PLAY plays the song, the sheep dance its end, and TXIRULIRULI! |
| R-202 | When the song's last note is played in Aldapeko Sagarra, the companion app shall show TXIRULIRULI! with the baserri's windows lit. | D-063, UC-18, ST-54 | A | Approved (owner) | In Aldapeko Sagarra PLAY plays the song, the sheep dance its end, and TXIRULIRULI! |
| R-176 | When the unicorn has waited 8 s with no key, the companion app shall play a neigh. | D-059, D-060, UC-18, ST-51 | A | Approved (owner) | A unicorn left waiting neighs, then falls asleep until a key |
| R-177 | When the unicorn has waited 20 s with no key, the companion app shall show the unicorn asleep until a key is played. | D-059, UC-18, ST-51 | A | Approved (owner) | A unicorn left waiting neighs, then falls asleep until a key |
| R-178 | The companion app shall offer the Unicorn Song, written for the game, as a song of the game. | D-059, UC-18, ST-51 | A | Approved (owner) | The unicorn has its own song |
| R-179 | The companion app shall offer four taught songs, MY SONG 1 to MY SONG 4, after the built-in songs of the game. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-180 | When REC is pressed on a MY SONG, the companion app shall show the unicorn listening without fences until SAVE or REC is pressed. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-181 | While the unicorn listens, the companion app shall add each note played on the keys or received over MIDI to the song being taught. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-182 | While the unicorn listens, the companion app shall move a note outside F3 to G5 into F3 to G5 by octaves. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-183 | When a note is added while the unicorn listens, the companion app shall show the unicorn dancing a step and the note floating up to it. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-184 | When K1 is turned back while the unicorn listens, the companion app shall take back the last note taught. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-185 | When SAVE or REC is pressed while the unicorn listens, the companion app shall keep the song taught, up to 120 notes, over power-off. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-186 | While a MY SONG has no notes, the companion app shall show TEACH ME and run no fences. | D-061, UC-18, ST-52 | A | Approved (owner) | A parent teaches the unicorn a song, and it keeps it |
| R-187 | When REC is pressed on a built-in song, the companion app shall leave the song unchanged. | D-061, UC-18, ST-52 | A | Approved (owner) | The built-in songs cannot be taught over, and leaving while teaching keeps nothing |
| R-188 | When the game is left while the unicorn listens, the companion app shall keep the MY SONG as it was. | D-061, UC-18, ST-52 | A | Approved (owner) | The built-in songs cannot be taught over, and leaving while teaching keeps nothing |
| R-189 | While a MY SONG plays, the companion app shall play the pad and the bass in the song's key worked out from its notes. | D-061, UC-18, ST-52 | H | Approved (owner) | A taught song's pad and bass follow its key |

**The game: the Night Train** (story ST-55; D-064. Approved by the owner, 2026-11-15: "Approve all the train and implement in
firmware"; R-192 amended to reach it, Decision #90.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-204 | When the Night Train opens, the companion app shall show Old Number 7 waiting on the line in a desert night under a huge moon, its lamp lit. | D-064, UC-18, ST-55 | A | Approved (owner) | The train waits under the moon, and a key is a chuff |
| R-205 | When a key is played in the Night Train, the companion app shall play the song's next note and move the engine on with a chuff and a puff of smoke in the note's colour. | D-064, UC-18, ST-55 | A | Approved (owner) | The train waits under the moon, and a key is a chuff |
| R-206 | When K3 is turned in the Night Train, the companion app shall change the song between I've Been Working on the Railroad and Funiculì, funiculà. | D-064, UC-18, ST-55 | A | Approved (owner) | K3 changes the train's song to Funiculì, funiculà |
| R-207 | When a wrong key is played in Key mode in the Night Train, the companion app shall make the engine cough black smoke. | D-064, UC-18, ST-55 | A | Approved (owner) | In the train game a wrong key is a cough, and two in a row are a sneeze |
| R-208 | When two wrong keys are played in a row in the Night Train, the companion app shall make the engine sneeze with its front rearing up, the puppy barking and the driver cross. | D-064, UC-18, ST-55 | A | Approved (owner) | In the train game a wrong key is a cough, and two in a row are a sneeze |
| R-209 | When eight right notes are played in a row in Key mode in the Night Train, the companion app shall turn the engine into the golden super train for six seconds. | D-064, UC-18, ST-55 | A | Approved (owner) | Eight right notes in a row in Key mode make the golden super train |
| R-210 | When PLAY is pressed in the Night Train, the companion app shall play the song with the train running it. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-211 | When the song's last note is played in the Night Train, the companion app shall run the golden super train and then stop the train at Star Station. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-212 | When the train stops at Star Station, the companion app shall add a star to the train's tender. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-213 | The companion app shall keep the train's stars over power-off. | D-064, UC-18, ST-55 | A | Approved (owner) | The song's end brings the train to Star Station, where it wins a star it keeps |
| R-214 | When a line of the song ends in the Night Train, the companion app shall blow the whistle and ring the engine's bell. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |
| R-215 | While the train runs in the Night Train, the companion app shall show the line's life: telegraph poles and an owl, a ranch, a camp, a longhorn, prairie dogs, a jackrabbit and now and then a canyon on a trestle. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |
| R-216 | While the last part of the song plays in the Night Train, the companion app shall open a flower on each cactus the lamp lights. | D-064, UC-18, ST-55 | K | Approved (owner) | The night line's life and sounds, in a play test |
| R-219 | While the companion app is in Guided mode, the guided mode shall show the lesson's number and title, the step's number, the step's words and what to do next. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |
| R-220 | When the action a step asks for is done, the guided mode shall show a green tick and sound a two-note chime. | D-068, UC-19, ST-57 | A | Approved (owner) | A step done shows a green tick and sounds a chime |
| R-221 | When SELECT is turned one click clockwise, the guided mode shall go to the next step. | D-068, UC-19, ST-57 | A | Approved (owner) | SELECT turns the guided mode's steps |
| R-222 | When SELECT is turned one click anticlockwise, the guided mode shall go back one step. | D-068, UC-19, ST-57 | A | Approved (owner) | SELECT turns the guided mode's steps |
| R-223 | When HOME is tapped in Guided mode, the guided mode shall show the list of the lessons with each lesson's number of steps. | D-068, UC-19, ST-57 | A | Approved (owner) | HOME tapped shows the lessons, and HOME opens the chosen one |
| R-224 | While the list of the lessons shows, when HOME is tapped, the guided mode shall open the chosen lesson at its first step. | D-068, UC-19, ST-57 | A | Approved (owner) | HOME tapped shows the lessons, and HOME opens the chosen one |
| R-225 | While a lesson's song plays, the guided mode shall set the levels of the drums, the bass, the chords and the melody with K1 to K4, from 0 to 10. | D-068, UC-19, ST-57 | A | Approved (owner) | K1 to K4 are the guided mode's mixer |
| R-226 | While the companion app is in Guided mode, the guided mode shall show a 16-step sequencer of the kick, the snare, the hats, the bass, the chords and the melody, with the step's rows lit and the others dimmed. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |
| R-227 | While a step names keys to play, the guided mode shall light those keys. | D-068, UC-19, ST-57 | A | Approved (owner) | A key outside the key is named and said not to be in the key |
| R-228 | When C4, D4 or E4 is pressed on the step that teaches the drums, the guided mode shall play the kick, the snare or the hat on its own. | D-068, UC-19, ST-57 | A | Approved (owner) | The three drum keys play the kick, the snare and the hat on their own |
| R-229 | If REC is pressed in lesson 1, then the guided mode shall show that REC comes in lesson 2. | D-068, UC-19, ST-57 | A | Approved (owner) | REC in lesson 1 says that REC comes in lesson 2 |
| R-230 | If a key outside the song's key is pressed on a step that lights the key's notes, then the guided mode shall name the note and show that it is not in the key. | D-068, UC-19, ST-57 | A | Approved (owner) | A key outside the key is named and said not to be in the key |
| R-231 | The guided mode shall give lesson 1 the 14 steps of ST-57. | D-068, UC-19, ST-57 | K | Approved (owner) | Lesson 1, played through by a grown-up who never made a beat |
| R-232 | When Guided mode opens after a power-off, the guided mode shall open the lesson and step it was on. | D-068, UC-19, ST-57 | A | Approved (owner) | The guided mode opens on the lesson and step it was on, over power-off |
| R-233 | While the companion app is in Guided mode, the guided mode shall show what to do next in the 24-pixel font on one line, or in the 16-pixel font on at most two lines. | D-068, UC-19, ST-57 | A | Approved (owner) | Guided opens on lesson 1, step 1, and says what to do |

**The games: PLAY lights the keys** (story ST-56; D-065. Draft: the owner approves before it merges, DoD-4.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-217 | When PLAY is pressed in Unicorn Jump, the companion app shall run the unicorn through the song by itself, jumping each fence as its note sounds. | D-065, UC-18, ST-56 | A | Approved (owner) | In Unicorn Jump PLAY runs the song by itself, each fence's key lit as its note sounds |
| R-218 | While a game plays its song on PLAY, the companion app shall light the key of each note as the note sounds. | D-065, UC-18, ST-56 | A | Approved (owner) | While a game plays its song on PLAY, each note's key lights as the note sounds |

---

**One pattern for the tracks (ST-84)** (D-074; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-271 | While the BASS track's IDEAS page shows, when K3 turns, the companion app shall set the song's speed from half speed to full speed. | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |
| R-272 | While the BASS track's PLAY page shows, the companion app shall add the octave or the fifth to each note that K4 PLUS names. | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |
| R-273 | While the DRUMS track's AUTO page shows, the companion app shall set the feel with K3 and the ghost notes with K4. | D-074, ST-84 | A | Approved (owner) | The bass and the drums follow the tracks' pattern |

**The chords' HELP steps (ST-79)** (D-075; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-246 | While the CHORDS track's PLAY page shows, when K1 turns, the companion app shall step HELP through Free, Key, Shapes and Pads. | D-075, ST-79 | A | Approved (owner) | The chords' HELP steps from Free to Pads |
| R-247 | While HELP is Key, the companion app shall light the key's notes dim and its tonic at half light. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-248 | While HELP is Key, when one key is held, the companion app shall light the other notes of a chord of the key that holds the held note, with the colour set on K3. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-249 | While HELP is Key and a chord is suggested, when SELECT turns, the companion app shall suggest the next chord of the key that holds the notes held. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-250 | While HELP is Key, the companion app shall show the key's seven chords and light the chord held. | D-075, ST-79 | A | Approved (owner) | One note held on Key lights a chord of the key around it |
| R-251 | While HELP is Free or Key, when K2 TRANSPOSE is set to whites, the companion app shall shift the keys so that the white keys play the notes of the song's key. | D-075, ST-79 | A | Approved (owner) | TRANSPOSE whites plays the key on the white keys |
| R-252 | While HELP is Shapes, the companion app shall light the keys of the progression's chord at full light and the keys of its next chord at half light. | D-075, ST-79 | A | Approved (owner) | Shapes lights the chord to play and the next one |
| R-253 | While HELP is Shapes, when SELECT turns, the companion app shall move to the next chord of the progression in the turn's direction. | D-075, ST-79 | A | Approved (owner) | Shapes lights the chord to play and the next one |

**The chord pads and the progressions (ST-80)** (D-076; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-254 | While HELP is Pads, the companion app shall play on the white keys C to B the chords of the key's degrees I to vii, in each octave of the keyboard. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-538 | While HELP is Pads, the companion app shall voice the roots of the diatonic chord pads in ascending pitch from left to right, with each repeated degree one octave higher. | D-161, ST-80 | A | Approved (owner) | Adjacent chord pad roots rise across the keyboard |
| R-255 | While HELP is Pads, when a black key is held with a pad, the companion app shall add the black key's colour to the chord. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-256 | While HELP is Pads, the companion app shall draw the FM-1's 27 keys with the chord or the colour each key plays. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-257 | When PROGRESSION turns, the companion app shall show the numbered list of progressions with each one's style and numerals. | D-076, ST-80 | A | Approved (owner) | PROGRESSION opens a numbered menu |
| R-258 | While HELP is Pads, when F5 is pressed, the companion app shall play the progression's next chord in the octave of the last pad. | D-076, ST-80 | A | Approved (owner) | Pads: C plays I and D plays ii in every key |
| R-259 | The companion app shall list None, Mine, Follow bass and Follow melody before the styles' progressions. | D-076, ST-80 | A | Approved (owner) | PROGRESSION opens a numbered menu |

**How the pads play a chord (ST-81)** (D-077; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-260 | While HELP is Pads, the companion app shall play each chord with the note timing and velocities of the FEEL chosen on K4. | D-077, ST-81 | A | Approved (owner) | FEEL pianist plays the bass first and the inner notes softer |

**Chord ideas (ST-82)** (D-079; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-261 | The companion app shall make each chord idea 2 bars or 4 bars long. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-262 | While an idea plays, the companion app shall light the keys of the chord now at full light and the keys of the next chord at half light from the bar before it. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-263 | While IDEAS shows, when SELECT turns, the companion app shall move to the idea's next chord in the turn's direction and light its keys. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |
| R-264 | When the IDEAS page closes, the companion app shall set SPEED back to full speed. | D-079, ST-82 | A | Approved (owner) | A chord idea lights its next chord a bar ahead and fills 4 bars |

**Chord auto: song parts (ST-83)** (D-080; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-265 | While the CHORDS track's AUTO page shows, the companion app shall play the style's intro, verse, pre-chorus, chorus, bridge, break and outro calm on the white keys F3 to E4 and with energy on the white keys F4 to E5. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-266 | While a part plays on AUTO, when another part's key is pressed, the companion app shall start that part on the next bar. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-267 | While nothing plays, when a part's key is pressed on AUTO, the companion app shall play that part on its own. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-268 | While a black key is held on AUTO, the companion app shall apply the black key's move to the part playing. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-269 | The companion app shall lay out each AUTO part in 2 bars or 4 bars. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |
| R-270 | While FOLLOW is set to bass or melody, the companion app shall play the AUTO part on the chord of the key that fits the recorded bass or melody at that moment. | D-080, ST-83 | A | Approved (owner) | AUTO plays the style's verse, then the chorus from the next bar |

**The sequencer: SONG (ST-85)** (D-081; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-274 | The companion app shall hold 16 sequences, each a section of the four tracks. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-275 | While SONG shows and the song is stopped, when a lit sequence key is pressed, the companion app shall add that sequence to the song after the cursor's block. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-276 | While the song plays on SONG, when a lit sequence key is pressed, the companion app shall play that sequence from the next bar. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-277 | While a lit sequence key is held, when a dark sequence key is pressed, the companion app shall copy the held sequence to the dark key. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-278 | When EDIT and a lit sequence key are pressed, the companion app shall ask whether to delete that sequence. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-279 | While the delete question shows, when EDIT and the same sequence key are pressed within 3 s, the companion app shall delete the sequence and its blocks. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-280 | While SONG shows, the companion app shall light the keys of the sequences that hold notes and leave the keys of the empty ones dark. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-281 | While SONG shows, the companion app shall draw a repeated block as the sequence followed by a dashed copy for each repeat. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |
| R-282 | When a new song is made, the companion app shall start it with sequence 1, empty, as its only block. | D-081, ST-85 | A | Approved (owner) | SONG adds a sequence after the cursor, and asks before deleting one |

**The sequencer: SEQUENCE (ST-86)** (D-082; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-283 | While REC records on SEQUENCE, the companion app shall keep each note's start, length and velocity as played. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-284 | When K1 QUANTIZE turns, the companion app shall play the track's notes moved toward the chosen grid by the K3 STRENGTH amount, without changing the recorded notes. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-285 | When SAVE is held after a take, the companion app shall remove that take. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-286 | When EDIT and REC are pressed, the companion app shall clear the track's notes and motion in the sequence. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-287 | When SAVE is held after a track was cleared, the companion app shall restore the track. | D-082, ST-86 | A | Approved (owner) | A take is undone with SAVE held, and quantize keeps what was played |
| R-679 | If a note is played less than two thirds of a 16th before the loop ends, then the companion app shall record the note on the loop's first step. | D-260, replaces R-288, ST-86, #196 | A | Approved (owner) | A note played just before the loop's end plays on its first step |
| R-680 | While REC is armed and the song is stopped or counting in, when a note is played at most an 8th before recording starts, the companion app shall record the note on the loop's first step. | D-260, ST-86, #196 | A | Approved (owner) | A note played just before PLAY plays on the first step |
| R-681 | While REC is armed and the song is stopped, when PLAY is pressed while a key is held, the companion app shall record the key's note on the loop's first step. | D-260, ST-86, #196 | A | Approved (owner) | A key held when PLAY is pressed plays on the first step |
| R-700 | While the smoothed FM-1 battery divider reading is between 1 and 560 inclusive, the companion app shall show a low battery icon in the top line. | D-270 | A | Approved (owner) | The top line warns only while the battery reading is low |
| R-701 | While the FM-1 battery reading is unavailable or at least 561 after smoothing, the companion app shall hide the low battery icon. | D-270 | A | Approved (owner) | The top line warns only while the battery reading is low |
| R-702 | While EDIT shows a sampled key, the companion app shall offer FILTER after TRIM with type (off, low pass, high pass, band pass), cutoff, resonance and signed amplitude envelope depth. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |
| R-703 | While EDIT shows a sampled key, the companion app shall offer EQ after FILTER with low, mid and high gains of ±12 dB and a mid frequency from 200 Hz to 8 kHz. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |
| R-704 | While EDIT shows a sampled key, the companion app shall offer STEREO before PAD FX with width, delay, detune and mix and keep the three pages with the song, defaulting to bypass for older songs. | D-271, #189 | A | Approved (owner) | A sample key keeps its filter, EQ and stereo double |
| R-705 | While Sound Edit shows a supported pitched engine, the companion app shall offer LFO with rate, depth, target and wave. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-706 | While Sound Edit shows a supported pitched engine, the companion app shall offer two signed mod wheel routes. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-707 | When a USER sound is recalled, the companion app shall restore the saved LFO and MOD settings. | D-272, #141 | A | Approved (owner) | The LFO and MOD pages travel with a saved Analog sound |
| R-690 | When Sound Edit opens on a Phase sound, the companion app shall show its PHASE and LINE pages, each with its picture. | D-263, #141 | A | Approved (owner) | Init Phase shows its own pages, drawn as the lab draws them |
| R-691 | When Sound Edit opens on a Lo-fi sound, the companion app shall show its CHIP and MOTION pages, each with its picture. | D-263, #141 | A | Approved (owner) | Init Lo-fi shows its own pages, drawn as the lab draws them |
| R-692 | When Sound Edit opens on a Trio sound, the companion app shall show its OSC and TONE pages, each with its picture. | D-263, #141 | A | Approved (owner) | Init Trio shows its own pages, drawn as the lab draws them |
| R-693 | When Sound Edit opens on a Organ Wheel sound, the companion app shall show its BARS and TONE pages, each with its picture. | D-263, #141 | A | Approved (owner) | Init Organ Wheel shows its own pages, drawn as the lab draws them |
| R-694 | When Sound Edit opens on a Noise sound, the companion app shall show its SOURCE and MOVE pages, each with its picture. | D-263, #141 | A | Approved (owner) | Init Noise shows its own pages, drawn as the lab draws them |
| R-695 | When A.ENV is edited on a Felucca engine's sound, the firmware shall shape that sound's level with the edited attack, decay, sustain and release. | D-263, #141 | A | Approved (owner) | A Felucca sound's A.ENV edit is kept in the saved sound |
| R-696 | When a Felucca engine's sound with an edited A.ENV is saved, the companion app shall keep that A.ENV in the saved sound. | D-263, #141 | A | Approved (owner) | A Felucca sound's A.ENV edit is kept in the saved sound |

**The sequencer: STEPS (ST-87)** (D-083; approved by the owner on 2026-11-19.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-290 | While STEPS shows and REC is off, the companion app shall play the keys without writing notes. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-534 | While STEPS is stopped with REC armed, when keys are pressed, the companion app shall write their notes at the cursor. | D-160, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-535 | While STEPS is playing with REC armed, when keys are pressed, the companion app shall record their notes at the playhead. | D-160, ST-87 | A | Approved (owner) | STEPS records in time when REC is armed during playback |
| R-292 | While STEPS shows, when EDIT and a key are pressed, the companion app shall remove that key's note at the cursor. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |
| R-293 | While STEPS shows, the companion app shall light the keys of the notes at the cursor. | D-083, ST-87 | A | Approved (owner) | STEPS writes only with REC on and removes with EDIT |

**The sequencer: STEPS fixes one note (#217)** (lab v8; approved by the owner on 2026-12-17.) Why: a wrong note in a take should be fixed without playing the take again. STEPS opens where the music is, so you find it by ear (journey 38). One note is changed at a time, so fixing a chord's third leaves the rest of the chord alone (journey 39). EDIT tapped clears the whole step, to take out a chord at once (the owner).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-758 | While the transport plays, when STEPS opens, the companion app shall show the bar playing with the cursor on its first step. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-759 | While STEPS shows the bar playing and nothing has been edited, when the next bar plays, the companion app shall show that bar. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-760 | While STEPS shows, when a note is written, removed or changed or a knob is turned, the companion app shall keep the cursor and the bar shown while the transport plays. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-761 | While the transport is stopped, when STEPS opens, the companion app shall show the cursor where it was last left. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-762 | While STEPS shows, when ALGORITHM is turned, the companion app shall show the next track's STEPS at the same place in time. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-763 | While STEPS shows, when ALGORITHM is turned, the companion app shall restore the grid, the octave and the key played last of the track shown. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-764 | While STEPS shows, the companion app shall show the cursor's place as bar, beat and part of the beat of the grid. | #217, ST-87 | A | Approved (owner) | STEPS opens at the bar playing and keeps the place across tracks |
| R-765 | While STEPS shows, when K2 STEP is turned, the companion app shall move the cursor by one step of the grid without writing a note. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-766 | While STEPS is stopped with REC armed, when the last of the keys held together is let go, the companion app shall move the cursor on by one step. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-767 | While STEPS shows, when K1 GRID is turned, the companion app shall keep the timing of the notes recorded. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-768 | While STEPS shows, the companion app shall select the note at the cursor of the key played last, or else the first note at the cursor. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-769 | While STEPS shows, when K3 LENGTH or K4 VELOCITY is turned, the companion app shall change the selected note alone. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-770 | While STEPS shows, the companion app shall show the selected note's length on K3 and its velocity on K4. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-771 | While STEPS shows, the companion app shall outline the selected note. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-772 | While STEPS shows a drums track, the companion app shall show the drum rows in keyboard order. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |
| R-773 | While STEPS shows, when EDIT is tapped, the companion app shall remove the notes at the cursor. | #217, ST-87 | A | Approved (owner) | Fixing one note in STEPS changes only that note |

**The sequencer: MOTION over the notes (#222, #44)** (lab v10, the owner's design of 2026-12-17; D-280, D-281; R-294..R-296 approved with ST-88, the rest drafts for the owner.) Why: a filter sweep or a reverb throw can be part of the song and seen against the notes it shapes; the FM-1 is a sketchpad, so each track has four knobs to move and the song a few hundred moves, not a DAW's automation, and a sound swapped keeps what still makes sense (the owner, 2026-12-17).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-294 | While REC records and the song plays, when a knob turns, the companion app shall record the knob's value into the sequence playing. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-295 | While MOTION shows, the companion app shall list the track's recorded lanes with their values in their own units. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-296 | When EDIT is tapped on a MOTION lane, the companion app shall clear that lane. | ST-88 | A | Approved (owner) | A knob turned while recording becomes a MOTION lane |
| R-774 | While a track's sequence page or STEPS shows, when SCL is pressed, the companion app shall show MOTION over the track's notes. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-775 | While MOTION shows, when SCL is pressed, the companion app shall show the track's notes without MOTION. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-776 | While MOTION shows, when K1, K2, K3 or K4 turns, the companion app shall change the target that knob holds. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-777 | While MOTION shows and EDIT is held, when a knob turns, the companion app shall list the targets the track's sound provides with that knob's target marked and the targets that hold motion dotted. | #222, ST-88, D-281 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-778 | While MOTION shows, the companion app shall draw the motion of the four knobs' targets as lines in the knobs' colours over the dimmed notes. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-779 | While MOTION shows, the companion app shall show the number of moves the song has left. | #222, ST-88, D-280 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-780 | While the transport plays, the companion app shall set each target that holds motion to the value recorded at each 16th. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-781 | While REC records and the song plays, when a knob turns over a 16th that holds a move, the companion app shall replace that move. | #222, ST-88 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-782 | If the song holds 500 moves, then the companion app shall keep a knob's turn in the sound without recording it. | #222, ST-88, D-280 | A | Approved (owner) | A level move recorded on MOTION plays back on the next loop |
| R-783 | When SAVE is held after a take, the companion app shall remove the take's moves and bring back the moves the take replaced. | #222, ST-88 | A | Approved (owner) | SAVE held undoes the take's motion |
| R-784 | When a track's sound changes, the companion app shall keep the motion of the targets the new sound provides. | #222, D-281 | A | Approved (owner) | A drums track's CUTOFF filters the beat on its mix |
| R-785 | If a track's sound has no filter of its own, then the companion app shall move a filter on the track's mix for CUTOFF and RESONANCE. | #222, D-280, D-281 | A | Approved (owner) | A drums track's CUTOFF filters the beat on its mix |

**The sequencer: Variations (#219, ST-85)** (D-282, the owner's choice of 2026-12-17 in Decision #251; approved by the owner on 2026-12-17.) Why: one good loop turns into an intro, a fill, a breakdown and an ending in minutes by copying it and changing a part, without a clip matrix or a timeline (the owner: left out).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-786 | When a sequence is copied, the companion app shall copy its motion with its notes. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-787 | While the song is stopped, when a sequence is copied, the companion app shall select the copy. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-788 | While the song plays, when a sequence is copied, the companion app shall play the copy from the next bar. | ST-85, D-282 | H | Approved (owner) | A sequence copied while the song plays, and with no sequence empty |
| R-789 | While SEQUENCE shows, when SEQ is pressed with EDIT held, the companion app shall copy the sequence shown to the first empty sequence. | ST-85, D-282 | A | Approved (owner) | EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it |
| R-790 | While SEQUENCE shows and no sequence is empty, when SEQ is pressed with EDIT held, the companion app shall say that no sequence is empty. | ST-85, D-282 | H | Approved (owner) | A sequence copied while the song plays, and with no sequence empty |
| R-791 | When LENGTH settles at a whole multiple of the length it had before it was turned, the companion app shall repeat the old bars' notes and motion into the new bars of each track with nothing past the old end. | ST-85, D-282 | A | Approved (owner) | LENGTH doubled repeats the bars, and SAVE held undoes it |
| R-792 | When SAVE is held after the bars were repeated, the companion app shall remove the repeated notes and motion and restore the earlier length. | ST-85, D-282 | A | Approved (owner) | LENGTH doubled repeats the bars, and SAVE held undoes it |

**The sequencer: STEPS, select then erase, move or copy (#253, #148, ST-87)** (D-283, the owner's choice of option A on 2026-12-17; approved by the owner on 2026-12-17.) Why: a fill that went wrong, a snare half a beat late or a riff to repeat is fixed in a few turns, without playing it again; one way to choose steps and three actions known from the other pages (the owner, 2026-12-17).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-793 | While STEPS shows, when K2 turns with EDIT held, the companion app shall select the steps from the step where the turn began to the cursor. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-794 | While STEPS shows and no step is selected, when EDIT is let go after a hold without a turn, the companion app shall select the cursor's step. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-795 | While steps are selected on STEPS, when K2 turns, the companion app shall move the selected notes and their motion by the steps turned, replacing the notes they land on. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-796 | While steps are selected on STEPS, when EDIT is tapped, the companion app shall clear the selected steps. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-797 | While steps are selected on STEPS, when SEQ is pressed with EDIT held, the companion app shall copy the selected notes and their motion to the steps right after the selection. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-798 | When steps are copied on STEPS, the companion app shall select the copy. | ST-87, D-283 | A | Approved (owner) | Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move |
| R-799 | When SAVE is held after a selection on STEPS was moved, cleared or copied, the companion app shall undo that change. | ST-87, D-283 | A | Approved (owner) | One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back |
| R-800 | While steps are selected on STEPS, when a key is pressed, the companion app shall drop the selection. | ST-87, D-283 | H | Approved (owner) | A selection on STEPS is dropped by a key and by 5 seconds of nothing |
| R-801 | While steps are selected on STEPS, when 5 seconds pass with no change, the companion app shall drop the selection. | ST-87, D-283 | H | Approved (owner) | A selection on STEPS is dropped by a key and by 5 seconds of nothing |

**The sequencer: a track's sequence, SEQ tapped and held (ST-86, ST-87)** (D-266; the owner agreed the design on 2026-12-13 and approved these on 2026-12-14.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-725 | While a track's page shows, when SEQ is tapped, the companion app shall show the track's sequence page. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-726 | While a track's sequence page shows, when SEQ is tapped, the companion app shall show STEPS. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-727 | While STEPS shows, when SEQ is tapped, the companion app shall show the track's sequence page. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-728 | While a track's page, its sequence page or STEPS shows, when SEQ is held, the companion app shall show SEQUENCE. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-729 | While SEQUENCE shows, when SEQ is tapped, the companion app shall show SONG. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-730 | While SONG shows, when SEQ is tapped, the companion app shall show SEQUENCE. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-731 | While SEQUENCE or SONG shows, when SEQ is held, the companion app shall show the sequence page of the track picked. | D-266, ST-86 | A | Approved (owner) | SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG |
| R-732 | While a drums track's sequence page shows, the companion app shall draw the DRUMS PLAY page with the sequence's number on the top line. | D-266, ST-86 | A | Approved (owner) | A drums sequence is the DRUMS PLAY page with the sequence's name, LEVEL, TUNE, QUANTIZE and LENGTH |
| R-733 | While a drums track's sequence page shows, the companion app shall draw a pink dot by the row of each key that plays a sample. | D-266, ST-86 | A | Approved (owner) | A drums sequence marks the keys that play a sample with a pink dot |
| R-734 | While a drums track's sequence page shows, the companion app shall give K1 the LEVEL and K2 the TUNE of the key played last, K3 QUANTIZE and K4 LENGTH. | D-266, ST-86 | A | Approved (owner) | A drums sequence is the DRUMS PLAY page with the sequence's name, LEVEL, TUNE, QUANTIZE and LENGTH |
| R-735 | While a chords, bass or melody track's sequence page shows, the companion app shall draw the sequence's notes across one piano down the left with its C keys named. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-736 | While a chords, bass or melody track's sequence page shows, when a key is played outside the piano shown, the companion app shall scroll the piano to the key's note. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-737 | While a chords, bass or melody track's sequence page shows, when OCT changes, the companion app shall move the piano by an octave. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-738 | While a chords, bass or melody track's sequence page shows, the companion app shall give K1 SWING, K2 STRENGTH, K3 QUANTIZE and K4 LENGTH. | D-266, ST-86 | A | Approved (owner) | A melody's sequence shows one piano down the left that follows the notes played and OCT |
| R-739 | When K1 turns on a drums key's LEVEL, the companion app shall change the level by 1 a click from 0 to 100, with 80 as loud as level 8 was. | D-267, ST-96 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-740 | While SEQUENCE shows, the companion app shall draw a row for each track with its name, its note count or MUTED, and its notes as long as they play. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-741 | While SEQUENCE shows, when SCL is pressed, the companion app shall mute or unmute the track picked, as MIX does. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-742 | While SEQUENCE shows, when K4 turns, the companion app shall move the cursor a beat a click. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-743 | While SEQUENCE shows and the sequence is stopped, when PLAY is pressed without a count-in, the companion app shall play from the cursor. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-744 | While a track's sequence page or SEQUENCE shows, the companion app shall show the bar playing and the sequence's bars. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-745 | While the sequence page of a muted chords, bass or melody track shows, the companion app shall show MUTED under the knobs. | D-269, ST-86, #221 | A | Approved (owner) | SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor |
| R-746 | While a drums track's sequence page shows, the companion app shall draw one row for each key the sequence uses, in keyboard order, named in its family's colour. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |
| R-747 | While a drums track's sequence page shows, the companion app shall draw each row at least 8 pixels high. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |
| R-748 | While a drums track's sequence page shows more keys than fit, when a key is played by hand, the companion app shall scroll the rows so that the key's row shows. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-749 | While a drums track's sequence page shows more keys than fit, the companion app shall show how many rows are out of sight above and below. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-750 | While a drums track's sequence page shows and the sequence plays, the companion app shall keep the rows scrolled where they are. | #218, ST-86 | A | Approved (owner) | More drum sounds than fit scroll only to a key played by hand |
| R-751 | While a drums track's sequence page shows a track with no notes, the companion app shall say how to record live and how to open STEPS. | #218, ST-86 | A | Approved (owner) | A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty |
| R-752 | While a drums track's PLAY page shows, when K3 turns, the companion app shall change the decay of the key played last. | #216, ST-96, replaces R-369 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-753 | While a drums track's PLAY page shows, when K4 turns, the companion app shall change the reverb send of the key played last. | #216, ST-96, replaces R-370 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-754 | While a drums track's PLAY page shows and the sequence plays, the companion app shall keep the key played last by hand as the key shown. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY keeps the key played by hand while the beat plays |
| R-755 | While a drums track's PLAY page shows a kit other than SAMPLE, the companion app shall draw the kit's keyboard in the sounds' family colours, with the key played last marked and a pink dot on each key that plays a sample. | #216, ST-96, replaces R-373 | A | Approved (owner) | DRUMS PLAY shows the sound played last and a keyboard of the kit |
| R-756 | While a drums track's PLAY page shows, the companion app shall show the name of the key played last, its key, and whether it plays ONE SHOT or NOTE ON, with its mute group and REVERSE when they are set. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY shows the sound played last and a keyboard of the kit |
| R-757 | While a drums track's PLAY page shows the SAMPLE kit, the companion app shall draw the whole take with its slice boundaries, the slice of the key played last lit and each slice's key under it. | #216, ST-96 | A | Approved (owner) | DRUMS PLAY on the SAMPLE kit shows the take and its slices |

**fmini-1's Minimoog engine (ST-70)** (D-086; drafts for the owner: the owner asked for the sounds on 2026-11-21, "So you can
implement all sounds".)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-307 | When an FMini sound plays a note, the firmware shall sound the note within 15 cents of its pitch. | D-086, ST-70 | A | Draft | An FMini sound plays its note in tune and stops when released |
| R-308 | While a track plays an FMini sound, the firmware shall sound at most four of the track's notes at once. | D-086, ST-70 | A | Draft | FMini plays the owner's 66 picks, four notes at most a track |

**ST-92, Bass Something 2 (Draft, work order of 2026-11-23).**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-316 | When a Bass Something 2 sound is chosen, the companion app shall select its matching factory patch. | D-095, ST-92, UC-07 | A | Draft | The Sound Browser selects each picked Bass Something 2 patch |
| R-317 | While a track plays a Bass Something 2 sound, the firmware shall sound at most one of the track's notes at once. | D-095, ST-92, UC-07 | A | Draft | Bass Something 2 plays one voice per track |
| R-318 | When Square Solo plays C4, the firmware shall sound the note within 15 cents of its pitch. | D-095, ST-92, UC-07 | A | Draft | Square Solo plays the selected note and releases it |
| R-319 | When a note is played with Sync Lead selected, the firmware shall sound OberVave Sync Lead. | D-096, ST-72, UC-07 | A | Draft | OberVave Sync Lead sounds when played |
| R-320 | When Shadow Arp is selected, the firmware shall enable the track arpeggiator with the factory settings. | D-097, ST-72, UC-07 | A | Draft | Selecting Shadow Arp enables the track arpeggiator |

**CoralFlower VA (ST-73, Draft)**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-321 | When a note is played with Punch Bass selected, the firmware shall sound CoralFlower Punch Bass. | D-098, ST-73, UC-07 | A | Draft | CoralFlower Punch Bass sounds when played |
| R-322 | When a CoralFlower VA sound is chosen, the companion app shall select its matching factory patch. | D-098, ST-73, UC-07 | A | Draft | The Sound Browser selects each picked CoralFlower VA patch |

**FMini factory arpeggios (ST-77, Draft)**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-323 | When a chosen FMini patch has its factory arpeggiator enabled, the companion app shall play that pattern using the track's arpeggiator. | D-099, ST-77, UC-07 | A | Draft | FMini Pluck Arp plays through the track arpeggiator |

**Softer game sounds (ST-93, Draft)**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-324 | When Unicorn Jump plays the first three notes of Twinkle Twinkle in Listen mode, the companion app shall keep the mix peak at or below −10 dBFS. | D-100, UC-18, ST-93 | A | Draft | In Unicorn Jump PLAY runs the song by itself, each fence's key lit as its note sounds |
| R-325 | When the Night Train whistles and plays the first note of Funiculì with music off, the companion app shall keep the mix peak at or below −20 dBFS. | D-100, UC-18, ST-93 | A | Draft | K3 changes the train's song to Funiculì, funiculà |

**Clean Punch (ST-94, Draft).**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-326 | When Clean Punch plays C3, the firmware shall sound the note within 15 cents of its pitch. | D-101, ST-94, UC-07 | A | Draft | Clean Punch plays low notes in tune and releases them |
| R-327 | When a Clean Punch note is released, the firmware shall return its output to silence within 400 milliseconds. | D-101, ST-94, UC-07 | A | Draft | Clean Punch plays low notes in tune and releases them |

**Sub Bass and Bass Guitar after r10.groove (#209, Draft).**

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-804 | When Sub Bass plays C3, the firmware shall sound the note within 15 cents of its pitch. | D-288, #209, UC-07 | A | Approved (owner) | Sub Bass plays low notes in tune and releases them |
| R-805 | When a Sub Bass note is released, the firmware shall return its output to silence within 400 milliseconds. | D-288, #209, UC-07 | A | Approved (owner) | Sub Bass plays low notes in tune and releases them |
| R-806 | When Bass Guitar plays C3, the firmware shall sound the note within 15 cents of its pitch. | D-288, #209, UC-07 | A | Approved (owner) | Bass Guitar plays low notes in tune and releases them |
| R-807 | When a Bass Guitar note is released, the firmware shall return its output to silence within 400 milliseconds. | D-288, #209, UC-07 | A | Approved (owner) | Bass Guitar plays low notes in tune and releases them |

**The Grain engine (#142, Draft).** (D-300; the owner, 2026-12-19: "the idea is the presets and at least a couple of melodic samples that we can ship to get the people started", each Grain sound with its own sample, a simple animation, no SOURCE knob; the lab: Sound Edit lab, engine Grain.) Why: a sample turned into pads, textures and voices that move; the first sounds work before anything is recorded. Studio only (Learn has no room for the samples). Putting a MY KIT slice to GRAIN and saving it with a USER sound are the next story.

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-818 | When a key plays a Grain sound, the firmware shall sound the note as overlapping grains read from the sound's sample. | D-300, #142, UC-07 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-819 | When a key plays a Grain sound, the firmware shall shift its grains' pitch by the key's interval from C4. | D-300, #142, UC-07 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-820 | While a Grain note is held, the firmware shall sound no more than four of its grains at once. | D-300, #142 | A | Draft | A Grain sound plays its sample as grains, at the key's pitch |
| R-821 | When a factory Grain sound is chosen, the firmware shall play the factory sample that sound names. | D-300, #142, UC-07 | A | Draft | Each Grain sound brings its own sample |
| R-822 | When Init Grain is chosen, the firmware shall keep the track's Grain sample. | D-300, #142, UC-07 | A | Draft | Each Grain sound brings its own sample |
| R-823 | When a factory Grain sample plays, the firmware shall move it by the semitones that bring its strongest pitch class to the key's. | D-300, #142, UC-07 | A | Draft | Each Grain sound brings its own sample |
| R-824 | While the firmware is Learn, the companion app shall list no Grain sound. | D-300, D-251, #142 | A | Draft | Learn lists no Grain sound |
| R-825 | While the GRAIN page shows, the companion app shall draw the sample's outline with the grain window at POSITION, as wide as SIZE is of the sample. | D-300, #142 | A | Draft | The GRAIN and MOTION pages draw the sample and the grain window |
| R-826 | While the MOTION page shows, the companion app shall draw the path SCAN moves the grains along and the band SCATTER spreads them over. | D-300, #142 | A | Draft | The GRAIN and MOTION pages draw the sample and the grain window |
| R-827 | While a Grain note sounds and its GRAIN or MOTION page shows, the companion app shall draw each grain sounding where it reads, as tall as its envelope. | D-300, #142 | A | Draft | The grains move over the sample while a note sounds |
| R-828 | While a Grain note sounds and its GRAIN or MOTION page shows, the companion app shall draw a ring over each grain that sounds an octave up. | D-300, #142 | A | Draft | The grains move over the sample while a note sounds |
| R-844 | While PUT shows in the sampler of Studio, when K4 turns, the companion app shall choose one, each or GRAIN. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-845 | While PUT is GRAIN, when G5 is pressed twice, the companion app shall put the slice chosen on G5 of the MY KIT chosen. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-846 | When PUT GRAIN stores a slice on a MY KIT's G5, the firmware shall play that slice on the tracks whose sound is a Grain sound. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-847 | While a track's Grain sample is its sound's own, the firmware shall play the factory sample its Grain sound names. | D-303, #286, UC-07 | A | Approved (owner) | The GRAIN and MOTION pages draw the sample and the grain window |
| R-848 | While the GRAIN page shows, the companion app shall name the sample Grain plays, the MY KIT and its key or the factory sample's name, over the outline's top right. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-849 | While Grain's SAMPLE page shows, when K1 turns, the companion app shall choose the track's Grain sample among the factory samples and the MY KITs holding a slice. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |
| R-850 | While Grain's SAMPLE page shows a MY KIT, when K2 turns, the companion app shall choose the key of that MY KIT whose slice Grain plays, among the keys holding one. | D-303, #286, UC-07 | A | Approved (owner) | A slice put on G5 with PUT GRAIN is what Grain plays |

**FM-106's Juno-106 engine (ST-71b)** (D-090; drafts for the owner, from "Let's go with the other engines!", 2026-11-22.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-312 | When a Juno-106 sound plays a note, the firmware shall sound the note within 15 cents of its pitch. | D-090, ST-71b | A | Draft | A Juno-106 sound plays its note in tune and stops when released |
| R-313 | While a track plays a Juno-106 sound, the firmware shall sound at most five of the track's notes at once. | D-090, ST-71b | A | Draft | The Juno-106 plays the owner's 28 picks, five notes at most a track |

**The effects bus (ST-69)** (D-093; drafts for the owner, from "implement ... the fx in our fx so they sound the same", 2026-11-22.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-314 | When a track sends to the delay, the firmware shall repeat the track's sound after the delay's time. | D-093, ST-69 | A | Draft | The effects bus delays, drives and choruses a track's sound by its sends, and ends |
| R-315 | When an FMini sound is chosen for a track, the firmware shall set the track's effect sends from the sound's patch. | D-093, ST-69 | A | Draft | An FMini sound plays its note in tune and stops when released |
| R-328 | When DELAY TONE is lowered, the firmware shall soften a short impulse in the delayed signal. | D-102, ST-69, UC-07 | A | Draft | Delay tone softens the echo |
| R-329 | When FX is tapped on a synth track's playing page, the companion app shall show the PERFORM page. | D-072, ST-69, UC-07 | A | Draft | FX opens a live performance page and delay |
| R-330 | While DELAY shows, when K3 is turned, the companion app shall change the selected track's delay send. | D-072, ST-69, UC-07 | A | Draft | FX opens a live performance page and delay |
| R-331 | When room pre-delay is set to 100 ms, the firmware shall delay the wet signal by an additional 100 ms. | D-103, ST-69, UC-07 | A | Draft | Room pre-delay delays only the wet onset |
| R-332 | While REVERB shows, when K2 is turned, the companion app shall change the selected track's reverb send. | D-072, ST-69, UC-07 | A | Draft | FX opens a live reverb page |
| R-333 | While DIRT MIX is zero, the firmware shall pass the track's samples through the dirt processor unchanged. | D-104, ST-69, UC-07 | A | Draft | Dirt crushes on one track with a dry bypass |
| R-334 | While DIRT shows, when K2 is turned, the companion app shall change crush for the selected track. | D-072, ST-69, UC-07 | A | Draft | FX opens the track dirt page |
| R-335 | While PERFORM shows, when SELECT is turned, the companion app shall move to the next or previous performance pair. | D-072, ST-69, UC-07 | A | Draft | PERFORM switches live effect pairs |
| R-336 | While a DUB performance overlay is applied, the firmware shall retain the base delay settings. | D-105, ST-69, UC-07 | A | Draft | Performance pairs preserve the track settings |
| R-540 | When DUB Y changes during a sustained tone, the firmware shall slew the delay position across audio samples. | D-166, ST-69, UC-07 | A | Draft | DUB time sweeps continuously during a held tone |
| R-541 | When WAH or SPACE crosses its bypass threshold during a sustained tone, the firmware shall crossfade its processed output with the dry signal. | D-162, ST-69, UC-07 | A | Draft | PERFORM bypass transitions stay continuous |
| R-337 | When WAH is set near 1 kHz, the firmware shall attenuate a 100 Hz test tone more than a 1 kHz tone. | D-106, ST-69, UC-07 | A | Draft | WAH emphasizes its sweep band |
| R-338 | While the DUB pair shows, when SELECT is turned one step back, the companion app shall show WAH. | D-072, ST-69, UC-07 | A | Draft | PERFORM opens WAH one step before DUB |
| R-339 | While WOBBLE DEPTH is above minimum, the firmware shall sweep the track's low-pass cutoff at the selected SPEED. | D-107, ST-69, UC-07 | A | Draft | Wobble sweeps cutoff on one track |
| R-340 | While WOBBLE DEPTH is zero, the firmware shall pass the track's samples through the Wobble overlay unchanged. | D-107, ST-69, UC-07 | A | Draft | Wobble sweeps cutoff on one track |
| R-341 | While the PERFORM DIRT pair shows, when SELECT is turned one step forward, the companion app shall show WOBBLE. | D-072, ST-69, UC-07 | A | Draft | PERFORM opens WOBBLE after DIRT |
| R-342 | When an FMini sound's cutoff is edited during a held note, the firmware shall apply the edited cutoff to that note. | D-108, ST-69, UC-07 | A | Draft | FMini cutoff edits affect a held note |
| R-343 | While PERFORM FILTER shows for an FMini sound, when K3 or K4 is turned, the companion app shall adjust the sound's cutoff or resonance respectively. | D-072, ST-69, UC-07 | A | Draft | PERFORM FILTER edits the current FMini sound |
| R-344 | While an FMini track is on its playing page, when EDIT is tapped, the companion app shall show OSC. | D-072, ST-46, UC-07 | A | Draft | EDIT opens the native FMini oscillator and filter |
| R-345 | While the FMini FILTER page shows, when K1 is turned, the companion app shall update the same cutoff shown by PERFORM FILTER. | D-110, ST-46, UC-07 | A | Draft | EDIT opens the native FMini oscillator and filter |
| R-346 | While an FMini oscillator sounds, when its waveform is edited, the firmware shall apply the waveform to the held note. | D-110, ST-46, UC-07 | A | Draft | FMini oscillator edits affect a held note |
| R-347 | When ENV is pressed from F.ENV on a Producer sound track, the companion app shall show A.ENV. | D-072, ST-46, UC-07 | A | Draft | ENV opens the native FMini contours |
| R-348 | When the release of an FMini amp envelope is edited, the firmware shall apply its selected time to the note's release. | D-111, ST-46, UC-07 | A | Draft | FMini envelope edits change the amp release |
| R-349 | While VOICE shows for a supported sound, when K4 is turned, the companion app shall change the track's pitch bend range. | D-112, ST-46, UC-07 | A | Draft | VOICE changes the track bend range |
| R-350 | While a supported track's bend range is 12 semitones, when pitch bend reaches its upper endpoint, the firmware shall raise the sounding note by one octave. | D-112, ST-46, UC-07 | A | Draft | VOICE changes the track bend range |
| R-351 | When LFO is pressed on a Producer sound track, the companion app shall open LFO. | D-072, ST-46, UC-07 | A | Draft | LFO opens the editable FMini modulation |
| R-352 | While a note is held on an FMini track, when the LFO adds volume modulation, the firmware shall vary the note's level. | D-113, ST-46, UC-07 | A | Draft | FMini LFO changes a held sound |
| R-353 | While an FMini MOD route targets cutoff with negative amount, when the modulation wheel is raised, the companion app shall lower the active cutoff. | D-114, ST-46, UC-07 | A | Draft | MOD applies a signed cutoff route |
| R-354 | While the modulation wheel offsets the track's effects, the firmware shall retain the base effect sends. | D-114, ST-46, UC-07 | A | Draft | Wheel offsets preserve base FX sends |
| R-355 | While FMini FILTER shows, the companion app shall display the selected track's live spectrum. | D-115, ST-46, UC-07 | A | Draft | FILTER shows the FMini spectrum while playing |
| R-356 | While a C4 sine sounds on the selected FMini track, the firmware shall report the largest spectrum value in the band nearest its fundamental. | D-115, ST-46, UC-07 | A | Draft | Spectrum measures the selected FMini track |
| R-357 | While an FMini note sounds on the selected track, the companion app shall display its envelope marker on the selected envelope page. | D-116, ST-46, UC-07 | A | Draft | Sound Edit plots the sounding note's markers |
| R-358 | While an FMini note is releasing, the firmware shall report the falling envelope level. | D-116, ST-46, UC-07 | A | Draft | FMini motion reports live contour and phase |
| R-359 | While EDIT FILTER shows on a Juno-106 track, when K1 is turned, the companion app shall change the same cutoff shown on PERFORM FILTER. | D-117, ST-46, UC-07 | A | Draft | Juno EDIT FILTER shares the active cutoff |
| R-360 | While a selected Juno-106 note sounds, the firmware shall publish its energy in the selected track spectrum. | D-117, ST-46, UC-07 | A | Draft | Juno native filter edits affect a held note |
| R-361 | While ENV shows on a Juno-106 track, when an envelope knob is turned, the companion app shall edit the native ADSR shared by the filter and amplifier. | D-118, ST-46, UC-07 | A | Draft | Juno edits its shared ADSR on one ENV page |
| R-362 | While the selected Juno-106 voice is releasing, the firmware shall report its native envelope level. | D-118, ST-46, UC-07 | A | Draft | Juno reports its shared native envelope |
| R-520 | While Sound Edit is open for a pitched track, when SAVE is pressed, the Companion app shall show the preset save options with Cancel selected. | D-119, UC-07 | A | Approved (owner) | Sound Edit opens the preset save panel |
| R-521 | When a modified INIT sound is saved as a user preset, the Companion app shall restore the edited sound when its user preset is selected after restart. | D-119, D-150, UC-07 | A | Approved (owner) | An edited INIT patch can be saved as a user preset |
| R-814 | When Overwrite is confirmed for a USER sound, the Companion app shall keep the edited sound in place of the saved one. | D-119, #9, UC-07 | A | Approved (owner) | Overwrite keeps the new edit in the USER sound |
| R-815 | When Cancel is confirmed in the preset save options, the Companion app shall leave the saved USER sounds unchanged. | D-119, #9, UC-07 | A | Approved (owner) | Cancel leaves the saved USER sound as it was |
| R-524 | When Init VA is selected from the INIT group, the companion app shall load the VA starting patch. | D-150, UC-07 | A | Draft | Init VA sounds from the INIT group |
| R-813 | When an Init sound is chosen again in PRESETS, the companion app shall load that sound's starting values. | D-150, #10, UC-07 | A | Approved (owner) | Choosing an Init sound again brings back its starting values |
| R-525 | While a factory preset label is visible in the Sound Browser or Sound Edit, the companion app shall display it in title case with established acronyms capitalized. | ST-46, UC-07 | A | Draft | Factory preset labels use title case |
| R-526 | While FILTER is open for a VA preset, when a filter knob is turned, the companion app shall edit that knob's native VA parameter. | ST-46, UC-07 | A | Draft | Init VA opens the native filter |
| R-527 | While A.ENV or F.ENV is open for a VA preset, when a knob is turned, the companion app shall adjust the corresponding native envelope stage. | ST-46, UC-07 | A | Draft | Init VA has independent amplifier and filter envelopes |

**The Sound Browser (ST-68)** (D-087; drafts for the owner, from the Sound Browser Lab approved on 2026-11-21.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-309 | When PRESETS is turned on a synth track's page, the companion app shall show the sound list on the group of the track's sound. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |
| R-310 | While the sound list shows, when K1 is turned, the companion app shall choose the next group's sound. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |
| R-311 | When 2 s pass with no turn and no key held, the companion app shall close the sound list. | D-087, ST-68 | A | Draft | PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after |

**ARP on every track (ST-77, ST-78)** (D-088; approved by the owner on 2026-11-19, from the Arp Lab.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-302 | When ARP is tapped, the companion app shall switch the track's arpeggiator on or off. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-303 | When ARP is tapped twice within 350 ms, the companion app shall switch latch on or off. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-304 | While ARP is on, the companion app shall play the notes held in the order K1 MODE sets, at K2 RATE, over K3 OCTAVES, with K4 GATE, in the rhythm SELECT chooses. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-305 | While ARP is on the DRUMS track, the companion app shall repeat the sound held at K2 RATE with the velocity K1 RAMP sets and the pitch K3 PITCH sets. | D-088, ST-78 | A | Approved (owner) | ARP on the drums repeats a hat at the rate |
| R-306 | While the ARP page shows, when SELECT turns, the companion app shall show the numbered list of rhythms, each drawn as its 16 steps with their accents, notes, ghosts and rests. | D-088, ST-77 | A | Approved (owner) | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-456 | When ARP is held for 500 ms, the companion app shall show the arpeggiator's settings. | D-141, ST-77 | A | Draft | ARP plays the notes held up in 16ths, and latch keeps it going |
| R-457 | While ARP is on a melodic track, the companion app shall sound the notes its page plays only through the arpeggiator. | D-141, ST-77 | A | Draft | With ARP on, the page plays the notes and only the ARP sounds them |
| R-523 | When a player records with ARP on, the companion app shall store the generated notes in the armed track. | D-141, ST-77 | A | Approved (owner) | ARP notes stay in the loop when ARP is turned off |

**The song kept over power-off (ST-89)** (D-085; approved by the owner on 2026-11-19, where it lives on 2026-11-20 in Decision #115.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-297 | When the FM-1 is switched on, the companion app shall load the song it held when it was switched off. | D-085, ST-89 | A | Approved (owner) | The song is there after a power-off |

**The drum map v2** (story ST-95; D-121, D-122.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-363 | The companion app shall play the 12 drum sounds AUTO and IDEAS use on the keys F3 to E4 of each kit, in the drum map's order: F3 kick, F#3 hat, G3 snare, G#3 open hat, A3 clap, A#3 shaker, B3 rim, C4 tom 1, C#4 ghost, D4 tom 2, D#4 perc, E4 tom 3. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-364 | When a key from F3 to E4 is played on a drums track, the companion app shall show the key's drum map role. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-365 | When a key from F4 to G5 is played on a drums track, the companion app shall show the name of its sound. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |
| R-366 | While a drums track plays AUTO or IDEAS, the companion app shall play each drum part on its drum map key. | D-121, ST-95 | A | Approved (owner) | The drum map puts AUTO's sounds on the first octave |

**The DRUMS track's PLAY knobs and EDIT pages** (story ST-96, first part; D-121, D-124.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-367 | While a drums track's PLAY page shows, when K1 turns, the companion app shall change the level of the key played last. | D-121, replaces R-129, ST-96 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-720 | While a drums track's PLAY page shows, when K2 turns, the companion app shall change the tuning of the key played last. | D-265, replaces R-368 | A | Approved (owner) | DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does |
| R-721 | When TUNE turns on a drums key, the companion app shall tune that key from 24 semitones down to 24 semitones up. | D-265 | A | Approved (owner) | A synthesized drum tunes two octaves each way, as a drum machine does |
| R-722 | When a synthesized drum sound with a tone is tuned, the firmware shall move its tone by the whole tuning and its noise by half of it. | D-265 | A | Approved (owner) | A synthesized drum tunes two octaves each way, as a drum machine does |
| R-723 | When a synthesized drum sound is tuned down, the firmware shall lengthen its decay by a factor that doubles at 24 semitones down. | D-265 | H | Approved (owner) | Tuned drums sound like a drum machine's on the FM-1 |
| R-724 | When a noise drum sound is tuned down, the firmware shall darken it with a low-pass filter that falls with the tuning. | D-265 | H | Approved (owner) | Tuned drums sound like a drum machine's on the FM-1 |
| R-378 | When EDIT is tapped on a drums track, the companion app shall show the KIT, SOUND, TRIM and PAD FX pages in turn. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-379 | While EDIT KIT shows, when PRESETS turns, the companion app shall give the key played last the next sound of the list of the kits' sounds. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-381 | When a key gets a new sound, the companion app shall set that key's settings to their defaults. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-382 | While EDIT KIT shows, when K2 turns, the companion app shall set how much the key's level follows the velocity, from fixed to 10. | D-121, ST-96 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-384 | While EDIT SOUND shows, when a knob turns, the companion app shall leave the key silent. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-385 | While EDIT SOUND shows, when SELECT turns, the companion app shall set the key's mute group to off, A, B, C or D. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-386 | When a key of a mute group sounds, the companion app shall stop the other keys of that group within 10 ms. | D-121, ST-96 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-371 | While REC records with a GRID set, the companion app shall record each note at the nearest position of that grid. | D-121, replaces R-140 and R-141, ST-96 | A | Approved (owner) | GRID places notes as they are recorded, and FEEL moves them afterwards |
| R-372 | While a track's FEEL is set, the companion app shall move each recorded note that lies on an off-sixteenth by that feel's swing. | D-121, replaces R-142, ST-96 | A | Approved (owner) | GRID places notes as they are recorded, and FEEL moves them afterwards |
| R-374 | While REC is on and the song plays, when EDIT and a key are held, the companion app shall remove that key's notes of the track as the playhead passes them. | D-121, replaces R-146, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-375 | If EDIT and a key are held while REC is off, then the companion app shall show that erasing needs REC on. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-376 | When SAVE is tapped once on a page where holding it undoes, the companion app shall show HOLD: UNDO. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-377 | When SAVE is tapped twice within 400 ms after an undo, the companion app shall redo the change undone. | D-121, ST-96 | A | Approved (owner) | Erasing needs REC on, and SAVE undoes and redoes |
| R-389 | When SAVE is held on the save panel, the companion app shall store the kit's keys in the MY KIT K1 chose. | D-121, ST-96 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-392 | When FX is tapped on a drums track, the companion app shall show the PUNCH, COLOR and SPACE pages in turn. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-393 | While FX PUNCH shows, the companion app shall set the compressor amount, its speed, the clipper amount and its shape with K1, K2, K3 and K4. | D-121, replaces R-136, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-394 | While FX COLOR shows, the companion app shall set the tape, lofi, drive and crush amounts with K1, K2, K3 and K4. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-395 | While FX SPACE shows, the companion app shall set the delay time, the delay feedback, the reverb type and the reverb size with K1, K2, K3 and K4. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-396 | While EDIT PAD FX shows, the companion app shall set the key's sends to PUNCH, COLOR, DELAY and REVERB with K1, K2, K3 and K4. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-397 | The firmware shall run each of a drums track's four effects once, fed by the sends of its keys. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-398 | While an effect's amounts are 0 on FX, the companion app shall show that effect as off on EDIT PAD FX. | D-121, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-399 | While a drums track sends to its four effects with eight keys sounding, the firmware shall keep the audio work under 80 % of the CPU. | D-121, D-091, ST-97 | A | Approved (owner) | The kit's effects run once, and each pad sends to them |
| R-808 | When a sample is put on a drums key, the companion app shall set that key's PUNCH send to 0. | D-294, #172, ST-97 | A | Approved (owner) | A sample starts without PUNCH and a kit sound with it |
| R-809 | When SELECT turns while EDIT PAD FX shows, the companion app shall switch the page between the sends of the key played last and the sends of the track's keys together. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-810 | While EDIT PAD FX shows the track's keys together, the companion app shall move the send of K1, K2, K3 or K4 on each key of the track by the knob's turn, each send held between 0 and 10. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-811 | While EDIT PAD FX shows the track's keys together, the companion app shall show each send's lowest and highest value over the track's keys. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX ALL KEYS moves a send on every key by the same amount |
| R-812 | When EDIT is left, the companion app shall show the key played last the next time EDIT PAD FX shows. | D-294, #172, ST-97 | A | Approved (owner) | PAD FX shows the key again when EDIT is left |
| R-400 | While the FM-1 is connected by USB, the firmware shall send the FM-1's stereo output to the USB host as audio. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-401 | While the FM-1 is connected by USB, the firmware shall receive the USB host's audio as the input. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-402 | While GLO USB AUDIO's MONITOR is when sampling, the firmware shall play the input through the FM-1 only while TAKE or CHOP shows. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-403 | While GLO USB AUDIO's MONITOR is on, the firmware shall play the input through the FM-1. | D-121, ST-98 | H | Approved (owner) | The FM-1 is a USB audio device both ways |
| R-404 | While GLO USB AUDIO shows, when K3 turns, the companion app shall set the input level from -12 dB to +24 dB. | D-121, ST-98 | A | Approved (owner) | GLO USB AUDIO shows the input's monitor and level, and the FM-1 is recorded over USB |
| R-405 | When LFO is tapped on a drums track, the companion app shall show the TAKE and CHOP pages in turn. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-406 | While TAKE shows and no take records, the companion app shall draw the input's level with its peak and two marks, at -6 dBFS and -1 dBFS. | D-121, ST-99, D-204 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-407 | While TAKE shows with START on sound, when REC is tapped, the companion app shall start recording when the input passes -34 dBFS. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-462 | While TAKE shows, the companion app shall set the input's level with K1 and START with K2. | D-143, ST-99 | A | Approved (owner) | TAKE's knobs are the first two: K1 the input's level, K2 START |
| R-408 | While a take records, when REC is tapped, the companion app shall stop recording. | D-121, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-409 | When a take reaches 9.6 s, the companion app shall stop recording. | D-121, D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-410 | If REC is tapped on TAKE while the SAMPLE kit has been played or chopped, then the companion app shall ask before replacing its take. | D-121, D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-411 | The firmware shall record a take into the SAMPLE kit's flash as 4-bit IMA ADPCM at 22050 Hz. | D-121, D-132, ST-99 | I | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-448 | When a take ends, the companion app shall put the whole take on F3 of the SAMPLE kit as one slice. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-449 | When a take ends, the companion app shall set CHOP's SLICES to 1. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-450 | While the SAMPLE kit is the drums track's kit, the companion app shall play the take's slices on the keys from F3 up, in order. | D-132, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-451 | The companion app shall keep the SAMPLE kit's take and its slices over power-off. | D-132, ST-99 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-441 | When a take with one pitch is recorded, the companion app shall show its note and its cents from that note. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-442 | When a take of 1.5 s or more without one pitch is recorded, the companion app shall show its key when one of the 24 keys fits it. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-443 | When a take of 1.5 s or more without one pitch is recorded, the companion app shall show its tempo when one from 70 BPM to 180 BPM fits it. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-444 | While TAKE shows a key, when SELECT turns, the companion app shall ask to make it the song's key. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-445 | While EDIT SOUND shows a pitched sound, when K1 turns, the companion app shall tune it to the nearest note first and then a semitone a step. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-446 | While FIT is speed, when a slice is put on a key, the companion app shall tune that key so the take's tempo matches the song's. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-447 | While FIT is slices, when each slice is put on keys, the companion app shall offer to write the take's first bar as notes at the song's tempo. | D-121, ST-101 | A | Approved (owner) | A take shows its note, key and tempo, and fits the song |
| R-412 | While CHOP shows, when K4 turns, the companion app shall cut the take into 1, 2, 4, 8 or 16 equal slices or at its hits. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-413 | While CHOP shows, when a key is played, the companion app shall play the slice whose number the key's position gives. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-414 | While CHOP shows, when SELECT turns, the companion app shall choose the next slice and play it. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-415 | While CHOP shows, when OCT+ is pressed, the companion app shall split the slice chosen at the play line, or in its middle while it is silent. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-416 | While CHOP shows, when OCT- is pressed, the companion app shall join the slice chosen to the slice before it. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-417 | The companion app shall cut a take into 27 slices at most. | D-121, ST-99 | A | Approved (owner) | CHOP cuts the take, splits and joins slices, and the keys play them |
| R-418 | While CHOP shows, when REC is tapped, the companion app shall switch the put mode on or off. | D-121, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-419 | While CHOP's put mode is on, when a key is pressed twice, the companion app shall copy the slice chosen onto that key of the MY KIT that K1 chose. | D-121, D-132, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-420 | While CHOP's put mode is on, when a key is pressed, the companion app shall show the key and play what that key of the MY KIT has now. | D-121, ST-99, D-214 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-421 | While CHOP's put mode is on with K4 PUT on each, when a key is pressed twice, the companion app shall copy each slice onto the keys from that key up of the MY KIT that K1 chose. | D-121, D-132, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-423 | If a slice would take a MY KIT past 7 s of sound, then the companion app shall keep the kit as it was and show that it is full. | D-121, ST-99 | A | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-424 | The firmware shall keep MY KIT 1 (7 s), MY KIT 2 (7 s) and the SAMPLE kit (9.6 s) in the flash from 0x9F000 to 0xE0000. | D-121, D-132, ST-99 | I | Approved (owner) | A slice goes on a key of MY KIT 1 or 2 with two presses |
| R-426 | While EDIT SOUND shows a sample, the companion app shall limit its GAIN to the gain that brings its peak to 0 dBFS. | D-121, ST-99, D-215 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |
| R-427 | While a sample's take is gone, the companion app shall limit its START and END to the part kept. | D-121, ST-99 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |
| R-428 | When ENV is pressed on a drums track page, the companion app shall show NOTES for the key played last. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-429 | While NOTES or CHORDS shows, when ENV is pressed, the companion app shall show the other of the two. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-430 | While NOTES shows 16 LEVELS on velocity, the companion app shall play the key's sound on the 16 white keys from 6 % to 100 % of its level. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-431 | While NOTES shows 16 LEVELS on tune, the companion app shall play the key's sound on the 16 white keys from 7 semitones down to 8 semitones up. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-432 | While NOTES shows FREE or KEY, the companion app shall play the key's sound at each key's own note. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-433 | While NOTES shows KEY, the companion app shall light the keys of the song's scale and its tonic in full. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-434 | While NOTES shows WHITES, the companion app shall play the song's scale on the white keys from its tonic. | D-121, ST-100 | A | Approved (owner) | ENV plays a pad on 16 levels, or as notes in the song's scale |
| R-435 | While CHORDS shows, when a white key is played, the companion app shall play the song key's chord on that key's letter with the key's sound. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-436 | While CHORDS shows and a black key is held, the companion app shall add that black key's colour to the chords played. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-437 | While CHORDS shows, when F5 is played, the companion app shall play the progression's next chord. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-438 | While CHORDS shows, when G5 is played, the companion app shall play the last chord again. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-439 | While CHORDS shows, when F#5 is played, the companion app shall keep the colour held on the chords played. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-440 | While REC records on NOTES or CHORDS, the companion app shall record each note on the drums track with its pitch. | D-121, ST-100 | A | Approved (owner) | ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads |
| R-452 | When SAVE is held on an EDIT page of a drums track, the companion app shall show MY KIT 1 and 2 to save the kit to. | D-132, replaces R-388, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-453 | The companion app shall keep MY KIT 1 and 2 over power-off. | D-132, replaces R-390, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-454 | When PRESETS turns on a drums track's PLAY page, the companion app shall step through the built-in kits, then MY KIT 1, MY KIT 2 and SAMPLE. | D-132, replaces R-391, ST-99 | A | Approved (owner) | A kit is saved as MY KIT 1 or 2, and SAMPLE follows them |
| R-464 | While a producer track's page shows, when GLO is tapped, the companion app shall show the mixer page. | UC-23, ST-102, D-182 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-465 | While the mixer page shows, when GLO is tapped, the companion app shall show the song page. | UC-23, ST-102, D-182, replaces R-096 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-466 | While the song page shows, when GLO is tapped, the companion app shall show the mixer page. | UC-23, ST-102, D-182, replaces R-096 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-467 | While the mixer page shows, when HOME is tapped, the companion app shall show the page of the track ALGORITHM picked. | UC-23, ST-102, D-182 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-468 | When the mixer page opens from a track's page, the companion app shall show its VOLUMES view with that track picked. | UC-23, ST-102, D-182, D-217 | A | Approved (owner) | GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track |
| R-469 | While the mixer page shows, when SCL is tapped, the companion app shall show the next of the VOLUMES, TRACK and CUSTOM views. | UC-23, ST-102, D-182, D-217 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-470 | While the mixer page shows without EDIT held, when ALGORITHM turns, the companion app shall pick the next or previous of the four tracks. | UC-23, ST-102, D-182 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-509 | While the TRACK view shows, when K1, K2 or K3 turns, the companion app shall change the picked track's volume, reverb send or delay send. | UC-23, ST-103, D-190, replaces R-471 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-472 | While the VOLUMES view shows, when K1, K2, K3 or K4 turns, the companion app shall change the volume of CHORDS, BASS, MELODY or DRUMS. | UC-23, ST-102, D-182 | A | Approved (owner) | SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view |
| R-473 | While the CUSTOM view shows without EDIT held, when a knob turns, the companion app shall change the parameter assigned to that knob on the track assigned to it. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-474 | While the CUSTOM view shows with EDIT held, when a knob turns, the companion app shall step that knob's parameter through VOLUME, REVERB, DELAY, CHORUS and DRIVE. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-475 | While the CUSTOM view shows with EDIT held, when ALGORITHM turns, the companion app shall change the track of the knob turned last. | UC-23, ST-102, D-182 | A | Approved (owner) | In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track |
| R-476 | When a track's volume turns one click, the companion app shall change it by 1 dB within OFF to +6 dB, with OFF one click below -40 dB. | UC-23, ST-102, D-183 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-477 | When a track's volume changes, the companion app shall change the level of the notes that track is sounding within 20 ms. | UC-23, ST-102, D-183 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-478 | While the mixer page shows, the companion app shall show on each track's strip its volume in dB and the level it plays at, updated at least 10 times a second. | UC-23, ST-102, D-187 | A | Approved (owner) | A track's volume moves 1 dB a click down to OFF and changes the notes already sounding |
| R-816 | While the mixer keys are set, when F3, B3, E4 or A4 is tapped, the companion app shall switch the mute of CHORDS, BASS, MELODY or DRUMS. | UC-23, #247, D-185 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-817 | While the mixer keys are set, when G3, C4, F4 or B4 is tapped, the companion app shall switch the solo of CHORDS, BASS, MELODY or DRUMS. | UC-23, #247, D-185 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-481 | While the mixer keys are set, when a mute or solo key held for 400 ms or more is released, the companion app shall set that mute or solo back to what it was before the key was pressed. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-482 | While a track is solo, the companion app shall silence each track that is not solo. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-483 | While a muted track is solo, the companion app shall sound that track. | UC-23, ST-102, D-184 | A | Approved (owner) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-484 | While the mixer keys are set, the companion app shall light each mute key at ON while its track is unmuted and at DIM while it is muted. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-485 | While the mixer keys are set, the companion app shall light each solo key at DIM while its track is not solo and at ON while it is solo. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-486 | While the mixer keys are set, the companion app shall switch off the lights of the 19 keys other than the eight mixer keys. | UC-23, ST-102, D-185 | A | Approved (owner) | On the mixer keys only the eight mixer keys are lit, ON or DIM |
| R-487 | While the mixer page shows, when SELECT turns, the companion app shall switch the keys between the mixer keys and the play keys. | UC-23, ST-102, D-182 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-488 | While the play keys are set, when a key is played, the companion app shall play it on the picked track as that track's page plays it. | UC-23, ST-102, D-182 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-489 | While the play keys are set and REC records, the companion app shall record what the keys play onto the picked track. | UC-23, ST-102, D-182 | A | Approved (owner) | SELECT gives the keys to the picked track, and REC records what they play |
| R-490 | When a song is saved, the companion app shall store each track's volume, its sends and CUSTOM's four assignments with it. | UC-23, ST-102, D-186 | A | Approved (owner) | The mix is kept with the song, and the mutes and solos are not |
| R-491 | When a song is loaded, the companion app shall start it with no track muted or solo. | UC-23, ST-102, D-186 | A | Approved (owner) | The mix is kept with the song, and the mutes and solos are not |
| R-492 | When GLO is held on the mixer page, the companion app shall show the mixer's help with the eight mixer keys drawn. | UC-23, ST-102, D-182, R-461 | A | Approved (owner) | GLO held on MIX shows its help with the eight mixer keys |
| R-493 | When a track's volume, mute or solo changes, the companion app shall ramp the track to its new level over 5 ms to 20 ms. | UC-23, ST-102, D-183 | H | Approved (owner) | Volume, mute and solo changes ramp without a click on a real FM-1 |
| R-501 | While TRACKS asks whether to change the template of a track with notes, when that track's knob turns, the companion app shall show the next or previous template in the question. | D-188, #86 | A | Approved (owner) | On TRACKS, a track with notes can be turned past the next template before SAVE |
| R-494 | While the TRACK view shows, when K4 turns, the companion app shall pan the picked track by 2 steps a click within L50 to R50. | UC-23, ST-103, D-182, D-190 | A | Approved (owner) | K4 pans the picked track, and the strip shows where |
| R-495 | While the mixer page shows, the companion app shall show each track's pan on its strip as L, C or R and the steps. | UC-23, ST-103, D-190 | A | Approved (owner) | K4 pans the picked track, and the strip shows where |
| R-496 | When a CUSTOM knob is assigned, the companion app shall offer PAN among its parameters. | UC-23, ST-103, D-190 | A | Approved (owner) | In CUSTOM, a knob can be given PAN |
| R-497 | While four tracks play with their sends and pans, the firmware shall keep the audio path within the CPU gate's budget. | UC-23, ST-103, D-190 | A | Approved (owner) | Four panned tracks with their sends stay within the CPU budget |
| R-502 | While the TRACKS page shows and no new song can be undone, when SAVE is held for 500 ms, the companion app shall clear the notes of each track in each sequence. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-503 | When a new song starts, the companion app shall stop the song and make its order sequence 1 alone. | UC-04, ST-105, D-189 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-504 | When a new song starts, the companion app shall keep each track's sound and template, the tempo, the key and the mix. | UC-04, ST-105, D-189 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-505 | While the TRACKS page shows after a new song, when SAVE is held for 500 ms, the companion app shall bring back the notes and the order of the song before it. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | SAVE held again on TRACKS brings the old song back |
| R-506 | While the TRACKS page shows after a new song, the companion app shall keep the song before it as the song kept over power-off. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | Until TRACKS is left, the song before the new one is the one kept |
| R-507 | When the TRACKS page is left after a new song, the companion app shall keep the new song as the song kept over power-off. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | A new song is kept once TRACKS is left |
| R-508 | While the TRACKS page shows, the companion app shall show what SAVE held does there: a new song, or the old one back. | UC-04, ST-105, D-189, D-216 | A | Approved (owner) | On TRACKS, SAVE held starts a new song: the notes go, the sounds stay |
| R-510 | When a song is saved, the companion app shall store each track's pan with it. | UC-23, ST-103, D-190 | A | Approved (owner) | The pans are kept with the song |
| R-614 | While GLO USB AUDIO shows, when K4 turns, the companion app shall set SPEAKER to on or off. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-615 | While SPEAKER is off and a computer records the FM-1 over USB, the firmware shall keep the FM-1's own output silent. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-616 | While a computer records the FM-1 over USB, the firmware shall send it the same audio whether SPEAKER is on or off. | UC-21, ST-108, D-195 | A | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-617 | While the input is monitored, the firmware shall play it at a level that follows MASTER. | UC-21, ST-108, D-195 | A | Approved (owner) | MASTER sets how loud the monitored input is heard |
| R-618 | When a song is saved, the companion app shall store SPEAKER with it. | UC-21, ST-108, D-195 | I | Approved (owner) | SPEAKER off keeps the FM-1 silent while a computer records it |
| R-619 | When a take ends, the firmware shall mute the FM-1's sound until the take is saved. | D-203, #102 | A | Approved (agent) | A take records at once, and is saved with the sound muted after it ends |
| R-621 | When a key of MY KIT 1 or 2 changes on a drums track, the companion app shall keep that change in that MY KIT. | D-205, #117 | A | Approved (owner) | A MY KIT key's change is kept at once, and a kit change asks first on a track with notes |
| R-622 | While a drums track has notes, when PRESETS turns with no key held, the companion app shall ask before it changes the kit. | D-205, #117 | A | Approved (owner) | A MY KIT key's change is kept at once, and a kit change asks first on a track with notes |
| R-623 | When a slice is put on a drum key, the companion app shall name that key SLICE. | D-210, #118 | A | Approved (owner) | A key keeps its role name until a slice is put on it, then it is named SLICE |
| R-624 | When a slice is put on a full MY KIT, the companion app shall ask whether to clear that kit's samples. | D-211, #129 | A | Approved (owner) | A full MY KIT asks to be cleared, and once cleared takes slices again |
| R-625 | When the clear is confirmed, the companion app shall give each key of that MY KIT that held a slice its kit sound. | D-211, #129 | A | Approved (owner) | A full MY KIT asks to be cleared, and once cleared takes slices again |
| R-626 | When a slice is put on a full MY KIT, the companion app shall first free the space of the slices that no key holds. | D-212, #129 | A | Approved (owner) | A slice taken off a MY KIT key gives its space back when the kit needs it |
| R-627 | While CHOP's put mode is on, the companion app shall mark with a dot each key of the chosen MY KIT that holds a slice. | D-214, #114 | A | Approved (owner) | PUT marks your slices and plays the key you select |
| R-628 | While EDIT TRIM shows, the companion app shall set the key's START, END, ATTACK and DECAY with K1, K2, K3 and K4. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-629 | While EDIT SOUND shows, the companion app shall set the key's TUNE, GAIN, REVERSE and PLAY (ONE SHOT or NOTE ON) with K1, K2, K3 and K4. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-630 | While a key plays ONE SHOT with DECAY FROM START, when it sounds, the companion app shall fade it to silence over its DECAY from the end of its ATTACK. | D-215, D-242, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-631 | While a key plays NOTE ON, when it is released, the companion app shall fade it to silence over its DECAY. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-632 | While a key's DECAY is FULL, the companion app shall play it without a fade (ONE SHOT to its END; NOTE ON until it is released). | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-633 | While EDIT SOUND shows, the companion app shall name SELECT's setting MUTE GROUP. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-634 | While EDIT KIT shows, when PRESETS turns, the companion app shall open the drum sound list over the page, for the key played last. | D-215, #121 | A | Approved (owner) | EDIT builds the kit from every sound, grouped by kit |
| R-635 | While EDIT shows a key with a kit sound, the companion app shall show START, END, GAIN and REVERSE as not used. | D-215, #121 | A | Approved (owner) | TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON |
| R-851 | While REVERSE is on for a key holding a sample, the companion app shall draw that key's wave back to front. | #292 | A | Approved (owner) | TRIM shortens a sample and makes it as loud as it goes |
| R-852 | When K3 turns on EDIT TRIM, the companion app shall set the key's ATTACK from 0 ms to 2 s. | #293 | A | Approved (owner) | A key's ATTACK reaches 2 s |
| R-636 | While the drum sound list shows, when K1 turns, the companion app shall go to the next kit, to the sound it was left on. | D-215, #121 | A | Approved (owner) | A held key's PRESETS opens the drum sound list, as the sound browser |
| R-637 | While a drums key is held, when PRESETS turns, the companion app shall open the drum sound list for that key. | D-215, #121 | A | Approved (owner) | A held key's PRESETS opens the drum sound list, as the sound browser |
| R-638 | While a melody track's PLAY page shows HELP Key, the companion app shall light the scale's keys at the half level and its tonic at the full level. | D-240 | A | Approved (owner) | The melody starts on the key's pentatonic |
| R-639 | While a track's SWING on SEQUENCE is 50 %, the companion app shall show SWING as off. | D-241, ST-86 | A | Approved (owner) | SWING reads off when it is straight |
| R-640 | While a key plays ONE SHOT with DECAY FROM END, when it sounds, the companion app shall fade it to silence over its DECAY so that the fade ends where the sound ends. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-641 | While EDIT TRIM shows, when SELECT turns, the companion app shall switch the key's DECAY FROM between END and START. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-642 | When a key gets a new sound, the companion app shall set its DECAY FROM to END. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-643 | The companion app shall step DECAY by 5 ms up to 100 ms, by 25 ms up to 500 ms and by 100 ms up to 3 s, then FULL. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-644 | When a song saved before DECAY FROM loads, the companion app shall give each of its keys the DECAY it was saved with, FROM START. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-645 | While EDIT TRIM shows, the companion app shall draw the key's fade as straight lines from silence at its start: up over ATTACK, full, then down to silence where its DECAY ends. | D-242 | A | Approved (owner) | DECAY FROM END fades a key out where it ends, START from its ATTACK |
| R-646 | While a track plays a Juno-106 sound, when EDIT opens, the companion app shall show the pages DCO, SUB, FILTER, ENV and VOICE, starting on DCO. | D-243, ST-46 | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-647 | While EDIT DCO shows a Juno-106 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's RANGE (16', 8', 4'), WAVE (SAW, PULSE, SAW+PULSE), PWM or PWM BY (MANUAL, LFO). | D-243, ST-46 | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-648 | While EDIT SUB shows a Juno-106 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SUB, NOISE, HPF (BASS +, FLAT, LOW CUT, MORE CUT) or CHORUS (OFF, I, II, I+II). | D-243, ST-46 | A | Approved (owner) | Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus |
| R-649 | While a track plays a Juno-106 sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to the BEND range set on its VOICE page. | D-243, ST-46 | A | Approved (owner) | Juno pitch bend follows the BEND range and moves the cutoff by BEND CUT |
| R-650 | While a Juno-106 sound is bent, the companion app shall move the sound's cutoff with the bend by the BEND CUT amount set on its VOICE page. | D-243, ST-46 | A | Approved (owner) | Juno pitch bend follows the BEND range and moves the cutoff by BEND CUT |
| R-651 | When a Juno-106 sound is saved in USER, the companion app shall keep its DCO, SUB, BEND and BEND CUT settings with it. | D-243, ST-46 | A | Approved (owner) | A Juno saved in USER keeps its DCO, SUB and VOICE settings |
| R-652 | The factory shall build each firmware variant from the variability model in `variants/`. | D-248, ST-120 | I | Approved (owner) | *(tools/variants.py reads `variants/features.json`; tools/build.py builds `companion` (Studio) and `companion-learn` (Learn) from it)* |
| R-653 | Where the firmware is Studio, the mode picker shall offer Producer only. | D-248, ST-120, UC-23 | A | Approved (owner) | Studio offers Producer only; Learn offers the three modes |
| R-654 | Where the firmware is Learn, the mode picker shall offer Producer, Guided and Game. | D-248, ST-120, UC-00 | A | Approved (owner) | Studio offers Producer only; Learn offers the three modes |
| R-655 | When an FM-1 starts with a variant other than the one that saved its data, the FM-1 shall keep the songs, MY KITs, samples and settings it finds, including the parts the running variant does not use. | D-248, ST-120 | A | Approved (owner) | Switching between Studio and Learn keeps the songs, kits, samples and the lesson place |
| R-656 | When a song uses a sound whose engine the running variant lacks, the FM-1 shall play that track with a Basic sound and show the sound's name with "not in this build". | D-248, ST-120, UC-23 | A | Approved (owner) | A song with a sound the build lacks plays with a Basic sound and says so |
| R-657 | Where the firmware is Studio, GLO › SYSTEM shall show "Studio" and the version; where it is Learn, "Learn" and the version. | D-248, ST-120, UC-25 | A | Approved (owner) | SYSTEM names the variant |
| R-658 | The factory shall check, for each variant, the build, the flash and RAM limits, the update path and the `@smoke` scenarios on every change. | D-248, D-249, ST-120 | I | Approved (owner) | *(factory/check.sh: both variants' build and safety gate, and the `@smoke` scenarios on each (docs/VERIFICATION.md))* |
| R-659 | While a track plays an OberVave sound, when EDIT opens, the companion app shall show the pages OSC 1, OSC 2, SYNC, FILTER, F.ENV, A.ENV, VOICE and ANALOG, starting on OSC 1. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-660 | While EDIT OSC 1 or OSC 2 shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set that oscillator's WAVE (OFF, SAW, PULSE, SAW+PLS), PW, LEVEL and, on OSC 1, NOISE or, on OSC 2, SEMI (-24..+24 st). | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-661 | While EDIT SYNC shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SYNC (OFF, ON), XMOD, ENV>OSC2 or FINE. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-662 | While EDIT ANALOG shows an OberVave sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's BEND (1..12 st), VINTAGE, SPREAD or DRIVE. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-663 | While a track plays an OberVave sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to the BEND range set on its ANALOG page. | D-255, ST-46 | A | Approved (owner) | OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend |
| R-664 | When an OberVave sound is saved in USER, the companion app shall keep its OSC 1, OSC 2, SYNC and ANALOG settings with it. | D-255, ST-46 | A | Approved (owner) | An OberVave saved in USER keeps its OSC, SYNC and ANALOG settings |
| R-665 | While a track plays a CoralFlower VA sound, when EDIT opens, the companion app shall show the pages OSC 1, OSC 2, OSC 3, OSC 4, MIX, FILTER, F.ENV, A.ENV and VOICE, starting on OSC 1. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-666 | While EDIT OSC 1, OSC 2, OSC 3 or OSC 4 shows a CoralFlower VA sound, when K1, K2, K3 or K4 turns, the companion app shall set that oscillator's WAVE (SAW, SQR, TRI, SIN, PWM, MORPH, NOISE, BROWN, VINYL), SHAPE, LEVEL or PITCH (-24..+24 st). | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-667 | While EDIT OSC 1, OSC 2, OSC 3 or OSC 4 shows a CoralFlower VA sound, the companion app shall name K2 for what SHAPE does on that oscillator's WAVE (SHAPE, WIDTH, FOLD, PWM, MORPH, TONE, CRACKLE) and hide K2 on TRI and NOISE. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-668 | While EDIT MIX shows a CoralFlower VA sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's SYNC 2>1 (OFF, ON), RING 4x3 (OFF, ON), DETUNE or SPREAD. | D-257, ST-46 | A | Approved (owner) | CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune |
| R-669 | When a CoralFlower VA sound is saved in USER, the companion app shall keep its OSC 1, OSC 2, OSC 3, OSC 4 and MIX settings with it. | D-257, ST-46 | A | Approved (owner) | A CoralFlower VA saved in USER keeps its OSC and MIX settings |
| R-670 | While EDIT VOICE shows a sound's BEND RANGE, the companion app shall draw each note of the picture bending up and down by that range. | D-257, ST-46 | A | Approved (owner) | VOICE draws how far BEND RANGE bends |
| R-671 | While a track plays a Bass Something 2 sound, when EDIT opens, the companion app shall show the pages OSC MIX, OSC 1, OSC 2, FILTER, F.ENV, A.ENV and VOICE, starting on OSC MIX. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-672 | While EDIT VOICE shows a Bass Something 2 sound, when K1, K2, K3 or K4 turns, the companion app shall set the sound's MODE (MONO, LEGATO), GLIDE, SLIDE or BEND RANGE (1..12 st). | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-673 | While a track plays a Bass Something 2 sound with SLIDE LEGATO, when a note starts while no other key of the track is held, the companion app shall start the note at its own pitch. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-674 | While a track plays a Bass Something 2 sound, when a pitch bend comes for the track, the companion app shall bend the sound's pitch by up to its BEND RANGE. | D-258, ST-46 | A | Approved (owner) | Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE |
| R-675 | When a Bass Something 2 sound is saved in USER, the companion app shall keep its VOICE MODE, SLIDE and BEND RANGE with it. | D-258, ST-46 | A | Approved (owner) | A Bass Something 2 saved in USER keeps its VOICE settings |
| R-676 | When ARP is tapped while SEQ or the SONG page shows, the companion app shall switch the track's arpeggiator on or off. | D-259, ST-77 | A | Approved (owner) | ARP plays from SEQUENCE and the SONG page |
| R-677 | While ARP is on and SEQ shows SEQUENCE or the SONG page shows, when keys are held, the companion app shall play the track's notes they play through the arpeggiator. | D-259, ST-77 | A | Approved (owner) | ARP plays from SEQUENCE and the SONG page |
| R-678 | While ARP is on and ENV shows on the DRUMS track, when keys are held, the companion app shall play the notes they play on ENV in turn at K2 RATE, with K4 GATE, in the rhythm SELECT chooses. | D-259, ST-77 | A | Approved (owner) | ARP arpeggiates ENV's notes and chords on the drums |
| R-620 | While a take records, the companion app shall draw the take's wave as it comes in, below the screen's rows that hold the take. | D-203, D-204 | A | Approved (owner) | The take goes into SAMPLE, and CHOP cuts it as you choose |
| R-511 | While a track page or the mixer page shows, when SCL is held for 500 ms, the companion app shall show the Vibe scene. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-512 | While the Vibe scene shows, when SCL or HOME is tapped, the companion app shall show the page Vibe was opened from. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page |
| R-513 | While the Vibe scene shows, when EDIT, FX, GLO, LFO or PRESETS is pressed, the companion app shall leave Vibe and act as on the page Vibe was opened from. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page |
| R-514 | While the Vibe scene shows, when a key, a knob, ALGORITHM, SELECT, PLAY, REC, ARP or OCT is used, the companion app shall act as on the page Vibe was opened from. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-515 | While the Vibe scene shows, the companion app shall light SCL. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-516 | While the Vibe scene shows, the companion app shall draw the owner's Kursaal sketch as its background. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-610 | While the Vibe scene shows, the companion app shall change only the Kursaal, the houses' windows, the lamps, the water, the bus and the sky's marks, and draw the rest of the sketch unchanged. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-517 | While the Vibe scene shows, the companion app shall set the Kursaal's colours and speed from the music's energy (tempo, notes a second, drums) and brightness (the key's mode). | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-518 | While the Vibe scene shows, when 8 bars have passed, the companion app shall fade the Kursaal's pattern to the next one of the music's feeling within 2 s. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-519 | While the Vibe scene shows from a track page, the companion app shall include the sound's waveform among the Kursaal's patterns. | UC-24, ST-107, D-191 | A | Approved (owner) | SCL held on a track page shows the Vibe scene and the keys still play |
| R-611 | While the Vibe scene shows, the companion app shall light the Kursaal's side at half the brightness of the front's right edge. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-600 | While the Vibe scene shows and the drums play, the companion app shall brighten lamps 1, 3 and 5 on the kick and lamps 2 and 4 on the snare. | UC-24, ST-107, D-191 | A | Approved (owner) | The lamps follow the kick and the snare, and the notes when the drums are silent |
| R-601 | While the Vibe scene shows and the drums are silent, the companion app shall brighten a lamp on each note played. | UC-24, ST-107, D-191 | A | Approved (owner) | The lamps follow the kick and the snare, and the notes when the drums are silent |
| R-612 | While the Vibe scene shows, the companion app shall light more of the houses' windows when the music is brighter. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-613 | While the Vibe scene shows, when a melody note plays, the companion app shall brighten one of the houses' windows. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-602 | While the Vibe scene shows, the companion app shall draw the water's reflections in the Kursaal's colours with drifting dots under them. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-603 | While the Vibe scene shows, when 8 bars have passed, the companion app shall drive a bus across the bridge behind the lamp posts. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene follows the feeling of the music |
| R-604 | While the Vibe scene shows with info, the companion app shall move the moon across the sky once a loop. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-605 | While the Vibe scene shows with info and a chord plays, the companion app shall show the chord's name and its notes in the stars. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-606 | While the Vibe scene shows with info, when a knob turns, the companion app shall show its name and value in the water until 1 s after the last turn. | UC-24, ST-107, D-191 | A | Approved (owner) | With info the moon, the chord in the stars and a turned knob show |
| R-607 | While VIBE is set to SCENE ONLY, the companion app shall show the Vibe scene without the moon, the chord and the knob's value. | UC-24, ST-107, D-191 | A | Approved (owner) | SCENE ONLY hides the info and is kept after power-off |
| R-608 | The companion app shall keep the VIBE setting across power-off. | UC-24, ST-107, D-191 | A | Approved (owner) | SCENE ONLY hides the info and is kept after power-off |
| R-609 | While the Vibe scene shows, the companion app shall redraw the scene at least 10 times a second with one sound playing and at least 6 times a second with the four-track song of `factory/cpu_timeline.py`. | UC-24, ST-107, D-191 | A | Approved (owner) | The Vibe scene keeps its frame rate while a song plays |

**Six tracks (#166)** (D-302; approved by the owner on 2026-12-20, from the six-tracks lab version 2. Studio only: Learn keeps four. Tracks 1-4's mute and solo keys stay R-816 and R-817.)

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-832 | While the firmware is Studio, the companion app shall play, record and show six tracks. | D-302, #166 | A | Approved (owner) | Studio has six tracks and ALGORITHM picks each in turn |
| R-833 | While the firmware is Studio, the companion app shall start tracks 5 and 6 with the MELODY and DRUMS templates. | D-302, #166 | A | Approved (owner) | Studio has six tracks and ALGORITHM picks each in turn |
| R-834 | While MIX VOLUMES shows six tracks, when K1, K2, K3 or K4 turns, the companion app shall set the volume of the first, second, third or fourth track under the outline: tracks 1 to 4, or 3 to 6 while track 5 or 6 is picked. | D-302, #166 | A | Approved (owner) | MIX VOLUMES turns the four tracks under the outline |
| R-835 | While TRACKS shows six tracks, when K1 turns, the companion app shall pick the track whose template K2 sets. | D-302, #166 | A | Approved (owner) | TRACKS picks a track with K1 and sets its template with K2 |
| R-836 | While TRACKS shows six tracks, when K2 turns, the companion app shall change the picked track's template. | D-302, #166 | A | Approved (owner) | TRACKS picks a track with K1 and sets its template with K2 |
| R-837 | While the mixer keys are set with six tracks, when C5 or E5 is tapped, the companion app shall switch the mute of track 5 or track 6. | D-302, #166 | A | Approved (owner) | The mute and solo keys of tracks 5 and 6 follow the other four |
| R-838 | While the mixer keys are set with six tracks, when D5 or F5 is tapped, the companion app shall switch the solo of track 5 or track 6. | D-302, #166 | A | Approved (owner) | The mute and solo keys of tracks 5 and 6 follow the other four |
| R-839 | The companion app shall keep tracks 5 and 6's notes, sounds and settings with the song across power-off. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-840 | When a song kept with four tracks is opened with six tracks, the companion app shall open it with tracks 5 and 6 empty. | D-302, #166 | A | Approved (owner) | A song kept with four tracks opens with tracks 5 and 6 empty |
| R-841 | When a song kept with six tracks is opened by an app with four tracks, the companion app shall open tracks 1 to 4 as kept. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-842 | The companion app shall keep each of the six tracks' template and MIDI channel across power-off. | D-302, #166 | A | Approved (owner) | Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks |
| R-843 | While the firmware is Studio, the companion app shall show a row or lane for each of the six tracks on SETUP MIDI, SEQUENCE and SONG. | D-302, #166 | A | Approved (owner) | SETUP MIDI, SEQUENCE and SONG show six tracks |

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
