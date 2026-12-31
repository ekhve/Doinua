# Preset workshop · #325

[Download the standalone editor](https://github.com/ekhve/Doinua/raw/refs/heads/codex-workshop-midi/docs/labs/preset-workshop/Doinua.html) · [Desktop](keyboard.png) · [Phone](keyboard-phone.png)

Open the downloaded workshop HTML in a modern browser. Start quietly. The editor works offline. Choose **MIDI input** to play from a keyboard or **Connect / refresh** for FM-1 preset transfer. Each requests its own access.

[See the USB controls](usb-preview.png) · [Read the FM-1 transfer guide](../../USB-PRESETS.md)

**Restore factory sound** resets the working copy to its original base, including INIT for an INIT-based preset. Factory sounds and saved USER slots stay intact. To keep the result on your FM-1, create a new USER copy or explicitly replace a selected slot. Both actions require HOME on the instrument.

## Play while you edit

Start with **Juno-106 → Brass**. Use touch, a mouse or the computer keys printed on the pads. The two rows run from F3 to G5. **Q** plays middle C at Oct 0. On phones the upper octave continues below the lower one.

1. Choose **Chords → C → Major → Sevenths**. Press **Q** once with **Hold** on. The four lit pads show C, E, G and B. Try changing the filter with both hands free. Tap Q again to release the chord. **Esc** or **Stop** silences everything.
2. Open **FX**. Add a little chorus, then delay. For a rougher sound, raise Crush and use Dirt mix to blend it in. Tone shapes the processed sound. Dial in Drive or Reverb last so you can hear the difference each makes.
3. Turn on **ARP** and play the chord again. Compare up and down at the same tempo. Change the pattern, octave range and gate to hear how the same notes can feel clipped or connected. Try **FMini → PLUCK ARP** for a sound with its own arpeggio.
4. Switch off Hold and ARP. Choose **Scale → A → Minor pentatonic**. Play any lit or enabled pad for an in-scale phrase. **Keys** brings back all twelve pitches. Scale uses 17 FM-1 scales. Chords offers triads and sevenths on seven-note scales.

**What travels with a sound?** Workshop copies and downloads keep edited ARP and FX settings. The FM-1 USER format carries all seven track FX values and recalls the base sound’s factory ARP. Custom ARP changes stay in the workshop until [USER ARP recall](https://github.com/ekhve/Doinua/issues/396) is supported. Tempo, keyboard mode, key, octave and Hold are playing controls for this session.

## Play from a MIDI keyboard

1. Open the workshop in a Web MIDI browser such as Chrome on HTTPS. Connect your keyboard, choose **MIDI input** below the pads and allow access. Pick one input by name. The workshop listens on all channels from that device.
2. Select **Keys** and play softly, then harder. The workshop passes velocity to the engine. Try the sustain pedal while playing. The controller keeps its own pitch range when you shift the on-screen octave.
3. Try **Chords → Sevenths** with **ARP** enabled. Hold one key and turn a dial. In **Scale** and **Chords**, keys outside the selected scale stay silent.
4. Choose **MIDI input** again to stop listening. Disconnecting releases that keyboard’s notes. **Esc** stops all playback.

Controller mode only receives performance messages. It sends nothing to the instrument. Use the separate **FM-1 · USER presets over USB** panel to transfer patches.

## Hear edits in a loop

Choose a loop from the note menu, set the tempo and tap **Play edit**. Drag a dial while the phrase plays. Each preview uses the current sound alone. **Play original** restarts the phrase with the starting preset. Switch back to **Play edit** to hear live changes again.

| Listen at 100 BPM | Try this |
|---|---|
| [Bassline · Bass Something 2, Grit Bass](bass.wav) | Open OSC MIX and raise the sub a little. Listen for the difference between the low notes and the octave jumps. |
| [Chord progression · Juno-106, Brass](chords.wav) | On SUB, change chorus while the chords ring. Try a slower tempo to hear the releases. A mono patch plays one note at a time. |
| [Lead melody · FMini, Pluck Arp](lead.wav) | On FILTER, lower cutoff and bring it back. On A.ENV, lengthen the attack until the shortest notes almost disappear. |

## Start with a WAV

1. Open **Find a sound from a WAV**. Use one dry note, ideally held for about three quarters of a second followed by its release. Choose the pitch you played. The lab accepts RIFF WAV files up to 12 MiB.
2. Select **Find matches**. The browser compares the note with each factory and INIT sound at the chosen pitch. The audio stays local. You can cancel the search.
3. Try a result. The list shows one candidate per engine. **Tuned** means the search found knob changes that improved its score. **Play WAV** plays your recording. **Play edit** plays the suggestion using the selected note or loop.
4. Save the version you like. The file stores the sound settings. Your reference audio stays separate.

The comparison uses relative level over time and the distribution of energy across frequency bands in six windows. It tries small filter, envelope, tone or oscillator level changes on the top three candidates where those pages exist. It does not infer a song’s instruments, separate a mix or reproduce effects. Different pitches, long attacks and room sound can change the ranking.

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
# Optional listening files and browser checks (Playwright with Chromium)
node docs/labs/preset-workshop/demos.mjs
python3 docs/labs/preset-workshop/browser_test.py
```

The build copies Companion into the ignored build directory and observes page and dial captions there. It links the repository’s portable engines and Sound Edit with a memory-only backend, then packs the resulting module into Doinua.html with layout.html and workshop.js. Source and licensing follow the [project](../../../README.md). Edit the sources and regenerate the bundle.
