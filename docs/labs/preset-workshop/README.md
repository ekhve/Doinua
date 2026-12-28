# Preset workshop · #325

[Download the standalone editor](https://github.com/ekhve/Doinua/raw/refs/heads/codex-midi-preview/docs/labs/preset-workshop/Doinua.html) · [Desktop](keyboard.png) · [Phone](keyboard-phone.png)

Open the downloaded workshop HTML in a modern browser. Start quietly. The editor works offline. MIDI access starts only when you choose **Connect / refresh**.

### Try a part you wrote

Open **Try a MIDI file** and choose a .mid or .midi file. Select a pitched part, move it up or down an octave if needed, then press **Play MIDI loop**. Change presets, tweak a knob and use **Play original** to hear what changed. The tempo selector above the keyboard also controls this loop.

![Two bars of test notes with the bass part raised one octave](midi-preview.png)

This preview for [#368](https://github.com/ekhve/Doinua/issues/368) takes the first two 4/4 bars starting at the first occupied bar of the selected part. It uses the first tempo (120 BPM by default, limited to 40–240) and rounds starts and ends to sixteenths. Amber notes have velocity 100 or above. Repeated keys retrigger. Notes on the same key and step merge. Check the counts below the roll for changes. A loose groove can sound straighter here.

Standard MIDI types 0 and 1 with beat timing are supported up to 2 MiB, 128 tracks and 50,000 pitched notes. Channel 10, controllers, bends, program changes and SysEx are ignored. The loop stays in this tab. It never becomes part of a preset or a device sequence. [Why start here? See the Karma comparison](karma-review.md).

### USER presets

[See the USB controls](usb-preview.png) · [Read the FM-1 transfer guide](../../USB-PRESETS.md)

**Restore factory sound** resets the working copy to its original base, including INIT for an INIT-based preset. Factory sounds and saved USER slots stay intact. To keep the result on your FM-1, create a new USER copy or explicitly replace a selected slot. Both actions require HOME on the instrument.

## Play while you edit

Start with **Juno-106 → Brass**. Use touch, a mouse or the computer keys printed on the pads. The two rows run from F3 to G5. **Q** plays middle C at Oct 0. On phones the upper octave continues below the lower one.

1. Choose **Chords → C → Major → Sevenths**. Press **Q** once with **Hold** on. The four lit pads show C, E, G and B. Try changing the filter with both hands free. Tap Q again to release the chord. **Esc** or **Stop** silences everything.
2. Open **FX**. Add a little chorus, then delay. For a rougher sound, raise Crush and use Dirt mix to blend it in. Tone shapes the processed sound. Dial in Drive or Reverb last so you can hear the difference each makes.
3. Turn on **ARP** and play the chord again. Compare up and down at the same tempo. Change the pattern, octave range and gate to hear how the same notes can feel clipped or connected. Try **FMini → PLUCK ARP** for a sound with its own arpeggio.
4. Switch off Hold and ARP. Choose **Scale → A → Minor pentatonic**. Play any lit or enabled pad for an in-scale phrase. **Keys** brings back all twelve pitches. Scale uses 17 FM-1 scales. Chords offers triads and sevenths on seven-note scales.

**What travels with a sound?** Workshop copies and downloads keep edited ARP and FX settings. The FM-1 USER format carries all seven track FX values and recalls the base sound’s factory ARP. Custom ARP changes stay in the workshop until [USER ARP recall](https://github.com/ekhve/Doinua/issues/396) is supported. Tempo, keyboard mode, key, octave and Hold are playing controls for this session.

## Hear edits in a loop

Choose a loop from the note menu, set the tempo and tap **Play edit**. Drag a dial while the phrase plays. Each preview uses the current sound alone. **Play original** restarts the phrase with the starting preset. Switch back to **Play edit** to hear live changes again.

| Listen at 100 BPM | Try this |
|---|---|
| [Bassline · Bass Something 2, Grit Bass](bass.wav) | Open OSC MIX and raise the sub a little. Listen for the difference between the low notes and the octave jumps. |
| [Chord progression · Juno-106, Brass](chords.wav) | On SUB, change chorus while the chords ring. Try a slower tempo to hear the releases. A mono patch plays one note at a time. |
| [Lead melody · FMini, Pluck Arp](lead.wav) | On FILTER, lower cutoff and bring it back. On A.ENV, lengthen the attack until the shortest notes almost disappear. |

## Match a sound from audio

[Try six outside instruments from NSynth](listening/nsynth.md) with two extra notes per instrument.

[Compare seven bass recordings](listening/bass-review.md) with the factory and single-note tuned patches.

[See the demo](match-demo.png) · [Listen to four test cases](listening/README.md) or open **Match a sound from audio** in the standalone editor. Select a demo to hear the source. **Find matches** runs the same search used for your own clips. Compare the top three before loading a patch.

1. Record a single dry note with a little space after you let go. Open **Match a sound from audio** and select a file up to 12 MiB. PCM WAV is the safest choice. MP3, FLAC and other formats depend on your browser. The recording stays on your device.
2. Check the detected note. Low bass, detuned oscillators and noisy attacks can fool pitch detection, so you can correct it by ear. Choose the closest note length. This is how long you held the key, excluding its release.
3. Choose **Find matches**. The browser tries every pitched factory and INIT sound at that note and refines the three leading engine candidates. You can cancel at any time.
4. **Compare #1**, **#2** or **#3** plays the recording followed by the proposed sound at a similar peak level, leaving your edits intact. Select a result to load it and try it on the keyboard. **Tuned** means the search improved the score with knob changes. Save a copy to keep it.

The matcher adapts [the host tool](../../../tools/match_sound.py) to compare loudness and 40 frequency bands over the first 1.5 seconds after onset. It uses short steps at the attack and wider steps in the sustain. A 512-sample analysis checks the initial attack. The matcher also compares the fundamental and up to 15 overtones below 16 kHz, the energy outside those peaks and the spectral centroid (brightness). Longer analysis windows help separate low bass harmonics. Very short clips fall back to the band and loudness comparison. Check the played key before searching. A sub oscillator can put the measured fundamental an octave below it. The renderer uses the played key while the harmonic analysis follows the measured octave when the note names agree. Comparison uses one note with ARP bypassed. Factory ARP can return when you play the loaded sound. This is a starting point for a playable patch. Chords, complete mixes and room effects can throw off the ranking.

## Scenarios for review

- Given a factory sound or INIT, when I choose an engine I see its own Sound Edit pages. I can turn a dial, hear a note and compare the starting sound without losing my edits.
- Given a named variation, when I save twice I get two separate copies. After a reload I can reopen either one, download it and import it in another browser with the same workshop version.
- Given a broken or incompatible file, when I import it the current sound and library stay intact.
- With compatible firmware, I want to audition in a temporary buffer over USB, read and back up a USER slot, compare the destination name, then confirm a write on the instrument. A disconnect before confirmation must leave the saved slot intact.

## Try it

1. Start on Juno-106 Brass. Choose **Cm chord** and press **Play original**.
2. Select **FILTER** and drag the first dial down. Tap **Play edit**. Use **−** and **+** for single steps. Switch between **Play original** and **Play edit** to hear how the attack changes.
3. Give your variation a name. **Save a copy** adds a new library entry. Try a second version with more chorus on **SUB**. Reopen either copy from the library.
4. **Download preset** writes a small JSON file. Keep the workshop HTML with it. Choose **Import preset** to audition it and **Save a copy** to keep it in the local library.

The same editor file can run without a server or a network. Browser storage depends on the origin, the file location and privacy settings. Back up important sounds as files. Browser downloads may be restricted on managed devices.

## Boundaries

This lab replays Sound Edit knob turns on a factory or INIT sound. A file contains a compatibility identifier, name, engine, base index and up to 4096 turns, with optional USER data, FX and ARP settings. The original workshop files remain compatible. The single-note preview is a fresh stereo render per tap with a fixed note length, a short fade and reduced output level. Single notes do not demonstrate every parameter. Try the chord for polyphony. Changes to live performance controls such as pitch bend need a player. Only the built-in Grain sources are available. No user samples, FX chains, drum kits, song data or account storage are included.

The Node check captures edited USER payloads, loads a different sound and recalls the payload through Companion in memory. It checks the bytes after recall on every pitched engine. This exercises the preset format only. The USB guide covers separate host and emulator checks. Real hardware still needs a play test.

## Reproduce

From the repository root with the Studio generated headers present, run the following commands. The lab uses a WebAssembly-capable Clang and wasm-ld only for rebuilding. Override their paths with CLANG and WASM_LD. No change to the firmware toolchain is required.

```sh
python3 docs/labs/preset-workshop/build.py
node docs/labs/preset-workshop/check.mjs
node docs/labs/preset-workshop/match_test.mjs  # add --write to regenerate synthetic listening files
# Optional listening files and browser checks (Playwright with Chromium)
node docs/labs/preset-workshop/demos.mjs
python3 docs/labs/preset-workshop/browser_test.py
```

The build copies Companion into the ignored build directory and observes page and dial captions there. It links the repository’s portable engines and Sound Edit with a memory-only backend, then packs the resulting module into Doinua.html with layout.html and workshop.js. Source and licensing follow the [project](../../../README.md). Edit the sources and regenerate the bundle.
