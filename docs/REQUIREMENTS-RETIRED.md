# Retired requirements

Requirements the owner retired: they describe behaviour the firmware no longer has. Kept for the record, with the decision that retired them; `factory/trace.py` does not read this file. Their scenarios are in `features/retired.feature`, and their checks were removed from `factory/scenarios/` in the PR that retired them (git keeps them).

## The manual chord builder (D-036), retired by ST-82

Retired on 2026-11-20 by the owner (#108, D-079): the chords' IDEAS page is now chord ideas (R-261..R-264). Building a chord moved to PLAY's HELP Key and Shapes (K3 COLOUR, K4 VOICING); ARP comes back with ST-77.

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-085 | When a knob changes the chord, the manual page shall light that chord's keys at the full level and show its notes on the screen's piano. | D-036 | A | Retired (#108) | The knobs build a chord that the keys and the screen show |
| R-086 | When K1 turns, the manual page shall step through the seven chords of the song's key before the five roots outside it. | D-036 | A | Retired (#108) | The knobs build a chord that the keys and the screen show |
| R-087 | While the song's key is AUTO, the manual page shall use the key that the recorded notes rank first. | D-036, D-032 | A | Retired (#108) | The manual page takes its key from what is recorded |
| R-088 | When a root outside the key is chosen, the manual page shall show that the chord is outside the key. | D-036 | A | Retired (#108) | The knobs build a chord that the keys and the screen show |
| R-089 | When notes are held, the manual page shall show the name of the chord they form. | D-036, D-035 | A | Retired (#108) | The knobs build a chord that the keys and the screen show |
| R-090 | When EDIT is pressed, the manual page shall switch its lights off or back on. | D-036 | A | Retired (#108) | EDIT switches the lights off and back on |
| R-091 | While the song plays, the manual page shall light the keys of the chord recorded at that moment at the breathing level. | D-036, D-031 | A | Retired (#108) | Chords made on the pad breathe on the manual page as the song plays |
| R-092 | When SELECT turns, the manual page shall set the knobs to the next or previous chord of the chord pad's selected progression, or of I-V-vi-IV when none is selected. | D-036 | A | Retired (#108) | SELECT walks the ideas of the chord pad's progression |
| R-093 | The chord pad and the manual page shall show the chords track's notes on the screen where they were played in the loop. | D-036, D-037 | A | Retired (#108) | Chords made on the pad breathe on the manual page as the song plays |
| R-094 | While ARP is on, the manual page shall play the held notes one at a time at the song's tempo. | D-036 | A | Retired (#108) | ARP plays the held notes one at a time at the song's tempo |

## The chord pad on AUTO (D-034), retired by ST-83

Retired on 2026-11-20 by the owner (#108, D-080): the chords' AUTO page is now song parts (R-265..R-270). Playing chords from one finger moved to PLAY's HELP Pads (C = I, the colours on the black keys, NEXT, AGAIN, LOCK: R-254..R-260).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-075 | When a white pad is pressed, the chord pad shall sound the chord of that scale degree in the song's key or palette. | D-034 | A | Retired (#108) | One finger plays a style's progression with its colours |
| R-076 | While a progression is selected, the chord pad shall give each chord the colour the progression assigns to it. | D-034, D-033 | A | Retired (#108) | One finger plays a style's progression with its colours |
| R-077 | When NEXT is pressed, the chord pad shall sound the progression's next chord. | D-034 | A | Retired (#108) | One finger plays a style's progression with its colours |
| R-078 | When a chord is played, the chord pad shall light the next chord's pads at the breathing level. | D-034 | A | Retired (#108) | One finger plays a style's progression with its colours |
| R-079 | While a black key is held, the chord pad shall add that key's colour to the chord played. | D-034, D-033 | A | Retired (#108) | A held black key adds its colour and AUTO locks it |
| R-080 | When AUTO is pressed with a colour held, the chord pad shall add that colour to every chord until AUTO is pressed again. | D-034 | A | Retired (#108) | A held black key adds its colour and AUTO locks it |
| R-082 | While the song plays, the chord pad shall light the pads of the chord recorded at that moment at the full level. | D-034, D-031 | A | Retired (#108) | Chords played on the pad are recorded as played and light their pads as the song plays |

## The drums PLAY knobs REPEAT, TUNE, DECAY (D-053), retired by ST-96

Retired on 2026-11-26 by the owner (D-121, the Sampler Lab): PLAY's knobs are LEVEL, REVERB, GRID, FEEL (R-367..R-370); TUNE and DECAY moved to EDIT SOUND (R-383); the ARP repeats a held drum (R-305).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-129 | When K1, K2 or K3 turns on a drums track's PLAY page, the companion app shall change the repeat, the tuning or the decay of the sound played last. | D-053, UC-10, ST-38 | A | Retired (D-121) | Each pad keeps its own repeat, tuning and decay |
| R-130 | While a key with a repeat is held on a drums track, the companion app shall play its sound again at the repeat's interval at the song's tempo. | D-053, UC-10, ST-38 | A | Retired (D-121) | Each pad keeps its own repeat, tuning and decay |

## GRID on playback, and erasing with REC off (D-051), retired by ST-96

Retired on 2026-11-26 by the owner (D-121, the Sampler Lab): GRID places each note as it is recorded and FEEL moves the
notes afterwards, from where each was recorded (R-371, R-372; D-127); erasing with EDIT and a key needs REC on (R-374,
R-375).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-140 | While a track's GRID is set, the companion app shall play the track's notes at the nearest grid position. | D-051, UC-13, ST-40 | A | Retired (D-121) | GRID and FEEL change the playback, never the recording |
| R-141 | The companion app shall keep a track's recorded notes as played when its GRID or FEEL changes. | D-051, UC-13, ST-40 | A | Retired (D-121) | GRID and FEEL change the playback, never the recording |
| R-142 | While a track's FEEL is set and its GRID is on, the companion app shall move each note by that feel's swing and shift for the note's drum group or track. | D-051, UC-10, ST-31 | A | Retired (D-121) | GRID and FEEL change the playback, never the recording |
| R-146 | While EDIT is held with a key held as the song plays, the companion app shall remove that key's notes of the track as the playhead passes them. | D-051, UC-13, ST-41 | A | Retired (D-121) | EDIT and a key erase that key's notes as they play |

## The drums' four FX in turn (D-055), retired by ST-97

Retired on 2026-11-26 by the owner (D-121, the Sampler Lab): the drums' FX are the kit's PUNCH, COLOR and SPACE, each key
sending to them (R-392..R-398; D-129).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-136 | While a drums track's FX is Punch, MPC, Lofi or Tape, the companion app shall process that track's sound through that effect. | D-055, UC-10, ST-34 | A | Retired (D-121) | The drums go through Punch, MPC, Lofi or Tape |

## MY KIT 1, 2 and 3 (D-121), retired by ST-99

Retired on 2026-11-28 by the owner (D-132, #35): two MY KITs and a SAMPLE kit for takes (R-452..R-454).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-388 | When SAVE is held on an EDIT page of a drums track, the companion app shall show MY KIT 1, 2 and 3 to save the kit to. | D-121, ST-96 | A | Retired (D-132) | A kit is saved as MY KIT 1, 2 or 3 and kept |
| R-390 | The companion app shall keep MY KIT 1, 2 and 3 over power-off. | D-121, ST-96 | A | Retired (D-132) | A kit is saved as MY KIT 1, 2 or 3 and kept |
| R-391 | When PRESETS turns on a drums track's PLAY page, the companion app shall step through the built-in kits and then MY KIT 1, 2 and 3. | D-121, replaces R-126, ST-96 | A | Retired (D-132) | A kit is saved as MY KIT 1, 2 or 3 and kept |

## GLO opens the song page (D-038), retired by ST-102

Retired by the owner's decision on the mixer (D-182, #85): GLO on a track's page opens MIX, and the song page is the next
GLO (R-464..R-467). The owner: "I don't change the tempo so often, so 2 glb clicks is no issue."

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-096 | When GLO is tapped, the firmware shall show the song page with the key, the tempo, the length and the time signature on the four knobs. | D-038 | A | Retired (D-182) | Tapping GLO opens the song page, where the key, tempo and length change and nothing played does |

## TRACK's K4 was DRIVE (D-182), retired by ST-103

TRACK's K4 pans the picked track (R-494, D-190), as the Mixer Lab v5 planned ("Until then K4 shows DRIVE"); DRIVE stays
in CUSTOM. R-509 keeps K1 to K3. Approved by the owner, 2026-12-06.

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-471 | While the TRACK view shows, when K1, K2, K3 or K4 turns, the companion app shall change the picked track's volume, reverb send, delay send or drive. | UC-23, ST-102, D-182 | A | Retired (D-190) | SCL steps TRACK, VOLUMES and CUSTOM, and K1 to K4 follow the view |

## HOLD and K3's next kit on the drums' EDIT, retired by #121

Retired on 2026-12-08 by the owner (#121, D-215): HOLD goes for every drum sound (TRIM's ATTACK and DECAY, and SOUND's PLAY ONE SHOT or NOTE ON, R-628..R-632, take its place), and the drum sounds are chosen in a list as the sound browser's, K1 jumping a kit (R-634, R-636, R-637).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-380 | While EDIT KIT shows, when K3 turns, the companion app shall give the key played last the first sound of the next kit in the list. | D-121, ST-96 | A | Retired (#121, D-215) | EDIT builds the kit from every sound, grouped by kit |
| R-383 | While EDIT SOUND shows, the companion app shall set the key's tune, attack, hold and decay with K1, K2, K3 and K4. | D-121, ST-96 | A | Retired (#121, D-215) | SOUND shapes a key with tune, attack, hold and decay, and mute groups |
| R-387 | While a key's HOLD is key, the companion app shall sound that key until it is released and then fade it over its DECAY. | D-121, ST-96 | A | Retired (#121, D-215) | SOUND shapes a key with tune, attack, hold and decay, and mute groups |
| R-425 | While EDIT TRIM shows a sample, the companion app shall set its start, end, reverse and gain with K1, K2, K3 and K4. | D-121, ST-99 | A | Retired (#121, D-215) | TRIM shortens a sample and makes it as loud as it goes |

## Half a 16th at the loop's end (D-082), replaced by D-260

The owner, 2026-12-12 (#196: "Ok" to "an 8th at the start, B at the loop"): a first note played a little early landed at the
loop's end, as half a 16th in whole ticks is 55 to 83 ms at 90 BPM. R-679 takes 2/3 of a 16th at fine resolution.

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-288 | If a note is played less than half a 16th before the loop ends, then the companion app shall record the note on the loop's first step. | D-082, ST-86 | A | Retired (D-260) | A take is undone with SAVE held, and quantize keeps what was played |

## DRUMS PLAY's K2 REVERB (D-121), retired by D-265

Retired on 2026-12-13 by the owner ("Yes off": K2 on DRUMS PLAY tunes the key played last, as on the drums sequence page). The key's reverb send stays on EDIT's sends page. Replaced by R-720.

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-368 | While a drums track's PLAY page shows, when K2 turns, the companion app shall change the reverb send of the key played last. | D-121, ST-96 | A | Retired (D-265) | PLAY sets the key's level and reverb, and the track's grid and feel |

## DRUMS PLAY's GRID, FEEL and rows (D-121), retired by #216

Retired by the owner's DRUMS PLAY design (#216, 2026-12-14; taken over and finished by Claude, 2026-12-17): K3 and K4 shape the key played last (R-752, R-753); GRID and FEEL stay on the REC layer; the rows of the beat are on the track's sequence page, and PLAY shows the keyboard (R-755).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-369 | While a drums track's PLAY page shows, when K3 turns, the companion app shall change the track's GRID. | D-121, ST-96 | A | Retired (#216) | PLAY sets the key's level and tuning, and the track's grid and feel |
| R-370 | While a drums track's PLAY page shows, when K4 turns, the companion app shall change the track's FEEL. | D-121, ST-96 | A | Retired (#216) | PLAY sets the key's level and tuning, and the track's grid and feel |
| R-373 | While a drums track's PLAY page shows, the companion app shall draw one row for each key recorded, in the order the keys were first recorded, sharing the bar's height. | D-121, ST-96 | A | Retired (#216) | GRID places notes as they are recorded, and FEEL moves them afterwards |

## STEPS's one bar of four numbered beats (D-083), retired by #217

Retired on 2026-12-17 by the owner (#217): STEPS shows a bar of sixteen steps of the grid around the cursor, its place read as bar.beat.part (R-764).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-289 | While STEPS shows, the companion app shall show one bar with its four beats numbered and the cursor's beat divided by K1 GRID. | D-083, ST-87 | A | Retired (#217) | STEPS writes only with REC on and removes with EDIT |

## The mixer keys in two groups (D-185), retired by #247

Retired by the owner (#247, 2026-12-17: "your recommendation is good. With space for now"; option A): the mute and solo keys are now a white-key pair per track with a dark key between tracks (R-816, R-817).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-479 | While the mixer keys are set, when F3, G3, A3 or B3 is tapped, the companion app shall switch the mute of CHORDS, BASS, MELODY or DRUMS. | UC-23, ST-102, D-185 | A | Retired (#247) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |
| R-480 | While the mixer keys are set, when C4, D4, E4 or F4 is tapped, the companion app shall switch the solo of CHORDS, BASS, MELODY or DRUMS. | UC-23, ST-102, D-185 | A | Retired (#247) | The mute and solo keys switch on a tap, last only while held, and solo beats mute |

## MIX VOLUMES' outline over tracks 3 to 6 (D-302), retired by #349

Retired on 2026-12-24 by the owner (#349, D-354): track 5 sat on K3. VOLUMES now pages: tracks 1 to 4, or 5 and 6 on K1 and K2 (R-964).

| ID | Requirement | Source | Mode | Status | Verified by |
|---|---|---|---|---|---|
| R-834 | While MIX VOLUMES shows six tracks, when K1, K2, K3 or K4 turns, the companion app shall set the volume of the first, second, third or fourth track under the outline: tracks 1 to 4, or 3 to 6 while track 5 or 6 is picked. | D-302, #166 | A | Retired (#349) | MIX VOLUMES turns the four tracks under the outline |
