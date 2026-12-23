# From workshop to FM-1

Review prototype based on 1fac99a. The only files in this change are under docs/labs/afterbeat. Each accepted device change needs its own story, interface review, scenarios and Factory run. The workshop is deliberately independent of the beta build and the web companion.

## Proposed order

1. **Smart voicing (#264).** Audition Lift and Turn, then listen to the longer jazz changes with five or more notes. Test repeated pads, jumps, AGAIN, NEXT and octave limits. For live performance compare choosing the nearest inversion to the previous hand shape with the precomputed loop. A player jumping between pads may prefer the former. Keep the written chord name and intended bass even when the keyboard inversion changes.
2. **Melody (#264).** The browser ranks four-note chords from the key by membership, with extra weight on beat one. The prototype uses one note per beat. Sustains, syncopation, borrowed chords and voice allocation need a separate design before reading sequencer data. Record accompaniment onto a destination chosen by the player. Preserve melody events and the original progression on cancellation.
3. **Hit timing (#227).** A sixteenth is six ticks. Keep the original step as the edit address, store a signed offset, and combine it with FEEL once. Test a first kick moved early across a loop, simultaneous notes, undo, power cycle, and songs from before the change. Compare holding EDIT with a separate timing layer because STEPS already uses K2 for selection with EDIT held.
4. **Custom (#84).** The workshop swaps assignments. Decide how the FM-1 should treat a target missing from the current engine. Check that moving an assigned control updates Sound Edit and that song recall keeps the mapping. Preserve existing mixer assignments.
5. **Resampling (#212).** Compare the mix first with solo capture. On the device, the stereo buffer immediately after kit__synth_render_st in fm1kit/src/device.c precedes USB input monitoring. On the host, compare the matching block in host.c. The current take path uses kit__audio_input for incoming audio. A new source selector would have to feed only one input per block. Verify the click and effects position with isolated renders before picking a capture point. Solo is a listening aid, not proof of an isolated effects return. The workshop renders voices directly and contains no metronome or FM-1 effects.
6. **Kit editor (#236).** Coordinate transport and slot ownership with #324 and #325. Preview the actual destination, ask before replacement, and retain the other slot and song. Test unplugging before, during and after a transfer. Browser JSON is an editing project. It is not a flash image.

## Measurable limits

- At 100 BPM a four-bar pass lasts 9.6 seconds. Each MY KIT slot has 19 sectors of 4,096 bytes, or about 7.06 seconds. One bar at that tempo uses 26,460 bytes. Four slices sharing that bar cost the same as one.
- The separate TAKE slot has 27 sectors, about 10.03 seconds. A four-bar pass plus the workshop's 0.65 second release exceeds that. An on-device implementation must show the remaining time or capture a shorter section before committing. The current arm path lends screen rows to TAKE. Check redraws, the cancel path, audio headroom, flash interruption and preservation of the old take on failure.
- The local browser uses RAM for source audio. It imports up to 60 seconds per source, downmixed to mono. It keeps mapped sources, positions and sample rate in the project. Changing or closing the page loses unsaved edits. Beat timing is relative to the browser audio clock. Keyboard and speaker latency depend on the machine.

## Reproduce from this directory

Run these commands from a checkout of the review branch.

    python3 build.py
    node test.cjs audio
    python3 codec_test.py
    python3 browser_test.py --pictures

The build reads the existing chord catalogue and firmware step table. Node checks all 2,928 key, mode and progression combinations, confirms that no pitch classes were lost, and renders eight WAVs. The codec test compiles the encoder and decoder from smp.c with a C compiler and compares every sample. The UI test requires Python Playwright and Chromium. It exercises the assembled document offline, including a complete live recording and cancellation, suggestions, assignment swaps, hit timing, overflow rejection, WAV input, kit round-trip and invalid-project handling.
