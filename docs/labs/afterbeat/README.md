# Doinua · Loop workshop

[Download Doinua.html](Doinua.html) with the download arrow on GitHub, then open the saved file in a browser. It works offline. This is a listening and interaction prototype for the next version. The FM-1 stays disconnected.

Start with **125 Lift** in E major. Play one four-bar loop. Change from **Root** to **Smooth** while it plays. Follow the top note under each chord. Which version makes the return to F#m7 feel easier?

![Lift in E major with the four chord names, their notes and the melody editor](harmony.png)

## Hear it without opening the workshop

All eight clips use the same four chords at 100 BPM. Within each pair, the bass, drum hits, chord rhythm and mix stay the same. The practice grooves are original. These are browser synth sounds. GitHub may ask you to download the WAV.

| Listen for | Root | Smooth |
|---|---|---|
| Mirror ball · the bass jumps up an octave between kicks | [Root](audio/Mirror-ball-root.wav) | [Smooth](audio/Mirror-ball-smooth.wav) |
| Soft funk · let the long keyboard chords overlap the bass | [Root](audio/Soft-funk-root.wav) | [Smooth](audio/Soft-funk-smooth.wav) |
| Loose pocket · hear how the hats answer the late chords | [Root](audio/Loose-pocket-root.wav) | [Smooth](audio/Loose-pocket-smooth.wav) |
| West coast · follow the bass slide in the second half of each bar | [Root](audio/West-coast-root.wav) | [Smooth](audio/West-coast-smooth.wav) |

## Find chords for a melody · [#264](https://github.com/ekhve/Doinua/issues/264)

1. Press **Record a loop**. Tap the onscreen notes or play A S D F G H J K for the white keys on a computer. The last note you play in each beat wins. Stop cancels the take. For a slower start, select a bar and use **Tap four beats**.
2. Choose E4, G#4, B4 and D#5 in the first bar with the four beat menus. Choose **Try whole melody**. Every bar with notes gets a proposed seventh chord from the song key. Empty bars keep their chords.
3. **Discard preview** returns to the previous backing. **Keep progression** applies the changes to this sketch. Try a single alternative under one bar and listen for the note that now feels settled.
4. Save the sound with **Save WAV**. Changing the progression clears your melody. Switching key or mode restores the catalogue chords and keeps the entered notes at their original pitches.

The 122 progressions come from the chord lab export. Each bar here lasts four beats. Smooth chooses inversions over the entire loop while keeping the first chord fixed and preserving the pitch classes. The score charges one point per semitone and five for adding or dropping a voice. It includes the return to bar one. A lower score is a listening prompt, not a quality rating.

## Give the drummer a little space · [#227](https://github.com/ekhve/Doinua/issues/227)

![Single snare offset on the sixteenth-note grid](timing.png)

Choose **Loose pocket**. Select the second snare, step 13. Move it two ticks late and back. At 100 BPM that's 50 ms. Clap on beats two and four while the loop plays. Which snare feels closer to your hands? Only the selected drum hit changes. The edit repeats each bar. Swing still affects the offbeat steps.

## Play the controls · [#84](https://github.com/ekhve/Doinua/issues/84)

Open **Custom**. Choose **Soft funk**, solo Chords and turn Cutoff down slowly. Raise Resonance and sweep again. Switch to Full mix. Put Punch on K1. The old K1 assignment moves to the knob that held Punch. Compare the kick with Punch high and low. Color changes the brightness of noisy drums. This proposes a control layout for review.

## Make four keys from one bar · [#212](https://github.com/ekhve/Doinua/issues/212) and [#236](https://github.com/ekhve/Doinua/issues/236)

![A one-second take chopped across the first four keys](kit.png)

1. Pick **Chords** or **Full mix**. Open Sample kit and choose **Capture selected part**. This renders one pass with time for the release. You can also drop a WAV onto the waveform.
2. Set the end to 2.4 seconds for one bar at 100 BPM. Listen with **Hear trim**. Choose F3 and **Chop across keys** with four slices.
3. Play the four green keys in reverse order. Select one and press **Edit slice** to change its boundaries. **Put** commits it after confirmation.
4. **Save kit project** keeps the mapped audio sources and positions in a local JSON file. Reload the page and open that file to keep editing. **Save trim WAV** exports just the selection.

A kit holds 77,824 bytes. Slices from a single source share one continuous region, including any gaps between them. The encoded preview uses 22,050 Hz mono IMA ADPCM. The project keeps the decoded source before ADPCM encoding. There is no USB transfer or device flash write.

## Further reading

- [A filmed lesson using today's FM-1](LESSON.md)
- [Engineering notes, next checks and limits](NOTES.md)
