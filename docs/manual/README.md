# Doinua · Start playing

Choose your edition. Each chapter opens on its own, with Previous, Next and a way back to the contents.

| | Studio | Learn |
|---|---|---|
| **Browse every chapter** | [Studio index](studio/README.md) | [Learn index](learn/README.md) |
| First time with the FM-1 | [Meet the controls](studio/01-what-is-doinua.md#read-the-pictures) | [Meet the controls](learn/01-what-is-doinua.md#read-the-pictures) |
| Play a chord with one finger | [Shapes and Pads](studio/05-map.md#two-routes-to-the-same-chord) | [Shapes and Pads](learn/05-map.md#two-routes-to-the-same-chord) |
| Record a first song | [Make a loop](studio/04-first-song.md) | [Make a loop](learn/04-first-song.md) |
| Learn a groove | [Drums](studio/08-beat.md) | [Drums](learn/08-beat.md) |
| Put your own sounds on keys | [Sampler](studio/09-sample.md) | [Sampler](learn/09-sample.md) |
| Change a sound | [Sound Edit](studio/06-edit.md) | [Sound Edit](learn/06-edit.md) |
| Choose an instrument | [13 engines](studio/07-engines.md) | [10 engines](learn/07-engines.md) |
| Read or search the whole book | [Studio in one file](../MANUAL-STUDIO.md) | [Learn in one file](../MANUAL-LEARN.md) |

[Explore the interactive map](https://ekhve.github.io/Doinua/map/) · [Hear the examples](https://github.com/ekhve/Doinua/tree/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening)

![G3 plays the snare. K4 changes how much of it goes to the reverb.](img/beat-backbeat.png)

## Notes for authors and video makers

The user manual is written here, one file a chapter, and built into two editions:

- [`docs/MANUAL-STUDIO.md`](../MANUAL-STUDIO.md): Doinua Studio
- [`docs/MANUAL-LEARN.md`](../MANUAL-LEARN.md): Doinua Learn

**Edit a chapter, then:**

    python3 tools/manual_shots.py      # the pictures (only when a shot or a screen changed; ID ... for some)
    python3 tools/manual.py            # the two editions
    python3 tools/manual.py --check    # both up to date, every picture made

- **Order:** `manual.json` lists the parts and chapters. A chapter only one edition has says `"editions": ["learn"]`.
- **Text for one edition** goes between `<!-- studio -->` and `<!-- /studio -->` (or `learn`). `{{EDITION}}` becomes
  Studio or Learn.
- **Pictures** are made by the firmware: each is a shot in `shots.json` (a key script, a moment, a title), run on the
  host simulator by `tools/manual_shots.py` into `img/<id>.png`, a 1920×1080 scene with a 3× screen beside the full panel.
  The renderer needs rustc and the pinned fm1-emu submodule. The host supplies the LCD, held notes and LED modes.
  Knob angles illustrate turns from a neutral start. Read values on the display. Breathing lights are shown partway up.
  Use `knobs` for four short labels (empty string for an unused slot), `focus` for the yellow outlines and `show` for the steps.
  Edit the source chapters here. Both subfolders are generated. Write them as `![The snare](img/beat-backbeat.png)`. After a screen
  changes, run the shots again and look at them.
- **Style (#287):** each section opens with a **Scene**: one or two sentences you could say over the picture in a
  video, then the picture, then numbered steps that each name one control. Plain words, for a ten-year-old and their
  grown-up. A "Try this" is something to play.

## Filming the first song

Use [Your first song in ten minutes](04-first-song.md) as a single performance. The eight captures in
`shots.json` starting with `lesson-` replay the same song from an empty device. Use the Learn version of a picture
where it exists. Each **Scene** is a line to say aloud. Give the sound a turn before explaining the next control.

| Picture | Show | Leave room to hear |
|---|---|---|
| count | The REC cards, then a finger pressing F3 on the last click | Four clicks without speech |
| beat | Lift the hand and let the red dot go out | A full bar with nobody touching the keys |
| pads | Alternate between C4 and A4, holding each for four beats | The same beat under two chords |
| follow | Keep both hands in view, clear of the keys | The bass moving from C to A |
| note | Show the green E, wait for the next chord and play E again | Sing E, then match it on the keyboard |
| copy | Hold F3 while tapping G3. Release both, then tap G3 alone | Pause here so the viewer can copy the gesture |
| order | Point along the empty melody row in block 1 and the coloured row in block 2 | Ask when the melody will enter. Wait for an answer |
| show | Start on block 1, then open Vibe | All four bars without speech, about 11 seconds at 90 BPM |

For a shorter clip, start with the question over the order picture, play the four bars, then show how the second
block got its own tune. Leave the first pass in so the listener can hear what changed.

## Filming Part 3

[Eight listening examples](https://github.com/ekhve/Doinua/tree/codex-pads-sustain-review/docs/labs/manual-listening) cover the sounds below. Run `python3 docs/manual/play_examples.py` from the repository root after building both hosts to make fresh stereo WAVs in `work/manual-audio`. It compares the audio from Studio and Learn and checks the Follow and borrowed chords by MIDI pitch. The three bass passes and the Whistle phrase play inside the instrument without sending MIDI notes. Use their audio.

Treat each scene as a separate take. Start in C major at 90 BPM, Oct 0, with REC off. Use an empty practice song for recorded guides. For bass, start with the drums and chords from Part 2, before recording the bass. Film the displayed track name for the edition being shown. The MELODY pictures have separate Learn versions.

| Picture in shots.json | What to keep in frame | Where to leave the sound alone |
|---|---|---|
| play-name | Three fingers stay down as two join and leave | Let the small chord come back at the end of grow.wav |
| play-shapes | G4 and the two softer lights beside it | Ask which note can stay before the hand moves |
| play-lift | The finger on G4 and the Em7 bubble together | Play the same four keys in Root, then Smooth |
| play-borrow | Green D5 under the blue Cmaj7 bubble | Let detour.wav run through AGAIN and NEXT before naming the surprise |
| play-guide2, play-guide3 | Keep F5 in view while the other hand turns SELECT | Play bass-note.wav and melody-note.wav separately. Sing E over the second pair |
| play-idea | The word listen, then the turn cue | Leave four bars for listening and one for the learner |
| play-queue, play-space | Keep both hands clear after B4 so the arrow is visible | In verse.wav the second take starts around 5.5 seconds |
| bass-whites, bass-slide, bass-auto | Show the same low F3 on each page | Count one bar aloud, then let the player repeat it |
| bass-fills | Point under the beat row at the kick marks | In kick.wav the changes come at 5.4 and 10.8 seconds. Keep the volume steady |
| play-third, play-echo | One finger on C4, then lift it | voices.wav plays echo first, then the third at 2 seconds |
| play-version | Keep the number after the dot visible as SELECT turns | Clap through the change without speaking |
| play-answer | Hold F3 as call changes to answer | Leave the whole eight beats of answer.wav clear |

## Filming one sample four ways

[Studio walkthrough](studio/10-one-slice.md) · [12-second WAV](https://github.com/ekhve/Doinua/blob/4df35235986a0148a02647f6dc986aab3c5409df/docs/labs/manual-listening/one-slice.wav)

After building the Studio host, run `python3 docs/manual/sample_examples.py`. The output is `work/manual-audio/one-slice.wav`. Cut from take-hit to take-grain, take-voice and take-scratch every three seconds. Keep the kit and G5 label visible. For Scratch, show the selected record before pressing G4. Wait until the comparison ends to explain the four sounds.

## Filming the sound workshop

Start with the map. Trace the arrow from the player's hand to the track sound, then follow the recorded route with hands off. Cut back to the same keyboard after each close-up. Keep the monitor level fixed within a comparison.

| Scene | Hands and screen | Pause for the listener |
|---|---|---|
| Shape or pad | Hold C and E in Shapes. Let the viewer find G. Switch to Pads and play C alone | Ask which way makes it easier to change the rhythm |
| The orange line | Frame C4 and K1 together on Mini FILTER | Play cutoff.wav. Ask which note sounds darker before replaying with the dial visible |
| The end of a note | Hold C4 while turning sustain down. Repeat with sustain up and a long release | Leave the tail audible after the finger lifts |
| A fifth from one key | Show the middle line on Trio as OSC 2 moves to +7 | Play fifth.wav. Let the viewer sing the extra pitch |
| A falling note | Zoom in on the start of Lo-Fi MOTION | Play sweep.wav. Ask whether the bend lasts for the whole note |
| A vowel that lasts (Studio) | Show G5 in gold on PUT, then the same key on SAMPLE | First play the slice as a hit. Then hold two notes longer than the recording |

Run `python3 docs/manual/tone_examples.py` after building both hosts. Each six-second WAV in `work/manual-audio` has the plain note at 0 s, one change at 2 s and the original again at 4 s. The script compares the audio and MIDI of both editions. Learn skips Juno and OberVave on the way to Lo-Fi and Trio. Use the preset names when filming.

## Filming the beat and sampler

| Picture | Show | Leave room to hear |
|---|---|---|
| beat-backbeat | Keep both fingers over F3 and G3. Turn K4 after the snare | Count two bars, then let the reverb fade |
| beat-guide | Watch only the snare row | Leave one pass for clapping and the next for playing |
| beat-fill | Show the change from F3 to A3 | Play a main bar, then the fill |
| beat-switch | Pause on the fifth sound in the 808 group | Alternate kick and snare before and after |
| beat-send, beat-space | Show K4 on the pad and K3 on SPACE | Compare the same snare in two rooms |
| beat-ask, beat-put | Stop on the question before pressing F4 again | Let the viewer name the destination |
| beat-pair | Show the two keys side by side | Play F4 then G4, then reverse the order |
