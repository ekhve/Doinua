# Doinua board

The owner's view of the work (D-219). Each card: what it is, why it matters, and what done means at a high level; the
full definition of done is `DONE.md`. Claude and Codex move their own cards in the PR that does the work; the page
is redrawn on every merge to main. Order inside a column is priority, top first.

## Needs you

### [#489](https://github.com/ekhve/Doinua/issues/489) Play test: new sounds in the games in Learn
- **Who:** Owner, with your daughter (play test)
- **What to do:** 1. Install the Learn file I send after the merge. 2. In Game, turn SELECT to Hiru Damatxo, Aldapeko Sagarra and the Night Train. 3. Press PLAY in each, then let her play it. 4. Turn K2 in Aldapeko Sagarra and the Night Train. 5. Listen for crackles and for anything too loud or too quiet.
- **Description:** The sounds you picked by ear: a txistu and its drum for Damatxo, a village dance for Aldapeko, a marimba and a pluck for the train. Unicorn Jump and Ocarina keep theirs.
- **Benefit:** Each game sounds like itself, and every part of its music can be heard.
- **Acceptance:** The three games sound good to you both on the FM-1, with no crackles.

### [#480](https://github.com/ekhve/Doinua/issues/480) Play test: Ocarina, the new game in Learn
- **Who:** Owner, with your daughter (play test)
- **What to do:** 1. Install the Learn file I send. 2. Hold HOME, pick Game, turn SELECT back one: Ocarina. 3. Let her play it in Easy, then Key (K1). 4. Teach it a song: K3 to MY SONG 1, REC, play, REC. 5. Say if the notes slide smoothly, if she likes the hands, and if Argi's "Nuh-uh!" is funny or sad.
- **Description:** A forest girl plays the ocarina; each note paints more of her pencil forest. Screens and name approved by you, 2027-01-01. The lighter Aldapeko background made the room for it.
- **Benefit:** A calm game in the mood your daughter asked for, with songs you can teach it.
- **Acceptance:** She plays a song to its end and wants another.

### [#475](https://github.com/ekhve/Doinua/issues/475) Play test: ONE SOUND, a whole kit from one sound
- **Who:** Owner (play test)
- **What to do:** 1. Install the new Studio file. 2. On DRUMS take a sound and go to CHOP. 3. Press REC for PUT and turn K4 to kit. 4. Press a key twice: it makes 12 sounds. 5. Play them; PRESETS makes another kit, or another of the key you hold. 6. Say how many seconds a kit takes, and if the short silence while it is made bothers you.
- **Description:** CHOP's PUT makes 12 sounds from one slice: drums, the sound itself, two notes and a bass in the song's key. Screens approved by you, 2027-01-01.
- **Benefit:** A clap, a door or your voice becomes a kit in a few presses.
- **Acceptance:** You made a kit on your FM-1 that you want to keep. Studio only for now.

### [#472](https://github.com/ekhve/Doinua/issues/472) Play test: SHUFFLE, a sample's slices in a new order
- **Who:** Owner (play test)
- **What to do:** 1. Install the new Studio file. 2. On DRUMS take a sample, go to CHOP and turn K4 to random. 3. Press SCL for SHUFFLE, then PLAY. 4. Turn PRESETS, hold a lit key to take it out. 5. Press REC and let it loop; press REC again. 6. Say if what plays back is what you liked, and if you hear clicks.
- **Description:** A page on DRUMS after AUTO plays the slices of SAMPLE or MY KIT in a new order and records it live. CHOP gets random cuts. Screens approved by you, 2027-01-01.
- **Benefit:** Many beats from one loop, by turning a knob.
- **Acceptance:** You recorded a shuffled beat on your FM-1 that you like. Studio only for now.

### Check full songs on your FM-1 (#465)
- **Who:** Owner (play test)
- **What to do:** 1. Press STOP and wait for Saved on TRACKS, then install the new file. 2. Check that your song is there. 3. Change something, wait for Saved, switch off and on. 4. With a nearly full song, say if you notice a pause when it saves.
- **Description:** Full songs are merged and tested on the emulator, not yet on a real FM-1.
- **Benefit:** You know your songs are safe before you rely on it.
- **Acceptance:** Your song survives the install and a power-off.

### [#454](https://github.com/ekhve/Doinua/issues/454) LFO in time with the song
- **Who:** Owner (play test), Claude (build)
- **What to do:** 1. Install the next build. 2. Choose Rolling Wah, press LFO and turn RATE left to 1/4. 3. Say if the wah sits right in your 85 BPM song. (Screens approved by you, 2026-12-31.)
- **Description:** LFO RATE starts with note lengths, 4 bars to 1/16T, then goes on in Hz. On a Juno sound LFO opens the sound's own wobble (RATE, PITCH, CUTOFF, DELAY), and LFO again the added one, LFO 2.
- **Benefit:** A wah or tremolo sits in the beat and follows the tempo.
- **Acceptance:** Rolling Wah at 85 BPM set to 1/4 wobbles once a beat, and still does after the tempo changes.

### Grain: one sample that ships, SOFT CHORDS; PIANO CLOUDS and CHOIR HYMN (D-424)
- **Who:** Owner (screens, play test), Claude (build)
- **Description:** Grain's two ECHOFIELD samples leave the firmware; both Grain sounds play SOFT CHORDS, the intro chords of your Suno track Grain_Am_C (S2 on the [Grain audition](https://claude.ai/artifact/9SW3FQCKYhv1XEyAS5a1JS)). FELT CLOUDS is now PIANO CLOUDS and HYMN CHOIR HYMN, in their own GRAIN group before VOCODER; the manual says which samples of your own work best.
- **What to do:** 1. Look at the GRAIN group screens on the PR (the SAMPLE list and outline are approved). 2. Say "approve screens". 3. Play both sounds on your FM-1 once it is merged.
- **Benefit:** 19.1 KB of flash back, and a sample that is ours.
- **Acceptance:** Factory passes; your OK on the screens; your play test.

### USB USER presets and factory restore (#325, D-413)
- **Who:** Codex (USB transfer), owner (review)
- **Description:** Open a USER preset in the browser, back it up or restore its factory sound. Save a copy or replace a named slot with HOME confirmation.
- **What to do:** 1. Review the [three USB cards](labs/preset-workshop/usb-cards.png). 2. Try the [transfer guide](USB-PRESETS.md) on a spare USER copy when the firmware is ready.
- **Benefit:** Compare variations without changing the saved sound until you choose to.
- **Acceptance:** The instrument requires HOME, refuses a stale replacement and keeps the selected sound on cancellation. A saved patch reads back after restart.

### [#325](https://github.com/ekhve/Doinua/issues/325) Web page 2: Presets
- **Who:** Claude (taken over from Codex, the owner 2026-12-26), owner (review)
- **What to do:** 1. Open the [Preset workshop](https://ekhve.github.io/Doinua/presets/) on the Doinua site (once this PR is merged; until then, download the [workshop lab](labs/preset-workshop/README.md) and open Doinua.html). 2. Compare the Juno brass chord with a darker edit. Save, download and import a copy. 3. Review the workflow before USB integration. The lab has no device access.
- **Description:** After Samples (#324), in your order (Samples, Presets, RemoteFM1, Songs, Presets from a recording, More connections): edit a preset with big knobs on the page, hear it on the FM-1 as you turn, save and send it. On a computer or on your iPhone (the page in a Web MIDI browser app; our own iOS app later).
- **Benefit:** Sound design on a big screen, from the computer or the phone.
- **Acceptance:** A preset edited on the page plays the same on the FM-1; saved and sent back.

### MIX FX CHAIN: every track's effects in one view, and DUCK (D-340)
- **Who:** Owner (requirements, screens, FM-1 play test), Claude (build)
- **Description:** A fourth view on MIX, as the [chain lab](labs/chain-lab.html) v5: every track's pedals in a map (DRV CRU FLT PAN, GLT, CHO DLY REV, DCK), SELECT jumps between three groups, K1-K4 turn them, the black keys switch them and off keeps the amount, kept with the song. DUCK (side-chain): a track dips when another track, or one key of a drums track, plays. Building on branch `mix-chain`.
- **What to do:** 1. Look at the FX CHAIN screens and the requirements on the PR. 2. Say "approve" or what to change.
- **Benefit:** See and play the whole mix's effects at once; the kick pushes the bass down.
- **Acceptance:** Factory passes; your OK on the screens and the requirements; your play test on the FM-1.

### [#328](https://github.com/ekhve/Doinua/pull/328) The trap kit: TRAP drum kit and Trap 808 (D-328), merged
- **Who:** Owner
- **Description:** TRAP, a fifth drum kit on the drum track after USER: a heavy 808 kick, snare, clap, hats, and the log drum hit on the three tom keys (C4, D4, E4). Trap 808 ends the Bass group for a synth track. Screens approved by you, merged.
- **What to do:** 1. Install the next build. 2. Play TRAP and Trap 808 on your FM-1 and say what to change (you asked for heavier later: a card in the Backlog).
- **Benefit:** Heavy trap drums and a log drum from the start, without spending a track on the kick.
- **Acceptance:** The play test on your FM-1.

### Moog Bass, a preset from your recording (#170, D-326)
- **Who:** Owner
- **Description:** Your Moog one-shot matched on Bass Something 2 and searched setting by setting; in tune, and the low notes keep their weight. You liked the phrase ("Wow that bassline sounds dope").
- **What to do:** 1. Look at the four Sound Browser screens (Clean Punch, Sub Bass, Bass Guitar, Moog Bass) on the PR. 2. Say "approve screens".
- **Benefit:** A fat Moog-style bass from the start, and the method for more presets.
- **Acceptance:** Screens approved by you; the play test on your FM-1 later.

### [#313](https://github.com/ekhve/Doinua/issues/313) VOCODER NEXT: a chopped voice sings slice by slice (Studio)
- **Who:** Owner (screens, requirements, FM-1 play test), Claude (build)
- **Description:** VOCODER's K3 PLAY gets a third value, NEXT (D-324, [vocoder lab](labs/vocoder-lab.html) v5): after each pause the voice moves to the following MY KIT key holding a slice of the same take, wrapping at the last; the page says which key comes next. K1 VOICE still picks any slice while you play.
- **What to do:** 1) Look at the three new VOCODER screens on the PR (NEXT B4, then B4 with NEXT C5, then C5) and say "Approve screens" (or what to change). 2) After the merge, install the newest Studio from Actions, Factory. 3) Record a sentence in the Sampler, CHOP it and PUT the slices on MY KIT 1. 4) On CHORDS tap FX six times (VOCODER), K1 to the first slice, K3 to NEXT, and play a chord, let go, play another.
- **Benefit:** A whole phrase fits your chords, piece by piece.
- **Acceptance:** Factory passes; your OK on the screens and R-905..R-908; your play test on the FM-1.

### [#314](https://github.com/ekhve/Doinua/issues/314) SCRATCH: a track is a turntable (Studio)
- **Who:** Owner (screens, requirements, FM-1 play test), Claude (build)
- **Description:** The seventh FX page (D-321): K1 puts a record on the track (the factory AHHH, made by us, or any MY KIT key), white keys hold the lab's patterns in time (1/4, 1/8, 1/16, PHRASE, GROOVE, CALL, CHIRP), black keys push the record by hand (further up, longer; harder, faster), PRESETS is the platter. VINYL, STROKE, START; SELECT: SWING, HUMAN, HAND. The keys are drawn with what each does. Flash gate now 98.5 % (D-322, your OK).
- **What to do:** 1) Look at the SCRATCH screens on the PR (SET UP, PERFORM, FEEL, TRACKS) and say "Approve screens" (or what to change). 2) Install the test firmware Claude sends. 3) GLO, TRACKS: track 5, K2 to SCRATCH; HOME and go to track 5. Hold C4, then C#4..A#4 (SET UP). SELECT: PERFORM; hold a key and turn K1 right and left. EDIT: FEEL. Record a bar with REC. 4) Tell Claude what felt wrong (speed, length, the knob's feel, timing).
- **Benefit:** Scratch along with your songs on the FM-1, and record it.
- **Acceptance:** Factory passes; your OK on the screens and R-893..R-902; your play test on the FM-1.

### [#287](https://github.com/ekhve/Doinua/issues/287) A new manual: Part 1, Meet Doinua
- **Who:** Owner (read), Claude and Codex (write)
- **Description:** The manual rewritten as a story, in two editions (Studio and Learn) built from one set of chapters, with pictures the firmware draws itself (16:9 scenes, ready for a video). Part 1 is written: what Doinua is, the ideas in five pictures, and templates and why. The old manual follows it as a reference until Parts 2 to 5 replace it.
- **What to do:** 1) Open `docs/MANUAL-STUDIO.md` (or Learn) on the PR's branch and read Part 1. 2) Comment on the PR or in the chat: tone, pictures, what is missing. 3) Claude goes on with Part 2 (your first beat); Codex drafts the chords, bass and melody chapters.
- **Benefit:** Someone new gets from "what is this?" to a first song, and finds every feature.
- **Acceptance:** Your comments on Part 1 answered; then a part at a time, each read by you.

### Release v0.5 beta on The Firmware Hub
- **Who:** Owner
- **Description:** Doinua is ready to be listed on [The Firmware Hub](https://thefirmwarehub.com/): `fmhub.json`, a card picture, `CHANGELOG.md` and a release workflow that makes a draft release with `doinua-studio.fwsc` and `doinua-learn.fwsc` (D-298). The hub lists a firmware only after its maker sends the form and tests it on a real FM-1.
- **What to do:** 1) Done: Learn has its own identity, `FM-1_1302` (you said yes, D-299). 2) Install Studio from V15, play, then install another firmware and come back; unplug during "Writing", plug in, press Install again: it should continue. 3) Send the form at thefirmwarehub.com/submit (device FM-1, open source, repository ekhve/Doinua, name Doinua); in "Anything else" ask whether one repository can show two cards, Doinua Studio and Doinua Learn (the owner, 2026-12-19: "I can ask if i can have both versions"). 4) Tell Claude the hub's code (`hub-...`): it goes into `fmhub.json`. 5) When Codex's work is in and the tests pass, say "release v0.5.0": Claude tags it, the draft release is made, and you publish it.
- **Benefit:** Anyone with an FM-1 can install Doinua from the hub or the Adafruit flasher.
- **Acceptance:** A published v0.5.0 beta with both packages; Doinua's card on the hub.

### FM-1 test: the sequencer
- **Who:** Owner
- **Description:** Everything new in the sequencer, on a real FM-1: SEQ from a track (D-266), drum TUNE on K2, the track colours (#238), STEPS, MOTION (#222), copies and longer loops (Variations, #219) and selecting steps (#253).
- **What to do:** 1) **Ready** (2026-12-18: Variations and STEPS selection are in main). 2) GitHub, Actions, Factory, the newest green run on main (Doinua-Studio-a890e79e or later): download its firmware and install Doinua-Studio the way you installed 57dd9766. 3) Play this: on CHORDS tap SEQ, PLAY, REC and play 4 bars; tap SEQ again (STEPS) and fix a note; tap SCL (MOTION), hold REC + PLAY and turn K1; hold SEQ (SEQUENCE) and press EDIT + SEQ to copy it; turn K4 LENGTH from 2 to 4 bars; on DRUMS turn K2 TUNE; in STEPS hold EDIT and turn K2 to select steps, then turn K2 to move them, tap EDIT to clear, EDIT + SEQ to copy. 4) Tell Claude "OK", or what felt wrong (timing, LEDs, knob feel, anything hard to read).
- **Benefit:** Real hardware finds what the emulator can't.
- **Acceptance:** Your OK, or problem reports (S1 first).

### LED levels from the light test
- **Who:** Owner
- **Description:** A test firmware with only a light screen, to choose how bright the scale keys (HALF) and the glow (DIM) are. Not Doinua: reinstall Doinua after.
- **What to do:** 1) Install `Doinua-LightTest-39612b8.fwsc` (Claude sends it in the chat; built from branch `light-test`). 2) K3 VIEW picks what the keys show: LADDER (off, DIM, HALF, BREATH, ON from the left), MELODY (C major), ALL HALF, ALL DIM, ALL ON. 3) Turn K1 HALF (1 in N: 1 is as bright as ON; Doinua uses 8 today) and K2 DIM (500 to 4000 ns; Doinua uses 3200) until MELODY looks right in daylight and in a dim room. 4) Tell Claude the two numbers on the screen.
- **Benefit:** The melody keys light as brightly as you want.
- **Acceptance:** Your two numbers; Claude puts them in the firmware.

### [#255](https://github.com/ekhve/Doinua/pull/255) A gate for the sequencer pages with a full song (#223)
- **Who:** Owner
- **Description:** Measured: every sequencer page (TRACK, STEPS, MOTION, SEQUENCE, SONG) draws 63 to 91 frames a second with the full song playing, and the audio stays within the CPU budget. The Factory would check this on every change.
- **What to do:** Say "approve R-802, R-803 and the gate", or what to change.
- **Benefit:** A later change can't make the sequencer slow or make the song click unnoticed.
- **Acceptance:** Your approval; Factory passes.

### FM-1 test of Studio and Learn
- **Who:** Owner
- **Description:** First pass done 2026-12-11 with 57dd9766: no audio delays; the screen lag and the FX bar became #178 and #179, fixed in [#182](https://github.com/ekhve/Doinua/pull/182). This is the stability pass before the INIT sounds (#10) and sound matching (#170). Do it with the sequencer test above, same build.
- **What to do:** 1) Install Studio from the same Factory run, play the sampler, Sound Edit, drum EDIT, MY KIT, NEW SONG and MIX. Also DRUMS, FX, SPACE: turn K2 up and K3 through ROOM, PLATE, HALL, SPRING (the new reverb's memory test runs on first use: if it fails, the reverb stays silent). 2) Install Learn, play the games and the lessons. 3) Tell Claude "OK", or what went wrong.
- **Benefit:** Real hardware finds what the emulator can't.
- **Acceptance:** Problem reports for anything wrong (S1 first), or an OK.

### [#277](https://github.com/ekhve/Doinua/pull/277) INIT sounds reload their starting values (#10)
- **Who:** Owner
- **Description:** Every engine already has its Init sound in the INIT group (built in #141). The one missing test is added: choosing an Init sound again brings back its starting values (R-813, Draft). Your answer "synth engines only" left out Init Basic, which already ships: Claude recommends keeping it.
- **What to do:** Say "approve R-813 and its screens", and "keep Init Basic" or "drop Init Basic".
- **Benefit:** #10 closes.
- **Acceptance:** Your approval; Factory passes.

### [#9](https://github.com/ekhve/Doinua/issues/9) Save your sounds: built, two tests added
- **Who:** Owner
- **Description:** SAVE in Sound Edit already saves an edited sound under a name, overwrites it, or saves it as a new one, and the sound comes back after a restart. Added: overwriting keeps the new edit after a restart (R-814), and Cancel leaves the saved sound as it was (R-815). Both Draft, with 8 new screens that only show screens you already know (SAVE PRESET, FILTER).
- **What to do:** Say "approve R-520, R-521, R-814, R-815 and the screens", or what to change. Then save a sound on your FM-1 when you next test.
- **Benefit:** #9 closes.
- **Acceptance:** Your approval; Factory passes.

### [#276](https://github.com/ekhve/Doinua/pull/276) Match a sound you send (#170)
- **Who:** Owner
- **Description:** The tool is built: it ranks every preset against your recording and writes an A/B file (yours, then ours). On our own sounds it finds the right one first, by a wide margin.
- **What to do:** Send three dry WAVs of sounds you like, one held note each (a chord too for a pad), with the note names and how long each is held.
- **Benefit:** Presets of the sounds you like, quickly.
- **Acceptance:** Three sounds matched and judged by ear; the kept presets approved by you.

### [#247](https://github.com/ekhve/Doinua/issues/247) MUTE and SOLO keys in pairs per track: built (option A)
- **Who:** Owner
- **Description:** Your layout A from the mixer lab, now v6: a white-key pair per track, mute then solo, with one dark key between tracks. CHORDS F3 G3, BASS B3 C4, MELODY E4 F4, DRUMS A4 B4. The lights work as before, and the help draws the four pairs. R-816 and R-817 (Draft) replace R-479 and R-480, which move to the retired requirements (D-295).
- **What to do:** Say "approve R-816, R-817 and the screens", or what to change. Try it on your FM-1 when you next test.
- **Benefit:** Solo one track and mute another without pressing the wrong key.
- **Acceptance:** Your approval; Factory passes.

### [#189](https://github.com/ekhve/Doinua/issues/189) FILTER, EQ and STEREO for sample keys
- **Who:** Codex
- **Description:** Shape one sampled key at a time. The owner chose B, the delayed double, for voices and melodic samples.
- **Benefit:** Adjust tone and width without affecting other keys.
- **What to do:** Open the listening lab below with headphones, play the voice and the melodic sample, and say whether the delayed double (B) sounds right or what to change.
- **Acceptance:** Bypassed on older songs, edits survive reload, owner approved the three pages on 2026-12-12, listening review pending, Factory passes.
- [Listening lab](labs/sample-width.html)

### [#167](https://github.com/ekhve/Doinua/issues/167) Your drum kits
- **Description:** The samples for the drum kits, when you have them; which kits go in Studio and which in Learn.
- **Benefit:** The drums sound the way you want.
- **What to do:** When you have them, put the samples (WAV, one per key) in a folder and tell Claude which kits go in Studio and which in Learn.
- **Acceptance:** The samples; then the story.
- **Who:** Owner

### [#291](https://github.com/ekhve/Doinua/issues/291) Recheck: the help level in CHORDS with ARP on
- **Who:** Owner
- **Description:** You saw that the help level couldn't be changed in the chords template after turning on hold ARP, and thought it might have been an older firmware.
- **What to do:** 1) Install the latest Studio build. 2) On CHORDS, turn ARP on (hold), then try to change the help level. 3) Say in the chat whether it changes: if not, Claude fixes it; if it does, Claude closes #291.
- **Benefit:** Help works the same with ARP on.
- **Acceptance:** Your recheck on the FM-1.

### [#307](https://github.com/ekhve/Doinua/issues/307) Play test GLITCH and the song's one delay (#61)
- **Who:** Owner
- **Description:** GLITCH is merged (#308): the fifth FX page in Studio, PATTERN and PLAY, black keys choose the tracks (D-313). DELAY, REVERB and the drums' SPACE now say they are the whole song's (D-314, #309).
- **What to do:** 1) Install Studio from the next Factory run on main. 2) Record a beat and a melody, open FX, turn to GLITCH. 3) In PATTERN, turn K2 through the patterns (past the last one each click rolls the dice). 4) Press SELECT for PLAY and hold the white keys while the song plays. 5) Press the black keys to switch tracks in and out, or turn K3 through the sets. 6) Tell Claude "OK", or what sounds wrong or too heavy (crackles mean the CPU is short).
- **Benefit:** Glitch fills and stutters on your FM-1, checked by ear.
- **Acceptance:** An OK, or problem reports.

## In progress

### [#386](https://github.com/ekhve/Doinua/pull/386) Stereo per sound
- **Description:** A sound that spreads its voices plays them left and right, not summed to mono. First OberVave: its SPREAD (ANALOG page) is now stereo (D-408). Next: CoralFlower's SPREAD, then a WIDTH for the other engines (lab first), once flash room is found.
- **Benefit:** Pads and unison leads sound wide in headphones, and the mono speaker plays as before.
- **Acceptance:** An OberVave chord with SPREAD up measures wide on both sides, with SPREAD 0 in the middle; no song gets louder or quieter.
- **Who:** Claude

### [#324](https://github.com/ekhve/Doinua/issues/324) Sounds out of the box, and a kits page for MY KIT
- **Description:** Your short sounds (kick, snare, txalaparta, pandero) inside the firmware; MY KIT 1 filled at first start with sounds our synths make (a kit, a voice for VOCODER, a pad for GRAIN); a page on our site that shows what each slot holds, plays it, and replaces it after asking. **Built** (branch `samples-usb`, D-332): the FM-1 side (it asks, loads, checks the CRC from the flash, a broken load leaves an empty kit) and the Samples page at `/samples/` (Web MIDI: read, hear and save the slots; add WAVs or test sounds; send). Your choices: the flash gate to 98.6 % (#331, D-334) and the screens approved. **Waiting on:** your recordings, a test with your FM-1 and your phone.
- **Benefit:** Install and play every feature at once; better kits one click away.
- **Acceptance:** Your sounds within the flash gate; MY KIT 1 never written over a recording; a kit sent from the page and heard on the FM-1.

### Profiling: room in flash, time and memory (D-338)
- **Description:** A profiler for where the flash and the time go (`tools/profile.py`), then savings that keep the sound and the screens the same. First pass: fonts without the 11 characters no text uses (2.8 KB, a gate keeps it so) and the effects' small helpers inlined (six-track song 98.0 % to 94.1 % of the time). Next: the effects' sends without slowing the main loop (a first try made two screens a frame late), the effects bus, the two big page functions, RAM.
- **Benefit:** Room for RESAMPLE, Codex's musical parts and more voices, without a gate raised.
- **Acceptance:** The same samples and screens (the full check); CPU and flash gates green with more headroom.
- **Who:** Claude

### [#104](https://github.com/ekhve/Doinua/issues/104) Faster audio: optimise one core, then use both
- **Description:** One core: the Juno's filter skips work it only needs near self-oscillation, same samples ([#160](https://github.com/ekhve/Doinua/pull/160): Juno 109.1 to 105.8 M of 110.8 M). FMini SPACE DRONE (108.3 M) is now the heaviest; its profile found no further same-sample saving yet. Both cores (D-247, as Melodee, fm1-base, LOOM-8 and X0X): built and measured on branch `both-cores` (Juno 109.1 to 74.9 M; if the second core misreads, it stops for good, the sound goes on with one and SYSTEM says so). **Done on Studio** ([#176](https://github.com/ekhve/Doinua/pull/176), merged 2026-12-11: 8-voice peak 105.8 to 99.8 M; Learn stays on one core). The FMini's voices on both cores ([#181](https://github.com/ekhve/Doinua/pull/181)); six more engines' ([#274](https://github.com/ekhve/Doinua/pull/274), E4, D-293, merged): Studio's peak about 88 M of 110.8 M. SLOOP E8 (an idle track costing nothing) measured and shelved: a few M at most, on Learn only. **Next:** close after your FM-1 test of Studio and Learn.
- **Benefit:** Room for more voices, engines and effects without clicks.
- **Acceptance:** Bit-exact where the sound must not change; CPU gate green. Both cores: your safety review and screens done; a test on your FM-1 with the builds.
- **Who:** Claude

### [#141](https://github.com/ekhve/Doinua/issues/141) Every engine's controls in Sound Edit (engine wiring)
- **Description:** The order you chose (D-243): Juno, OberVave, CoralFlower VA, Bass Something 2, then the natives; pages first, LFO and MOD after a flash measurement; the lab draws each page first (rule 10). Where each engine stands:
  - **Juno-106:** done ([#153](https://github.com/ekhve/Doinua/pull/153)): DCO, SUB, FILTER, ENV and VOICE with BEND and BEND CUT; follows the pitch wheel.
  - **OberVave:** done ([#180](https://github.com/ekhve/Doinua/pull/180)): OSC 1, OSC 2, SYNC and ANALOG (BEND range) pages; follows the pitch wheel.
  - **CoralFlower VA:** done ([#184](https://github.com/ekhve/Doinua/pull/184)): OSC 1..4 and MIX pages; BEND RANGE drawn on VOICE for every engine.
  - **Bass Something 2:** done ([#187](https://github.com/ekhve/Doinua/pull/187)): OSC MIX, OSC 1, OSC 2 first, VOICE MODE, GLIDE, SLIDE, BEND RANGE; follows the pitch wheel.
  - **Phase 2, Codex:** [#206](https://github.com/ekhve/Doinua/pull/206) adds LFO, MOD and USER recall to all ten engines. The owner approved the four built frames and R-705..707. Reference generation is pending.
  - **FMini:** complete.
  - **Natives** (Analog, Phase, Lo-fi, Trio, Organ wheel, Noise): done ([#204](https://github.com/ekhve/Doinua/pull/204)): each engine's two pages drawn as the lab you approved, full-word names, and **A.ENV** (kept in a saved sound); requirements and screens approved by you.
  - **Basic:** VOICE only (by design).
  - **Live envelope dot:** FMini and Juno only so far.
- **Benefit:** You can shape any sound fully, so INIT sounds ([#10](https://github.com/ekhve/Doinua/issues/10)) and saving ([#9](https://github.com/ekhve/Doinua/issues/9)) make full sense.
- **Acceptance:** Per engine: the lab pages first, requirements and screens approved by you, every control audible and kept with the sound, CPU and flash gates green. Studio's ~110 KB room (#162) is what makes LFO and MOD on every engine fit.
- **Who:** Claude (pages, natives); Codex (LFO and MOD)

## Backlog

### [#467](https://github.com/ekhve/Doinua/issues/467) A drum kit of your own that is always there
- **Who:** Owner (the sounds), Claude (build)
- **Description:** A few more sampled kicks, snares and hats in their own place in the flash, picked with PRESETS in any song, loaded once from the Samples page. About 4 sounds in the 12 KB left after #465.
- **Benefit:** Your drums in every song, without using MY KIT or SAMPLE.
- **Acceptance:** The kit survives a new song, a cleared MY KIT and an update.

### [#468](https://github.com/ekhve/Doinua/issues/468) Can the original firmware's 72 KB hold samples?
- **Who:** Claude (study), owner (decides)
- **Description:** Find out, and test on a real FM-1, whether going back to the original firmware puts that part back. Nothing of ours is written there before your yes.
- **Benefit:** Room for about 26 more drum sounds, if it is safe.
- **Acceptance:** A written answer with a test, and your decision.

### [#453](https://github.com/ekhve/Doinua/issues/453) A busy track uses the note room the others leave
- **Description:** A track holds up to 240 notes instead of 120, from the 480 a sequence's tracks already share. Undo keeps only the notes each step needs, to free the RAM for it.
- **Benefit:** An 8-bar arpeggio or busy drums fit next to a track with a couple of effects.
- **Acceptance:** A 2-bar 16th-note arpeggio with LENGTH turned to 8 plays all 8 bars, and SAVE held brings the 2 bars back.

### Web page 3: Doinua on RemoteFM1
- **Description:** RemoteFM1 (Quixotic7) runs FM-1 firmwares built for the host as `.rfm1` on iOS (AUv3), Android, a browser and the Move. Build Doinua that way and test it there; being listed in their catalog publishes Doinua outside our repo, so that step is yours.
- **Benefit:** Doinua on the phone and in a DAW without an FM-1.
- **Acceptance:** A `.rfm1` that plays and draws as on the FM-1 in our tests; listing only with your yes.

### Web page 4: Songs
- **Description:** Back up, restore and share songs from the page (the song part of the web lab you refined).
- **Benefit:** Songs are never lost, and you can share one.
- **Acceptance:** A song backed up and restored to the FM-1 plays the same.

### Web page 5: Presets from a recording
- **Description:** Drop a recording of one note; the page searches our synths for the closest preset and plays yours, then ours (built on #276's matcher, as Moog Bass was made).
- **Benefit:** A preset from any sound you like.
- **Acceptance:** A recording gives a preset you keep.

### More connections
- **Description:** Other community tools and hosts after RemoteFM1 (to list when we get there).
- **Benefit:** Doinua plays with more of the FM-1's world.
- **Acceptance:** To shape when it comes up.

### [#329](https://github.com/ekhve/Doinua/issues/329) RESAMPLE: take the FM-1's own sound with its effects
- **Description:** Built (branch `resample`, D-336): on TAKE, K4 FROM *Doinua* takes the song with its effects (never the click or the USB input), as loud as it played; K2 START *next bar* starts on the bar line; with the song stopped, REC plays it from the top and takes it from beat 1, and REC again stops both (your option A). Sampler lab v18. Waiting on: the screens, then a play test.
- **Benefit:** Your own sounds with effects, chopped and played again: very creative.
- **Acceptance:** Lab and story approved by you; the CPU gate green.
- **What to do:** 1. Look at the new TAKE screens (FROM Doinua, NEXT BAR, RECORDING) in the PR. 2. Say "approve" or what to change.

### Heavier trap kit
- **Description:** You: "We could make it sound heavier, but lets work in the rest so far." More weight in TRAP's 808 and snare.
- **Benefit:** Trap that hits harder.
- **Acceptance:** You choose it by ear (A/B).

### Round off for the v0.5 beta
- **Description:** The Mixer and Vibe chapters, Bass exercises and edition-specific track instructions are in the manuals. Finish the FM-1 tests and play tests in Needs you, fix what they find, then review the release checklist.
- **Benefit:** A beta that people can install, learn from and trust.
- **Acceptance:** DONE.md's release checklist complete; v0.5.0 published.
- **Who:** Claude and Codex

### [#168](https://github.com/ekhve/Doinua/issues/168) Better sounds in the Learn games
- **Description:** Jump, miss, the song done and the cheer get sounds that feel like a game, within Learn's free flash.
- **Benefit:** The games feel like games.
- **Acceptance:** Requirements and scenarios approved by you; a play test.
- **Who:** Claude

### [#169](https://github.com/ekhve/Doinua/issues/169) A sampled piano on Studio (later)
- **Description:** A space study first (notes, length, rate), after the engines, the drum kits and both cores.
- **Benefit:** A real piano "for the fun of it".
- **Acceptance:** The study, then requirements approved by you.
- **Who:** Claude

### [#124](https://github.com/ekhve/Doinua/issues/124) A quick drums page
- **Description:** The drums track shows its pads with short names and a progress bar. Its sequencer opens on request.
- **Benefit:** The drums page stays fast, and the sequencer is one press away.
- **Acceptance:** The frame cost measured first, then the page as agreed, with screens approved.

### Sequences and songs
- **Description:** More than one sequence per song, and a song built from them. First: [#148](https://github.com/ekhve/Doinua/issues/148), a piano down the left of the sequencer for the melody, bass and chords tracks, then block tools (copy, move).
- **Benefit:** Whole songs, not one loop, and you see the notes you recorded.
- **Acceptance:** To be shaped into stories with you; #148 drawn in the sequencer lab first.

### [#126](https://github.com/ekhve/Doinua/issues/126) BETA switch
- **Description:** IDEAS and AUTO are off unless a GLOBAL BETA switch is on.
- **Benefit:** The release ships the tested core first.
- **Acceptance:** Off by default; while off, nothing reaches IDEAS or AUTO. The switch is kept, and songs are unchanged.

### [#84](https://github.com/ekhve/Doinua/issues/84) Sound parameters in CUSTOM
- **Description:** CUSTOM's knobs reach the sound itself: CUTOFF and RESO, and the drums' PUNCH and COLOR.
- **Benefit:** One page holds the moves you perform with.
- **Acceptance:** As in the story's requirements, with screens approved.

### [#77](https://github.com/ekhve/Doinua/issues/77) Other languages (low)
- **Description:** Basque, then Spanish, then Swedish.
- **Benefit:** Children read the screens and the help in their own language.
- **Acceptance:** Every screen and help page in the chosen language, and the choice kept.

### [#481](https://github.com/ekhve/Doinua/issues/481) The first hit starts the take
- **Description:** With REC on, the first key you play starts the song on beat one. A new value on COUNT-IN (your answer, 2027-01-02).
- **Benefit:** No reaching for PLAY: you just start.
- **Acceptance:** Screens and requirements approved by you; your first hit lands on step 1.
- **Who:** Claude

### [#482](https://github.com/ekhve/Doinua/issues/482) ARP rolls: flam, ruff, rising, falling
- **Description:** Four new ARP shapes on every track, heard on a listening page first (your answer, 2027-01-02).
- **Benefit:** A real drum fill with one finger.
- **Acceptance:** You like the shapes; they record as heard.
- **Who:** Claude

### [#486](https://github.com/ekhve/Doinua/issues/486) Nine sounds after your STREETS picks
- **Description:** 808 Dirt, FM Keys, Plugg Pluck, Pizz, Go Dumb, Whistle, Theremin, Bells and Ooh Vox, made again on our engines.
- **Benefit:** The sounds you picked, in Doinua, for little flash.
- **Acceptance:** A listening page, then the ones you keep are in the Sound Browser.
- **Who:** Claude

### [#484](https://github.com/ekhve/Doinua/issues/484) Choose which instruments each device carries
- **Description:** Instruments switched on or off per build, so the FM-1 and the SMK-37 can differ. Studio has 3 KB free, so sampled instruments need this first.
- **Benefit:** Each device has the sounds you want there.
- **Acceptance:** A chosen build fits and passes the checks; a song moves between devices and keeps its sounds.
- **Who:** Claude

### [#485](https://github.com/ekhve/Doinua/issues/485) Sampled bass guitar, pianos, vibraphone and Rhodes
- **Description:** From the original free libraries. All CC0 but the Rhodes, whose page says non-commercial: it waits for an answer or another source.
- **Benefit:** Real instruments under your beats.
- **Acceptance:** You choose the sizes on a listening page; then a build with them.
- **Who:** Claude

### [#483](https://github.com/ekhve/Doinua/issues/483) Borrow a part
- **Description:** Notes from one track, sequence or song to another, moved into the key. First: steps pasted on another track.
- **Benefit:** A good idea used again in seconds.
- **Acceptance:** A lab with the gesture approved by you; one undo takes it back.
- **Who:** Claude

### [#487](https://github.com/ekhve/Doinua/issues/487) Play Doinua in the browser
- **Description:** Our own code on a web page with the whole panel, iPhone too.
- **Benefit:** Anyone can try Doinua, and you can play without the FM-1.
- **Acceptance:** A small trial on your iPhone, then the page.
- **Who:** Claude

## Later

### Sample toys, the rest: HUM and BEATBOX
- **Who:** Claude, once Studio has room (about 7 to 8 KB; 0.1 KB is free)
- **Description:** Your voice, recorded in TAKE, becomes notes on a melody, bass or chords track (HUM, the page after AUTO; a knob adds a 3rd, a 6th, an octave or chords, in the song's key) or a beat on DRUMS (BEATBOX, between AUTO and SHUFFLE; a knob chooses how many sounds). [The concept](https://claude.ai/artifact/GnBQ6bMp4czRWjLfSqaq93), [the lab](https://claude.ai/artifact/PrLvzzxCi82yjzdCDYfthi).
- **Benefit:** A beat or a melody from your own voice.
- **Acceptance:** You approve the screens and made a beat and a melody you like.

### Doinua on the SMK37 with Bluetooth MIDI: a feasibility study
- **Description:** After the beta, a short note only: what the SMK37's hardware is, what of Doinua carries over, a new hardware layer, build, checks and update safety, and the risks. Then you decide.
- **Benefit:** Knowing whether a second device is worth it before starting.
- **Acceptance:** The note, read by you.

### [#143](https://github.com/ekhve/Doinua/issues/143) Reset a MY KIT directly
- **Description:** A clear way to reset MY KIT 1 or 2 (sounds and samples) and to empty a key, instead of today's workarounds.
- **Benefit:** Starting a kit over is one obvious action.
- **Acceptance:** The gesture and confirmation you choose, and the kit fresh afterwards.

### [#107](https://github.com/ekhve/Doinua/issues/107) Shared LFO, pitch bend and mod wheel
- **Description:** An LFO for engines without one, and pitch bend and mod wheel routed to every engine that can respond.
- **Benefit:** Movement and expression on every sound.
- **Acceptance:** Audible on each engine, with saved sounds unchanged.

### [#132](https://github.com/ekhve/Doinua/issues/132) Filter and EQ
- **Description:** A filter (low pass, high pass) and a simple EQ where sounds have none.
- **Benefit:** Shape a drum, a sample or a whole track, as on any groovebox.
- **Acceptance:** After your answers on the issue.

### [#130](https://github.com/ekhve/Doinua/issues/130) More presets
- **Description:** More factory sounds, once Sound Edit decides what a preset holds.
- **Benefit:** More to start from.
- **Acceptance:** To shape after #9 and #10.

### Screen mirror
- **Description:** The FM-1's screen shown live on the web page.
- **Benefit:** Easy filming for the videos and the manual.
- **Acceptance:** To shape when it comes up (#325).

### Share by link
- **Description:** A preset or a song as a short link, and a gallery on the site.
- **Benefit:** Sounds and songs pass from one FM-1 to another.
- **Acceptance:** To shape when it comes up (#325).

### Backup everything
- **Description:** Songs, sounds, samples and settings in one file, and put back.
- **Benefit:** Nothing lost when changing firmware or FM-1.
- **Acceptance:** To shape when it comes up (#325).

### Record on the page
- **Description:** Record from the FM-1's USB audio or the mic on the page, chop, send to MY KIT.
- **Benefit:** Sampling with a big screen.
- **Acceptance:** To shape when it comes up (#325).

### Songs to take apart
- **Description:** A few finished songs to mute and change, as demos, with the sample packs of the website too. Your maybe, 2027-01-01.
- **Benefit:** The first minute already sounds good.
- **Acceptance:** To shape when it comes up.
- **Who:** Claude

### A hit every second time
- **Description:** A hit that plays every other time round, next to the chance and repeats of [#368](https://github.com/ekhve/Doinua/issues/368). Your maybe, 2027-01-01.
- **Benefit:** Loops that stay alive.
- **Acceptance:** To shape with #368.
- **Who:** Claude

### Each part on its own USB channel
- **Description:** Kick, snare, bass, keys and so on sent apart to the computer. Kept for very late, as you said on 2027-01-01.
- **Benefit:** Mixing a song on the computer.
- **Acceptance:** To shape when it comes up.
- **Who:** Claude

## Done

### STREETS audition: your picks
- **Description:** 222 sounds heard, 15 kept, 6 skipped; 5 of 12 ideas a yes, 3 a maybe ([notes](audition/streets/README.md)). The yeses are #481 to #487.
- **Benefit:** More hip hop sounds you like, and ideas in your order.
- **Acceptance:** Done: the picks are written down and each yes is a story.

### Fixes from the videos: names, lengths, notes that hang (D-510 to D-512)
- **Who:** Claude (build), owner (screens approved, 2027-01-02)
- **Description:** The five faults seen while making the videos, and those a search found: notes that kept playing after you let go, a crash risk on BASS, the Vibe opening in the wrong red, long names cut off. The manual says where VOCODER and SCRATCH are now.
- **Benefit:** What the screen says is what you hear, and a note stops when you let go.
- **Acceptance:** Factory passes, with random players in it.

### [#465](https://github.com/ekhve/Doinua/issues/465) Every song you can make is kept (D-481)
- **Description:** All 16 sequences full of notes, 7,680, fit. Only what changed is saved, and a power cut never breaks a sequence. Your sample space stays as it is.
- **Benefit:** You can fill the FM-1 and never lose a song because it grew.
- **Acceptance:** A full song comes back after a power-off, also one played by hand; a song kept before still loads.

### [#464](https://github.com/ekhve/Doinua/issues/464) Your song comes back whole, with your sound changes (D-480)
- **Who:** Claude (build), owner (screens approved, 2026-12-31)
- **Description:** A bigger song was no longer saved, and nothing said so; changes made to a sound in EDIT were never kept with the song. Now both are kept, and TRACKS says Saved or Not saved yet.
- **Benefit:** What you made yesterday is there today.
- **Acceptance:** A song of 1,800 notes and its changed sounds come back after a power-off; one that is too big says so.

### [#462](https://github.com/ekhve/Doinua/issues/462) AUTO and IDEAS light the keys the beat plays (D-479)
- **Description:** On DRUMS, IDEAS and AUTO light the keys the beat plays, on the screen and on the FM-1, with a pink dot on a sound you recorded. IDEAS names their parts; the help lists the key of all 12.
- **Benefit:** You know which keys to change so a beat plays your own sounds.
- **Acceptance:** A slice on F3 has its dot on both pages and plays as the kick.
- **Who:** Claude

### EQ cuts as much as it says, and the battery icon has its place (D-473, D-474)
- **Description:** On a slice, an EQ cut is as wide and deep as the same boost, and the page draws the real curve. On a full top line the low battery icon takes turns with the octave.
- **Benefit:** LOW and MID down together leave no bump, and nothing hangs over the page.
- **Acceptance:** LOW and MID at -12 dB with MID FREQ at 200 Hz cut smoothly; the battery icon never sits over a page.
- **Who:** Claude

### DECAY grows from the slice's end (D-472)
- **Description:** On a slice, DECAY goes left from FULL to a 5 ms fade at the end, and grows to the left until it covers the slice.
- **Benefit:** Clean a slice's end with a few clicks instead of about 58.
- **Acceptance:** Four clicks left give a 20 ms fade at the end; saved songs sound the same.
- **Who:** Claude

### PUT: PRESETS picks the MY KIT, K1 stays START (D-470)
- **Description:** Putting slices on a kit, PRESETS chooses MY KIT 1 or 2, and K1 to K3 still move the slice's start and end and zoom. The kit's name is bright.
- **Benefit:** Trim a slice right before storing it, and never change the beat's kit by accident.
- **Acceptance:** On PUT, PRESETS changes only the MY KIT the slice goes to, and K1 moves the start.
- **Who:** Claude

### EDIT + REC clears the track and stays put (D-471)
- **Description:** On SEQUENCE and SONG, EDIT + REC clears the track without opening the REC LAYER page.
- **Benefit:** Clear a track and keep working where you were.
- **Acceptance:** EDIT + REC on SEQUENCE leaves SEQUENCE on the screen.
- **Who:** Claude

### Leaving the sampler keeps your drum kit (D-469)
- **Description:** HOME from TAKE or CHOP gives the drums the MY KIT they had, instead of leaving them on SAMPLE. The take stays in SAMPLE on PRESETS.
- **Benefit:** Record or hear a new sample without losing the kit your beat uses.
- **Acceptance:** On MY KIT 2, play, chop or record a take and tap HOME: the drums play MY KIT 2.
- **Who:** Claude

### [#415](https://github.com/ekhve/Doinua/issues/415) Tine electric keys for Studio
- **Who:** Codex
- **Description:** Four-voice Tine on pitched tracks, with 14 patches across Keys, Bass and Pluck.
- **Benefit:** Play warm electric keys, reeds and bass with controls for touch and movement.
- **Acceptance:** Tone and Motion survive USER recall, prior sound IDs stay stable and Factory passes.

### [#376](https://github.com/ekhve/Doinua/issues/376) A bird's-eye map of Doinua
- **Description:** One page with the whole instrument: you play, tracks and templates, helpers, record, sound, effects, MIX, out, the song, the sampler and the modes. Each station zooms in and names its FM-1 page; a guided tour steps through them. Kursaal night style.
- **Benefit:** A child, a parent or a teacher sees how the parts fit before reading the manual; a video can follow from the tour.
- **Acceptance:** The map opens at the bird's-eye view, each station zooms in and back out, and the tour plays the stops in order, at ekhve.github.io/Doinua/map/.
- **Who:** Claude
- **Done:** live at [ekhve.github.io/Doinua/map/](https://ekhve.github.io/Doinua/map/) (#385).

### [#330](https://github.com/ekhve/Doinua/issues/330) Play a loop several ways (0.5 beta)
- **Who:** Codex
- **Description:** Smooth on Pads, two Follow variations, six CHORDS AUTO styles and six ARP rhythms on every track.
- **What to do:** The owner approved [the scenarios and screens for both builds](https://github.com/ekhve/Doinua/tree/codex-pads-sustain-review/docs/labs/beta-pocket-review). Try the grooves on the FM-1 at the next play test.
- **Benefit:** Try another harmony over the same line, or take the drummer’s timing to a synth.
- **Acceptance:** The recorded line stays intact, the old shortcuts work, the approved screens match and Factory passes.

### [#315](https://github.com/ekhve/Doinua/issues/315) SILENCE: clean the pauses of a sample (Studio)
- **Description:** Drum EDIT's page after TRIM on a key holding a slice, as the [silence lab](labs/silence-lab.html) v2: K1 FROM and K2 TO with a zoom on the edge, K3 FADE, K4 the pauses found; SELECT asks, PLAY silences it with fades (D-320).
- **Benefit:** Phone recordings lose their background noise between words, so the vocoder and the slices sound clean.
- **Acceptance:** Factory passed; screens approved by the owner; merged in #316. Your OK on R-884..R-892 and a test on your FM-1 are still welcome.

### [#311](https://github.com/ekhve/Doinua/pull/311) Funk progressions
- **Who:** Codex
- **Review** [Compare the four screens and listen to the sketches](https://github.com/ekhve/Doinua/tree/codex-pads-sustain-review/docs/labs/funk).
- **Description:** In Chord Pads choose Lift in E major or Turn in D major. Use E5 to jump to the turnaround in Turn.
- **Benefit:** Play each change directly or advance with NEXT.
- **Acceptance:** Preserve existing song IDs and all chord colours, including both major ninths and Bm7.

### [#268](https://github.com/ekhve/Doinua/issues/268) Six ARP grooves for one-shot loops
- **Who:** Codex
- **What to do:** The owner approved [both screens](https://github.com/ekhve/Doinua/tree/codex-pads-sustain-review/docs/labs/arp-grooves-review) on #270. Try recording a held hat with and without swing on hardware.
- **Description:** Hold a hi-hat or sample on DRUMS and select rhythms 23–28 in the [ARP lab](labs/arp-lab.html).
- **Benefit:** Play a swinging loop, ghost hits or a short roll from a single key.
- **Acceptance:** Preserve existing rhythms and saved IDs. Verify repeat timing, velocity, two-key alternation and REC playback without double swing. Lab first, then firmware and screen review.

### [#263](https://github.com/ekhve/Doinua/issues/263) More progressions and scales
- **Who:** Codex
- **Description:** Play 72 new progressions in Pads or Shapes. Audition 12 more scales in the [Chord lab](labs/chord-lab.html).
- **Benefit:** Start with a style, hear the scale and see whether it contains every chord tone.
- **Acceptance:** Preserve existing IDs, verify transposition and actual note membership in all keys, measure flash and test recall before shipping.

### [#262](https://github.com/ekhve/Doinua/issues/262) Play a progression on the white keys
- **Who:** Codex
- **Description:** In CHORDS with HELP set to Pads, turn K2 to choose a progression and K1 to jump groups while browsing.
- **Benefit:** Play any step by hand or harmonise a recorded melody with Follow melody.
- **Acceptance:** The keys show and play the same chords. The selected row shows the song’s chord names. The selection survives a reboot and a change of HELP. None and both Follow modes retain degree pads. NEXT follows the selected step and AGAIN repeats it. [Lab](labs/chord-lab.html).

### [#310](https://github.com/ekhve/Doinua/issues/310) VOCODER: a track's synth sings your sample (Studio)
- **Description:** The sixth FX page, as the vocoder lab v4: VOICE (a MY KIT key, START, ONCE/LOOP, STYLE) and TONE (FORMANT, RELEASE, AIR, DRY VOICE). The track's own synth is the carrier; AIR and DRY keep the sample's harmonics (D-319). About 15 % of the CPU while a track sings.
- **Benefit:** Vocals in tune with the song: "baby baby" as an instrument, a long vocal over the chords.
- **Acceptance:** Factory passed; screens approved by the owner; merged in #312. A play test on your FM-1 is still welcome.

### [#307](https://github.com/ekhve/Doinua/issues/307) GLITCH: punch-in and pattern glitch effects (D-313)
- **Description:** The fifth FX page in Studio, as the glitch lab v4: 14 patterns and the dice, 16 held punch-ins, any mix of tracks.
- **Benefit:** Glitch-hop fills and stutters while you play.
- **Acceptance:** Factory passed; screens approved by the owner; merged in #308.

### [#302](https://github.com/ekhve/Doinua/issues/302) Bass that grooves (D-310)
- **Description:** BASS AUTO's FOLLOW: + kick locks the pattern onto the recorded kick; + fills adds slides into the next chord, octave pops and ghost notes. New lines on IDEAS and AUTO: Electro funk, Soft funk, Electro, and Shatta's Wine.
- **Benefit:** A bass line that makes the drums and chords feel like a band.
- **Acceptance:** Done: lab v2, R-853..R-861 and screens approved by you; Factory green.

### [#300](https://github.com/ekhve/Doinua/issues/300) The requirements by feature, with why and acceptance criteria (D-309)
- **Description:** `REQUIREMENTS.md` in 21 feature chapters, each with its why, use cases, hazards, manual pages and the checks a person runs; every requirement has a Why; `TRACEABILITY.md` lists each feature's acceptance criteria (its scenarios' steps) and the manual gaps.
- **Benefit:** You can read what each part does and why, and see what the manual still lacks.
- **Acceptance:** Done: the 714 requirements unchanged, only grouped; trace checks features, whys and manual pages.

### [#298](https://github.com/ekhve/Doinua/issues/298) Room in Studio's memory (D-308)
- **Description:** As LOOM-8, one buffer for the song save instead of two, and the chord probe in the pool. Merged in [#299](https://github.com/ekhve/Doinua/pull/299).
- **Benefit:** Studio has room again: 13.5 KB of pool and 3.3 KB of RAM free.
- **Acceptance:** Done: song kept, NEW SONG and MY KIT scenarios unchanged; Factory green.

### [#286](https://github.com/ekhve/Doinua/issues/286) Grain plays your own samples (D-300, D-303)
- **Description:** The granular engine (#142), and PUT GRAIN in the sampler; Grain's SAMPLE page picks any factory sample or any MY KIT key's slice. Merged in [#295](https://github.com/ekhve/Doinua/pull/295).
- **Benefit:** Pads, textures and strange voices from anything you record.
- **Acceptance:** Done: lab, R-844..R-850 and screens approved by you; Factory green.

### [#292](https://github.com/ekhve/Doinua/issues/292), [#293](https://github.com/ekhve/Doinua/issues/293) REVERSE draws the wave backwards; ATTACK up to 2 s
- **Description:** Your play-test notes. Merged in [#296](https://github.com/ekhve/Doinua/pull/296) and [#297](https://github.com/ekhve/Doinua/pull/297).
- **Benefit:** What you hear is what you see; slow swells.
- **Acceptance:** Done: R-851, R-852 and screens approved by you.

### [#198](https://github.com/ekhve/Doinua/issues/198) Sustain short sampled notes
- **Description:** NOTE ON keys loop a region until release, with a crossfade. Merged by Codex in [#199](https://github.com/ekhve/Doinua/pull/199).
- **Benefit:** Long piano, string and vowel notes from short recordings.
- **Acceptance:** Done.

### [#166](https://github.com/ekhve/Doinua/issues/166) Six tracks on Studio (D-302)
- **Description:** Studio plays, records and shows six tracks; tracks 5 and 6 start as MELODY 2 and DRUMS 2 and take any template. MIX, TRACKS, SETUP MIDI, SEQUENCE and SONG show all six; songs open across four and six tracks both ways. Learn keeps four, with its own approved screens (D-307). Merged in [#290](https://github.com/ekhve/Doinua/pull/290), 2026-12-20.
- **Benefit:** Fuller songs: a second melody and a second drum part.
- **Acceptance:** Done: lab v2, R-832..R-843 and screens approved by you; Factory green. Memory was then nearly full on Studio; #298 made room.

### [#172](https://github.com/ekhve/Doinua/issues/172) Samples start without PUNCH; PAD FX ALL KEYS (D-294)
- **Description:** A sample put on a drums key starts with PUNCH 0, kit sounds with 10. On EDIT PAD FX, SELECT shows ALL KEYS: K1-K4 move a send on every key by the same amount, each bar showing the range. Merged in [#275](https://github.com/ekhve/Doinua/pull/275), 2026-12-19.
- **Benefit:** Samples and kit sounds share a drums track, and the whole kit moves in one turn.
- **Acceptance:** Done: lab, R-808..R-812 and screens approved by you; Factory green.

### Studio's voices on both cores for six more engines (SLOOP study E4, D-293)
- **Description:** Organ, Analog, Trio, Lo-fi, Noise and CoralFlower VA split their voices across Studio's two cores, as the FMini and Juno do. The same samples (checked on every sound).
- **Benefit:** Studio's heaviest case falls from 109.8 to about 88 M of 110.8 M: room for more effects and voices.
- **Acceptance:** Byte-identical audio with the split; CPU gate; Factory passes.
- **Who:** Claude (PR in review)

### [#272](https://github.com/ekhve/Doinua/pull/272) The app's code compiled for size (SLOOP E7, D-292)
- **Description:** -Oz for the screens' code: Learn has 2,480 B more flash room. The Vibe scene draws 10.3 frames a second (at least 10).
- **Benefit:** Learn can take new features again.
- **Acceptance:** Factory passes.
- **Who:** Claude (merged)

### [#271](https://github.com/ekhve/Doinua/pull/271) Faster CI (D-291)
- **Description:** CI on pull requests and main only, an older run cancelled, the check in six jobs side by side: about 25 to 40 minutes instead of 85, twice.
- **Benefit:** Merges sooner, every check kept.
- **Acceptance:** Every job passes; nothing skipped.
- **Who:** Claude (merged)

### [#150](https://github.com/ekhve/Doinua/issues/150) SLOOP's reverb, the only one (D-287, D-289)
- **Description:** ROOM, PLATE, HALL and SPRING run SLOOP's reverb ("3 is good"); CLASSIC retired ("Sounds bad anyway"), so held sounds are drier; the tank made cheaper with the same samples; hello on both cores (D-290).
- **Benefit:** Drums and sounds in a real space, without the metallic ring.
- **Acceptance:** Your OK on the sound; Factory passes; the FM-1 test above checks it on hardware.
- **Who:** Claude (merged in [#261](https://github.com/ekhve/Doinua/pull/261) and [#269](https://github.com/ekhve/Doinua/pull/269))

### [#209](https://github.com/ekhve/Doinua/issues/209) Sub Bass and Bass Guitar, after r10.groove (D-288)
- **Description:** Two Bass Something 2 presets matched to r10's SUB and BASS; the click at the start softened after your listen.
- **Benefit:** The first two sounds of a boom bap and trap palette.
- **Acceptance:** Your OK on the sound and screens (given); Factory passes.
- **Who:** Claude (merged in [#259](https://github.com/ekhve/Doinua/pull/259))

### [#253](https://github.com/ekhve/Doinua/issues/253) STEPS: select steps, then erase, move or copy them
- **Description:** On STEPS, hold EDIT and turn K2 to select steps; then K2 moves them, EDIT tapped clears them, EDIT + SEQ copies them right after; SAVE held undoes.
- **Benefit:** A fill, a late snare or a riff to repeat is fixed in a few turns, without playing it again.
- **Acceptance:** R-793..R-801 and the screens approved by you; Factory passes; your test on an FM-1.
- **Who:** Claude (merged in [#254](https://github.com/ekhve/Doinua/pull/254))

### [#219](https://github.com/ekhve/Doinua/issues/219) Variations: copy a sequence and change a part
- **Description:** On SEQUENCE, EDIT + SEQ copies the sequence to the next empty one; on SONG, hold a sequence and tap an empty one. The copy takes the notes, length, feel and motion and becomes the one selected. Turning LENGTH to double (or 4x) repeats the bars; SAVE held undoes it.
- **Benefit:** One good loop becomes an intro, a fill, a breakdown and an ending in minutes.
- **Acceptance:** R-786..R-792 and the screens approved by you; Factory passes; your test on an FM-1.
- **Who:** Claude (merged in [#252](https://github.com/ekhve/Doinua/pull/252))

### [#222](https://github.com/ekhve/Doinua/issues/222) MOTION: four knobs a track, drawn over the notes
- **Description:** SCL on a track's sequence or STEPS: K1..K4 become four knobs of the track, drawn as lines in their colours over the dimmed notes. EDIT + turn picks what a knob holds (CUTOFF, RESONANCE, DRIVE, REVERB, DELAY, VIBRATO, PAN, LEVEL). REC + PLAY + turn records; EDIT tapped clears the knob turned last; SAVE held undoes the take. The sound pages record too. The drums get CUTOFF through a filter on their mix. A track's targets come from what its sound provides, so a new preset keeps its motion (D-281). The song keeps about 500 moves.
- **Benefit:** A filter sweep or a reverb throw becomes part of the song.
- **Acceptance:** R-774..R-785 and the MOTION screens approved by you; Factory passes; your test on an FM-1 (the movements and the screen size).
- **Who:** Claude

### [#81](https://github.com/ekhve/Doinua/issues/81) Low battery icon
- **Description:** A small battery icon while the battery is low.
- **Benefit:** The FM-1 doesn't die mid-session without warning.
- **Acceptance:** The icon shows only when low, with the threshold taken from the other FM-1 firmwares. Divider API in review. Icon and threshold are proposed in [#194](https://github.com/ekhve/Doinua/pull/194).
- **Who:** Codex (after #150, or alongside if #150 waits on your ear)

### [#238](https://github.com/ekhve/Doinua/issues/238) One calm, clear set of track colours (D-270)
- **Who:** Claude
- **Description:** CHORDS violet, BASS orange, MELODY cyan, DRUMS pink, the same on every screen: the sequencer, the track pages, the mixer, the guided song and the labs. CHORDS no longer shares the knobs' blue.
- **Benefit:** A track is the same colour wherever you meet it, and stands apart from the buttons.
- **Acceptance:** The changed screens approved by you; Factory passes.

### The sequencer from a track out (D-266)
- **Who:** Claude
- **Description:** SEQ tapped on a track opens that track's sequence, tapped again STEPS; SEQ held opens SEQUENCE, tapped there SONG, held again back to the track. Drums: DRUMS PLAY with the sequence's name, a pink dot on your samples, K1 LEVEL, K2 TUNE, K3 QUANTIZE, K4 LENGTH. Chords, bass, melody: one piano down the left that follows your notes and OCT, K1 SWING, K2 STRENGTH, K3 QUANTIZE, K4 LENGTH. Next: STEPS bigger and simpler, then the MOTION lane.
- **Benefit:** Record and fix one track without losing your place, then step out to the sequence and the song.
- **Acceptance:** R-725..R-738 and the screens approved; you play it on an FM-1; Factory passes.
- [Sequencer Lab](labs/sequencer-lab.html)

### Drum tuning like a drum machine's; TUNE on K2
- **Who:** Claude
- **Description:** Every drums key tunes ±24 semitones. Synthesized sounds tune like a drum machine's: the tone moves fully, the noise by half, and a sound tuned down decays longer and gets darker. TUNE replaces REVERB on DRUMS PLAY's K2 (D-265).
- **Benefit:** Tuned drums sound right, and TUNE is at hand while you play.
- **Acceptance:** R-720..R-724 and the K2 screens approved; you play it on an FM-1; Factory passes.

### [#217](https://github.com/ekhve/Doinua/issues/217) STEPS: fix one note
- **Description:** STEPS is the track zoomed in: sixteen steps of the grid, rows to the bottom. Playing, it opens at the bar playing and follows it until you edit. K3 LENGTH and K4 VELOCITY change the note played last in the step. Keys held together write one step and the cursor moves on. EDIT + key removes one note; EDIT tapped clears the step. ALGORITHM changes track at the same place.
- **Benefit:** Fix a wrong note without playing the take again.
- **Acceptance:** R-758..R-773 and the STEPS screens approved by you; Factory passes.
- **Who:** Claude ([#246](https://github.com/ekhve/Doinua/pull/246)); your test on an FM-1 welcome

### [#218](https://github.com/ekhve/Doinua/issues/218) Drum rows in keyboard order
- **Description:** A drums track's sequence page shows the sounds it uses in keyboard order, each row 8 px or more. When there are more than fit, the rows scroll only to a key played by hand, never as the beat plays. Triangles count the rows out of sight. An empty track says how to begin.
- **Benefit:** Find a drum sound in the same place every time.
- **Acceptance:** R-746..R-751 and the screens approved by you; Factory passes.
- **Who:** Claude ([#245](https://github.com/ekhve/Doinua/pull/245)); your test on an FM-1 welcome

### [#216](https://github.com/ekhve/Doinua/issues/216) DRUMS PLAY: the sound you play, four knobs, the keyboard
- **Description:** DRUMS PLAY shows the key played by hand big in its colour, its key, sound and kit, and the kit's keyboard with a pink dot on sample keys; K1 LEVEL, K2 TUNE, K3 DECAY, K4 REVERB of that key, as EDIT; on the SAMPLE kit the whole take with its slices. GRID and FEEL stay on the REC layer.
- **Benefit:** Play and shape a sound without the sequencer in the way.
- **Acceptance:** R-752..R-757 and the screens approved by you; Factory passes.
- **Who:** Codex, finished by Claude ([#228](https://github.com/ekhve/Doinua/pull/228)); your test on an FM-1 welcome

### [#243](https://github.com/ekhve/Doinua/issues/243) Erasing one drum key keeps the others
- **Description:** EDIT and a drum key held with REC on erased every key an octave away too (a kick with a percussion sound twelve keys up). Now a drum key erases only its own notes.
- **Benefit:** Remove a sound from the loop without losing the kicks you already have.
- **Acceptance:** A scenario records a kick and the key an octave above it, erases the upper one and hears the kick still; Factory passes.
- **Who:** Claude; your test on an FM-1 welcome

### [#221](https://github.com/ekhve/Doinua/issues/221) SEQUENCE at a glance
- **Description:** SEQUENCE shows the four tracks down to the bottom, each with its notes as long as they play; SCL mutes a track as MIX does; K4 CURSOR, and PLAY starts there; the bar and the bars on top; MUTED on a muted track's page.
- **Benefit:** See the whole sequence and play from any bar.
- **Acceptance:** R-740..R-745 and the screens approved by you (2026-12-15); Factory passed.
- **Who:** Claude ([#234](https://github.com/ekhve/Doinua/pull/234)); your test on an FM-1 still welcome

### [#186](https://github.com/ekhve/Doinua/issues/186) USER sounds in their own record
- **Description:** USER sounds were the end of the 1 KB settings record (about 9 fully edited sounds). They now have their own record in the store's existing flash sectors (no new flash region), with room for 35 fully edited sounds. The sounds you have move over once, at the first start; a power cut on the way loses none.
- **Benefit:** Room for your kicks, snares and percussion, and for every engine's LFO and MOD settings.
- **Acceptance:** Layout (D-261) and R-682..R-686 approved by you (2026-12-12); on your FM-1 your USER sounds are still there after the update and after a second restart; every gate passed.
- **Who:** Claude ([#200](https://github.com/ekhve/Doinua/pull/200)); your test on an FM-1 still welcome

### [#197](https://github.com/ekhve/Doinua/pull/197) The first note of a take on step 1 (#196)
- **Description:** Recording, a first note played a little early landed at the loop's end, and one played just before PLAY (or in the count-in) was lost. Now a note up to 2/3 of a 16th before the loop comes round goes on step 1, and so does one played up to an 8th before recording starts, or held when PLAY is pressed.
- **Benefit:** The take starts on the one, however it was played in.
- **Acceptance:** R-679..R-681 approved by you (they replace R-288); every gate passed; merged 2026-12-12.
- **Who:** Claude
### [#201](https://github.com/ekhve/Doinua/issues/201) Keys on time with no computer connected
- **Description:** With no USB cable, the FM-1 tried to start USB every second (every 3 s on the emulator), and each try held the keys for about 30 ms, so a note now and then started late. Now it tries only after half a second without playing, or past a key held unchanged for 10 s.
- **Benefit:** Drums and notes land when you play them, on battery too.
- **Acceptance:** R-687 and R-688 approved by you; on your FM-1, unplugged and playing feels even, and a cable plugged in while a key is held still lets the installer update it (within 12 s); every gate passed.
- **Who:** Claude ([#202](https://github.com/ekhve/Doinua/pull/202)); your test on an FM-1 still welcome

### [#191](https://github.com/ekhve/Doinua/pull/191) ARP everywhere, and on ENV's notes and chords (#190)
- **Description:** ARP did nothing on SEQ and the SONG page, and ENV played its notes and chords plain with ARP lit. Now ARP works on every page of the track, and arpeggiates ENV's notes and chords (a sample or slice across the keys) (D-259).
- **Benefit:** The arpeggiator wherever you play.
- **Acceptance:** Your screens and R-676..R-678; every gate passed; merged 2026-12-12.
- **Who:** Claude

### [#184](https://github.com/ekhve/Doinua/pull/184) The CoralFlower VA's own pages in Sound Edit; BEND RANGE drawn (#141)
- **Description:** OSC 1..4 (WAVE with MORPH and three noises, SHAPE named for its wave, LEVEL, PITCH) and MIX (SYNC, RING, DETUNE, SPREAD), as the lab draws them, kept in USER sounds (D-257, API 69). VOICE now draws each note bending by the BEND RANGE, on every engine.
- **Benefit:** The CoralFlower VA can be shaped fully on the FM-1; BEND RANGE shows what it does.
- **Acceptance:** Your screens and R-665..R-670; every gate passed; merged 2026-12-12.
- **Who:** Claude

### [#182](https://github.com/ekhve/Doinua/pull/182) A quicker screen; the sequencer's line a step at a time (#178, #179)
- **Description:** The screen sends only the parts of rows that changed, so the sequencer's line, the drums playhead, the song page and the mixer's meters reach the panel far sooner and no longer show half drawn. The line moves a 1/16 step at a time (your pick of four drawings); the meters update 25 times a second. The drums FX, EDIT, ENV and sampler pages no longer get the song's line over their top bar.
- **Benefit:** The FM-1 looks as quick as it now sounds.
- **Acceptance:** SEQUENCE 10 to 29 updates a second, each a fifth of the size; every gate passed; your screens; merged 2026-12-12.
- **Who:** Claude

### [#180](https://github.com/ekhve/Doinua/pull/180) The OberVave's own pages in Sound Edit (#141)
- **Description:** OSC 1, OSC 2, SYNC and ANALOG as the lab draws them, kept in USER sounds; the OberVave now follows the pitch wheel by its BEND range (D-255, API 68).
- **Benefit:** The OberVave can be shaped fully on the FM-1.
- **Acceptance:** Your screens and R-659..R-664; every gate passed; merged 2026-12-11.
- **Who:** Claude

### [#181](https://github.com/ekhve/Doinua/pull/181) The FMini on Studio's second core (D-254)
- **Description:** The FMini's voices are shared between the two cores, sample for sample the same sound.
- **Benefit:** The heaviest FMini load went from 108.5 M to 82.8 M of the 110.8 M budget.
- **Acceptance:** Bit-exact (host and a device self-check); every gate passed; merged 2026-12-11.
- **Who:** Claude

### [#176](https://github.com/ekhve/Doinua/pull/176) Both cores on Studio (D-247)
- **Description:** Studio renders the Juno's voices on both cores; if the second core misreads, it stops for good, the sound goes on with one, and SYSTEM says "Cores: one". Learn stays on one core. With it, D-253: the drums playhead on its 1/16 step, live spectra checked as drawn.
- **Benefit:** The heaviest 8-voice sound went from 105.8 M to 99.8 M of the 110.8 M budget: room for more.
- **Acceptance:** Every gate passed; your safety review and screens; merged 2026-12-11 (57dd976).
- **Who:** Claude

### [#173](https://github.com/ekhve/Doinua/pull/173) Learn's engines (D-252)
- **Description:** Learn leaves out the Juno-106 and OberVave, in its code and not only its menus (your choice, 2026-12-11). It keeps CoralFlower VA (pads, leads), Bass Something 2, FMini and the natives (Basic piano, Analog, Trio, Phase, FM, Drums). Learn keeps four tracks. Learn 562,204 to 523,596 B; the two engines' preset names stay so a song with their sounds still names them.
- **Benefit:** About 40 KB of room in Learn for your drum kits and game sounds.
- **Acceptance:** Every gate passed on Studio and Learn (1,325 checks; smoke on Learn 93); a song with a Juno sound plays as Basic on Learn and says so; merged 2026-12-11 (b696454).
- **Who:** Claude

### [#165](https://github.com/ekhve/Doinua/pull/165) Studio and Learn (#162)
- **Description:** Two firmwares from one model (`variants/features.json`): **Studio** (Producer, sampler, Sound Edit, Vibe) and **Learn** (adds the games, lessons, guided play and EXPLAIN). SYSTEM shows the build, with VIBE third and EXPLAIN last; a sound the build lacks plays as Basic and says so (D-251); `docs/VARIANTS.md` lists each feature with its variation point.
- **Benefit:** Room in Studio for both cores and the engine wiring; Learn for beginners.
- **Acceptance:** Every gate passed (1,325 checks; smoke on Learn 93); your screens approved; merged 2026-12-11 (9de7e69).
- **Who:** Claude

### [#159](https://github.com/ekhve/Doinua/pull/159) How we verify, with two variants
- **Description:** `docs/VERIFICATION.md` (D-249): music parts tested once, in Studio; games and lessons in Learn when they change; cheap per-variant checks always for both; everything for both before a release.
- **Benefit:** Checks take about as long as with one firmware, not twice as long.
- **Acceptance:** Approved by you; merged 2026-12-11 (53f7c42).
- **Who:** Claude

### [#157](https://github.com/ekhve/Doinua/pull/157) Notes on time on every page (#145)
- **Description:** The song player runs in the audio interrupt, every 0.73 ms, as X0X and LOOM-8 do (D-246). Notes came up to 35 ms late on Vibe, 24 ms browsing sounds, 15 ms on SONG; now within 1 ms on every page.
- **Benefit:** The loop no longer stutters or shifts with the page shown, however busy the song is.
- **Acceptance:** Full check and CI passed; merged 2026-12-11 (8f7ef76). A listen on your FM-1 with a song playing confirms it.
- **Who:** Claude

### Loom 8 study
- **Description:** How LOOM-8 is built for speed: its sequencer runs in the audio interrupt and its voices are split over both cores. Both ideas are now ours (D-246 in #157, D-247).
- **Benefit:** Notes on time on every page, and about a third less CPU for Juno.
- **Acceptance:** Used in D-246 and D-247.
- **Who:** Claude

### [#156](https://github.com/ekhve/Doinua/pull/156) The CPU gate plays sounds as a player does
- **Description:** Each sound is chosen through the browser as a player would, and the gate checks it really played that sound (D-245).
- **Benefit:** The CPU budget is measured on what you hear.
- **Acceptance:** Merged 2026-12-10.
- **Who:** Claude

### [#154](https://github.com/ekhve/Doinua/pull/154) Sound Edit and FX drawings without words
- **Description:** Only knobs and pictures on the Sound Edit and FX drawings; PERFORM as two wheels and the X/Y pad (D-244).
- **Benefit:** Cleaner pages, read at a glance.
- **Acceptance:** Screens approved; merged 2026-12-10.
- **Who:** Claude

### [#153](https://github.com/ekhve/Doinua/pull/153) Juno's DCO and SUB pages, BEND and BEND CUT
- **Description:** Sound Edit shows the Juno's DCO and SUB pages; BEND and BEND CUT; the Juno follows the pitch wheel (#141 phase 1).
- **Benefit:** Juno sounds are editable like the original's panel.
- **Acceptance:** Screens approved; merged 2026-12-10.
- **Who:** Claude

### [#147](https://github.com/ekhve/Doinua/pull/147) Drum DECAY in fine steps, FROM END or START
- **Description:** DECAY steps by 5 ms, then 25 ms, then 100 ms up to 3 s. A key fades out where it ends (END) or right after its ATTACK (START); SELECT on TRIM switches. Old songs keep their sound.
- **Benefit:** Turning DECAY down no longer cuts a sound short, and you shape drums as on an MPC.
- **Acceptance:** Screens and wording approved 2026-12-10. Merged 2026-12-10.
- **Who:** Claude

### [#146](https://github.com/ekhve/Doinua/pull/146) SWING off and brighter melody LEDs
- **Description:** SWING at 50 % reads "off"; the melody's PLAY lights a level brighter.
- **Benefit:** Beats start straight, and the scale is easier to see.
- **Acceptance:** Screens approved 2026-12-10. Merged 2026-12-10.
- **Who:** Claude

### [#140](https://github.com/ekhve/Doinua/pull/140) Sound Edit drawn as the lab
- **Description:** The OSC, FILTER, envelope and VOICE pages look like the Sound Lab. The filter curve comes from the engine's real cutoff, shown in Hz.
- **Benefit:** What you see is what you hear, and the screen matches the lab you design with.
- **Acceptance:** Screens match the lab (approved 2026-12-09). Merged 2026-12-10.
- **Who:** Claude

### [#139](https://github.com/ekhve/Doinua/pull/139) MIX opens on VOLUMES
- **Description:** MIX views in the order VOLUMES, TRACK, CUSTOM.
- **Benefit:** All the levels at hand first.
- **Acceptance:** Merged 2026-12-09.

### [#138](https://github.com/ekhve/Doinua/pull/138) NEW SONG on TRACKS
- **Description:** SAVE held on TRACKS starts a new song, and holding it again brings the old one back.
- **Benefit:** A new song where you choose the tracks.
- **Acceptance:** Merged 2026-12-09.

### [#136](https://github.com/ekhve/Doinua/pull/136) Lessons from the retrospectives
- **Description:** 26 lessons in the way of working, binding for Claude and Codex.
- **Benefit:** The same mistakes don't come back.
- **Acceptance:** Merged 2026-12-09.

### [#135](https://github.com/ekhve/Doinua/pull/135) Startup in 1.5 s
- **Description:** A shorter start screen.
- **Benefit:** Playing sooner.
- **Acceptance:** Merged 2026-12-09.

### [#134](https://github.com/ekhve/Doinua/pull/134) Sampler fixes and drum EDIT as an MPC
- **Description:** Sampler fixes, clearing MY KIT, PUT dots, and drum EDIT with KIT, SOUND, TRIM and mute groups.
- **Benefit:** Building a kit from samples works as on an MPC.
- **Acceptance:** Merged 2026-12-09.

### [#97](https://github.com/ekhve/Doinua/pull/97) Sound Edit
- **Description:** Live sound controls for every pitched engine.
- **Benefit:** Shape a sound on the FM-1.
- **Acceptance:** Merged 2026-12-09.
