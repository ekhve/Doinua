# fm1-scales — behaviour scenarios
#
# Each scenario names a starting state, an action, and what must then be true. Two audiences:
#   1. The factory — scenarios tagged @auto are checked by a machine. Each one is implemented either by an
#      executable scenario in factory/scenarios/*.json (its "scenario" field is this title, exactly) and run
#      on the host simulator and the emulated firmware, or by a gate named in a @gate:<name> tag
#      (build, unit, oracle, safety, usb_midi, cpu; see factory/check.sh).
#   2. A person — scenarios tagged @manual are checked on a real FM-1 or in a play test with a child.
#
# Traceability: every scenario is cited by a requirement in docs/REQUIREMENTS.md; @UC-nn links to
# docs/USE_CASES.md, @D-nnn to docs/PLATFORM.md. factory/trace.py fails if any link is broken.

Feature: Playing the keys
  The first thing the platform must do: a key makes its note, in tune, and the screen and lights say what it is.

  @D-004 @auto
  Scenario: A key plays its note in tune and the screen names it
    Given the hello app has started
    When C4 is held, then E4
    Then C4 sounds within 15 cents of 261.6 Hz, then E4 within 15 cents of 329.6 Hz
    And it is silent before, between and after the notes
    And the device's screen is the host simulator's, pixel for pixel

  @D-004 @auto
  Scenario: The keys of the scale glow, the tonic breathes, and they follow the key
    Given the key is "C major"
    Then the keys of C major are lit dim and the Cs breathe
    And a held key is lit fully
    When SELECT turns two clicks
    Then the keys of D major are lit dim and the Ds breathe

  @D-014 @auto
  Scenario: Every engine's first preset plays its note
    Given each engine's first preset in turn
    When C4 is held
    Then Analog, Phase and Lo-fi sound C4, Trio FAT BASS and Organ wheel FULL ORGAN sound C3, Noise makes sound
    And every note stops when released

  @D-025 @auto
  Scenario: PLAY plays the scale up at the tempo
    Given the key is "C major" and the tempo 90
    When PLAY is pressed
    Then C4, D4, E4 and F4 sound in turn, one every 667 ms
    And the key of each sounding note is lit fully

  @D-025 @auto
  Scenario: The patterns change the order
    Given the pattern "Down"
    When PLAY is pressed
    Then C5, B4 and A4 sound in turn

  @D-025 @auto
  Scenario: PLAY again stops the playing
    Given the hello app is playing
    When PLAY is pressed again
    Then the note stops and no other note follows

  @D-025 @auto
  Scenario: OCT- and OCT+ move the keys at most two octaves
    When OCT+ is pressed three times
    Then C4's key sounds C6
    When OCT- is pressed five times
    Then G5's key sounds G3

  @D-025 @gate:unit @auto
  Scenario: The player keeps time and note length
    Given a sequence at a step of 667 ms
    When the main loop runs for 200 steps, polled every 1 ms or every 7 ms
    Then each note starts within 2 ms of its step and the error does not grow
    And each note sounds for 92 % of a step
    And stopping silences the note at once, and a sequence that does not loop ends once

  @D-028 @auto
  Scenario: The firmware draws the concept's game and study screens
    When HOME is pressed
    Then the device shows the kids' game screen with its pixel-art images, pixel for pixel as the host
    When HOME is pressed again
    Then it shows the study screen, pixel for pixel as the host

  @D-028 @gate:unit @auto
  Scenario: The firmware draws images inside the screen only
    Given a small image with a transparent pixel
    Then it is drawn with the right colours, at scale 1 and 2, the transparent pixel unchanged
    And drawn across every edge of the screen it writes nothing outside it

  @D-029 @auto
  Scenario: Four tracks sound at once with their own sounds
    Given the bass on Analog SQR BASS, the melody on Phase BELL and the drums on the kit
    When a note arrives on MIDI channel 2, then 3, then 10
    Then the bass sounds A2 and the melody E5 in tune, and the drum sounds
    When notes arrive on all four tracks together
    Then all of them sound

  @D-029 @gate:unit @auto
  Scenario: The four tracks share eight voices, chords first
    Given eight voices in use on the four tracks
    When a melody or bass note arrives
    Then it takes a chord voice, a releasing one first
    When a chord note arrives with only bass, melody and drum voices sounding
    Then the chord note is not played and their notes go on

  @D-031 @auto
  Scenario: A song plays its four tracks, looping, and stops
    Given the demo song at 120 BPM: in bar 1 the bass, the melody, a chord and the drums each alone, in bar 2 all together
    When SEQ is pressed
    Then the bass sounds A2 and the melody E5 in tune on their beats, then the chord and the drums, then all of them
    And the song starts again from the top after two bars
    When SEQ is pressed again
    Then the notes are released and nothing more is played

  @D-031 @gate:unit @auto
  Scenario: A recorded performance plays back as it was played
    Given an empty two-bar song at 120 BPM with the bass track armed
    When a note is played at tick 30 and held for 24 ticks while it loops
    Then the song keeps it at tick 30, 24 ticks long, and plays it back there on the next loop
    And a note held over the loop's end keeps its whole length
    And a step-entered chord fills its bar, and the notes of the four tracks start and stop on their ticks
    And at 97 BPM, loop 1000 starts within one main-loop pass of its exact time

  @D-032 @gate:unit @auto
  Scenario: The song's settings never change what was played
    Given a song with C F C on the bass and a drum on C sharp
    Then its AUTO key is C major, ambiguous, and with E and B on the melody C major for sure
    When its key is locked to A minor and set back to AUTO
    Then every note is as it was
    When it is transposed up a tone
    Then its notes and its locked key move up a tone, and the drum stays
    When it is shortened to one bar, the note in bar 2 is kept and not played, and back at two bars it is there
    When the tempo doubles on beat 2
    Then beat 3 comes half a beat-length later at the new tempo

Feature: Input
  How hard a key is pressed, and notes from other instruments.

  @D-017 @auto
  Scenario: Velocity comes from how hard a key is pressed
    Given the Sine sound
    When C4 is pressed softly (velocity 32), then hard (127), then F3 at 64
    Then the hard press is 3.97 times as loud as the soft one, and F3 twice, within 10 %

  @D-017 @manual
  Scenario: Velocity feels right on a real FM-1
    Given hello on a real FM-1
    When a person plays soft and hard on keys F3..C5
    Then the loudness follows the touch evenly, from a whisper to full

  @D-020 @auto
  Scenario: Notes from a MIDI keyboard on the TRS jack play and stop
    Given a MIDI keyboard on the TRS jack
    When it sends C4, E4 and G4 using running status, note-on 0 as release and a clock byte mid-message
    Then each note sounds in tune and stops when released

  @D-020 @gate:usb_midi @auto
  Scenario: Keys go out over USB-MIDI and notes from a computer come in
    Given the FM-1 connected to a computer by USB
    When C4 is pressed at velocity 100 and released
    Then the computer receives note-on 90 3C 64 within 20 ms and note-off 80 3C 00
    And a note-on sent from the computer reaches the app

  @D-008 @auto
  Scenario: The output stays at or below −6 dBFS
    Given MASTER at full and the Organ sound
    When eight keys are held at velocity 127
    Then the output's peak is at or below −6 dBFS

Feature: Remembering
  What a child set up is still there next time.

  @D-019 @auto
  Scenario: Settings survive a power-off
    Given the key is set to D, the scale to Natural minor and the names to Do-Re-Mi
    When the FM-1 is switched off and on again
    Then it comes back in D Natural minor with Do-Re-Mi names

  @D-019 @gate:unit @auto
  Scenario: A power cut during a save keeps a whole record
    Given a saved record
    When the power fails at any step of saving a new one
    Then the old record or the new one loads, whole

  @D-023 @gate:unit @auto
  Scenario: The store paces its flash writes
    Given an app that saves a new record every 10 ms for 10 minutes
    Then nothing is written until the record has stayed the same for 2 s
    And then it is written once, and the last record saved is the one stored
    And two writes are at least 60 s apart
    And no write happens while a key is held or a voice sounds
    And a record equal to the stored one is not written

  @D-022 @gate:unit @auto
  Scenario: The store never erases another firmware's data
    Given another firmware's data in some of the store's sectors
    When the app saves many times, with power cuts in between
    Then that data is unchanged, byte for byte
    And when every sector holds another firmware's data, the save is refused and nothing changes

  @D-261 @approved:owner @gate:unit @auto
  Scenario: The sounds and the settings keep to their own records
    Given saved settings and saved USER sounds, each in its own record
    When either one is saved many times, with a power cut at each step of a save
    Then the other one is unchanged, byte for byte
    And the one being saved loads whole, the old record or the new one
    And bytes 0xF00 to 0xF07 of each sector stay erased

  @D-261 @approved:owner @gate:unit @auto
  Scenario: USER sounds saved by an older firmware move to their own record
    Given USER sounds that an older firmware kept in the settings record
    When the FM-1 starts with this firmware
    Then the sounds are in the browser at once
    And they move to their own record, and a power cut on the way loses none of them
    And the settings stay as they were

  @D-261 @approved:owner @gate:unit @auto
  Scenario: At least 30 fully edited USER sounds fit
    Given no USER sounds
    When fully edited sounds with 12-letter names are saved one after another
    Then at least 30 of them are kept

Feature: Staying updatable
  An FM-1 running this firmware can always be given another firmware.

  @D-006 @gate:safety @auto
  Scenario: The installer can always replace the firmware
    Given the firmware running, connected by USB
    Then it enumerates as USB-MIDI and answers the installer's handshake
    And the UBOOT soft key takes it into update mode

  @D-018 @gate:safety @auto
  Scenario: Holding OCT- and OCT+ for 5 seconds enters update mode, and not sooner
    When OCT- and OCT+ are held for 2 seconds
    Then nothing happens
    When they are held on
    Then update mode starts 5 seconds after the press

  @D-006 @HAZ-04 @gate:safety @auto
  Scenario: A firmware that crashes at boot drops into update mode
    Given a test build of the firmware that faults 1 s after boot
    When the FM-1 boots, faults, and boots again
    Then on the third boot the firmware enters update mode instead of running the app
    And the normal build neither resets nor asks for update mode

  @D-011 @gate:safety @auto
  Scenario: Every build carries the pinned update loader
    Then the package's update loader is byte for byte the pinned felucca-bsp loader

  @D-006 @manual
  Scenario: It installs on a real FM-1 and goes back to stock
    Given a real FM-1 with a backup of its flash
    When hello.fwsc is installed with the felucca-bsp installer
    Then it starts and plays
    When the official firmware is installed over it
    Then the FM-1 is back to stock

  @D-262 @auto
  Scenario: A key played while no computer is connected starts on time
    Given the FM-1 with no USB cable, on DRUMS PLAY
    When a key is played every 300 ms for 10 s
    Then each one sounds within 25 ms of its press

  @D-262 @manual
  Scenario: A key held down does not keep the installer away
    Given a real FM-1 with no USB cable and a key held down
    When a cable to a computer is plugged in
    Then within 12 s the FM-1 shows up on the computer
    And the installer can update it

  @D-262 @manual
  Scenario: A song played while no computer is connected keeps its time
    Given a real FM-1 with no USB cable, in Aldapeko Sagarra
    When PLAY plays the song
    Then each eighth sounds 250 ms long, none late
    And once the song ends a cable plugged in is found within 2 s

Feature: Fitting the hardware
  @D-016 @gate:cpu @auto
  Scenario: Every sound with eight voices fits the CPU
    Given each of the 42 sounds with eight notes held
    Then the interrupts take less than 75 % of the CPU on the cycle-modelled emulator
    And so they do with four tracks at once: each sound on track 0 with four notes, and the bass, melody and drums

  @D-001 @gate:build @auto
  Scenario: The firmware fits the flash and the RAM
    Then the image fits 90 % of the app area, and RAM and the pool fit theirs

Feature: Music theory
  @D-005 @gate:oracle @auto
  Scenario: Note names and scales match Sketchpad in every key
    Then the C port's note names, key spellings and scales equal Sketchpad's for all 24 keys and 17 scales

  @D-024 @gate:oracle @auto
  Scenario: Run orders and tempo match Sketchpad
    Then the C port's run orders equal Sketchpad's for every scale, four tonics, the four patterns, with and without ending on the top, and four seeds
    And its tempo limits and step lengths equal Sketchpad's

  @D-030 @gate:oracle @auto
  Scenario: Chords, voicings and key analysis match Sketchpad
    Then the C port's triads, numerals and inversions equal Sketchpad's for the seven-note scales in every key
    And its judgement of progressions against keys (keyFit) equals Sketchpad's on 469 progressions
    And its ranking of keys for played notes (keysForNotes), ambiguity included, equals Sketchpad's on 407 note sets

  @D-033 @gate:oracle @auto
  Scenario: Colour chords, voicings and the next chord match Sketchpad
    Then the C port's chord for each triad quality and colour is a chord of Sketchpad's dictionary, with its symbol
    And its notes in the five voicings (root, inversion 1 and 2, open, wide) equal Sketchpad's for 12 roots in 3 octaves
    And Sketchpad's identifyChord names each chord as the C port labels it
    And its likely next chord after each of a key's chords equals Sketchpad's suggestNextChords in the 24 keys

  @D-035 @gate:oracle @auto
  Scenario: Names of played chords match Sketchpad
    Then the C port names played notes as Sketchpad's identifyChord does, in the key's spelling, for the colour chords in two voicings and 600 random note sets

Feature: The chord pad
  (Since D-042 the chord pad is the CHORDS track's AUTO page: SCL steps PLAY, IDEAS, AUTO.)
  The CHORDS track's PAD page (concept v0.4, docs/MANUAL.md): one finger plays a style's progression with its colours,
  the black keys add colours, and what is recorded lights its pads as the song plays.

  # CP-1: play a style's progression with one finger

  # CP-3: add or lock a colour

  # CP-5 and CP-6: record in real time, see what is recorded

  # CP-7: know where you are
  @D-034 @auto
  Scenario: Holding GLO shows help for the screen
    Given the chords' AUTO page
    When GLO is held
    Then the AUTO page's help is shown over its lights, and when GLO is let go the page again
    When SCL goes back to the keyboard page and GLO is held
    Then that page's help is shown

  @D-034 @approved:owner @auto
  Scenario: Every screen has its own help: the ARP, the REC layer, the sequencer, the kit
    (The owner, 2026-11-29: "the help screen is not in arp for instance, every screen should have a help screen
    holding global".)
    Given the ARP's settings, the REC layer, the sequencer's STEPS page, or the drums' kit edit
    When GLO is held
    Then that screen's help shows what its knobs and buttons do

  @D-034 @approved:owner @gate:unit @auto
  Scenario: Every help fits the screen
    (The owner, 2026-11-29: "the explanation should fit in the screen".)
    Given every screen's help
    Then it has at most 10 lines, and each line fits the screen's width

Feature: The song page and the modes
  GLO tapped: the song's settings (concept v0.5 §2.4). HOME held: Producer, Guided, Game (§2.5); Guided and Game are
  placeholders for now.

  @D-038 @auto
  Scenario: Tapping GLO opens the song page, where the key, tempo and length change and nothing played does
    Given a C4 recorded on the chords track of the empty song
    When GLO is tapped twice (MIX, then the song page: D-182)
    Then the song page shows KEY, TEMPO, LENGTH and TIME on the four knobs, and the four tracks as played
    When K1 is turned to D, K2 to 100 BPM and K3 to 2 bars, and HOME is tapped
    Then the manual page is in D major: its first chord, D, lights D4 F#4 A4, and C4 is dark
    And the recorded C4 still plays when the 2-bar loop comes round

  @D-038 @auto
  Scenario: Holding HOME opens the modes; a new mode asks first, shows its home and keeps the song
    Given a C4 recorded in a 1-bar loop that is playing
    When HOME is held
    Then the mode picker shows Producer (now), Guided and Game
    When SELECT is turned to Guided and HOME is pressed
    Then it asks "Switch to Guided?", and HOME again switches
    And Guided shows its first lesson with a teal top line, while the song goes on
    When Producer is chosen and confirmed the same way
    Then the song is still there: the C4 plays when the loop comes round

  @D-071 @approved:owner @auto
  Scenario: The song page closes when the track's sound or octave changes
    Given the song page is open
    When OCT+ is pressed
    Then the song page closes, the octave goes up and C4 sounds C5

  @D-071 @approved:owner @auto
  Scenario: HOME tapped closes the song page, the REC layer and a question
    Given the REC layer is open and asks to clear the track
    When HOME is tapped
    Then the layer and the question are gone, and OCT+ raises the octave again

  @D-071 @HAZ-02 @approved:owner @auto
  Scenario: A question takes the knobs and new keys until it is answered
    Given playback is stopped and changing the template of a track with notes asks for confirmation
    When a key is pressed
    Then it makes no sound
    When PLAY cancels the question and the song page is closed
    Then the key plays again

  @D-071 @approved:owner @auto
  Scenario: SAVE tapped says how to undo and keeps the take
    Given a C4 recorded in a 1-bar loop that is playing
    When SAVE is tapped
    Then the screen says to hold SAVE to undo, and the C4 still plays the next time round

  @D-071 @HAZ-02 @approved:owner @auto
  Scenario: A key let go while the modes show stops its note
    Given an organ chord held on CHORDS
    When HOME is held and the key is let go while the modes show
    Then the organ stops

Feature: The bass track
  BASS, three pages on SCL (concept v0.5, BASS.md, tried in the bass lab and approved by the owner on 2026-11-08):
  PLAY (the keys play the bass an octave down, with HELP and one SCALE), IDEAS (a style's line falls onto its keys)
  and AUTO (a degree pad plays a pattern on its root).

  @D-040 @UC-01 @approved:owner @auto @smoke
  Scenario: The bass plays an octave down and lights the key; notes outside it play softly or not at all
    Given the song is empty, in C major, and ALGORITHM is on BASS (page PLAY, HELP Key)
    When A3 is played
    Then A2 sounds, and the key's notes glow dim with C breathing
    When OUTSIDE is set to mute and C#4 is played
    Then nothing sounds

  @D-040 @UC-01 @approved:owner @auto
  Scenario: On Whites the white keys play the scale and the black keys rest
    Given BASS, page PLAY, HELP Whites, in C major
    When the first white key (F3) is played
    Then C3 sounds, and the white keys glow with the tonic's breathing
    When a black key is played
    Then nothing sounds

  @D-040 @UC-03 @approved:owner @auto
  Scenario: Key and root light the root of the chord recorded at that moment over the dim scale
    Given a 1-bar song with Am recorded on the chords track, playing
    When BASS is on PLAY with HELP Key+root
    Then while the Am sounds, the A keys light full and the rest of the scale glows dim

  @D-040 @UC-03 @approved:owner @auto
  Scenario: IDEAS plays a style's line, then leaves the next time round to you
    Given a 1-bar song with no chords (so the line goes over the key's I) and BASS on IDEAS, HEAR listen/play
    When PLAY is pressed
    Then the line plays the first time round (its first note C3), is silent the second, and plays again the third
    And its notes fall onto the keys they belong to on the screen

  @D-040 @UC-01 @approved:owner @auto
  Scenario: AUTO: holding a pad plays a pattern on its root, starting and stopping the song
    Given BASS on AUTO, Latin tresillo, in C major, the song stopped
    When the I pad (F3) is held
    Then the song starts and the pattern plays on C3, the I pads lit
    When it is let go
    Then the song stops
    When the ii pad (G3) is held
    Then the pattern plays on D3

  @D-310 @UC-01 @approved:owner @auto
  Scenario: AUTO's FOLLOW + fills plays the pattern with a note into each chord change
    Given BASS on AUTO, Latin tresillo, in C major, no chords recorded (so the key's I V vi IV)
    When K4 FOLLOW turns to + fills and PLAY starts the song
    Then the bass plays by itself, the row marking a note on the bar's last eighth that slides into the next chord ("/")
    And the screen says "with the kick"

  @D-310 @gate:unit @approved:owner @auto
  Scenario: The bass locks onto the recorded kick, with fills
    Given BASS on AUTO, Latin tresillo over a recorded kick on 1, the and of 2 (a sixteenth late) and beat 3's last sixteenth
    When FOLLOW is + kick
    Then the pattern's notes within an eighth of a kick move onto it, and a kick with no note gets the root
    When FOLLOW is + fills and the next chord differs
    Then a soft ghost root comes a sixteenth before the notes on the kicks, and a step below the next root sounds on the last eighth
    When nothing sits near the and of 2
    Then the root an octave up pops there

  @D-310 @gate:unit @approved:owner @auto
  Scenario: New bass lines: Electro funk, Soft funk, Electro and Shatta's Wine
    Then K1 STYLE offers Electro funk (Talk box, Strut, Moog pops), Soft funk (Sunday, Glide) and Electro (Robot, 808, Acid) after Drum & bass
    And Shatta offers Wine after Bounce and Stab

  @D-040 @gate:unit @auto
  Scenario: The bass keeps its ideas and patterns inside the scale
    Then each note of a line or pattern outside the chosen scale moves to the nearest note in it, on the song's key
    And the white keys play the scale from its tonic, and the scales offered follow the key's mode

  @D-041 @UC-03 @approved:owner @auto
  Scenario: With chords, SCALE walks the scales that fit them, best first, in a pop-up with their fit
    Given a song with Am recorded on the chords track, in C major, and BASS on PLAY
    When K2 SCALE turns
    Then the scales come in the order they fit the chords (Sketchpad's fit), best first, the chosen one lit
    And a pop-up lists the scales around it with how much of the chords each holds, then closes by itself
    And the keys light the chosen scale

Feature: Chord play
  CHORDS · PLAY, where the FM-1 starts (ST-14, D-042): play notes on the keys or a MIDI keyboard on channel 1, and the
  FM-1 names the chord they make; a chord with no name shows its notes and the closest chord. Proposed by the agent from
  the owner's request of 2026-11-12, for the owner to confirm.

  @D-042 @UC-08 @approved:agent @auto @smoke
  Scenario: Held notes are named as a chord, and a note added names the new chord
    Given the companion app has started on CHORDS, PLAY, in C major (HELP Key)
    Then the key's notes glow dim
    When A3, C4 and E4 are held
    Then they sound, their keys light full, C breathes as the key's tonic, and the screen says Am, vi
    When G4 and B4 are added
    Then the screen says Am9, vi, and lists the notes A C E G B

  @D-042 @UC-08 @approved:agent @auto
  Scenario: Notes that are no chord show the notes and the closest chord
    Given CHORDS, PLAY, in C major
    When C4, C#4 and D4 are held
    Then the screen shows the notes C Db D, and says no chord
    When C4, E4 and B4 are held
    Then the screen shows the notes C E B, and under them, smaller, closest Cmaj7 with 1 missing

  @D-042 @UC-08 @approved:agent @auto
  Scenario: Notes from a MIDI keyboard on channel 1 are named as a chord
    Given CHORDS, PLAY, in C major
    When a MIDI keyboard holds A3, C4 and E4 on channel 1
    Then they sound, their keys light full, and the screen says Am with the MIDI channel
    When it lets go
    Then the keys go back to the key's lights

Feature: Playing with other gear over MIDI
  MIDI clock in and out, and a keyboard's controls (ST-15, ST-16, ST-18, D-044), from the owner's choice of 2026-11-12
  among what Felucca supports. Proposed by the agent, for the owner to confirm.

  @D-044 @UC-09 @approved:agent @auto
  Scenario: The song follows a MIDI clock: Start plays it, each clock moves it, Stop stops it
    Given a 1-bar song at 90 BPM with C4 recorded near its start
    When MIDI Start and then a clock at 100 BPM come in on the TRS jack
    Then the C4 sounds after Start and again a bar of 96 clocks later, on the clock's time and not the song's
    When MIDI Stop comes in
    Then the song stops

  @D-044 @UC-09 @approved:agent @gate:usb_midi @auto
  Scenario: PLAY sends MIDI Start, the clock and Stop over USB
    Given the companion app, connected over USB
    When PLAY is pressed, and pressed again 0.7 s later
    Then Start goes out, then a clock 24 times a beat at the song's tempo, then Stop

  @D-044 @UC-09 @approved:agent @auto
  Scenario: A MIDI keyboard's sustain pedal, pitch bend and all notes off play on its track
    Given a MIDI keyboard on channel 2 (the bass)
    When it holds C4, presses the sustain pedal and lets C4 go
    Then C4 keeps sounding until the pedal lifts
    When it plays A3 and bends all the way up
    Then B3 sounds, and A3 again when the bend goes back to the middle
    When it sends all notes off
    Then the FM-1 is silent
    And on channel 1 (the chords' piano) the bend works the same

Feature: The settings behind the song page
  GLO opens SONG; SCL steps to CLICK, MIDI and SYSTEM (the owner, Decision #63, D-045: "a sub menu with midi. Not all
  in home visible. Leave home for the main song properties"). ST-17, ST-19, ST-20. Kept over power-off.
  Since the GLO tidy (D-301): SCL steps SONG, TRACKS and SETUP (MIDI, SYSTEM, USB AUDIO); since D-372 TRACKS comes first; the click and the count-in
  are the REC layer's (CLICK off or 1-10), and SONG's K4 tunes the FM-1.

  @D-301 @UC-09 @approved:owner @auto
  Scenario: SCL steps the song pages: TRACKS, SONG, then SETUP's MIDI, SYSTEM and USB AUDIO
    Given the song page, opened with GLO twice, on TRACKS
    When SCL is pressed five times
    Then the screen shows SONG, SETUP MIDI, SETUP SYSTEM, SETUP USB AUDIO, and TRACKS again
    And three tabs at the bottom say TRACKS, SONG and SETUP, with SETUP's group marked by a dot

  @D-301 @UC-09 @approved:owner @auto
  Scenario: K3 in the REC layer sets the click and its level
    Given a 1-bar empty song that clicks on every beat
    When REC is held and K3 is turned down to 1
    Then the REC layer shows CLICK 1
    And the clicks play quieter

  @D-045 @UC-09 @approved:agent @auto
  Scenario: The click on CLICK plays every beat while the song plays
    Given CLICK is set to On
    When PLAY is pressed
    Then a click sounds on each beat, and nothing between

  @D-160 @UC-13 @approved:owner @auto
  Scenario: CLICK defaults to On and keeps a saved choice
    Given the app starts without kept settings
    When PLAY is pressed
    Then a click sounds on every beat
    When CLICK is turned Off in the REC layer and the app restarts
    Then playback stays silent in an empty song

  @D-045 @D-051 @UC-01 @approved:owner @auto
  Scenario: With REC armed, PLAY counts in before recording
    Given a 1-bar song, COUNT-IN 1 bar and the click Off, the song stopped
    When REC is tapped
    Then the transport stays stopped and silent
    When PLAY is pressed
    Then four clicks count in, the beats left shown on screen, and then the song starts
    When C4 is played on the song's first beat
    Then it is recorded there and comes round a bar later

  @D-051 @UC-13 @approved:owner @auto
  Scenario: PLAY starts immediately with REC off
    Given a 1-bar song with C4 on its first beat, COUNT-IN 1 bar, REC off and the song stopped
    When PLAY is pressed
    Then C4 sounds at once, with no count-in first

  @D-160 @UC-13 @approved:owner @auto
  Scenario: PLAY cancels a two-bar count-in
    Given a stopped track with REC armed and COUNT-IN set to 2 bars
    When PLAY is pressed
    Then the count-in reaches its second bar
    When PLAY is pressed before the count-in completes
    Then the count-in stops and transport stays stopped

  @D-045 @UC-09 @approved:agent @auto
  Scenario: A track's MIDI channel is set on the MIDI page and kept over power-off
    Given CHORDS is set to channel 5 on the MIDI page
    When a note comes in on channel 5, and then one on channel 1
    Then the first plays on the chords and the second plays nothing
    And after a power-off a note on channel 5 still plays the chords

  @D-045 @UC-09 @approved:agent @auto
  Scenario: MIDI IN sends every channel to the track on screen, or follows the track played
    Given MIDI IN This track
    When a note comes in on channel 7
    Then it plays on the track on screen
    Given MIDI IN Follow
    When a note comes in on channel 2
    Then the screen goes to BASS, and the keys then play the bass

  @D-045 @UC-09 @approved:agent @auto
  Scenario: SONG tunes the FM-1 and SYSTEM darkens the screen when nothing is played; a key wakes it and does nothing else
    Given TUNE +50 cents on SONG and SCREEN OFF 1 minute on SYSTEM
    When C4 is played
    Then it sounds 50 cents sharp
    When nothing is played for a minute
    Then the screen is dark
    When a key is pressed
    Then the screen wakes and nothing sounds
    When a key is pressed again
    Then it plays

  @D-247 @UC-09 @approved:agent @auto
  Scenario: SYSTEM shows the cores: when the second core fails, the sound goes on with one and SYSTEM says so
    Given a Juno sound and a second core that misreads what it loads
    When a chord of four notes is played
    Then the chord sounds
    And SYSTEM shows Cores: one

Feature: Track templates and voices
  Each track picks a template on GLO's TRACKS page (ST-36, D-046); the help listens to the notes of the other tracks.
  Up to twelve voices within a CPU budget, taken fairly, and a dot when one is taken (ST-37, D-047). Agreed with the
  owner on 2026-11-12.

  @D-046 @UC-07 @approved:owner @auto
  Scenario: Two tracks can share a template
    Given GLO's TRACKS page
    When K1 turns track 1 from CHORDS to MELODY (it has no notes)
    Then track 1 is MELODY 1 at once, track 3 is MELODY 2, and track 1's keys play notes

  @D-046 @UC-04 @approved:owner @auto
  Scenario: A track with notes changes its template only after SAVE, and its notes stay
    Given C4 recorded on track 1 (CHORDS) in a 1-bar loop
    When K1 turns track 1 to BASS on TRACKS
    Then the page asks first, and SAVE changes it
    And the C4 still plays as the loop comes round, and track 1's keys now play the bass

  @D-188 @UC-04 @approved:owner @auto
  Scenario: On TRACKS, a track with notes can be turned past the next template before SAVE
    Given C4 recorded on track 1 (CHORDS) in a 1-bar loop
    When K1 turns track 1 two clicks on TRACKS
    Then the page asks for MELODY, not only BASS
    And SAVE makes track 1 MELODY

  @D-046 @UC-03 @approved:owner @auto
  Scenario: The help hears every track's notes, whatever its template
    Given Am recorded on track 3, a MELODY track, in a 1-bar loop
    When the bass's HELP is Key+root while the song plays
    Then when the Am comes round, A lights full over the dim scale

  @D-047 @UC-00 @approved:owner @gate:unit @auto
  Scenario: Twelve voices within the CPU budget, taken fairly
    Then eleven voices across four tracks sound at once and nothing is taken
    And with no room a note takes a releasing voice, else the oldest of another track with two or more (the song's before the live ones), else its own oldest
    And a track never loses its last note, and heavy sounds fit fewer voices so the CPU stays under 75 %

  @D-047 @UC-00 @approved:owner @auto
  Scenario: When a note has to take a voice, a dot shows it, and TRACKS shows the voices and the CPU
    When thirteen keys are held
    Then twelve sound, an amber dot shows on the top line for two seconds, and TRACKS reads Voices 12 of 12 with the CPU

Feature: The melody track
  @D-050 @ST-50 @UC-00 @approved:owner @auto
  Scenario: Every template opens on PLAY
    Given a track of any template, CHORDS, BASS, MELODY or DRUMS
    When ALGORITHM moves to it for the first time
    Then it shows its PLAY page

  @D-050 @ST-44 @UC-00 @approved:owner @auto
  Scenario: With HELP Free, the scale's settings are greyed
    Given a melody or bass track on PLAY with HELP Free
    Then the SCALE and OUTSIDE cards are greyed and PLUS is not
    And only the keys being played light
    When SCALE turns
    Then the explanation says HELP is Free, so the scale does nothing now

  @D-050 @D-240 @ST-26 @UC-11 @approved:owner @auto @smoke
  Scenario: The melody starts on the key's pentatonic
    Given a song in C major and a melody track on PLAY with HELP Key
    Then the keys of C D E G A light at half, C in full

  @D-050 @D-240 @ST-26 @UC-11 @approved:owner @auto
  Scenario: HELP Chord lights the chord now and colours the note played
    Given chords C G Am F recorded, the song playing, a melody track with HELP Chord
    When the Am sounds
    Then A C E light full and the scale's other notes at half
    When E is played
    Then its name shows in green
    When F# is played
    Then its name shows in amber

  @D-050 @ST-26 @UC-11 @approved:owner @auto
  Scenario: The melody page shows the notes held, and the chord they make
    When C4, E4 and G4 are held on the melody's PLAY page
    Then the screen shows C, and under it C E G, with no octave

  @D-050 @ST-29 @UC-11 @approved:owner @gate:unit @auto
  Scenario: PLUS adds a voice in the key, or an echo
    Given C major and PLUS 3rd
    When C, D and E are played
    Then E, F and G sound with them
    When PLUS is 6th and E is played
    Then C above sounds with it
    When PLUS is echo and C is played
    Then C repeats twice, softer, a dotted eighth apart

  @D-050 @ST-49 @UC-11 @approved:owner @gate:unit @auto
  Scenario: The scale list says which scales fit the chords and what the others lack
    Given Am9 and Dm9 recorded in A minor
    When SCALE turns on the bass or the melody
    Then natural minor says fits and dorian says it lacks F

  @D-050 @ST-27 @UC-12 @approved:owner @auto
  Scenario: A melody idea falls onto its keys, in versions
    Given a melody track on IDEAS, the Pentatonic hook, chords C G Am F
    When PLAY is pressed
    Then the hook's notes fall onto their keys and the first time round it plays
    When SELECT turns
    Then another version plays, the same rhythm with other notes

  @D-050 @ST-28 @UC-11 @approved:owner @gate:unit @auto
  Scenario: Holding a pad plays a phrase in a style, call and answer
    Given a melody track on AUTO, style Pop, in C major pentatonic
    When the first pad is held
    Then the song starts and the Pop hook plays over C, its answer the next bar, every note in the scale

Feature: Recording, the same on every track
  @D-051 @ST-40 @UC-13 @approved:owner @auto
  Scenario: Holding REC opens the track's REC layer
    When REC is held
    Then GRID, FEEL, CLICK and COUNT-IN are on the knobs, and OCT+, EDIT and SAVE say what they do
    When REC is tapped while stopped with COUNT-IN 1 bar and PLAY is pressed
    Then four clicks count in, 4 3 2 1, and recording starts on the next beat

  @D-051 @ST-40 @UC-13 @approved:owner @auto
  Scenario: Holding OCT+ in the REC layer clears the track
    When OCT+ is tapped in the REC layer
    Then the track keeps its notes
    When OCT+ is held for half a second
    Then the track is empty

  @D-051 @ST-41 @UC-13 @approved:owner @auto
  Scenario: SAVE held undoes the last change
    When a recording, an erase and a clear are each undone with SAVE held
    Then the track is as it was before each of them

  @D-051 @ST-42 @UC-12 @approved:owner @auto
  Scenario: SPEED slows the whole song while practising
    Given a 90 BPM song and a track on IDEAS
    When SPEED is 70 %
    Then every track plays at 63 BPM and the top line shows 63 of 90
    When a note is recorded at that speed and SPEED goes back to 100 %
    Then it plays at its place in the song at 90 BPM

Feature: Explanations
  @D-052 @ST-43 @UC-00 @approved:owner @auto
  Scenario: A knob explains its value, unless explanations are off
    Given explanations are off as the FM-1 starts, and turned on (GLO, SYSTEM)
    When a knob turns
    Then a short explanation of the new value shows for under two seconds
    When explanations are off and a knob turns
    Then no explanation shows

Feature: The drums
  @D-053 @ST-30 @UC-10 @approved:owner @gate:unit @auto @smoke
  Scenario: Every key is its own drum sound, named on the screen
    Given a drums track on PLAY with the Dusty kit
    When each of the 27 keys is played
    Then 27 different sounds play and the screen names each one (kick1, snare2, tamb1 ...)

  @D-374 @225 @approved:owner @auto
  Scenario: A knob of 100 steps moves 1 a click
    Given DRUMS PLAY with a key played
    When K4 is turned one click
    Then REVERB reads 1
    When K4 is turned five more clicks
    Then REVERB reads 6
    And a song or kit saved before the finer steps sounds as it did

  @D-053 @ST-39 @UC-14 @approved:owner @auto
  Scenario: PRESETS changes the kit; a held key and PRESETS change that key's sound
    When PRESETS turns
    Then the next kit plays and the top line names it
    When a key is held and PRESETS turns
    Then that key takes the next sound of any kit and the top line says My kit

  @D-053 @ST-38 @UC-14 @approved:owner @auto
  Scenario: A tuned pitched drum names its note
    Given kick1 played on Dusty, then kick4 of the 808 kit
    When EDIT SOUND's K1 TUNE turns up five semitones
    Then kick1 played once, and the screen names the note kick4 sounds, A1

  @D-054 @ST-32 @UC-10 @approved:owner @gate:unit @auto
  Scenario: Holding a pad plays a style's beat, with fills and ghost notes
    Given a drums track on AUTO, style Boom bap
    When the main pad is held
    Then the song starts and the beat plays; letting go stops it
    When FILLS is 4 bars
    Then the fourth bar is the fill
    When GHOSTS is off
    Then no ghost snare plays

  @D-054 @ST-33 @UC-12 @approved:owner @auto
  Scenario: A drum beat falls onto its keys to learn
    Given a drums track on IDEAS, Boom bap, SPEED 70 %
    When PLAY is pressed
    Then the song plays at 63 of 90 BPM and the hits fall onto the keys of their sounds

  @D-498 @UC-10 @approved:owner @auto
  Scenario: CHOP cuts at random places on the beat, and again with PRESETS
    Given a take of a two-bar loop on CHOP
    When I turn K4 SLICES to random
    Then the take is cut into uneven slices on its 16ths
    When I turn PRESETS
    Then it is cut again, in other places

  @D-499 @UC-10 @approved:owner @auto
  Scenario: One slice becomes a kit of 12 sounds, and each can be made again
    Given a slice chosen on CHOP
    When I press REC, turn K4 to kit and press a key twice
    Then ONE SOUND opens and F3 to E4 play 12 sounds made from that slice
    When I hold a key and turn PRESETS
    Then only that key gets another sound, and turned back it has the one before
    When I turn PRESETS with no key held
    Then all 12 are made anew
    When I press HOME
    Then the track plays that MY KIT

  @D-499 @UC-10 @approved:owner @auto
  Scenario: The player's own sounds are asked about before a kit replaces them
    Given a MY KIT with samples on F3 to E4
    When I make a kit from a slice on it
    Then it asks first, and HOME keeps what was there

  @D-499 @UC-10 @approved:owner @auto @gate:unit
  Scenario: The notes and the bass made from a sound are in tune
    Given a song in A
    When a kit is made from a slice
    Then its short note, long note and bass sound an A, or the fifth or the octave over it

  @D-498 @UC-10 @approved:owner @auto
  Scenario: SHUFFLE plays the slices of SAMPLE in a new order, and REC keeps what you hear
    Given a take cut into slices on CHOP
    When I press SCL
    Then SHUFFLE shows the slices in a new order, and every slice's key is lit
    When I press PLAY
    Then the slices play in that order
    When I hold a slice's key
    Then it leaves the shuffle
    When I press REC and turn PRESETS while it plays
    Then another order starts on the next bar
    When I press REC again
    Then SHUFFLE is quiet and the sequence plays the last pass

  @D-498 @UC-10 @approved:owner @auto
  Scenario: SHUFFLE mixes the keys you choose on any kit, and keeps the knobs over power-off
    Given a drums track on a built-in kit
    When I open SHUFFLE and hold four keys in turn
    Then those four are lit and in the shuffle
    When I record two passes
    Then the sequence plays the last one, as loud as it was heard
    And after a power-off the page has the same keys and knobs

  @D-498 @UC-10 @approved:owner @auto @gate:unit
  Scenario: A recorded slice keeps its direction and its octave
    Given a slice on a key
    When its note is recorded backwards, and then an octave up
    Then it plays backwards, and then twice as fast

  @D-479 @UC-10 @approved:owner @auto
  Scenario: AUTO and IDEAS light the keys the beat plays
    Given a drums track on MY KIT 2 with a slice on F3 and on G3
    When IDEAS shows Boom bap
    Then only the keys its beat plays are coloured, with a pink dot on F3 and G3
    And those keys are lit on the FM-1 itself
    And a list says F3 KICK, G3 SNARE, F#3 HAT and C#4 GHOST
    When I press PLAY
    Then the hits fall onto the coloured keys, without the list
    When I hold GLO
    Then the help lists the key of each of the 12 parts
    When I hold a pad on AUTO
    Then the coloured and lit keys are those of its beat, and the slice on F3 plays as its kick

  @D-054 @ST-31 @UC-10 @approved:owner @auto
  Scenario: The screen draws where the feel puts each hit
    Given a drums track with a beat recorded, GRID 1/16, FEEL Dilla
    Then each hit is drawn where it plays, with a line from its grid position: the snare to the right, the kick swung

  @D-056 @ST-35 @UC-14 @approved:owner @gate:build @auto
  Scenario: The user kit comes from numbered sound files with a licence
    Given kits/user/01-kick1.wav and 05-snare1.wav and a LICENSE file
    When the firmware is built
    Then the USER kit has kick1 on F3 and snare1 on A3
    When the LICENSE file is missing
    Then the build stops and says why

  @D-057 @ST-48 @UC-17 @approved:owner @gate:unit @auto
  Scenario: A style is on every template
    Then reggae, afrobeats, shatta, reggaeton and drum and bass are styles of the drums, the chord pad, the bass and the melody

Feature: The game: Unicorn Jump
  For a child of four (the owner's daughter): it waits for her, any key in Easy, the lit key in the Key modes; a bump
  for a wrong key, a poop for two, wings for eight and a flight to the moon; a pad and a bass under the bells;
  endless and friendly (the owner, 2026-11-14).

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: The game waits for a key, then the unicorn runs to the first fence and waits there
    Given the Game mode opened (HOME held, Game)
    Then the unicorn waits in a night meadow and every key breathes
    When C4 is played
    Then the unicorn runs to the first fence and stops in front of it, the keys breathing

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: In Easy mode any key jumps the fence and plays its note
    Given K1 Easy and the unicorn waiting at the first fence (Twinkle's C)
    When F3 is played
    Then the unicorn jumps the fence, lands beyond it, and C4 sings
    When A4 is played as the next fence comes
    Then the unicorn dashes to it, jumps it, and C4 sings

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: In Key mode the next fence's key lights; a wrong key bumps and it waits; two wrong, a poop
    Given K1 Key
    Then C4, the first fence's note, lights
    When D4 is played at the fence
    Then the unicorn bumps it and waits on
    When E4 is played
    Then it bumps again, poops (a low buzz, then a plop), and the top line counts one poop
    When C4 is played
    Then it jumps the fence and C4 sings

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: Eight good jumps in Key mode earn the wings, and the unicorn flies when the song ends
    Given K1 Key, Happy Birthday (25 notes) and K2 fast
    Then each fence's note shows as its letter in its colour, over the fence
    When the lit key is played for eight fences in a row
    Then WINGS! shows and the unicorn runs on, in the middle of the song
    When the lit key is played to the song's last fence
    Then YAY, and the unicorn flies away to the moon, smaller and smaller, goes round it and comes back, leaving a rainbow
    And it lands, and the song starts again at its first note

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: A poop comes round again and any key hops it
    Given a poop made at the first fence
    When the unicorn moves on and the poop leaves the screen behind it
    Then the poop comes back ahead in the place of a fence and the unicorn waits in front of it
    When F3 is played
    Then the unicorn hops the poop

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: The song never ends
    Given K1 Easy and Mary's Little Lamb
    When a key is played for every fence
    Then the song done, the unicorn cheers YAY and the song starts again

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: In Easy mode the fences are plain and the unicorn flies when the song ends
    Given K1 Easy, Mary's Little Lamb (26 notes) and K2 fast
    When a key is played for each fence
    Then the unicorn runs with no rainbow behind it, and the fences show no notes
    When it jumps the song's last fence
    Then YAY, and it flies away to the moon with a rainbow behind it
    And no fence comes until it lands; then the song starts again

  @D-059 @ST-51 @UC-18 @approved:agent @auto
  Scenario: The unicorn has its own song
    Given K1 Easy and K3 turned to the Unicorn Song, the last of the built-in songs
    When a key is played at each of the first fences
    Then the fences sing the Unicorn Song: G4, E4, G4

  @D-059 @D-060 @ST-51 @UC-18 @approved:agent @auto
  Scenario: A unicorn left waiting neighs, then falls asleep until a key
    Given the unicorn waiting at a fence with no key played
    Then after 8 s it neighs
    And after 20 s it lies down asleep, z z Z over its head
    When a key is played
    Then it wakes and jumps

  @D-059 @D-060 @ST-51 @UC-18 @approved:agent @auto
  Scenario: With the music on, a pad and a bass play under the bells, and K4 turns them off
    Given the game started with C4 and the unicorn waiting at the first fence
    Then a pad and a bass go on sounding while it waits
    When K4 turns the music off
    Then it is quiet while it waits
    When K4 turns the music on again
    Then the pad and the bass sound again

Feature: Teach the unicorn a song
  The owner, 2026-11-14 (#84): "you teach, the unicorn learns is quite fun. So i can play zelda songs ... I would still
  keep a couple of songs that ppl cant rewrite. REC alone is fine ... the unicorn listens to you, no jumping ... it
  dances or does sth ... When u are finished, u can press save". Taught songs stay on the FM-1, never in the repository.

  @D-061 @ST-52 @UC-18 @approved:agent @auto
  Scenario: A parent teaches the unicorn a song, and it keeps it
    Given the game on MY SONG 4, not taught yet, and the music off
    Then the unicorn waits with TEACH ME
    When REC is pressed
    Then the unicorn listens: no fences, it dances a step to each note and the note floats up to it
    When C4, E4, G4 and A4 are played, K1 is turned back, C5 is played and C6 comes in over MIDI
    Then the unicorn has learned C4 E4 G4 C5 C5 (C6 moved down into the keys)
    When SAVE is pressed
    Then it says LEARNED!
    When the FM-1 is switched off and on, and the game opened on MY SONG 4
    Then the fences sing C4, E4, G4

  @D-061 @ST-52 @UC-18 @approved:agent @auto
  Scenario: The built-in songs cannot be taught over, and leaving while teaching keeps nothing
    Given the game on Twinkle Twinkle
    When REC is pressed
    Then nothing changes: PRESS A KEY
    When K3 goes to MY SONG 4, REC is pressed and two notes are played
    And HOME is held and the game picked again
    Then MY SONG 4 still says TEACH ME

  @D-061 @ST-52 @UC-18 @approved:agent @manual
  Scenario: A taught song's pad and bass follow its key
    Given a song in G major taught to MY SONG 1 on a real FM-1, the music on
    When it is played through
    Then the pad and the bass play G, C and D chords under the bells, and nothing sounds out of key

Feature: The games: choosing one
  The games in the Game mode (the owner, 2026-11-14: "Implement the rest (not the train) in the firmware"; 2026-11-15,
  the Night Train: "Fix the train and u can implement it").

  @D-062 @D-064 @D-504 @ST-53 @ST-55 @ST-112 @UC-18 @approved:agent @auto
  Scenario: SELECT turns from one game to the next
    Given the Game mode open on Unicorn Jump
    When SELECT is turned up
    Then Hiru Damatxo shows
    When SELECT is turned up again
    Then Aldapeko Sagarra shows
    When SELECT is turned up once more
    Then the Night Train shows
    When SELECT is turned up a fourth time
    Then Ocarina's girl waits in her forest
    When SELECT is turned up a fifth time
    Then Unicorn Jump shows again

Feature: The game: Hiru Damatxo
  The three little ladies of Donostia dance on La Concha's promenade to the traditional tune, a jump a note; they wait
  for her (the owner's sketch, 2026-11-14: the dance costume, no castanets, a fall, a seagull).

  @D-062 @ST-53 @UC-18 @approved:agent @auto
  Scenario: In Hiru Damatxo a key dances the next note
    Given Hiru Damatxo, K1 Easy and the music off
    When D4 is played
    Then the first dancer jumps and the txistu sings D4

  @D-507 @ST-113 @UC-18 @approved:owner @auto
  Scenario: In Hiru Damatxo a soft drum marks every other note
    Given Hiru Damatxo, K1 Easy and the music on
    When D4 is played
    Then a soft low drum sounds under the txistu

  @D-062 @ST-53 @UC-18 @approved:agent @auto
  Scenario: In Hiru Damatxo a wrong key sits a dancer down, and two bring the seagull
    Given Hiru Damatxo, K1 Key and the music off
    When C4 is played (the first note is D4)
    Then the first dancer sits down hard and the other two giggle behind their hands
    When C4 is played again
    Then a seagull cries, flies in low and poops on her head

  @D-062 @ST-53 @UC-18 @approved:agent @auto
  Scenario: In Hiru Damatxo PLAY plays the song, danced, and its end brings fireworks
    Given Hiru Damatxo
    When PLAY is pressed
    Then the song plays and the dancers dance it
    And at its end the three turn together, fireworks burst over the bay and ZORIONAK! shows

Feature: The game: Aldapeko Sagarra
  A golden late afternoon on a Basque hillside: the robin on the old apple tree sings the traditional tune a note a key,
  the sheep dance its end (the owner's sketch, 2026-11-14).

  @D-063 @ST-54 @UC-18 @approved:agent @auto
  Scenario: In Aldapeko Sagarra the robin sings each note in the voice K2 picks, the bird whistle an octave up
    Given Aldapeko Sagarra, K1 Easy and the music off
    When D4 is played
    Then the robin sings D4 on the organ
    When K2 is turned to the txistu and D4 is played
    Then the robin sings D4 on the txistu
    When K2 is turned to the bird whistle and E4 is played
    Then the robin sings E5, an octave above the key

  @D-507 @ST-113 @UC-18 @approved:owner @auto
  Scenario: In Aldapeko Sagarra a village dance plays under the tune
    Given Aldapeko Sagarra, K1 Easy, K2 the bird whistle and the music on
    When D4 is played
    Then a short bass D2 plays under it
    When K4 turns the music off and D4 is played
    Then the whistle sings alone

  @D-063 @ST-54 @UC-18 @approved:agent @auto
  Scenario: In Aldapeko Sagarra a wrong key drops an apple on a sheep, and two make it poop
    Given Aldapeko Sagarra, K1 Key and the music off
    When C4 is played (the first note is D4)
    Then an apple drops on a sheep's head: stars and a baa
    When C4 is played again
    Then that sheep leaves four droppings and the robin hides its eyes

  @D-063 @ST-54 @UC-18 @approved:agent @auto
  Scenario: In Aldapeko Sagarra PLAY plays the song, the sheep dance its end, and TXIRULIRULI!
    Given Aldapeko Sagarra
    When PLAY is pressed
    Then the song plays, and in its last part the sheep dance
    And at its end TXIRULIRULI! shows and the baserri's windows light

Feature: The game: the Night Train
  Old Number 7 steams across the desert at night, a chuff a note: the owner's sketch, 2026-11-15, the one their son
  liked most ("Sneeze is amazing. With maybe the dog barking and the driver kind of angry?"; "the train gets a star").

  @D-064 @ST-55 @UC-18 @approved:agent @auto
  Scenario: The train waits under the moon, and a key is a chuff
    Given the Night Train, K1 Easy and the music off
    Then Old Number 7 waits on the line under the moon, its lamp lit
    When G4 is played
    Then the marimba plays G4, the first note of the Railroad, a puff goes up and the engine moves on

  @D-064 @ST-55 @UC-18 @approved:agent @auto
  Scenario: In the train game a wrong key is a cough, and two in a row are a sneeze
    Given the Night Train, K1 Key and the music off
    When C4 is played (the first note is G4)
    Then the engine coughs black smoke
    When C4 is played again
    Then the engine sneezes: ah... ah... CHOO, its front rearing up and the driver's cap flying off
    And the puppy barks, the driver goes red and shakes his fist, and the sooty cloud blows back over them

  @D-064 @ST-55 @UC-18 @approved:agent @auto
  Scenario: K3 changes the train's song to Funiculì, funiculà
    Given the Night Train and the music off
    When K3 is turned
    Then the whistle blows and the top line says FUNICULI
    When A4 is played
    Then the marimba plays A4, the first note of Funiculì, funiculà in D

  @D-507 @ST-113 @UC-18 @approved:owner @auto
  Scenario: K2 changes the train's voice between a marimba and a pluck
    Given the Night Train and the music off
    When K2 is turned to the pluck and G4 is played
    Then the pluck plays G4, loud enough to hear
    When K2 is turned back
    Then the marimba plays the next notes

  @D-507 @ST-113 @UC-18 @approved:owner @auto
  Scenario: In the Night Train a strum answers each long note
    Given the Night Train and the music on
    When G4, the song's first note, is played
    Then the bass plays with it and the chord is strummed halfway through it

  @D-064 @ST-55 @UC-18 @approved:agent @auto
  Scenario: Eight right notes in a row in Key mode make the golden super train
    Given the Night Train and K1 Key
    When the Railroad's first eight notes are played right
    Then the engine turns gold, rainbow stars come from its stack and a cowboy gallops alongside

  @D-064 @ST-55 @UC-18 @approved:agent @auto
  Scenario: The song's end brings the train to Star Station, where it wins a star it keeps
    Given the Night Train on Funiculì, funiculà
    When PLAY is pressed
    Then the song plays with the train running it
    And at its end the train makes a golden run, then stops at Star Station
    And the sheriff throws a star onto the tender
    When the FM-1 is switched off and on again and the Night Train opened
    Then the star is still on the tender

  @D-064 @ST-55 @UC-18 @approved:agent @manual
  Scenario: The night line's life and sounds, in a play test
    Given the Night Train on a real FM-1, played by a child
    When a song is played through
    Then each line's end blows the whistle and rings the bell
    And along the line go telegraph poles with an owl, a ranch, a camp, a longhorn, prairie dogs and a jackrabbit, and now and then a canyon on a trestle
    And near the song's end the cacti the lamp lights open their flowers

Feature: The games: PLAY lights the keys
  PLAY plays a game's song by itself; each key lights as its note sounds, so a child sees the song before playing it
  (the owner, 2026-11-15: "Maybe just the play button").

  @D-065 @ST-56 @UC-18 @approved:owner @auto
  Scenario: In Unicorn Jump PLAY runs the song by itself, each fence's key lit as its note sounds
    Given Unicorn Jump on Twinkle Twinkle
    When PLAY is pressed
    Then the unicorn runs the song by itself, jumping each fence as its bell sounds
    And C4 lights for the first fence, C4 again for the second, then G4, the other keys dark

  @D-065 @ST-56 @UC-18 @approved:owner @auto
  Scenario: While a game plays its song on PLAY, each note's key lights as the note sounds
    Given Hiru Damatxo, Aldapeko Sagarra or the Night Train
    When PLAY is pressed
    Then the song plays by itself, and each note's key lights as it sounds, the other keys dark

Feature: The game: Ocarina
  A forest girl plays the ocarina; the forest is a pencil sketch, and each note runs watercolour into it (the owner and
  their daughter, 2026-12-31 to 2027-01-01, #480).

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: Ocarina's girl waits in a pencil forest, and in Easy any key plays the song's next note
    Given Ocarina, K1 Easy and the music off
    Then she waits with her ocarina in a pale forest, the song's next notes over her
    When any key is played
    Then the song's note sounds, a finger lifts, and the forest takes more colour

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: In Key mode the next note's key lights; a wrong key makes Argi cross, and two in a row something silly
    Given Ocarina, K1 Key and the music off
    Then only the key of the next note is lit, and its letter is in the note
    When a wrong key is played
    Then Argi turns red and says nuh-uh, and the song waits
    When wrong keys are played again, two in a row
    Then she sneezes leaves, the next time a bubble grows, and then an acorn drops on her head

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: In Ocarina PLAY plays the song with its rhythm, each note's key lit
    Given Ocarina, the music off
    When PLAY is pressed
    Then Ocarina Song plays with its rhythm
    And each note's key lights as it sounds, the other keys dark

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: The song's end paints Ocarina's whole forest
    Given Ocarina, K1 Easy
    When the song's last note is played
    Then the whole forest is painted, with stars in it
    And after a while the song waits at its first note again, in a pencil forest

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: A parent teaches Ocarina a song with its rhythm, and the unicorn knows it too
    Given Ocarina, K3 on MY SONG 1, not taught yet: Teach me!
    When REC is pressed, a song is played with long and short notes, and REC is pressed
    Then PLAY gives it back with its long and short notes, after a power-off too
    And MY SONG 1 in Unicorn Jump has the same notes

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: A taught song longer than eight bars plays to its end
    Given a song of 64 quick notes and two long ones taught to MY SONG 1 in Ocarina
    When PLAY is pressed
    Then the song plays on past its eighth bar, in time, to its last note

  @D-504 @ST-112 @UC-18 @approved:agent @auto
  Scenario: Left waiting, the girl falls asleep until a key
    Given Ocarina left alone for 20 s
    Then she sleeps
    When a key is played
    Then she wakes and the song goes on

Feature: The guided mode
  Lessons for a grown-up who never made a beat, a step at a time (ST-57, #98). Its own simple controls (#94): K1-K4 the
  mixer, ALGORITHM the tempo, PRESETS the drums, OCT the key, SELECT the step, HOME tapped the lessons. The screen is
  layout E (the owner, 2026-11-16): what to do the largest, the sequencer, the knobs.

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: Guided opens on lesson 1, step 1, and says what to do
    Given the FM-1 just switched on
    When HOME is held, SELECT turned to Guided and HOME pressed twice
    Then the screen shows "1 WHAT'S IN A BEAT" and "1 / 14", "Press PLAY" in amber in the large font, the step's words
    And under them the lesson's song in a 16-step sequencer (kick, snare, hats, bass, chord, melody), and the four knobs

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: A step done shows a green tick and sounds a chime
    Given Guided on step 2, "Turn K1 up"
    When K1 is turned up to 6
    Then the screen shows a green tick and "Done!", and two clicks sound

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: SELECT turns the guided mode's steps
    Given Guided on step 1
    When SELECT is turned one click clockwise, then another, then one back
    Then the screen shows step 2, step 3, then step 2

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: HOME tapped shows the lessons, and HOME opens the chosen one
    Given Guided on step 3
    When HOME is tapped
    Then the lessons show, lesson 1 "WHAT'S IN A BEAT" with its 14 steps and the others coming soon
    When HOME is tapped again
    Then lesson 1 opens at step 1

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: K1 to K4 are the guided mode's mixer
    Given Guided on step 1 and its song playing, only the chords up (K3 at 8)
    When K3 is turned down to 0
    Then the song goes silent

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: The three drum keys play the kick, the snare and the hat on their own
    Given Guided on step 7, just the drums
    Then C4, D4 and E4 light: KICK, SNARE, HAT
    When C4 is played
    Then the kick sounds and the sequencer shows the kick alone

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: REC in lesson 1 says that REC comes in lesson 2
    Given Guided on step 1
    When REC is pressed
    Then the screen says "REC comes in lesson 2" in red and nothing records or sounds

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: A key outside the key is named and said not to be in the key
    Given Guided on step 13, where you play the melody
    Then the keys of A minor light and the black keys stay dark
    When D#4 is played
    Then it sounds and the screen says "D#: not in the key" in red

  @D-068 @ST-57 @UC-19 @approved:owner @auto
  Scenario: The guided mode opens on the lesson and step it was on, over power-off
    Given Guided on step 5
    When the FM-1 is switched off and on again and Guided opened
    Then it opens on step 5 of 14

  @D-068 @ST-57 @UC-19 @approved:owner @manual
  Scenario: Lesson 1, played through by a grown-up who never made a beat
    Given a real FM-1 in Guided mode, and a grown-up who never made a beat, who reads only the screen
    When they go through lesson 1's 14 steps
    Then every step says clearly what to do, and they can do it without help

Feature: Glide and mono (ST-46)
  How a synth track plays its notes (API 27, D-073). The engine part: the screen that sets it is R-237, still open.
  Checked by the unit gate, which measures the pitch in the rendered sound, on the Basic synth and on the engines.

  @D-073 @ST-46 @UC-07 @approved:owner @auto @gate:unit
  Scenario: A key pressed while another is held slides there over the glide time
    Given a synth track with a glide of 200 ms
    When C4 is held and G4 pressed
    Then G4 starts near C4, is between them after 100 ms and at G4 after 200 ms
    And with no glide G4 sounds at once

  @D-073 @ST-46 @UC-07 @approved:owner @auto @gate:unit
  Scenario: A mono track sounds the last key, and goes back to the key still held
    Given a synth track set to mono
    When C4 is held and G4 pressed
    Then one note sounds, G4
    When G4 is let go while C4 is still held
    Then C4 sounds again, without a new attack in legato

Feature: One pattern for the tracks (ST-84)
  @D-074 @ST-84 @approved:owner @auto
  Scenario: The bass and the drums follow the tracks' pattern
    Given the BASS track's IDEAS page
    Then K3 is SPEED, and on PLAY K4 PLUS offers the octave and the fifth
    And on the DRUMS track's AUTO page K3 is FEEL and K4 GHOSTS

Feature: The chords' HELP steps (ST-79)
  @D-075 @ST-79 @approved:owner @auto
  Scenario: The chords' HELP steps from Free to Pads
    Given the CHORDS track's PLAY page on HELP Free
    When K1 is turned three clicks clockwise
    Then HELP shows Key, then Shapes, then Pads

  @D-075 @ST-79 @approved:owner @auto
  Scenario: One note held on Key lights a chord of the key around it
    Given C major on HELP Key
    When A3 is held
    Then C4 and E4 light full, the row lights Am, and SELECT then lights F's notes

  @D-075 @ST-79 @approved:owner @auto
  Scenario: TRANSPOSE whites plays the key on the white keys
    Given E-flat major on HELP Free with TRANSPOSE on whites
    When C4, E4 and G4 are played
    Then E-flat, G and B-flat sound and the screen names Eb

  @D-075 @ST-79 @approved:owner @auto
  Scenario: Shapes lights the chord to play and the next one
    Given HELP Shapes on Pop I-V-vi-IV in C major
    Then C, E and G light full and G, B and D half
    When SELECT is turned one click
    Then G, B and D light full and A, C and E half

Feature: The chord pads and the progressions (ST-80)
  @D-076 @ST-80 @approved:owner @auto
  Scenario: Pads: C plays I and D plays ii in every key
    Given D major on HELP Pads
    When C4 is pressed, then D4 with C#4 held
    Then D major sounds, then Em7, and the screen draws every key with its chord or colour

  @D-161 @ST-80 @approved:owner @auto
  Scenario: Adjacent chord pad roots rise across the keyboard
    Given F major on HELP Pads with Root voicing at Oct 0
    When the first eight white pads are played from left to right
    Then the roots sound Bb3, C4, D4, E4, F4, G4, A4 and Bb4 in order

  @D-076 @ST-80 @approved:owner @auto
  Scenario: PROGRESSION opens a numbered menu
    When K2 PROGRESSION is turned on Pads
    Then a list shows numbered progressions, None, Mine, Follow bass and Follow melody first, each with its style and numerals

  @D-274 @ST-80 @UC-03 @approved:owner @auto
  Scenario: Pads play progression steps and jump between groups
    Given F major on HELP Pads with Pop I-V-vi-IV selected
    When F3, G3, A3, AGAIN, NEXT and F4 are played
    Then the roots sound F3, C4, D4, D4, Bb3 and F4
    When K2 opens the browser and K1 advances twice
    Then the groups shown are Neo soul then Hip hop
    And a repeated chord keeps its key while NEXT follows both occurrences
    And AGAIN repeats a suggestion without moving NEXT

Feature: How the pads play a chord (ST-81)
  @D-274 @ST-80 @UC-03 @approved:agent @auto
  Scenario: Play both extra Funk sets from the end of the progression list
    Given D major on HELP Pads
    When Turn is selected and F4 then E5 are played
    Then F sharp minor and the B minor seventh turnaround each have their own pad
    When the key changes to E major and Lift is selected
    Then F4 starts the four-chord climb on F sharp minor seventh

  @D-077 @ST-81 @approved:owner @auto
  Scenario: FEEL pianist plays the bass first and the inner notes softer
    Given HELP Pads with FEEL on pianist
    When a pad is pressed
    Then the lowest note sounds first, the inner notes 10 to 40 ms later and softer, and the top note louder

Feature: Chord ideas (ST-82)
  @D-079 @ST-82 @approved:owner @auto
  Scenario: A chord idea lights its next chord a bar ahead and fills 4 bars
    Given IDEAS on Neo soul, idea 1 (ii-V-I, push)
    When PLAY is pressed
    Then Dm9 lights full and G13 half, and the idea lasts 4 bars, Cmaj7 held for the last two

Feature: Chord auto: song parts (ST-83)
  @D-080 @ST-83 @approved:owner @auto
  Scenario: AUTO plays the style's verse, then the chorus from the next bar
    Given AUTO on Neo soul, stopped
    When G3 (VERSE, calm) is pressed
    Then the verse plays on its own
    When B4 (CHORUS, energy) is pressed
    Then the chorus starts on the next bar, busier and louder

Feature: The sequencer: SONG (ST-85)
  @D-081 @ST-85 @approved:owner @auto
  Scenario: SONG adds a sequence after the cursor, and asks before deleting one
    Given a song of blocks 1, 2 with the cursor on block 1 and the song stopped
    When the key of sequence 3 is pressed
    Then the song is 1, 3, 2
    When EDIT and the key of sequence 3 are pressed
    Then the screen asks "Delete sequence 3?"
    When EDIT and the same key are pressed again
    Then sequence 3 and its block are gone

Feature: The sequencer: SEQUENCE (ST-86)
  @ST-86 @UC-20 @D-471 @approved:agent @auto
  Scenario: EDIT and REC clear the track and stay on the page
    Given a track with a take, on SEQUENCE
    When EDIT and REC are pressed
    Then the track is empty and SEQUENCE still shows
    Given SONG with a sequence twice
    When EDIT and REC are pressed, and SAVE is held
    Then SONG shows both blocks, with the notes back

  @D-082 @ST-86 @approved:owner @auto
  Scenario: A take is undone with SAVE held, and quantize keeps what was played
    Given sequence 1 playing, MELODY recorded with one take
    When QUANTIZE is set to 1/16 and back to off
    Then the notes play on the grid and then as played again
    When SAVE is held
    Then the take is gone

  @D-260 @ST-86 @approved:owner @auto
  Scenario: A note played just before the loop's end plays on its first step
    Given a one-bar loop on SEQUENCE at 90 BPM, recording on MELODY
    When C4 is played 80 ms before the loop ends
    Then C4 plays on the loop's first step, on the beat, in every later loop

  @D-260 @ST-86 @approved:owner @auto
  Scenario: A note played just before PLAY plays on the first step
    Given SEQUENCE stopped with REC armed on MELODY
    When E4 is played 200 ms before PLAY and let go before it
    Then E4 plays on the loop's first step in every later loop

  @D-260 @ST-86 @approved:owner @auto
  Scenario: A key held when PLAY is pressed plays on the first step
    Given SEQUENCE stopped with REC armed on MELODY
    When G4 is pressed 400 ms before PLAY and held while PLAY is pressed
    Then G4 plays on the loop's first step in every later loop

  @D-241 @ST-86 @approved:owner @auto
  Scenario: SWING reads off when it is straight
    Given a melody track on SEQUENCE
    Then SWING reads off
    When K2 turns one step
    Then SWING reads 54 %

Feature: The sequencer: STEPS (ST-87)
  @D-083 @ST-87 @approved:owner @auto
  Scenario: STEPS writes only with REC on and removes with EDIT
    Given STEPS on DRUMS, the cursor on beat 1 and REC off
    When the kick key is pressed
    Then the kick sounds and nothing is written
    When REC is on and the kick key is pressed
    Then a kick is on beat 1 and its key lights
    When EDIT and the kick key are pressed
    Then the kick is removed

  @D-160 @ST-87 @approved:owner @auto
  Scenario: STEPS records in time when REC is armed during playback
    Given a stopped one-bar sequence in STEPS and COUNT-IN Off
    When PLAY is pressed and REC is armed after playback starts
    And C4 is played after the first beat
    Then C4 plays in the same position in the following loop

  @ST-87 @approved:owner @auto
  Scenario: STEPS opens at the bar playing and keeps the place across tracks
    Given a two-bar sequence with drums and bass, playing in bar 2
    When SEQ is tapped twice on the drums track
    Then STEPS shows bar 2 with the cursor at 2.1, its rows in keyboard order
    When bar 1 plays
    Then STEPS shows bar 1
    When K2 STEP turns two steps
    Then the cursor stays at 1.1.3 while bar 2 plays
    When ALGORITHM turns to the bass track
    Then STEPS shows the bass at 1.1.3 with the bass's own grid and octave
    When K1 GRID turns to 1/8T
    Then the cursor reads 1.1.2, the triplet step it falls in, and the notes keep their timing
    When K2 STEP turns one step
    Then the cursor reads 1.1.3 and no note is written

  @ST-87 @approved:owner @auto
  Scenario: Fixing one note in STEPS changes only that note
    Given a melody with the chord C4 E4 G4 on beat 1, stopped, in STEPS at 1.1
    When E4 is played with REC off
    Then E4 is outlined and K3 and K4 show E4's length and velocity
    When K4 VELOCITY turns down four steps
    Then only E4 is quieter
    When EDIT and E4 are pressed
    Then E4 is removed and C4 and G4 stay
    When REC is on and D4 and F4 are held together, then let go
    Then D4 and F4 are written at 1.1 and the cursor moves to 1.2
    When K2 STEP turns back one step and EDIT is tapped
    Then the step 1.1 is empty

  @ST-88 @approved:owner @auto
  Scenario: A knob turned while recording becomes a MOTION lane
    Given REC on while sequence 1 plays
    When CUTOFF is turned on a sound page
    Then MOTION lists CUTOFF with its values in Hz, and EDIT tapped on it clears it

  @ST-88 @auto
  Scenario: A level move recorded on MOTION plays back on the next loop
    Given the melody's sequence one bar long with MOTION open
    When EDIT is held and K1 turned
    Then the list of targets shows and K1 holds LEVEL
    When REC is on while it plays and K1 turns LEVEL off in beat 2 and back to 0 dB in beat 3
    Then on the next loop a key played in beat 2 is silent and one played after beat 3 is heard

  @ST-88 @auto
  Scenario: A drums track's CUTOFF filters the beat on its mix
    Given the drums track's sequence page with MOTION open
    Then K1 holds CUTOFF, open, and K2 to K4 REVERB, DELAY and DRIVE
    When K1 turns CUTOFF to its bottom
    Then a shaker played again is under 2 % of its level

  @ST-88 @auto
  Scenario: SAVE held undoes the take's motion
    Given the melody's sequence with MOTION open, REC on and playing
    When K3 turns REVERB up over beat 2
    Then its line shows over the notes and fewer moves are left
    When SEQ opens STEPS
    Then MOTION stays open over the steps
    When SAVE is held
    Then the take is undone, the line is gone and 500 moves are left

  @ST-85 @D-282 @approved:owner @auto
  Scenario: EDIT + SEQ on SEQUENCE copies the sequence to the next empty one and selects it
    Given sequence 1 holds a note and SEQUENCE shows it
    When SEQ is pressed with EDIT held
    Then sequence 1 is copied to sequence 2, with its motion, and sequence 2 is the one selected
    When SONG shows and sequence 1's key is held and sequence 3's tapped
    Then sequence 1 is copied to sequence 3 and sequence 3 is the one selected

  @ST-85 @D-282 @approved:owner @auto
  Scenario: LENGTH doubled repeats the bars, and SAVE held undoes it
    Given the melody's sequence one bar long with a note at its start
    When K4 LENGTH turns to 2 bars and settles
    Then bar 2 repeats bar 1, with its motion, and it says so
    And the note sounds again at the start of bar 2
    When SAVE is held
    Then the sequence is one bar long again with its one note

  @ST-85 @D-282 @approved:owner @manual
  Scenario: A sequence copied while the song plays, and with no sequence empty
    Given a song playing on SONG
    When a sequence key is held and a dark one tapped
    Then the copy plays from the next bar
    Given the 16 sequences all hold notes and SEQUENCE shows
    When SEQ is pressed with EDIT held
    Then it says no sequence is empty and nothing is copied

  @ST-87 @D-283 @approved:owner @auto
  Scenario: Steps selected on STEPS are copied right after themselves and moved, and SAVE held undoes the move
    Given the melody's STEPS with notes on steps 1 to 4 and the cursor on step 1
    When K2 turns three steps with EDIT held and EDIT is let go
    Then steps 1-4 are selected
    When SEQ is pressed with EDIT held
    Then the notes are copied to steps 5-8 and the copy is selected
    When K2 turns two steps
    Then the copy moves to steps 7-10
    When SAVE is held
    Then the move is undone and the copy stays

  @ST-87 @D-283 @approved:owner @auto
  Scenario: One step selected on STEPS moves onto the next and is erased, and SAVE held brings it back
    Given the melody's STEPS with notes on steps 1 to 4 and the cursor on step 3
    When EDIT is held without a turn and let go
    Then step 3 is selected
    When K2 turns one step
    Then its note moves to step 4 and the note there goes
    When EDIT is tapped
    Then step 4 is cleared
    When SAVE is held
    Then its note is back on step 4

  @ST-87 @D-283 @approved:owner @manual
  Scenario: A selection on STEPS is dropped by a key and by 5 seconds of nothing
    Given steps selected on STEPS
    When a key is pressed
    Then the selection is gone and the key plays
    Given steps selected again
    When nothing changes for 5 seconds
    Then the selection is gone

  @ST-86 @approved:owner @auto
  Scenario: A drums track's sequence shows the sounds it uses in keyboard order, and says how to begin when empty
    Given the drums track and its sequence page, with no notes
    Then the page says how to record live and how to open STEPS
    When REC and PLAY are on and the snare, the kick and the clap are played in that order
    Then their rows show in keyboard order, kick, snare, clap, each 8 pixels high or more

  @ST-86 @approved:owner @auto
  Scenario: More drum sounds than fit scroll only to a key played by hand
    Given the drums track's sequence page and eighteen sounds recorded, the last played by hand
    Then the rows show the last sound, and how many rows are out of sight above
    When the sequence plays
    Then the rows stay where they are
    When the kick is played by hand
    Then the rows show the kick at the top, and how many rows are out of sight below

  @D-269 @ST-86 @approved:owner @auto
  Scenario: SEQUENCE shows the four tracks, SCL mutes the track and PLAY starts at the cursor
    Given a one-bar melody with C5 300 ms in, on SEQUENCE, stopped
    When K4 turns two clicks and PLAY is pressed
    Then the loop starts at beat 3 and C5 sounds when the loop comes round
    When SCL is pressed, K4 turns back and PLAY is pressed
    Then MELODY shows MUTED and nothing is heard
    And SEQ held shows the melody's sequence with MUTED on top

  @D-266 @ST-86 @approved:owner @auto
  Scenario: SEQ tapped and held move between the track's sequence, STEPS, SEQUENCE and SONG
    Given a melody with two notes in sequence 1
    When SEQ is tapped on MELODY PLAY
    Then the melody's sequence shows
    When SEQ is tapped again
    Then STEPS shows, and tapped again the melody's sequence
    When SEQ is held
    Then SEQUENCE shows, and SEQ tapped shows SONG
    When SEQ is held on SONG
    Then the melody's sequence shows again
    And from MELODY PLAY, SEQ held shows SEQUENCE

  @D-266 @ST-86 @approved:owner @auto
  Scenario: A drums sequence is the DRUMS PLAY page with the sequence's name, LEVEL, TUNE, QUANTIZE and LENGTH
    Given a kick and a snare recorded on DRUMS
    When SEQ is tapped on DRUMS PLAY
    Then DRUMS SEQ 1 shows the rows of the beat, the kit on the right of the top line
    When the tom is played and K1 and K2 turn
    Then the tom's LEVEL and TUNE change and it plays at its new pitch
    And K3 turns QUANTIZE and K4 LENGTH

  @D-266 @ST-86 @approved:owner @auto
  Scenario: A drums sequence marks the keys that play a sample with a pink dot
    Given a slice put on F4 of MY KIT 2, and the kick and F4 recorded
    When SEQ is tapped on DRUMS PLAY
    Then the slice's row has a pink dot and the kick's has none

  @D-266 @ST-86 @approved:owner @auto
  Scenario: A melody's sequence shows one piano down the left that follows the notes played and OCT
    Given a melody with C5 and E5 in sequence 1
    When SEQ is tapped on MELODY PLAY
    Then one piano down the left shows around C5 and E5, its C keys named
    When F3 is played
    Then the piano scrolls down to F3
    When OCT+ is pressed twice
    Then the piano moves two octaves up
    And K1 turns SWING, K2 STRENGTH, K3 QUANTIZE and K4 LENGTH

Feature: The song kept over power-off (ST-89)
  @D-085 @ST-89 @approved:owner @auto @smoke
  Scenario: The song is there after a power-off
    Given a song of three sequences
    When the FM-1 is switched off and on
    Then the same song plays

  @R-1074 @D-480 @UC-04 @approved:owner @auto
  Scenario: A song keeps the changes made to its sounds
    Given Rolling Wah on CHORDS with its LFOs and its DCO page changed, not saved in USER
    When the FM-1 is switched off and on
    Then its pages show the changed values, and it plays

  @R-1075 @D-480 @UC-04 @approved:owner @auto
  Scenario: TRACKS says whether the song is saved
    Given notes just recorded and the song stopped
    When TRACKS shows
    Then it says Not saved yet, and a few seconds later Saved and how full the song is

  @R-1076 @D-480 @UC-04 @approved:owner @auto
  Scenario: A song too big for the FM-1 says so
    Given a kept song that fills 95% of the room
    When a sequence is copied and it no longer fits the place for the song
    Then a card says Song full: not saved, again at each STOP, and TRACKS says so too
    And after a power-off the song kept before is there

  @R-1077 @D-480 @UC-04 @approved:owner @auto
  Scenario: A song of 1,800 notes is there after a power-off
    Given a song of ten sequences of 180 notes
    When the FM-1 is switched off and on
    Then SONG shows the ten sequences, and the song plays

  @R-1078 @D-481 @UC-04 @auto
  Scenario: A full song is there after a power-off
    Given 80 notes on each of six tracks, copied to all 16 sequences (7,680 notes)
    When the FM-1 is switched off and on
    Then SONG shows the 16 sequences, and the song plays
    And every note is as it was, also when all of them were played by hand

  @R-1079 @D-481 @UC-04 @gate:unit @auto
  Scenario: A power cut while the song is saved breaks no sequence
    Given a kept song of 16 full sequences, six of them changed
    When the power goes at any step of the save
    Then each sequence is as it was or as it is now, and the next save works

  @R-1080 @D-481 @UC-04 @gate:unit @auto
  Scenario: A song kept by the firmware before still loads
    Given a song kept by the firmware before API 112
    When the FM-1 is switched on with this firmware
    Then its sequences and their order are there, and stay there once it is saved the new way

  @R-1081 @D-481 @gate:unit @approved:owner @auto
  Scenario: The song is kept over what another firmware left
    Given another firmware's data in the place for the song
    When a song is saved
    Then it is kept, and nothing of the other data is read as a song

Feature: fmini-1's Minimoog engine (ST-70)
  @D-086 @ST-70 @auto
  Scenario: An FMini sound plays its note in tune and stops when released
    Given hello on FMini SINE SOLO
    When C4 is held and let go
    Then C4 sounds in tune, and is silent after its release

  @D-086 @ST-70 @gate:unit @auto
  Scenario: FMini plays the owner's 66 picks, four notes at most a track
    Given each of the 66 FMini sounds the owner picked
    When a note is held and let go
    Then it sounds below the mix's clip and ends after its release, and a fifth note on LUSH STRINGS takes the oldest

Feature: The effects bus (ST-69)

  @D-102 @ST-69 @auto @gate:unit
  Scenario: Delay tone softens the echo
    Given the delay receives a short impulse
    When its tone is changed from brightest to darkest
    Then the first echo has a lower peak at the same delay time
    And the dry impulse keeps its level

  @D-072 @ST-69 @auto
  Scenario: FX opens a live performance page and delay
    Given a synth track is ready to play
    When FX opens PERFORM and another tap opens DELAY
    And K3 raises the delay send
    Then the track's note and its echo sound
    And holding FX returns to PERFORM
    And HOME returns to the track

  @D-103 @ST-69 @auto @gate:unit
  Scenario: Room pre-delay delays only the wet onset
    Given a dry sound and the same sound with a room send
    When the room pre-delay is set to 100 ms
    Then the wet onset moves by 100 ms and the dry sound starts as before

  @D-072 @ST-69 @auto
  Scenario: FX opens a live reverb page
    Given a synth track is ready to play
    When FX steps through PERFORM and DELAY to REVERB
    And the room send and pre-delay are raised
    Then a note has an audible room tail

  @D-104 @ST-69 @auto @gate:unit
  Scenario: Dirt crushes on one track with a dry bypass
    Given DIRT crush is raised on one track
    When samples pass through DIRT at full mix
    Then the output is quantized
    And zero mix passes the same samples unchanged

  @D-072 @ST-69 @auto
  Scenario: FX opens the track dirt page
    Given a synth track is ready to play
    When FX steps through PERFORM, DELAY and REVERB to DIRT
    And the crush amount is raised
    Then the DIRT screen shows the altered transfer curve
    And the track still sounds with full mix and with zero mix

  @D-072 @ST-69 @auto
  Scenario: PERFORM switches live effect pairs
    Given PERFORM is open with DUB selected
    When X and Y are turned and a note is played
    Then the note echoes
    And SELECT steps through SPACE and DIRT

  @D-105 @ST-69 @auto @gate:unit
  Scenario: Performance pairs preserve the track settings
    Given a track with its original effects
    When DUB, SPACE, and DIRT are applied in turn
    Then their audible effects are added while the base settings stay available

  @D-166 @ST-69 @auto @gate:unit
  Scenario: DUB time sweeps continuously during a held tone
    Given a sustained tone and DUB with echo on
    When Y is advanced repeatedly
    Then adjacent-sample changes stay below twice the peak of the held-Y signal in the test fixture

  @D-162 @ST-69 @auto @gate:unit
  Scenario: PERFORM bypass transitions stay continuous
    Given a sustained tone with WAH or SPACE bypassed
    When the effect moves to its first active step
    Then the dry and processed paths crossfade without a hard sample edge

  @D-106 @ST-69 @auto @gate:unit
  Scenario: WAH emphasizes its sweep band
    Given WAH sweeps near 1 kHz
    When 100 Hz and 1 kHz tones play at equal input levels
    Then WAH attenuates the 100 Hz tone more strongly

  @D-072 @ST-69 @auto
  Scenario: PERFORM opens WAH one step before DUB
    Given PERFORM shows DUB
    When SELECT moves back one step
    Then WAH shows its SWEEP and SHARPNESS controls

  @D-107 @ST-69 @auto @gate:unit
  Scenario: Wobble sweeps cutoff on one track
    Given WOBBLE is active on the selected track
    When SPEED and DEPTH are changed
    Then the cutoff cycles at that speed and bypasses at zero depth
    And the other track keeps its original samples

  @D-072 @ST-69 @auto
  Scenario: PERFORM opens WOBBLE after DIRT
    Given PERFORM shows DIRT
    When SELECT moves forward one step
    Then WOBBLE shows its SPEED and DEPTH controls

  @D-108 @ST-69 @auto @gate:unit
  Scenario: FMini cutoff edits affect a held note
    Given an FMini sound with a note held
    When its cutoff is closed
    Then the held note becomes quieter without releasing
    And reselecting the sound restores its original filter settings

  @D-072 @ST-69 @auto
  Scenario: PERFORM FILTER edits the current FMini sound
    Given an FMini sound is selected and PERFORM FILTER is open
    When K3 and K4 are turned
    Then FILTER shows the edited cutoff and resonance

  @D-072 @D-110 @ST-46 @auto @smoke
  Scenario: EDIT opens the native FMini oscillator and filter
    Given an FMini sound is selected
    When EDIT opens OSC and SELECT moves to FILTER
    Then K1 sets the same native cutoff shown in PERFORM FILTER
    And HOME returns to playing

  @D-110 @ST-46 @auto @gate:unit
  Scenario: FMini oscillator edits affect a held note
    Given oscillator 1 of an FMini sound is playing a note
    When its waveform changes
    Then the held note uses the new waveform

  @D-072 @D-111 @ST-46 @auto
  Scenario: ENV opens the native FMini contours
    Given a Producer track plays an FMini sound
    When ENV is pressed twice
    Then the first press opens F.ENV and the second opens A.ENV
    And the amp release is editable

  @D-111 @ST-46 @auto @gate:unit
  Scenario: FMini envelope edits change the amp release
    Given two notes play with the same FMini attack and sustain
    When the second note has a longer release
    Then the second note keeps sounding longer after it is let go

  @D-112 @ST-46 @auto
  Scenario: VOICE changes the track bend range
    Given a Basic sound is playing
    When VOICE sets BEND RANGE to 12 semitones
    Then full upward pitch bend raises the note by an octave

  @D-072 @D-113 @ST-46 @auto
  Scenario: LFO opens the editable FMini modulation
    Given a Producer track with an FMini sound selected
    When LFO is pressed
    Then the rate, depth, target and waveform can be edited

  @D-113 @ST-46 @auto @gate:unit
  Scenario: FMini LFO changes a held sound
    Given an FMini note held with a square LFO
    When the editable route targets volume
    Then the held note cycles between two levels

  @D-114 @ST-46 @auto
  Scenario: MOD applies a signed cutoff route
    Given FMini MOD routes the wheel to cutoff with a negative amount
    When the modulation wheel is raised during a note
    Then the held note becomes darker
    And clearing the wheel restores the original cutoff

  @D-114 @ST-46 @auto @gate:unit
  Scenario: Wheel offsets preserve base FX sends
    Given the track has base delay and reverb sends
    When signed wheel offsets change those sends
    Then the audible send changes and the base settings remain available

  @D-115 @ST-46 @auto
  Scenario: FILTER shows the FMini spectrum while playing
    Given FMini FILTER is open
    When a note plays on the selected track
    Then its spectrum shows behind the cutoff curve

  @D-115 @ST-46 @auto @gate:unit
  Scenario: Spectrum measures the selected FMini track
    Given a C4 sine plays on the selected track
    When the spectrum window is read
    Then it peaks near the note's fundamental
    And sound from another track does not appear in the selected spectrum

  @D-116 @ST-46 @auto
  Scenario: Sound Edit plots the sounding note's markers
    Given an FMini sound is selected in Sound Edit
    When a note is played across F.ENV, A.ENV and LFO
    Then their graphs show live markers while the voice sounds

  @D-116 @ST-46 @auto @gate:unit
  Scenario: FMini motion reports live contour and phase
    Given a note plays on the selected FMini track
    When the note is released
    Then the contour levels fall as the LFO phase advances

  @D-093 @ST-69 @gate:unit @auto
  Scenario: The effects bus delays, drives and choruses a track's sound by its sends, and ends
    Given a track that sends to the delay, the drive or the chorus
    When it plays a click, a loud square or a tone, then stops
    Then the click repeats after the delay's time, quieter, the square is clipped softly, the chorus adds a moving copy, and all end in silence

Feature: FM-106's Juno-106 engine (ST-71b)
  @D-090 @ST-71b @auto
  Scenario: A Juno-106 sound plays its note in tune and stops when released
    Given hello on Juno-106 Flutes
    When C4 is held and let go
    Then C4 sounds in tune, and is silent after its release

  @D-090 @ST-71b @gate:unit @auto
  Scenario: The Juno-106 plays the owner's 28 picks, five notes at most a track
    Given each of the 28 Juno-106 sounds the owner picked
    When a note is held and let go
    Then it sounds below the mix's clip and ends after its release, and six notes on Synth Pad sound five voices

Feature: The Sound Browser (ST-68)
  @ST-46 @UC-07 @auto
  Scenario: Factory preset labels use title case
    Given the MELODY track on PLAY
    When I choose a factory FMini sound in PRESETS
    Then the Sound Browser shows its preset label in title case beneath the uppercase group
    When I open Sound Edit
    Then the header uses the same capitalization convention

  @D-087 @ST-68 @auto
  Scenario: PRESETS opens the sound list on the track's group, K1 jumps a group while it shows, and it closes 2 s after
    Given the CHORDS track on PLAY
    When PRESETS is turned, then turned two more, and K1 is turned
    Then the list shows Keys at CLAV SOFT, then HARPSICHORD, then Organ at FULL ORGAN
    When a key is held for 2.4 s and let go
    Then the list stays open while it is held and closes 2 s after, and K1 is then the page's own

Feature: ARP on every track (ST-77, ST-78)
  @D-088 @ST-77 @approved:owner @auto
  Scenario: ARP plays the notes held up in 16ths, and latch keeps it going
    Given MELODY with ARP on, MODE up, RATE 1/16
    When C4, E4 and G4 are held
    Then C4, E4, G4 play in turn in 16ths
    When ARP is tapped twice and the keys let go
    Then the pattern goes on

  @D-088 @ST-78 @approved:owner @auto
  Scenario: ARP on the drums repeats a hat at the rate
    Given DRUMS with ARP on, RATE 1/32 and RAMP crescendo
    When the hat key is held
    Then the hat repeats in 32nds, getting louder

  @D-088 @ST-78 @UC-10 @approved:agent @auto
  Scenario: Trap Burst rolls into the next bar
    Given DRUMS with the ARP settings open at RATE 1/8
    When SELECT turns three steps left from Straight
    And the rim key is held through a bar
    Then four hits fill steps 7 and 8
    And six hits fill steps 15 and 16 before the next downbeat

  @D-259 @ST-77 @approved:owner @auto
  Scenario: ARP plays from SEQUENCE and the SONG page
    Given MELODY on a quick, clean sound
    When SEQ shows SEQUENCE and ARP is tapped
    And C4 is held
    Then it repeats in 16ths
    When the SONG page shows and C4 is held
    Then it repeats in 16ths
    When ARP is tapped again
    Then C4 plays once

  @D-259 @ST-77 @approved:owner @auto
  Scenario: ARP arpeggiates ENV's notes and chords on the drums
    Given DRUMS with the tom played, and ENV showing NOTES
    When ARP is tapped and C4 is held
    Then the tom repeats in 16ths at C4's level
    When ENV shows CHORDS and C4 is held
    Then the chord's notes play in turn in 16ths
    When ARP is tapped again and C4 is held
    Then the chord plays

Feature: Bass Something 2 (ST-92)

  @D-095 @ST-92 @auto @gate:unit
  Scenario: The Sound Browser selects each picked Bass Something 2 patch
    Given the owner's eleven Bass Something 2 picks
    When each sound is chosen in the Sound Browser
    Then the track plays the matching upstream factory patch

  @D-095 @ST-92 @auto @gate:unit
  Scenario: Bass Something 2 plays one voice per track
    Given two tracks with Bass Something 2 patches
    When two keys overlap on one track while the other holds a note
    Then the first track sounds one voice and the other keeps its note

  @D-095 @ST-92 @auto
  Scenario: Square Solo plays the selected note and releases it
    Given Square Solo is selected with PRESETS
    When C4 is pressed and released
    Then C4 sounds within 15 cents and its release ends in silence

Feature: OberVave (ST-72)

  @D-096 @ST-72 @auto
  Scenario: OberVave Sync Lead sounds when played
    Given Sync Lead is selected with PRESETS
    When C4 is pressed
    Then the selected preset sounds

  @D-097 @ST-72 @auto
  Scenario: Selecting Shadow Arp enables the track arpeggiator
    Given the Sound Browser is open on the track's sounds
    When Shadow Arp is selected and C4 is held
    Then the track plays its factory arpeggio

Feature: CoralFlower VA (ST-73)

  @D-098 @ST-73 @auto
  Scenario: CoralFlower Punch Bass sounds when played
    Given Punch Bass is selected with PRESETS
    When C4 is pressed
    Then the selected preset sounds

  @D-098 @ST-73 @auto @gate:unit
  Scenario: The Sound Browser selects each picked CoralFlower VA patch
    Given the nine selected CoralFlower sounds in the browser
    When a selected sound is loaded
    Then the matching CoralFlower factory patch is used

Feature: Sounds start dry (D-497)

  @D-497 @auto @gate:unit
  Scenario: A sound from the Sound Browser starts with its list's reverb
    Given the Sound Browser's list, each sound with the reverb it starts with, every Bass none
    When sounds of the Bass, Pad, Lead and Keys groups are chosen with PRESETS
    Then each starts with its list's reverb send and keeps its drive, chorus and delay

  @D-506 @auto
  Scenario: WHISTLE LEAD bends a whole octave, and the next sound two semitones
    Given WHISTLE LEAD is chosen in the Sound Browser
    When a held note is bent all the way up
    Then it sounds an octave higher
    And the same bend on the next sound chosen raises a note by two semitones

Feature: FMini factory arpeggios (ST-77)

  @D-099 @ST-77 @auto @gate:unit
  Scenario: FMini Pluck Arp plays through the track arpeggiator
    Given Pluck Arp is selected for the melody track
    When C4 is held
    Then the track plays the factory's up-down pattern across its three octaves

  @D-243 @ST-46 @approved:owner @auto
  Scenario: Juno EDIT DCO and SUB set the DCO, its sub, noise, HPF and chorus
    Given Init Juno on the melody track
    When I press EDIT
    Then EDIT shows DCO, the first of DCO, SUB, FILTER, ENV and VOICE
    When K1 sets RANGE to 16' and I play C4
    Then it sounds C3
    When K2 sets WAVE to SAW+PULSE and K3 PWM to 50%
    Then DCO draws a saw and a pulse together
    When SELECT shows SUB and K1 to K4 set SUB 60%, NOISE 31%, HPF MORE CUT and CHORUS I+II
    Then SUB draws the sum with its sub and noise, the HPF's curve under it, and C4 still sounds

  @D-243 @ST-46 @approved:owner @auto
  Scenario: Juno pitch bend follows the BEND range and moves the cutoff by BEND CUT
    Given Init Juno on the melody track, its cutoff turned down
    When VOICE sets BEND to 5 st, C4 is held and a full bend up comes on MIDI channel 3
    Then it sounds F4
    When VOICE sets BEND CUT to 100% under the bend
    Then the cutoff opens and it sounds about twice as loud
    When the bend goes back
    Then it sounds C4

  @D-243 @ST-46 @approved:owner @auto
  Scenario: A Juno saved in USER keeps its DCO, SUB and VOICE settings
    Given Init Juno with RANGE 16', CHORUS I+II and BEND 5 st saved in USER
    When the FM-1 starts again and the USER sound plays C4
    Then it sounds C3
    And EDIT shows RANGE 16', CHORUS I+II and BEND 5 st

  @D-475 @UC-07 @approved:owner @auto
  Scenario: Rolling Wah's own LFO follows the song's tempo
    Given Rolling Wah on the melody track at 90 BPM
    When I press LFO and turn RATE to 1/4
    And I press PLAY and hold C4
    Then its filter closes once a beat, half way between the beats
    When I turn the tempo to 120 BPM and play again
    Then its filter closes once a beat, half way between the beats

  @D-475 @ST-46 @approved:owner @auto
  Scenario: A Juno saved in USER keeps its own LFO
    Given Rolling Wah with RATE 1/2, PITCH, CUTOFF and DELAY set, and LFO 2 at 1/8, saved in USER
    When the FM-1 starts again and I choose the USER sound
    Then LFO shows RATE 1/2 with the PITCH, CUTOFF and DELAY I set
    And LFO 2 shows RATE 1/8

  @D-255 @ST-46 @approved:owner @auto
  Scenario: OberVave EDIT OSC 1, OSC 2, SYNC and ANALOG set its oscillators, sync and bend
    Given Init OberVave on the melody track
    When I press EDIT
    Then EDIT shows OSC 1, the first of OSC 1, OSC 2, SYNC, FILTER, F.ENV, A.ENV, VOICE and ANALOG
    When OSC 2 sets WAVE SAW, a louder LEVEL and SEMI +12, OSC 1's WAVE OFF, and I play C4
    Then it sounds C5
    When SYNC sets SYNC ON with ENV>OSC2 and I play C4
    Then it sounds
    When ANALOG sets BEND to 5 st, C4 is held and a full bend up comes on MIDI channel 3
    Then it sounds F5
    When the bend goes back
    Then it sounds C5

  @D-255 @ST-46 @approved:owner @auto
  Scenario: An OberVave saved in USER keeps its OSC, SYNC and ANALOG settings
    Given Init OberVave with OSC 1 off, OSC 2 SAW at SEMI +12 and BEND 5 st saved in USER
    When the FM-1 starts again and the USER sound plays C4
    Then it sounds C5
    And EDIT shows OSC 1 off and OSC 2 SAW at SEMI +12

  @D-257 @ST-46 @approved:owner @auto
  Scenario: CoralFlower VA EDIT OSC 1..4 and MIX set its oscillators, sync and detune
    Given Init VA on the melody track
    When I press EDIT
    Then EDIT shows OSC 1, the first of OSC 1, OSC 2, OSC 3, OSC 4, MIX, FILTER, F.ENV, A.ENV and VOICE
    When OSC 1 sets WAVE MORPH with some MORPH, then LEVEL OFF
    And OSC 2 sets a louder LEVEL and PITCH +12, and I play C4
    Then it sounds C5
    When OSC 3 sets WAVE BROWN with some LEVEL
    Then K2 is named TONE
    When MIX sets SYNC 2>1 ON, some DETUNE and some SPREAD, and I play C4
    Then it sounds

  @D-257 @ST-46 @approved:owner @auto
  Scenario: A CoralFlower VA saved in USER keeps its OSC and MIX settings
    Given Init VA with OSC 1 SIN and OFF, OSC 2 louder at PITCH +12, MIX RING 4x3 ON and some DETUNE saved in USER
    When the FM-1 starts again and the USER sound plays C4
    Then it sounds C5
    And EDIT shows OSC 1 SIN and OFF, OSC 2 at PITCH +12, and MIX with RING 4x3 ON

  @D-257 @ST-46 @approved:owner @auto
  Scenario: VOICE draws how far BEND RANGE bends
    Given Init VA on the melody track
    When I open EDIT VOICE
    Then at the right of the picture each note bends up and down by 2 st
    When I turn BEND RANGE to 12 st
    Then each note bends up and down by 12 st

  @D-258 @ST-46 @approved:owner @auto
  Scenario: Bass Something 2 EDIT VOICE sets MODE, SLIDE and BEND RANGE
    Given Init Bass Something 2 on the melody track
    When I press EDIT
    Then EDIT shows OSC MIX, the first of OSC MIX, OSC 1, OSC 2, FILTER, F.ENV, A.ENV and VOICE
    When VOICE sets MODE MONO, a long GLIDE and BEND RANGE 5 st, with SLIDE LEGATO
    And I play C4, let it go and play G4
    Then G4 starts on G4
    When I hold C4 and bend the pitch wheel fully up
    Then it sounds F4
    When I turn SLIDE to ALWAYS
    Then EDIT shows SLIDE ALWAYS

  @D-258 @ST-46 @approved:owner @auto
  Scenario: A Bass Something 2 saved in USER keeps its VOICE settings
    Given Init Bass Something 2 with VOICE MODE MONO, SLIDE ALWAYS and BEND RANGE 7 st saved in USER
    When the FM-1 starts again and I open EDIT VOICE on the USER sound
    Then it shows MODE MONO, SLIDE ALWAYS and BEND RANGE 7 st
    When I hold C4 and bend the pitch wheel fully up
    Then it sounds G4

  @D-117 @ST-46 @auto
  Scenario: Juno EDIT FILTER shares the active cutoff
    Given a Juno-106 sound on the selected track
    When I turn cutoff on EDIT FILTER with a note held
    Then the cutoff shown on PERFORM FILTER changes

  @D-117 @ST-46 @auto @gate:unit
  Scenario: Juno native filter edits affect a held note
    Given the selected track plays a held Juno-106 note
    When I sample the selected track spectrum
    Then the bands show the held note's energy

  @D-118 @ST-46 @auto
  Scenario: Juno edits its shared ADSR on one ENV page
    Given a Juno-106 sound on the selected track
    When I edit release on ENV
    And I leave the page with SELECT and return with ENV
    Then ENV shows the edited release on the shared ADSR

  @D-118 @ST-46 @auto @gate:unit
  Scenario: Juno reports its shared native envelope
    Given a selected Juno-106 voice is releasing
    When I read its shared native envelope
    Then both envelope levels follow the voice

Feature: The drum map v2 (ST-95, D-121, D-122)

  @D-122 @ST-95 @UC-21 @gate:unit @auto
  Scenario: The drum map puts AUTO's sounds on the first octave
    Given a drums track on Dusty
    When F3, F#3 and G3 are played, then F4
    Then they sound the kick, the hat and the snare, and the screen names them KICK, HAT, SNARE, then F4's sound name
    And AUTO's beat plays its kick on F3, its snare on G3 and its hats on F#3

Feature: The DRUMS track's PLAY knobs and EDIT pages (ST-96, D-121, D-124)

  @D-265 @ST-96 @UC-10 @approved:owner @auto
  Scenario: DRUMS PLAY shapes the key played last with LEVEL, TUNE, DECAY and REVERB, as EDIT does
    Given a drums track's PLAY page, the tom played last
    When K1 turns down and K2 turns up an octave
    Then the tom is about half as loud and sounds an octave higher, and K2 names its note
    When K3 shortens its decay and K4 adds reverb
    Then EDIT shows the same decay and reverb for the tom

  @ST-96 @UC-10 @approved:owner @auto
  Scenario: DRUMS PLAY keeps the key played by hand while the beat plays
    Given a drums track's PLAY page and a beat playing
    When the hat is played by hand
    Then the page shows the hat, and the kick and snare the beat plays do not take its place

  @ST-96 @UC-10 @approved:owner @auto
  Scenario: DRUMS PLAY shows the sound played last and a keyboard of the kit
    Given a drums track's PLAY page with a kit
    When a key is played
    Then the page shows its sound's name big in its family's colour, its key, sound and kit, how it plays, and the kit's keyboard in the families' colours with that key marked

  @ST-96 @UC-10 @approved:owner @auto
  Scenario: DRUMS PLAY on the SAMPLE kit shows the take and its slices
    Given a take chopped into slices on the SAMPLE kit
    When a slice's key is played on DRUMS PLAY
    Then the page shows SLICE and its number big, the whole take with the slice boundaries, the slice lit and each slice's key under it

  @D-265 @approved:owner @ST-96 @UC-21 @auto
  Scenario: A synthesized drum tunes two octaves each way, as a drum machine does
    Given a drums track's EDIT SOUND page, the tom played last
    When TUNE turns up past 12 semitones
    Then it stops at 24 semitones and the tom sounds two octaves higher, shorter
    When TUNE turns back to 7 semitones
    Then the tom sounds a fifth higher

  @D-265 @approved:owner @ST-96 @UC-21 @manual
  Scenario: Tuned drums sound like a drum machine's on the FM-1
    Given the Dusty kit on a drums track of a real FM-1
    When the tom, the snare and tamb2 are each tuned 12 semitones down and then 12 up on PLAY's K2
    Then tuned down each rings a little longer, and tamb2 sounds darker
    And tuned up each is higher and shorter, and the snare still sounds like a snare

  @D-124 @ST-96 @UC-14 @approved:owner @auto @D-215
  Scenario: EDIT builds the kit from every sound, grouped by kit
    Given MY KIT 2, F4 played last, EDIT tapped
    Then the KIT page shows
    When PRESETS turns
    Then the drum sound list opens over the page as the sound browser, and F4 plays the next sound of the list, its settings the defaults
    When K1 turns
    Then F4 plays a sound of the next kit in the list
    When EDIT is tapped three times
    Then SOUND, TRIM and PAD FX show in turn

  @D-124 @D-215 @ST-96 @UC-21 @approved:owner @auto
  Scenario: TRIM fades a key with ATTACK and DECAY, and SOUND plays it ONE SHOT or NOTE ON
    Given EDIT TRIM on the snare, a kit sound
    Then START and END show as not used
    When SELECT sets DECAY FROM START and K4 DECAY turns down
    Then the snare is shorter, and no sound plays while the knob turns
    When the crash plays ONE SHOT with DECAY FULL
    Then it rings on
    When K4 PLAY on SOUND is NOTE ON and SELECT sets MUTE GROUP A, and the crash is held for 500 ms
    Then it sounds while held and is silent soon after it is let go

  @D-472 @ST-96 @UC-21 @approved:owner @auto
  Scenario: DECAY FROM END grows from the sound's end as K4 turns left
    Given EDIT TRIM on a slice with DECAY at FULL
    When K4 turns four clicks left
    Then DECAY shows 20 ms, and the slice is as loud near its end as at its start
    When K4 turns far left
    Then the fade covers the whole slice, and K4 goes no further
    When K4 turns back right
    Then DECAY shows FULL

  @D-242 @ST-96 @UC-21 @approved:owner @auto
  Scenario: DECAY FROM END fades a key out where it ends, START from its ATTACK
    Given EDIT TRIM on the crash, a sound that rings on, with K4 DECAY at 300 ms
    Then it shows DECAY FROM END, and the line stays full and falls to silence where the sound ends
    When the crash plays
    Then it still sounds 400 ms later
    When SELECT sets DECAY FROM START and the crash plays
    Then the line falls from the start, and it is silent 400 ms later

  @D-215 @ST-96 @UC-21 @approved:owner @auto
  Scenario: A held key's PRESETS opens the drum sound list, as the sound browser
    Given DRUMS PLAY and the snare held
    When PRESETS turns
    Then the drum sound list opens over the page, the kits as groups, and the snare plays the next sound of its kit
    When K1 turns
    Then it plays a sound of the next kit
    When nothing turns for 2 s
    Then the list closes, and HOME closes it at once

  @ST-96 @UC-13 @D-127 @approved:owner @auto
  Scenario: GRID places notes as they are recorded, and FEEL moves them afterwards
    Given GRID 1/16, REC on and the song playing
    When the kick is played 20 ms after a sixteenth, then the snare and the hat
    Then the kick is recorded on that sixteenth, and the bar draws a row for each key in that order
    When FEEL is set to Swing 62
    Then the hats on the off-sixteenths play later, and the kick on the beat does not move

  @ST-96 @UC-13 @D-127 @approved:owner @auto
  Scenario: Erasing needs REC on, and SAVE undoes and redoes
    Given a recorded beat playing with REC off
    When EDIT and the hat key are held
    Then the hats stay and the screen says REC on to erase
    When REC is on and EDIT and the hat key are held for a bar
    Then the hats are gone
    When SAVE is held
    Then the hats are back
    When SAVE is tapped twice within 400 ms
    Then the hats are gone again, and a single tap shows HOLD: UNDO

  @ST-97 @UC-21 @D-129 @approved:owner @auto
  Scenario: The kit's effects run once, and each pad sends to them
    Given FX PUNCH with COMP 6, FX COLOR with TAPE 5 and LOFI 3, FX SPACE with REVERB plate
    When the hats' COLOR send is 0 and the snare's REVERB send is 7 on EDIT PAD FX
    Then the kick and snare are compressed and coloured, the hats are clean, and only the snare rings in the plate
    When COMP and CLIP are 0
    Then PAD FX shows PUNCH off
    And the CPU gate stays under 80 % with eight keys sending to the four effects

  @ST-97 @UC-21 @D-294 @approved:owner @auto
  Scenario: A sample starts without PUNCH and a kit sound with it
    (The owner, 2026-12-11: "so i can add punch and color per sample, but also activate and lift all of them at once".)
    Given a drums track with MY KIT 1
    When a slice is put on a key
    Then that key's EDIT PAD FX shows PUNCH 0
    And a key with a kit sound shows PUNCH 10

  @ST-97 @UC-21 @D-294 @approved:owner @auto
  Scenario: PAD FX ALL KEYS moves a send on every key by the same amount
    Given a drums track whose keys send PUNCH 0 (a sample) and PUNCH 10 (kit sounds)
    When SELECT turns on EDIT PAD FX
    Then the page shows ALL KEYS with PUNCH 0-10
    When K1 turns up 3
    Then the page shows PUNCH 3-10, the sample's key sends PUNCH 3 and the kit sounds still send 10
    When SELECT turns again
    Then the page shows the key played last

  @ST-97 @UC-21 @D-294 @approved:owner @auto
  Scenario: PAD FX shows the key again when EDIT is left
    Given EDIT PAD FX showing ALL KEYS
    When HOME is pressed and EDIT is opened again to PAD FX
    Then the page shows the key played last

  @ST-98 @UC-21 @D-130 @manual @approved:owner
  Scenario: The FM-1 is a USB audio device both ways
    Given the FM-1 connected to a phone by USB
    When a beat plays
    Then the phone records it in stereo
    When the phone plays and GLO USB AUDIO's MONITOR is when sampling
    Then the FM-1 plays the phone only on TAKE and CHOP, and K3 sets its level from -12 dB to +24 dB

  @ST-98 @UC-21 @D-130 @approved:agent @gate:usb_audio @auto
  Scenario: GLO USB AUDIO shows the input's monitor and level, and the FM-1 is recorded over USB
    Given GLO's USB AUDIO page
    When K3 turns past the top and past the bottom, and K2 sets MONITOR on
    Then IN LEVEL shows +24 dB, then -12 dB, and MONITOR shows on
    And a computer recording the FM-1 over USB hears what it plays, in stereo at 44.1 kHz

  @ST-99 @UC-21 @D-143 @approved:owner @auto
  Scenario: TAKE's knobs are the first two: K1 the input's level, K2 START
    (The owner, testing on an FM-1, 2026-11-29: "it is strange that the knobs we use are 2 and 3".)
    Given the sampler's TAKE page
    When K1 is turned up and K2 is turned
    Then the IN LEVEL card over K1 shows the new level and the START card over K2 changes from "on sound" to "at once"

  @D-212 @auto
  Scenario: A slice taken off a MY KIT key gives its space back when the kit needs it
    Given four slices on F4, F#4, G4 and G#4 of MY KIT 1, 5.3 s of its 7.06 s
    When F4, F#4 and G#4 are each held while PRESETS turns
    Then they play kit sounds
    When the four slices are put again from A4
    Then they are stored without a question, and G4 plays its slice as before

  @D-211 @auto
  Scenario: A full MY KIT asks to be cleared, and once cleared takes slices again
    Given a 5.3 s take put whole on F4 of MY KIT 1 (7.06 s)
    When it is put on G4 too
    Then the screen says MY KIT 1 is full and asks "Clear its samples?" (PLAY: yes, HOME: no)
    When PLAY is pressed
    Then MY KIT 1 is clear, F4 plays its kit sound again, and the take can be put on G4

  @D-210 @auto
  Scenario: A key keeps its role name until a slice is put on it, then it is named SLICE
    Given a drums track on MY KIT 2, its keys named by their role (KICK, HAT ...)
    When a slice is put on F4 and F4 is played
    Then the screen names F4 SLICE

  @D-205 @auto
  Scenario: A MY KIT key's change is kept at once, and a kit change asks first on a track with notes
    Given a drums track on MY KIT 1
    When a key's level is turned down, and PRESETS goes to another kit and back
    Then the key plays as quietly as it was left
    Given a drums track with notes
    When PRESETS turns with no key held
    Then the screen asks "Change the kit?" and the kit stays
    When HOME is pressed
    Then the kit is as it was
    When PRESETS turns and PLAY is pressed
    Then the chosen kit plays the notes, and each note keeps the feel it had

  @D-203 @gate:unit @auto
  Scenario: A take records at once, and is saved with the sound muted after it ends
    Given TAKE shows
    When REC is tapped
    Then the take records without the flash being erased or written
    When REC is tapped again
    Then the FM-1's sound fades out before the flash is erased or written
    And only the sectors the take needs are erased
    And the sound comes back once the take is saved

  @ST-99 @UC-21 @D-132 @D-133 @approved:owner @auto
  Scenario: The take goes into SAMPLE, and CHOP cuts it as you choose
    Given the drums track, LFO tapped (TAKE), the input silent
    When REC is tapped and the input plays a kick 1 s later
    Then the recording starts on the kick, and REC tapped stops it
    And a take that reaches 9.6 s stops by itself
    And the SAMPLE kit has the whole take on F3, and CHOP's SLICES is 1
    When the SAMPLE kit has been played and REC is tapped on TAKE again
    Then the FM-1 asks before replacing the take
    And after power-off the SAMPLE kit still plays the take

  @ST-99 @UC-21 @D-133 @approved:owner @auto
  Scenario: CHOP cuts the take, splits and joins slices, and the keys play them
    Given a take of a two-bar break on CHOP
    When K4 is set to hits
    Then the slices start at the hits, and F3 plays slice 1, F#3 slice 2
    When slice 3 plays and OCT+ is pressed
    Then slice 3 is split at the play line
    When OCT- is pressed
    Then it is joined to the slice before it
    And SELECT chooses the next slice and plays it

  @ST-99 @UC-21 @D-132 @D-133 @D-214 @approved:owner @auto @smoke
  Scenario: A slice goes on a key of MY KIT 1 or 2 with two presses
    Given CHOP with one slice
    When REC is tapped, PRESETS turns to MY KIT 2 and F3 is pressed
    Then F3 of MY KIT 2 sounds as it is now and the screen says F3 · KICK: press again to store
    When F3 is pressed again
    Then F3 of MY KIT 2 plays the slice and the screen says Stored on F3; the SAMPLE kit is unchanged
    When K4 PUT is on each and F4 is pressed twice
    Then each slice is on MY KIT 2's keys from F4 up
    And a kit past 7 s stays as it was and says it is full

  @ST-99 @UC-21 @D-214 @approved:owner @auto
  Scenario: PUT marks your slices and plays the key you select
    Given CHOP's put mode on MY KIT 2, with a slice put on F4
    Then F4 has a dot and the keys without a slice have none
    When F3 is pressed
    Then F3 plays the kit sound it has now, and nothing is stored
    When F4 is pressed
    Then F4 plays its slice, and the screen says press F4 again to store

  @ST-99 @UC-21 @D-470 @approved:owner @auto
  Scenario: PUT takes the MY KIT from PRESETS, and K1 still moves the slice's start
    Given a take that starts with half a second of silence, and CHOP's put mode on
    When PRESETS turns once
    Then the screen says MY KIT 2, and the kit the track plays stays as it was
    When K1 moves the start past the silence and F4 is pressed twice
    Then F4 of MY KIT 2 sounds at once

  @ST-99 @UC-21 @D-469 @approved:owner @auto
  Scenario: Leaving the sampler gives the drums their MY KIT again
    Given a drums track on MY KIT 2, with a slice put on F4
    When the sampler is opened, a take is played, chopped or recorded, no slice is put, and HOME is tapped
    Then the drums play MY KIT 2 again, and PRESETS reaches the take in SAMPLE
    When a kit is chosen with PRESETS while CHOP shows, and HOME is tapped
    Then the drums play the kit chosen

  @ST-99 @UC-14 @D-132 @D-133 @approved:owner @auto
  Scenario: A kit is saved as MY KIT 1 or 2, and SAMPLE follows them
    Given Dusty with the snare's sound changed
    When SAVE is held on EDIT, K1 picks MY KIT 2 and SAVE is held again
    Then PRESETS reaches MY KIT 1, MY KIT 2 and SAMPLE after the built-in kits, MY KIT 2 with the changed snare
    And after power-off MY KIT 2 still has it

  @ST-99 @UC-21 @D-135 @D-215 @approved:owner @auto
  Scenario: TRIM shortens a sample and makes it as loud as it goes
    Given a quiet hat sample on EDIT SOUND
    When K2 GAIN turns up
    Then it stops at MAX with the hat's peak at 0 dBFS
    When K2 END turns down on EDIT TRIM
    Then the hat is shorter, and once its take is gone END cannot go past what was kept

  @ST-101 @UC-22 @approved:owner @auto
  Scenario: A take shows its note, key and tempo, and fits the song
    Given a piano C#3 8 cents sharp recorded on TAKE
    Then TAKE shows NOTE C#3 and its cents
    When it is on a key and K1 TUNE turns down on EDIT SOUND twice
    Then it plays C#3, then C3
    Given a chord loop in A minor at 95 BPM recorded on TAKE
    Then TAKE shows KEY A minor and 95 BPM, and SELECT asks to make A minor the song's key
    When FIT is speed and the take is put on a key
    Then it plays at the song's 90 BPM, lower
    When FIT is slices and each slice is put on keys
    Then the FM-1 offers to write the first bar as notes at 90 BPM

  @ST-100 @UC-22 @D-137 @approved:owner @auto
  Scenario: ENV plays a pad on 16 levels, or as notes in the song's scale
    Given a sung A3 on F4, the song in C minor, ENV pressed on the FX page
    Then NOTES shows 16 LEVELS, and the white keys play it from 6 % to 100 %
    When K2 is tune
    Then F3 plays it 7 semitones down and G5 8 up
    When K1 is KEY
    Then C4 plays C4 with the A3 sample, the keys of C minor are lit and the Cs in full
    When K1 is WHITES
    Then the white keys play C minor from C4

  @ST-100 @UC-22 @D-137 @approved:owner @auto
  Scenario: ENV CHORDS plays the key's chords with a pad, as the CHORDS track's pads
    Given the sung note's ENV, ENV pressed again, the song in C minor, progression i VI III VII
    When C4 is played
    Then it plays C minor with the sample
    When C#4 is held and D4 is played
    Then it plays the D chord with its 7th
    When F5, G5 and F#5 are played
    Then F5 plays the next chord, G5 the last one again, and F#5 keeps the colour
    And with REC on, each note of the chords is recorded on the drums track with its pitch

Feature: MASTER (the owner's first test on an FM-1, 2026-11-29: "Lowest volume is not 0, so it always sound")

  @D-139 @HAZ-01 @auto
  Scenario: MASTER turned fully down is silent
    Given eight loud notes held
    When MASTER is turned to the bottom of its travel, where an FM-1 still reads a little above 0
    Then nothing sounds
    When MASTER is turned up a little
    Then the notes sound

Feature: ARP over the page (D-141, the owner's first test on an FM-1, 2026-11-29)

  @D-141 @ST-77 @auto
  Scenario: With ARP on, the page plays the notes and only the ARP sounds them
    Given the CHORDS track on its Pads page
    When ARP is tapped
    Then the Pads page stays and ARP is lit
    When C4 is held, with Sound Edit open or not
    Then the ARP plays C major's notes one at a time, and not the chord as well

  @363 @ST-77 @approved:agent @auto
  Scenario: With ARP on, the Pads page's knobs stay the page's
    Given the CHORDS track on its Pads page with ARP tapped on and its page closed
    When K2 and K3 turn
    Then the Pads page shows the next progression and the next voicing
    And C4 held still plays the ARP's notes in 16ths

  @364 @ST-80 @approved:agent @auto
  Scenario: Holding a colour on Pads keeps the keys' names
    Given the CHORDS track on its Pads page
    When F#3 is held
    Then the drawn keys keep their own chords' names
    And C4 played with it shows the chord big with its colour

  @D-141 @ST-77 @auto
  Scenario: ARP notes stay in the loop when ARP is turned off
    Given a one-bar loop and ARP settings open on CHORDS
    When HOME returns to the track page, and the player records a 16th-note arpeggio
    And the player turns ARP off and overdubs a note on the same track
    Then the following bar plays the recorded arpeggio and the overdub

Feature: Playing while the screen is busy (D-140, the owner's first test on an FM-1, 2026-11-29)

  @D-140 @auto
  Scenario: Quick taps record on time while the screen is busy
    Given the drums track, a 1-bar loop at 90 BPM, GRID 1/16, and the panel taking its real time
    When REC and PLAY are tapped and a hi-hat is tapped on every 8th, with a kick and a snare
    Then the next loop plays every hi-hat on its 8th

  @D-140 @auto
  Scenario: Sixteenth-note hi-hats record and play back on time
    Given the drums track, a one-bar loop at 90 BPM, GRID 1/16, and the panel taking its real time
    When the player records 16 hi-hat taps, each held for 50 ms
    Then the next bar plays a hi-hat on every sixteenth note

Feature: Companion startup (D-125)

  @D-125 @D-213 @UC-07 @approved:owner @auto @smoke
  Scenario: Startup shows the Doinua artwork and proceeds to the first page
    Given Companion is starting
    Then the Doinua artwork and firmware build revision are visible
    When startup finishes
    Then the normal first page is visible

Feature: INIT sound presets (D-150)

  @D-150 @UC-07 @approved:owner @auto
  Scenario: The Sound Browser opens each engine's INIT sound in Sound Edit
    Given the INIT group in the Sound Browser
    When I choose Init Mini and open EDIT
    Then the FMini oscillator controls are available
    When I choose Init Juno and open EDIT FILTER
    Then the Juno filter controls are available

  @D-150 @UC-07 @auto
  Scenario: Choosing an Init sound again brings back its starting values
    Given Init Juno on the melody track, its RANGE changed to 16' on EDIT
    When PRESETS moves to another sound and back to Init Juno
    Then EDIT shows Init Juno's starting values again (RANGE 8')

  @D-150 @UC-07 @auto
  Scenario: Init VA sounds from the INIT group
    Given the INIT group in the Sound Browser
    When I choose Init VA and play C4
    Then the VA starting patch is audible and in tune

  @D-150 @ST-46 @UC-07 @auto
  Scenario: Init VA opens the native filter
    Given Init VA selected on MELODY
    When I open Sound Edit and turn to FILTER
    Then FILTER shows the VA cutoff, resonance, envelope amount and key tracking
    When I lower cutoff while holding C4
    Then the held note becomes quieter

  @D-150 @ST-46 @UC-07 @auto
  Scenario: Init VA has independent amplifier and filter envelopes
    Given Init VA selected on MELODY
    When I open F.ENV and adjust its attack
    Then its attack changes on the filter envelope page
    When I open A.ENV and reduce its sustain while holding C4
    Then the held note becomes quieter

Feature: Native bass and VA Sound Edit (D-179)

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Haze exposes playable glide on VOICE
    Given Haze selected on MELODY and Sound Edit open
    When I switch to VOICE and increase glide
    Then successive notes can glide into pitch

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Acid Slide exposes native filter envelopes and glide
    Given Acid Slide selected and Sound Edit open
    Then FILTER, F.ENV, A.ENV and VOICE are available
    When I alter the native glide time and play overlapping notes
    Then the next note reaches its pitch at the edited rate

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Neon Pad exposes OberVave filter envelopes and voice controls
    Given Neon Pad selected and Sound Edit open
    When I lower cutoff while holding a note
    Then the held note becomes quieter
    When I select VOICE and choose UNISON
    Then the unison voice count and detune controls are available alongside native glide

  @D-263 @auto
  Scenario: Init Phase shows its own pages, drawn as the lab draws them
    Given Init Phase is selected from PRESETS and INIT
    When I open Sound Edit while C4 plays
    Then its PHASE page shows its picture and its controls as the sound-edit lab
    When I turn SELECT
    Then its LINE page shows its picture and its controls as the sound-edit lab

  @D-263 @auto
  Scenario: Init Lo-fi shows its own pages, drawn as the lab draws them
    Given Init Lo-fi is selected from PRESETS and INIT
    When I open Sound Edit while C4 plays
    Then its CHIP page shows its picture and its controls as the sound-edit lab
    When I turn SELECT
    Then its MOTION page shows its picture and its controls as the sound-edit lab

  @D-263 @auto
  Scenario: Init Trio shows its own pages, drawn as the lab draws them
    Given Init Trio is selected from PRESETS and INIT
    When I open Sound Edit while C4 plays
    Then its OSC page shows its picture and its controls as the sound-edit lab
    When I turn SELECT
    Then its TONE page shows its picture and its controls as the sound-edit lab

  @D-263 @auto
  Scenario: Init Organ Wheel shows its own pages, drawn as the lab draws them
    Given Init Organ Wheel is selected from PRESETS and INIT
    When I open Sound Edit while C4 plays
    Then its BARS page shows its picture and its controls as the sound-edit lab
    When I turn SELECT
    Then its TONE page shows its picture and its controls as the sound-edit lab

  @D-263 @auto
  Scenario: Init Noise shows its own pages, drawn as the lab draws them
    Given Init Noise is selected from PRESETS and INIT
    When I open Sound Edit while C4 plays
    Then its SOURCE page shows its picture and its controls as the sound-edit lab
    When I turn SELECT
    Then its MOVE page shows its picture and its controls as the sound-edit lab

  @D-263 @auto
  Scenario: A Felucca sound's A.ENV edit is kept in the saved sound
    Given Init Analog is selected from PRESETS and INIT
    When I turn RELEASE up on A.ENV and play C4
    Then the note rings on after the key is let go
    When I save it as a new sound and power the FM-1 off and on
    And I choose that sound and play C4
    Then it rings on the same
    And its A.ENV shows the long RELEASE

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Init Analog opens its native oscillator and filter controls
    Given Init Analog is selected from PRESETS and INIT
    When I open Sound Edit
    Then the oscillator and filter parameters are available
    When I lower the cutoff on a held note
    Then its level drops

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Juno VOICE sets DCO glide and keeps it in a USER preset
    Given Init Juno selected on MELODY
    When I set glide on VOICE and play notes in succession
    Then the next note glides to its pitch
    When I save the edit and recall the USER preset after a restart
    Then its glide is still audible

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Bass Something 2 edits oscillator levels on a held note
    Given Init Bass Something 2 selected and OSC MIX open
    When I lower oscillator 1 to zero on a held note
    Then the sound becomes silent
    When I raise oscillator 1 with the note still held
    Then the sound returns at the same pitch

  @D-179 @ST-46 @UC-07 @approved:agent @auto
  Scenario: Bass Something 2 changes oscillator tuning on a held note
    Given Init Bass Something 2 selected and OSC 1 open
    When I raise the footage from 8 feet to 4 feet with C4 held
    Then the sound rises by an octave
    When I raise tuning by two semitones
    Then the sound reaches D5

Feature: User preset saving (D-119)

  @D-119 @auto
  Scenario: Sound Edit opens the preset save panel
    Given a pitched sound on the selected Producer track and Sound Edit open
    When I press SAVE
    Then the preset save options appear with Cancel selected
    When I choose Save As and confirm a name
    Then the saved preset is offered an explicit overwrite action

  @D-119 @D-150 @auto
  Scenario: An edited INIT patch can be saved as a user preset
    Given Init Juno is selected and its filter cutoff has been edited
    When I use Save As and confirm a user preset name
    Then the preset is saved to USER
    When I restart and select the saved user preset
    Then it sounds and its edited cutoff is restored

  @D-119 @auto
  Scenario: Overwrite keeps the new edit in the USER sound
    Given an edited Init Juno saved in USER and recalled after a restart
    When I lower its cutoff and confirm Overwrite
    And I restart and select the saved user preset
    Then its cutoff is the lowered one

  @D-119 @auto
  Scenario: Cancel leaves the saved USER sound as it was
    Given an edited Init Juno saved in USER and recalled after a restart
    When I lower its cutoff, press SAVE and confirm Cancel
    Then Sound Edit shows again with the lowered cutoff
    When I restart and select the saved user preset
    Then its cutoff is the saved one

Feature: The mixer (ST-102, D-182..D-187, from the Mixer Lab v5; approved by the owner 2026-12-05)

  @D-182 @UC-23 @auto
  Scenario: GLO opens MIX on the VOLUMES view, then the song page, then MIX again, and HOME goes back to the track
    Given the song plays on the MELODY track's page
    When GLO is tapped
    Then MIX shows its VOLUMES view with MELODY picked
    When GLO is tapped again
    Then the song page shows on TRACKS
    When GLO is tapped again
    Then MIX shows
    When HOME is tapped
    Then the MELODY track's page shows

  @D-182 @UC-23 @auto
  Scenario: SCL steps VOLUMES, TRACK and CUSTOM, and K1 to K4 follow the view
    Given MIX on the VOLUMES view, which shows the four volumes on K1 to K4
    When K4 turns down 6 clicks
    Then the DRUMS volume shows -6 dB
    When SCL is tapped
    Then the TRACK view shows the picked track
    When K2 turns up
    Then that track's reverb send goes up
    When SCL is tapped
    Then the CUSTOM view shows four boxes, each a track and a parameter

  @D-182 @UC-23 @auto
  Scenario: In CUSTOM, EDIT held with a knob chooses its parameter and ALGORITHM its track
    Given MIX on the CUSTOM view
    When EDIT is held and K1 turns one click
    Then K1's box shows the next parameter
    When ALGORITHM turns while EDIT is still held
    Then K1's box shows the next track
    When EDIT is released and K1 turns
    Then that track's parameter changes

  @D-183 @UC-23 @auto
  Scenario: A track's volume moves 1 dB a click down to OFF and changes the notes already sounding
    Given a long chord holding on CHORDS and MIX on the VOLUMES view
    When K1 turns down 12 clicks
    Then the chord already sounding plays about 12 dB quieter
    And the CHORDS strip shows -12 and its level falling
    When K1 turns down until OFF
    Then CHORDS is silent

  @D-184 @D-185 @UC-23 @auto
  Scenario: The mute and solo keys switch on a tap, last only while held, and solo beats mute
    Given the song plays with the mixer keys on MIX
    When A3 is tapped
    Then BASS is muted
    When B3 is tapped
    Then BASS plays alone, solo though muted
    When B3 is tapped again
    Then BASS is muted again and the others play
    When F4 is held for a bar and released
    Then the DRUMS play alone while it is held, and the mix is back as it was after

  @D-185 @UC-23 @auto
  Scenario: On the mixer keys only the eight mixer keys are lit, ON or DIM
    Given MIX with the mixer keys and BASS muted
    Then F3, C4 and E4 are ON, A3 is DIM, G3, B3, D4 and F4 are DIM
    And the other 15 keys are dark

  @D-182 @UC-23 @auto
  Scenario: SELECT gives the keys to the picked track, and REC records what they play
    Given MIX on the TRACK view of BASS
    When SELECT turns to the play keys and REC records while A3 is played
    Then the bass plays A3 as its own page plays it
    And the recorded bass note plays when the loop comes round

  @D-186 @UC-23 @auto
  Scenario: The mix is kept with the song, and the mutes and solos are not
    Given a song with MELODY at -9 dB, its delay up, K1 of CUSTOM on BASS DRIVE, and DRUMS muted
    When the song is saved and loaded again
    Then MELODY is at -9 dB with its delay, CUSTOM's K1 is BASS DRIVE
    And no track is muted

  @D-182 @UC-23 @auto
  Scenario: GLO held on MIX shows its help with the eight mixer keys
    Given MIX
    When GLO is held
    Then the mixer's help shows, with the eight mixer keys drawn

  @D-183 @UC-23 @manual
  Scenario: Volume, mute and solo changes ramp without a click on a real FM-1
    Given the song plays on a real FM-1 with headphones
    When a volume turns quickly, and the mute and solo keys are tapped
    Then nothing clicks

Feature: A new song (ST-105, D-189; approved by the owner 2026-12-06; on TRACKS, D-216, the owner 2026-12-09)

  @D-189 @D-216 @UC-04 @auto
  Scenario: On TRACKS, SAVE held starts a new song: the notes go, the sounds stay
    Given C4 recorded on CHORDS
    When GLO is tapped twice, SCL steps to TRACKS and SAVE is held
    Then TRACKS says the new song can be undone with SAVE held
    And PLAY plays nothing, and C4 still plays CHORDS' sound

  @D-189 @D-216 @UC-04 @auto
  Scenario: SAVE held again on TRACKS brings the old song back
    Given a new song started on TRACKS
    When SAVE is held again before TRACKS is left
    Then TRACKS says the song is back, and PLAY plays the C4 again

  @D-189 @D-216 @UC-04 @auto
  Scenario: A new song is kept once TRACKS is left
    Given a new song started on TRACKS
    When HOME is tapped and the FM-1 is switched off and on
    Then PLAY plays nothing

  @D-189 @D-216 @UC-04 @auto
  Scenario: Until TRACKS is left, the song before the new one is the one kept
    Given a new song started on TRACKS, which still shows
    When the FM-1 is switched off and on
    Then PLAY plays the C4 of the song before it

Feature: The mixer's PAN (ST-103, D-190, from the Mixer Lab v5; approved by the owner 2026-12-06)

  @D-190 @UC-23 @auto
  Scenario: K4 pans the picked track, and the strip shows where
    Given MIX on the TRACK view with CHORDS picked, its reverb and delay at 0
    When K4 turns to L50
    Then CHORDS plays on the left only
    When K4 turns to R20
    Then the left plays at 0.6 of the right, and the strip shows R20

  @D-190 @UC-23 @auto
  Scenario: In CUSTOM, a knob can be given PAN
    Given MIX on the CUSTOM view
    When EDIT is held and K1 turns a click, and then K1 turns 10 clicks left
    Then K1 is BASS's PAN, and BASS's strip shows L20

  @D-190 @UC-23 @gate:cpu @auto
  Scenario: Four panned tracks with their sends stay within the CPU budget
    Given MIX open, and the four tracks panned with reverb and delay sends
    When eight voices play in the four parts, recorded over USB
    Then the CPU gate passes

  @D-190 @UC-23 @auto
  Scenario: The pans are kept with the song
    Given CHORDS panned to L20 on MIX
    When the FM-1 is switched off and on
    Then MIX shows L20 on CHORDS and C4 plays louder on the left

Feature: Clean Punch (ST-94)

  @D-101 @ST-94 @auto
  Scenario: Clean Punch plays low notes in tune and releases them
    Given Clean Punch is selected in the Sound Browser's Bass group
    When C3 is played, D3 overlaps it, and D3 is released
    Then C3 and D3 sound within 15 cents of their pitches and the output returns to silence within 400 ms

Feature: Sub Bass and Bass Guitar after r10.groove (#209)

  @D-288 @auto
  Scenario: Sub Bass plays low notes in tune and releases them
    Given Sub Bass is selected in the Sound Browser's Bass group
    When C3 is played and released, then D3
    Then C3 and D3 sound within 15 cents of their pitches and the output returns to silence within 400 ms

  @D-288 @auto
  Scenario: Bass Guitar plays low notes in tune and releases them
    Given Bass Guitar is selected in the Sound Browser's Bass group
    When C3 is played and released, then D3
    Then C3 and D3 sound within 15 cents of their pitches and the output returns to silence within 400 ms

Feature: Moog Bass, a preset from the owner's recording (#170)

  @D-326 @UC-07 @approved:agent @auto
  Scenario: Moog Bass plays in tune, sounds on its lowest notes and releases them
    Given Moog Bass is selected in the Sound Browser's Bass group
    When C3 is played and released, then D3, then E1
    Then C3 and D3 sound within 15 cents of their pitches, E1 sounds, and the output returns to silence within 400 ms

  @D-332 @UC-21 @approved:agent @auto
  Scenario: The computer loads MY KIT 1 after the FM-1 asks
    (#324, part 3: a page sends a kit into MY KIT 1 or 2 over USB MIDI SysEx, the FM-1 asking before it overwrites.)
    Given DRUMS 1 on MY KIT 1 and a computer connected by USB
    When the computer sends 2048 bytes for MY KIT 1
    Then the FM-1 asks "Load MY KIT 1?" and nothing changes until HOME
    And after HOME the bar shows the load, the CRC is checked, and "MY KIT 1 loaded, 1 sound" shows
    And F3 plays the computer's sound, and the computer reads back the bytes and the key

  @D-332 @UC-21 @approved:agent @auto
  Scenario: A no on the FM-1 keeps MY KIT as it was
    Given a computer connected by USB
    When it asks what is there, then to load MY KIT 2
    Then it is told three slots and gets SAMPLE's bytes, and a write to SAMPLE is refused
    And C4 while "Load MY KIT 2?" shows is a no: C4 plays nothing, the computer is told no, and its data is refused

  @D-332 @UC-21 @approved:agent @auto
  Scenario: A load cut off leaves MY KIT empty, never wrong
    Given a yes to "Load MY KIT 1?"
    When one block arrives and then nothing for 5 s
    Then "Load stopped: MY KIT 1 is empty" shows until a press, and MY KIT 1 has no sounds on its keys

  @D-332 @UC-21 @approved:agent @auto @gate:unit
  Scenario: A load that arrives broken is refused
    (factory/unit/test_smp_usb.c: a CRC that differs, writes out of order, too many bytes, a key out of range, a load
    bigger than the slot, a take in progress.)
    Given a load into MY KIT 1
    When its CRC-32 read back from the flash differs from the computer's
    Then the computer is told no, MY KIT 1 has no sounds on its keys and "Load stopped" shows

  @ST-108 @UC-21 @D-195 @approved:owner @auto
  Scenario: SPEAKER off keeps the FM-1 silent while a computer records it
    (The owner, 2026-12-07: "It is actually very loud when i record from usb ... if i do it in public for instance.")
    Given GLO USB AUDIO with K3 SPEAKER off
    When a computer records the FM-1 over USB and C4 is played
    Then the FM-1 is silent and the computer gets C4
    And with SPEAKER on the FM-1 plays C4 and the computer gets it at the same level
    And once the recording ends the FM-1 plays again

  @ST-108 @UC-21 @D-195 @approved:owner @auto
  Scenario: MASTER sets how loud the monitored input is heard
    Given GLO USB AUDIO with MONITOR on and a tone coming in over USB
    When MASTER turns down from 900 to 450
    Then the tone is heard at about half its level

  @ST-108 @UC-21 @D-195 @approved:owner @manual
  Scenario: Record over USB on an FM-1 with SPEAKER off
    Given SPEAKER is off and the FM-1 is connected to a computer or phone
    When the recording app records the FM-1
    Then the speaker and the headphone jack are silent, with no pop
    And the recording has the FM-1's mix at the level it has with SPEAKER on
    When the app stops recording
    Then the FM-1 plays again, with no pop

  @D-392 @UC-21 @manual
  Scenario: Pull the USB cable while recording with SPEAKER off
    (The owner, 2026-12-25: recorded to a phone with SPEAKER off, pulled the cable, and the FM-1 stayed silent until SETUP turned SPEAKER on again.)
    Given SPEAKER is off and a phone records the FM-1 over USB, so the FM-1 is silent
    When the USB cable is pulled out
    Then the FM-1 plays again at once, with no pop
    And GLO USB AUDIO still shows SPEAKER off, so the next recording is silent again

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: SCL held on a track page shows the Vibe scene and the keys still play
    (Kursaal Lab v13: Track door, WITH INFO, Happy)
    Given the CHORDS page with a song playing
    When SCL is held for 500 ms
    Then the Vibe scene shows the owner's Kursaal sketch with SCL lit
    And the keys still play the chords
    And the sound's waveform is among the Kursaal's patterns

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: SCL held on MIX shows the Vibe scene and the mutes still work
    (Kursaal Lab v13: MIX door, Happy, DRUMS muted)
    Given the MIX page with a song playing
    When SCL is held for 500 ms and the DRUMS mute key is tapped
    Then the Vibe scene shows and the drums go silent

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page
    Given the Vibe scene opened from the CHORDS page
    When SCL is tapped
    Then the CHORDS page shows as it was left
    And from the Vibe scene HOME also returns to the CHORDS page, and EDIT opens the CHORDS EDIT page

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: A tap on SCL still steps the pages
    Given the MIX page
    When SCL is tapped and released before 500 ms
    Then MIX steps from TRACK to VOLUMES and the Vibe scene does not show

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: The lamps follow the kick and the snare, and the notes when the drums are silent
    (Kursaal Lab v13: MIX door, Happy; then DRUMS muted)
    Given the Vibe scene with the drums playing
    Then lamps 1, 3 and 5 brighten on the kick and lamps 2 and 4 on the snare
    And with the drums muted a played note brightens a lamp

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: With info the moon, the chord in the stars and a turned knob show
    (Kursaal Lab v13: WITH INFO, Melancholic, Neo-soul, K1 turned)
    Given the Vibe scene WITH INFO and a loop of Am and Dm9 playing
    Then the moon crosses the sky once a loop
    And the chord's name and notes show in the stars
    And while K1 turns its name and value show in the water until 1 s after the last turn

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: SCENE ONLY hides the info and is kept after power-off
    (Kursaal Lab v13: INFO off)
    Given GLO SYSTEM with VIBE set to SCENE ONLY
    When the FM-1 is switched off and on and the Vibe scene opens
    Then it shows without the moon, the chord or the knob's value

  @ST-107 @UC-24 @D-191 @approved:owner @gate:vibe_fps @auto
  Scenario: The Vibe scene keeps its frame rate while a song plays
    Given the Vibe scene on fm1-emu
    Then it redraws at least 10 times a second with one sound playing
    And at least 6 times a second while the four-track song plays

  @ST-107 @UC-24 @D-191 @approved:owner @auto
  Scenario: The Vibe scene follows the feeling of the music
    (Kursaal Lab v13: the Lullaby, Dance and Dreamy songs)
    Given the Vibe scene
    When a calm song plays the Kursaal blooms in warm colours, and when an intense one plays it rises in cool colours
    And after 8 bars the pattern fades to the next one of the feeling
    And the side, the windows, the water and the bus follow the music

  @ST-107 @UC-24 @D-191 @approved:owner @manual
  Scenario: Play over the Vibe scene on an FM-1
    Given the latest firmware on the owner's FM-1
    When the owner opens Vibe from a track page and from MIX and plays along for a while
    Then the scene is alive with the music, the keys and knobs respond as on the page, and the sound does not glitch

  # ST-120: Studio and Learn, two variants from one variability model (D-248, #162; verification D-249)
  @ST-120 @UC-00 @D-248 @approved:owner @auto
  Scenario: Studio offers Producer only; Learn offers the three modes
    Given the Studio firmware
    When the mode picker opens
    Then it lists Producer only
    Given the Learn firmware
    When the mode picker opens
    Then it lists Producer, Guided and Game

  @ST-120 @UC-00 @D-248 @approved:owner @auto
  Scenario: Switching between Studio and Learn keeps the songs, kits, samples and the lesson place
    (changed by the owner, #163 1a: lesson 2 is not written yet)
    Given a song, a sample on MY KIT 1 and Guided at lesson 1, step 5, saved by Learn
    When the FM-1 restarts with Studio, and then with Learn again
    Then Studio plays the song and the sample
    And Learn's Guided is on lesson 1, step 5

  @ST-120 @UC-23 @D-248 @D-251 @approved:owner @auto
  Scenario: A song with a sound the build lacks plays with a Basic sound and says so
    Given a song whose chords track uses a sound Learn does not have, saved by Studio
    When the FM-1 starts with Learn and plays it
    Then the chords track sounds with a Basic sound
    And its name shows "not in this build"

  @ST-120 @UC-25 @D-248 @approved:owner @auto
  Scenario: SYSTEM names the variant
    Given each variant
    When GLO > SYSTEM opens
    Then it shows "Studio" or "Learn" and the version

  @ST-99 @UC-21 @D-306 @approved:agent @auto
  Scenario: Sustain a recorded key
    Given a one-second A3 take on F4 of MY KIT 2
    When I select NOTE ON and choose Auto on EDIT LOOP and hold F4 for four seconds
    Then F4 still sounds in the fourth second and falls silent after release
    And after power off the same key sustains and releases again
    And I can adjust the markers and crossfade and play a held Forward loop

  @ST-99 @UC-21 @D-271 @approved:owner @auto
  Scenario: A sample key keeps its filter, EQ and stereo double
    Given a slice on F4 of MY KIT 2
    When I set a low pass with envelope depth, shape the three EQ bands and widen F4
    Then playing F4 sounds the slice
    And after power off the three EDIT pages show the same settings and F4 still sounds

  @UC-07 @D-272 @approved:owner @auto
  Scenario: The LFO and MOD pages travel with a saved Analog sound
    Given Init Analog is selected
    When the LFO and mod-wheel routes are edited and saved as a USER sound
    Then the sound shows the saved settings after a power cycle

  @UC-20 @D-270 @approved:owner @auto
  Scenario: The top line warns only while the battery reading is low
    Given the CHORDS page with no battery reading
    When the divider reports a low reading then recovers to 561
    Then the amber icon appears while the reading is low and disappears on recovery

  @UC-20 @D-474 @approved:owner @auto
  Scenario: On a full top line the low battery icon takes turns with the octave
    Given MELODY with REC on, a full top line
    When the battery reading turns low
    Then the icon shows in the octave's place for 2 s, and the octave comes back for 6 s
    When the octave changes
    Then the octave shows at once

  @UC-21 @D-473 @approved:owner @auto
  Scenario: An EQ cut takes off what the same boost adds
    Given a 147 Hz tone on a key, and EDIT EQ with MID FREQ at 200 Hz
    When LOW turns to -12 dB
    Then the tone is 7.5 dB quieter
    When MID turns to -12 dB too
    Then the tone is about 18 dB quieter, and the curve has no bump between the two bands

Feature: The trap kit: the TRAP drum kit and Trap 808

  @D-328 @UC-07 @approved:agent @auto
  Scenario: Trap 808 plays in tune and sounds on its low notes
    Given Trap 808 is selected in the Sound Browser's Bass group
    When it plays the C4 key, then the E2 key
    Then the C4 key sounds C3 within 15 cents, the E2 key sounds, and it is silent after

  @D-328 @UC-07 @approved:agent @auto
  Scenario: The TRAP kit plays its 808 kick and a log drum on the tom keys
    Given the drum track, PRESETS turned to TRAP, the kit after USER
    When F3 is struck, then C4, D4 and E4
    Then the kick sounds and is silent within 2 seconds, and each log drum sounds and is silent before the next

Feature: The Grain engine (#142, D-300; drafts for the owner, from the Sound Edit lab's Grain engine)

  @D-300 @UC-07 @auto @gate:unit
  Scenario: A Grain sound plays its sample as grains, at the key's pitch
    Given Piano Clouds is selected on the MELODY track
    When C4, then D4, then C5 are held
    Then each sounds, below full scale, and is silent after its release
    And D4 sounds C4's spectrum two semitones up and C5 an octave up
    And no more than four grains sound at once

  @D-300 @D-424 @UC-07 @auto @gate:unit
  Scenario: Both Grain sounds play the one sample that ships
    Given the MELODY track
    When Piano Clouds is chosen, then Choir Hymn, then Init Grain
    Then each plays SOFT CHORDS, the one factory sample, and Init Grain keeps it
    And SOFT CHORDS plays as recorded, in A minor, so C4 sounds its own C

  @D-424 @auto
  Scenario: The Grain sounds have their own group, before VOCODER
    Given Studio, the MELODY track, PRESETS open
    When K1 walks the groups past FX
    Then GRAIN shows PIANO CLOUDS, then CHOIR HYMN, and C4 plays it
    And K1 on one more shows VOCODER

  @D-300 @D-251 @auto
  Scenario: Learn lists no Grain sound
    Given FM-1 Learn
    When the Sound Browser shows the INIT group
    Then it ends with Init Noise

  @D-300 @auto
  Scenario: The GRAIN and MOTION pages draw the sample and the grain window
    Given Init Grain is selected
    When EDIT opens the GRAIN page, then the MOTION page
    Then each matches its approved screen

  @D-300 @auto
  Scenario: The grains move over the sample while a note sounds
    Given Init Grain is selected and its GRAIN page shows
    When C4 is held
    Then bright marks move over the grain window while it sounds
    And they are gone once it has faded

  @UC-07 @auto
  Scenario: A key's ATTACK reaches 2 s
    Given the DRUMS track and its key C5
    When EDIT TRIM's K3 turns ATTACK all the way up
    Then it shows 2 s
    And C5 then starts silent and swells

  @R-1035 @R-1036 @UC-07 @auto
  Scenario: Grain plays a span of MY KIT keys as one sample
    Given a take chopped in 4 and put on MY KIT 1 with PUT each from C4, so C4, C#4, D4 and D#4 hold its slices
    And the MELODY track plays Init Grain, its SAMPLE page showing
    When K1 turns to MY KIT 1 and K2 back to C4
    Then the page reads MY KIT 1 · C4 and TO shows -
    When K3 turns three on
    Then the page reads MY KIT 1 · C4-D#4, TO shows D#4 and the outline is the whole take's
    And C4 plays grains from the whole take
    And after power-off the span is kept

  @D-441 @UC-07 @auto
  Scenario: Tine plays a chord and edits Tone and Motion
    Given Studio with CHORDS on Keys
    When I choose Stage 73 and hold four notes
    Then I hear a chord
    And EDIT opens Tone with Tone, Bite, Decay and Tail
    And Motion has Touch, Trem, Rate and Drive
    And I can play Reed 200 from the same group

  @D-441 @UC-07 @auto
  Scenario: A USER Tine keeps both edit pages after restart
    Given Studio with Stage 73 on CHORDS
    When I change Tone and Trem and save a USER preset
    And I restart and recall it
    Then the eight native dials show the saved values
    And a note sounds and ends after release

  @D-303 @D-424 @UC-07 @auto
  Scenario: A slice put on G5 with PUT GRAIN is what Grain plays
    Given the MELODY track plays Init Grain
    And a take chopped in 4 and PUT showing for MY KIT 1
    When K4 turns to GRAIN
    Then G5 is marked in gold and the screen says SLICE 1: press G5
    When G5 is pressed twice
    Then it says Stored on G5 for Grain
    And slice 2 is put on A4 the usual way
    And MELODY's GRAIN page names MY KIT 1 · G5 over the slice's outline, and C4 plays the slice's grains
    When SELECT opens Grain's SAMPLE page
    Then it lists SOFT CHORDS, MY KIT 1 · G5 (chosen) and MY KIT 2 (empty)
    When K1 turns back one
    Then SOFT CHORDS is chosen and C4 plays it
    When K1 turns on one and K2 back one
    Then MY KIT 1 · A4 is chosen and C4 plays it, also after power-off

Feature: Six tracks (#166, D-302; approved by the owner on 2026-12-20, from the six-tracks lab version 2; Studio only, Learn keeps four)

  @D-302 @UC-23 @approved:owner @auto
  Scenario: Studio has six tracks and ALGORITHM picks each in turn
    Given Studio, on the CHORDS track
    When ALGORITHM turns four steps, then one, then one more
    Then MELODY 2's page shows, then DRUMS 2's, then CHORDS' again
    And a key held on MELODY 2 plays

  @D-354 @UC-23 @approved:owner @auto
  Scenario: ALGORITHM shows MIX VOLUMES' tracks 1 to 4 or 5 and 6
    Given MIX VOLUMES with six strips and the outline over tracks 1 to 4
    When ALGORITHM picks track 5, K1 turns down, then K4 turns
    Then the outline is over tracks 5 and 6, track 5's volume is lower and K4 changes nothing

  @D-302 @UC-09 @approved:owner @auto
  Scenario: TRACKS picks a track with K1 and sets its template with K2
    Given TRACKS with a row for each of the six tracks
    When K1 turns to track 5 and K2 turns one step
    Then track 5's row is marked and its template is DRUMS

  @D-388 @UC-23 @auto
  Scenario: ALGORITHM jumps MIX VOLUMES between tracks 1 to 4 and tracks 5 and 6
    Given MIX VOLUMES with six strips and the outline over tracks 1 to 4
    When ALGORITHM turns one click right, then one more, then one click left
    Then the outline is over tracks 5 and 6 after the first click, stays there after the second, and is back over tracks 1 to 4 after the third

  @D-302 @D-388 @UC-23 @approved:owner @auto
  Scenario: The mute and solo keys of tracks 5 and 6 follow the other four
    Given MIX with the mixer keys, track 5 picked and its sends at 0
    When G4 is tapped and a key is held on track 5
    Then it is silent, and after G4 again it plays
    And after A4 is tapped, a key held on CHORDS is silent

  @D-302 @UC-20 @approved:owner @auto
  Scenario: SETUP MIDI, SEQUENCE and SONG show six tracks
    Given Studio
    When SETUP MIDI, a sequence and the song show
    Then each shows six tracks: six channels, six lanes, six rows under the blocks

  @D-302 @UC-20 @approved:owner @auto
  Scenario: Tracks 5 and 6 are kept with the song, and Learn opens the same song with its four tracks
    Given a C4 recorded on track 5 in Studio
    When the FM-1 is switched off and on
    Then the sequence shows the note on MEL 2
    And Learn on the same FM-1 opens the song with its four tracks

  @D-302 @UC-20 @approved:owner @auto
  Scenario: A song kept with four tracks opens with tracks 5 and 6 empty
    Given a C5 recorded on MELODY in Learn
    When Studio starts on the same FM-1
    Then the sequence shows the note on MEL 1, and MEL 2 and DRUM 2 empty

Feature: GLITCH (D-313, #307)

  @D-313 @UC-07 @approved:owner @auto
  Scenario: A GLITCH pattern cuts the steps it marks, and the song plays as written when it is off
    Given a recorded hat loop playing and GLITCH open in Studio
    When all 16 step keys are held and SELECT gives them CUT
    Then the song is silent after each step's first moments
    And when K2 turns to a named pattern and back to OFF, the hats play as written

  @D-313 @UC-07 @approved:owner @auto
  Scenario: Held GLITCH keys play over the song and let it go when released
    Given a recorded hat loop playing and GLITCH's PLAY view
    When REVERSE and BITCRUSH are held, then TAPE STOP
    Then the screen names the moves held, and a beat into TAPE STOP the song is silent
    And when it is let go the song plays again

  @D-313 @UC-07 @approved:owner @auto
  Scenario: A black key takes a track out of the GLITCH
    Given a recorded hat loop playing and GLITCH's PLAY view
    When the fourth black key takes DRUMS out and TAPE STOP is held
    Then the hats keep playing
    And K3 TRACKS then sets DRUMS

  @D-313 @UC-23 @approved:owner @auto
  Scenario: Learn has no GLITCH page
    Given Learn on a synth track
    When FX is tapped five times
    Then it goes PERFORM, DELAY, REVERB, DIRT and back to PERFORM

Feature: MIX FX CHAIN and DUCK (D-340, the chain lab v5; the owner: "you can build the chain"; approved 2026-12-24, D-342)

  @D-340 @UC-23 @approved:owner @auto
  Scenario: FX CHAIN shows every track's pedals and switches them on the black keys
    Given MIX on its FX CHAIN view, BASS picked
    When D#4 is tapped, SELECT turns right, K3 turns 4 clicks right, and G#4 is tapped twice
    Then GLT switches, the map frames GLT CHO DLY REV, DELAY comes on at 20 %
    And G#4 switches DELAY off with 20 % kept and dim, then on again at 20 %

  @D-340 @UC-23 @approved:owner @auto
  Scenario: In FX CHAIN's DUCK group, K1 sets how deep and K2 what it listens to
    Given MIX on its FX CHAIN view, BASS picked, SELECT on DUCK
    When C#5 is tapped, K1 turns 2 clicks right and K2 one click right
    Then DUCK comes on at 70 % listening to DRUMS' first key, and then to its second

  @D-340 @UC-23 @approved:owner @gate:unit @auto
  Scenario: DUCK dips a track when its source's key plays, and only then
    Given CHORDS holding a note with DUCK 100 listening to DRUMS' kick key
    When another drums key plays, then the kick key
    Then CHORDS stays for the other key, dips more than 10 dB for the kick and is back within half a second

  @D-340 @UC-23 @approved:owner @auto
  Scenario: FX CHAIN's switches and DUCK come back with the song
    Given BASS with DELAY switched off and DUCK on from DRUMS' first key
    When the FM-1 starts again
    Then FX CHAIN shows DELAY off with its amount kept and DUCK as it was

Feature: VOCODER (D-319, #310)

  @D-319 @UC-07 @approved:agent @auto
  Scenario: The track's synth sings a MY KIT slice
    Given a slice of a take on MY KIT 1's A4 and CHORDS' sound Saw Chords in Studio, EDIT on VOCODER VOICE
    When K1 chooses MY KIT 1's A4 and C4 is held
    Then SAW WALL sings the slice, its read line moving
    And SELECT shows VOCODER TONE with the bands moving, and K1 sets FORMANT

  @D-319 @UC-07 @approved:agent @auto
  Scenario: ONCE: the voice ends with its slice; LOOP plays it again
    Given a slice of a take on MY KIT 1's A4 sung by CHORDS with PLAY on ONCE
    When C4 is held longer than the slice
    Then the track sings while the slice plays and is silent after it
    And with PLAY on LOOP a held C4 still sings after the slice's length

  @D-324 @UC-07 @approved:agent @auto
  Scenario: NEXT: each note after a pause sings the following slice of the take
    Given slices of one take on MY KIT 1's A4, B4 and C5 sung by CHORDS
    And VOCODER's K1 VOICE on A4 and K3 PLAY on NEXT
    Then the page says the next slice is B4
    When C4 is held and let go
    Then after the pause the voice is B4 and the page says the next slice is C5
    And C4 again sings, and after its pause the voice is C5

  @D-319 @UC-07 @approved:agent @auto
  Scenario: Learn has no VOCODER page
    Given the Learn firmware
    When FX is tapped five times
    Then it goes PERFORM, DELAY, REVERB, DIRT and back to PERFORM

Feature: SILENCE (D-320, #315)

  @D-320 @UC-07 @approved:agent @auto
  Scenario: SILENCE silences the part chosen, with fades
    Given a tone taken and put on MY KIT 1's F3 in Studio
    When EDIT shows SILENCE after TRIM, K1 moves FROM to the part's start and K2 moves TO later
    And SELECT asks and PLAY says yes
    Then a note says how much was silenced and F3 plays silence over that part

  @D-320 @UC-07 @approved:agent @auto
  Scenario: HOME keeps the sample as it was
    Given a tone taken and put on MY KIT 1's F3 in Studio, SILENCE showing
    When SELECT asks and HOME says no
    Then the page shows again and F3 still sounds

  @D-320 @UC-07 @approved:agent @auto @gate:unit
  Scenario: A silenced part lands back on the sample exactly
    Given a synthetic voice in a sample slot and 200 random parts with fades of 5 and 20 ms
    When each part is silenced
    Then the decoder lands on the sample's own state within 108 samples of the fade in, and nothing after it changes
    And the silence holds and no click is louder than the sample's own

  @D-320 @UC-07 @approved:agent @auto
  Scenario: Learn has no SILENCE page
    Given the Learn firmware and a tone taken and put on MY KIT 1's F3
    When EDIT is tapped four times
    Then it goes KIT, SOUND, TRIM and FILTER

Feature: RESAMPLE (D-336, #329)

  @D-336 @UC-21 @approved:agent @auto
  Scenario: A take of Doinua's own sound plays back as loud as it played
    (The owner, #329: "reuse the 10 sec sample recording from our own audio with fx".)
    Given DRUMS' TAKE with K4 FROM on Doinua and START at once
    When C4 plays a tom, then REC, C4 again, and REC
    Then the meter follows the tom, and the take holds the tom
    And F3 at full velocity plays it within 1 dB of the tom's level

  @D-336 @UC-21 @approved:agent @auto
  Scenario: A take from Doinua starts on the next bar, without the click
    Given the song playing with its click, and DRUMS' TAKE with FROM on Doinua and START on next bar
    When REC is tapped in the middle of a bar, C4 plays after the next bar line, and REC is tapped again
    Then the FM-1 shows "NEXT BAR. REC: stop" and records from the bar line
    And F3 plays the take: the tom 133 ms in, and no click on the bar line or the next beat

  @D-336 @UC-21 @approved:agent @auto
  Scenario: A take from Doinua leaves the USB input out
    Given DRUMS' TAKE with FROM on Doinua and a break coming in on the USB input
    When REC records while the break plays
    Then F3 plays a silent take

  @D-336 @UC-21 @approved:agent @auto
  Scenario: With the song stopped, REC plays the song and takes it from its first beat
    Given the song stopped, and DRUMS' TAKE with FROM on Doinua and START on next bar
    When REC is tapped, C4 plays 1.6 s later, and REC is tapped again
    Then the song plays with its click and the FM-1 shows "RECORDING. REC: stop" at once
    And the second REC stops the take and the song
    And F3 plays the tom 1.6 s into the take

Feature: SCRATCH (D-321, #314; a template since #355, D-370)

  @D-370 @UC-07 @approved:agent @auto
  Scenario: SCRATCH is a template: TRACKS makes a track a turntable, its SET UP screen plays patterns
    Given Studio's TRACKS on track 5 (MELODY 2)
    When K2 turns two clicks, and track 5 shows
    Then track 5 is SCRATCH with "Sample: AHHH" in its row, and it shows SET UP
    And C4 held scratches the AHHH in BABY 1/4 with the hand drawn over the pattern, and it is silent once let go

  @D-370 @UC-07 @approved:agent @auto
  Scenario: A SCRATCH track scratches the factory AHHH with patterns and a push
    Given a SCRATCH track on SET UP with the factory AHHH as its sample
    When C4 is held, then C#4
    Then the record scratches in BABY 1/4's time, then is pushed and pulled back
    And it is silent while nothing moves it

  @D-370 @UC-07 @approved:agent @auto
  Scenario: PERFORM: the knob spins the record and a held key is the crossfader
    Given a SCRATCH track on SET UP with the factory AHHH as its sample
    When SELECT shows PERFORM and K1 turns with no key held, then with C4 held right and left, then with C4 let go
    Then it is silent without a key, shows FORWARD and BACK with SOUND ON while C4 is held, and is silent again once let go
    And SELECT shows SET UP again

  @D-370 @UC-07 @approved:agent @auto
  Scenario: SCRATCH's EDIT is FEEL: swing, human, hand and the pattern shown, as written and as it plays
    Given a SCRATCH track on SET UP with the factory AHHH as its sample
    When EDIT shows FEEL, K1 turns SWING, K4 shows CALL and K3 lowers HAND
    Then FEEL draws the pattern as written and as it plays with SWING, HUMAN and HAND, and HOME shows SET UP again

  @D-370 @UC-07 @approved:agent @auto
  Scenario: A MY KIT slice is the record, and the vocoder takes the turntable over
    Given a slice of a take on MY KIT 1's A4 and a SCRATCH track on SET UP
    When K1 chooses MY KIT 1's A4 and D4 is held
    Then the slice scratches in BABY 1/8
    And when a VOCODER sound sings the slice on CHORDS, the SCRATCH track is silent

  @D-370 @UC-07 @approved:agent @auto
  Scenario: FX has five pages in Studio
    Given Studio on CHORDS
    When FX is tapped six times
    Then it goes PERFORM, DELAY, REVERB, DIRT, GLITCH and back to PERFORM

  @D-321 @UC-07 @approved:agent @auto
  Scenario: Learn has no SCRATCH page
    Given the Learn firmware
    When FX is tapped five times
    Then it goes PERFORM, DELAY, REVERB, DIRT and back to PERFORM

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Smooth
    Given Lift in C major
    When I set K3 to Smooth and play G4 after F4
    Then Em7 sounds in the same octave as Dm7

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Follow2
    Given a recorded D bass
    When I play NEXT before and after turning SELECT right
    Then I hear Dm followed by Dm7

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Follow3
    Given a recorded E melody
    When I play NEXT before and after turning SELECT right
    Then I hear C followed by Am7

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Auto7
    Given AUTO playing a verse without recorded guide notes
    When I turn K4 to Bass 7 then Mel 7
    Then the card names each choice and the tonic sounds

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Trance
    Given AUTO in Trance
    When I play G3
    Then the verse starts on Am(add9)

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Ambient
    Given AUTO in Ambient
    When I play G3
    Then the verse starts on Csus2

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket HatLift
    Given DRUMS with Hat Lift at 1/16
    When I hold F♯3
    Then the menu shows 23 of 34 and ten attacks sound between 1.8 and 4.6 seconds in the test

  @D-331 @UC-07 @approved:owner @auto
  Scenario: Pocket Pluck
    Given MELODY with Hat Lift
    When I hold C E G
    Then the menu shows 23 of 28 and the notes cycle with the same timing and accents as the closed hat

Feature: Sub 37-style sounds after AMBER37 (D-344)

  @D-344 @UC-07 @approved:agent @auto
  Scenario: Taurus Pedal plays in tune and releases
    Given Taurus Pedal is selected in the Sound Browser's Bass group
    When C2 is played and released
    Then C2 sounds within 15 cents of its pitch, below full scale, and the output is silent 2.6 s after the release

  @D-344 @UC-07 @approved:agent @auto
  Scenario: Tribe plays in tune and releases
    Given Tribe is selected in the Sound Browser's Lead group
    When F2 is played and released
    Then F2 sounds within 15 cents of its pitch, below full scale, and the output is silent 2.6 s after the release

Feature: Bigger basses, next to the originals (D-348)

  @D-348 @UC-07 @approved:agent @auto
  Scenario: Punch Plus plays low notes in tune and releases them
    Given Punch Plus is selected in the Sound Browser's Bass group
    When C3 is played and released, then D3
    Then C3 and D3 sound within 15 cents of their pitches and the output returns to silence within 400 ms

  @D-348 @UC-07 @approved:agent @auto
  Scenario: Sub Bass Plus plays low notes in tune and releases them
    Given Sub Bass Plus is selected in the Sound Browser's Bass group
    When C3 is played and released, then D3
    Then C3 and D3 sound within 15 cents of their pitches and the output returns to silence within 400 ms

Feature: Unison sounds within the CPU limit (#343)

  @UC-07 @approved:agent @auto
  Scenario: Unison LD sounds when a key is played
    Given Unison LD is selected in the Sound Browser's Lead group
    When C4 is played and released
    Then the note sounds, with the unison voices that fit the CPU limit, below the clipping ceiling

Feature: The reverb stays clean on synths (#345)

  @D-350 @UC-07 @approved:agent @auto @gate:unit
  Scenario: A sine through the reverb comes back without grain
    Given a held C5 sine on a track with its REVERB send at full
    When the reverb's return is taken (the render with the send minus the render without)
    Then its highs (a third difference: the tone 68 dB down, 15 kHz 15 dB up) are at least 50 dB under the return

Feature: The track effects count in the CPU limit (#347)

  @D-352 @UC-07 @approved:agent @auto @gate:unit
  Scenario: The voice guard counts VOCODER while it is on
    Given VOCODER is on a track with a MY KIT slice as its voice
    When the voice guard adds up the CPU in use
    Then VOCODER counts its measured cost (300 tenths of %, D-360), and nothing once it is off

Feature: A Juno track without its chorus counts as it costs (#351)

  @D-356 @UC-07 @approved:agent @auto @gate:unit
  Scenario: The voice guard counts a Juno's chorus only while it is on
    Given Rolling Wah (its chorus off) on one track and Synth Pad (its chorus on) on another
    When the voice guard asks whether each track's chorus runs
    Then it counts Synth Pad's chorus and leaves Rolling Wah's out

Feature: A USER sound plays without another sound's ARP (#358)

  @UC-07 @approved:agent @auto
  Scenario: A USER sound plays without the ARP of the sound browsed before it
    Given Clav Soft saved in USER
    When PRESETS goes to PAD's Nightdrive, which has a factory ARP, and K1 to USER
    Then C4 held plays C4 alone and the pluck dies away, no arpeggio

Feature: VOCODER is a sound (#355)

  @D-360 @UC-07 @approved:agent @auto
  Scenario: A vocoder is a sound in the Sound Browser
    Given CHORDS in Studio
    When PRESETS opens the Sound Browser and K1 goes to VOCODER
    Then Saw Chords is first, with Synth: SAW WALL and Sample: AHHH
    And C4 held sings, EDIT shows VOCODER VOICE (Sample: AHHH, SYNTH SAW WALL) and SELECT VOCODER TONE with its bands moving

  @D-360 @UC-07 @approved:agent @auto
  Scenario: Another sound lets the vocoder go
    Given Saw Chords on CHORDS
    When K1 goes on to INIT
    Then EDIT shows Init Mini's own pages and no VOCODER page

  @D-360 @UC-07 @approved:agent @auto
  Scenario: A vocoder sound saved in USER sings again
    Given Saw Chords on CHORDS with VOCODER TONE's FORMANT at +3 st
    When the sound is saved in USER and the FM-1 starts again
    And PRESETS chooses the USER sound
    Then C4 sings, and EDIT shows VOCODER VOICE and VOCODER TONE with FORMANT +3 st

  @D-360 @UC-07 @approved:agent @auto
  Scenario: Learn has no VOCODER sounds
    Given the Learn firmware
    When PRESETS opens the Sound Browser
    Then its groups have no VOCODER

Feature: VOCODER words (D-376)

  @D-376 @UC-07 @auto
  Scenario: Four word slots: a knob changes the word while the keys play the melody
    Given a take chopped onto MY KIT 1's A4 to C#5 and Saw Chords on CHORDS
    When EDIT, SELECT to VOCODER WORDS, K1 puts slot 1 on A4 and K2 slot 2 on B4
    Then slots 3 and 4 show empty, and SELECT back to VOCODER VOICE shows the four slots with slot 1 lit
    And C4 sings A4's slice; K1 WORD to 2 lights slot 2 and C4 sings B4's slice
    And with K3 PLAY on NEXT slot 1 is ringed, and after C4 and a pause slot 1 sings

  @D-376 @ST-88 @UC-07 @auto
  Scenario: WORD is recorded in MOTION
    Given Saw Chords on CHORDS with VOCODER WORDS' slot 2 on AHHH
    When REC records while the song plays and K1 WORD turns to 2 on VOCODER VOICE
    Then the song played again sets the word back to 2 where it was turned

  @D-376 @UC-07 @auto
  Scenario: A vocoder sound saved in USER keeps its words
    Given Saw Chords on CHORDS with slot 2 on AHHH and word 2 singing
    When the sound is saved in USER and the FM-1 starts again
    And PRESETS chooses the USER sound
    Then EDIT shows VOCODER VOICE with Word 2 lit and slot 2 on AHHH

Feature: The vocoder sings the factory AHHH (#355)

  @D-358 @UC-07 @approved:agent @auto @gate:unit
  Scenario: The vocoder sings the factory AHHH without a sample
    Given a track with the vocoder on and no MY KIT slice
    When AHHH is chosen as its voice and a note plays
    Then the track's synth sings AHHH, about as loud as the synth

  @D-380 @UC-07 @approved:owner @auto @gate:unit
  Scenario: The factory voice says RO-BO-TI
    Given the factory voice, made without a recording
    When it is read from start to end
    Then it has four loud voiced parts, ro, bo, a and ti, with a quiet gap between each

  @D-380 @UC-07 @approved:owner @auto
  Scenario: The owner's picked vocoder sounds sing
    Given a CHORDS track with the Sound Browser on the VOCODER group
    When PRESETS turns down one to Pulse Chords and C4 is held, then down one to Talking Bass and C4 is held
    Then the group holds three sounds, and each shows its synth, MELLOW PULSE and MINI BASS, and sings

Feature: TRACKS names a drum track's kit as it plays (#353)

  @UC-09 @approved:agent @auto
  Scenario: TRACKS names a drum track's kit as it plays
    Given the drums play a kit saved as MY KIT 1
    When the player opens TRACKS
    Then the drum track's row says MY KIT 1

Feature: Whole tracks on the second core (D-362)

  @D-362 @UC-07 @approved:agent @auto @gate:unit
  Scenario: The tracks on two cores sound the same as on one
    Given each companion scenario that plays without a recording or a restart
    When it renders with no split, with the split the FM-1 plans, and with every track the second core may take
    Then the three renders are the same audio, byte for byte

  @D-364 @UC-07 @approved:agent @auto @gate:cpu
  Scenario: The voices' budget counts both cores
    Given six tracks playing the dense stress song, every track sending to the effects
    When the voices' budget counts the tracks as the render shares them out between the cores
    Then the interrupts stay within the CPU budget, with and without a computer recording over USB

  @D-452 @UC-07 @approved:owner @gate:unit @auto
  Scenario: The voices' budget takes the heaviest song voice and leaves the drums for last
    Given the song playing chords, a bass and four drum hits, and the player's keys filling the twelve voices
    When the player plays another key
    Then it takes a chord voice, the heaviest of the song's, not a drum hit nor the lighter bass
    And the drums keep all four hits

  @D-458 @R-1054 @UC-07 @approved:owner @gate:unit @auto
  Scenario: After a late audio half a note takes a voice first
    Given the song playing chords and two drum hits, and the player's melody, with room for more voices
    When an audio half comes late and the player plays another key
    Then that key takes a chord voice first, not a drum hit
    And a second later on time, a new key takes no voice

  @D-454 @R-1053 @UC-07 @approved:owner @gate:unit @auto
  Scenario: TRACKS shows the CPU the FM-1 measures, the busiest block of the last second
    Given the FM-1 timing each audio block against the time it has
    When a second of blocks plays with one block busier than the rest
    Then TRACKS shows that block's share of its time, not the mean
    And a move under 3 points stays off the screen, a rise shows at once, and a late block shows 100

  @D-396 @UC-20 @auto
  Scenario: REC: SONG records a solo through the song, each block in its own copy
    Given a song of two blocks, sequences 1 and 2, and TAKE set to SONG on the REC layer
    When REC is on, PLAY is pressed with the cursor on the first block, and a note is played on the track's page in each block
    Then the song plays both blocks in order, each block now plays its own new copy (3 and 4) marked on SONG, and sequences 1 and 2 are as they were
    And SAVE held puts blocks 1 and 2 back and empties 3 and 4

  @D-396 @UC-20 @auto
  Scenario: REC: SEQ is the take when the FM-1 starts
    Given the FM-1 just started
    When REC is held
    Then the REC layer shows TAKE on SEQ

  @D-396 @UC-20 @auto
  Scenario: REC: SONG with every sequence used records into the block's own sequence
    Given all 16 sequences hold notes and TAKE is SONG
    When REC is on, PLAY is pressed and a note is played
    Then no copy is made, the note goes into the block's own sequence, and the screen says no sequence is free
  @D-394 @UC-07 @auto
  Scenario: A bass sound plays an octave down on any track
    Given the BASS template with SQR BASS, and the MELODY track with Phase BELL
    When C4 is played on the BASS track, then on the MELODY track, then on the MELODY track with Moog Bass chosen
    Then the BASS track plays C3, Phase BELL plays C4 and Moog Bass plays C3

  @D-394 @UC-07 @auto
  Scenario: OCT goes from -3 to +3 on every track
    Given a bass track and a melody track
    When OCT+ is pressed four times on the bass track and OCT- seven times on the melody track
    Then the keys stop three octaves up and three octaves down

  @D-394 @auto
  Scenario: On the BASS template's sequence the key held lights the row its note is recorded on
    Given the BASS track's sequence page with REC on and the song playing
    When C4 is played and held again
    Then the piano lights the row of the note recorded, C3 with the bass sound an octave down

  @D-398 @UC-04 @auto
  Scenario: LIMIT turns a loud mix down and MIX shows OVER
    Given MIX with the four tracks at +6 dB and LIMIT on, as at first
    When three drum pads are hit at once, and two pads twice after
    Then the output stays at or under -1 dB of full scale, OVER shows in amber in the top line, and two seconds after the last hit it is gone

  @D-400 @UC-23 @auto
  Scenario: MIX shows a track's pan only when it is panned
    Given MIX on TRACK with every track centred
    When K4 is turned right two clicks on CHORDS
    Then CHORDS's strip shows R4 under its dB, and the other strips show nothing there

  @D-398 @UC-04 @auto
  Scenario: LIMIT is on at first, SETUP SYSTEM K4 turns it off, and it is kept
    Given SETUP SYSTEM shows LIMIT On
    When K4 is turned left
    Then LIMIT shows Off, and after a power cycle it still shows Off

  @D-390 @UC-23 @auto
  Scenario: The chords' pages show where the song is in the loop
    Given the CHORDS page with REC on and the song playing
    When two chords are played
    Then the line under the top line shows them as marks, and the playhead moves right along it

Feature: Sounds kept from the owner's audition (#383)

  @D-404 @UC-07 @approved:agent @auto @gate:unit
  Scenario: Every sound kept from the owner's audition sounds, stays below the clip and ends
    Given each sound the owner kept from the audition (#383): 25 on Bass Something 2, 23 on FMini, 4 on Analog, 1 on Lo-fi, 7 on OberVave, 1 on VA
    When it plays a held note at velocity 100 and the note is released
    Then it sounds while held, its peak stays below 60000, and the note ends within 10 s of the release
  @D-408 @UC-23 @auto
  Scenario: An OberVave sound with SPREAD plays its voices across left and right, and SPREAD at 0 plays it in mono
    Given Neon Pad, an OberVave sound, on a track
    When a chord is played, and again after SPREAD on its ANALOG page is turned to 0
    Then the first chord sounds from both sides apart, and the second from the middle
  @D-428 @UC-23 @auto
  Scenario: A stereo sound stays stereo through its track's DRIVE and mix filter, with its sum as before
    Given Neon Pad, an OberVave sound with SPREAD, on a track
    When DRIVE and CUTOFF are turned on for that track in MIX FX CHAIN and a chord is played
    Then the chord sounds from both sides apart
  @D-428 @UC-23 @auto
  Scenario: A stereo sound stays stereo through its own LFO on the cutoff, with its sum as before
    Given Neon Pad, an OberVave sound with SPREAD, on a track
    When its LFO is set to full depth on the cutoff and a chord is played
    Then the chord sounds from both sides apart
  @D-414 @UC-23 @auto
  Scenario: A CoralFlower sound with SPREAD plays its voices across left and right, and SPREAD at 0 plays it in mono
    Given Haze, a CoralFlower sound, on a track
    When a chord is played, and again after SPREAD on its MIX page is turned to 0
    Then the first chord sounds from both sides apart, and the second from the middle

  @D-416 @UC-23 @auto
  Scenario: WIDTH spreads a track's notes across left and right, and the song keeps it
    Given MELODY 1 with WIDTH 0, as every song before
    When a wide chord is played, WIDTH is turned to 100 % in MIX CUSTOM, the chord is played again, and the FM-1 is switched off and on
    Then the first chord sounds from the middle, and the chord after, before and after the power cycle, from both sides, low left and high right

  @D-420 @UC-23 @auto
  Scenario: A Juno sound with its chorus on plays its chorus across left and right, and with the chorus off in mono
    Given Brass, a Juno sound with its chorus on, on a track
    When a chord is played, and again after CHORUS on its SUB page is turned off
    Then the first chord sounds from both sides apart, and the second from the middle

Feature: USER sounds in the preset workshop (#325)

  @D-413 @UC-07 @auto
  Scenario: HOME saves a new USB sound and another button cancels its replacement
    Given the workshop has sent a new USER sound with the song stopped
    When I confirm the copy with HOME and cancel a later replacement with EDIT
    Then reading the USER slot over USB returns the first sound unchanged

  @R-1037 @R-1038 @R-1039 @D-434 @auto
  Scenario: The TEST firmware plays a busy scene and counts the budget, and leaves the kept song alone
    Given the firmware is Studio TEST, SETUP SYSTEM showing
    Then SCENE shows -, Build says Studio TEST, and Voices, Notes lost, Late audio and Estimate count the own song
    When K3 turns seven on
    Then SCENE shows ALL, all six tracks play at once, Notes lost and Late audio stay 0
    And the screen says Power off to get your song back
    And after power-off SCENE shows - again

  @R-1040 @D-436 @auto
  Scenario: The TEST firmware shows the cache it lent as RAM
    Given the firmware is Studio TEST, SETUP SYSTEM showing
    Then the Cores row says two, 8 KB cache RAM

Feature: Names, lengths and notes let go (D-510 to D-512)

  @R-1150 @D-510 @UC-22 @auto
  Scenario: ENV CHORDS names the chord it plays
    Given ENV CHORDS with the song in C major
    When C#4, the 7 colour, is held and C4 is played
    Then the chord is named Cmaj7
    And G4 with it is named G7
    And B4 alone is named Bdim, and with the colour Bm7b5

  @R-1152 @D-510 @UC-21 @auto
  Scenario: TAKE says too quiet only while something plays
    Given TAKE with a loud tone coming in
    When the take is stopped and the tone ends
    Then the screen does not say too quiet

  @R-1157 @R-1158 @R-1159 @D-511 @UC-07 @auto
  Scenario: A note stops when its key is let go, whatever page opened meanwhile
    Given a key is held
    When OCT, another sound, SEQ, GLITCH or ENV is chosen and then the key is let go
    Then the FM-1 falls silent

  @R-1156 @D-511 @gate:unit @auto
  Scenario: Random playing finds no memory error
    Given the app built to stop at any memory error
    When twelve random players press, turn and hold anything, through a power-off
    Then no read or write is outside the app's memory

  @R-1160 @D-512 @UC-07 @auto
  Scenario: Long names stay on the screen and off each other
    Given a G minor line recorded with KEY on Auto
    Then SONG says G minor and, under it, heard in the notes
    And five notes held on MELODY PLAY show Ebsus4(9)/Ab on the screen
