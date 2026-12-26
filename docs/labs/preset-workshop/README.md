# Preset workshop · #325

[Download the standalone editor](https://github.com/ekhve/Doinua/raw/refs/heads/codex-web-preset-lab/docs/labs/preset-workshop/Doinua.html) · [See the screen](preview.png)

Offline experiment for Studio. Open the downloaded workshop HTML in a modern browser. Start quietly. Changes stay on this computer. No MIDI access, firmware update or device writes.

## Scenarios for review

- Given a factory sound or INIT, when I choose an engine I see its own Sound Edit pages. I can turn a dial, hear a note and compare the starting sound without losing my edits.
- Given a named variation, when I save twice I get two separate copies. After a reload I can reopen either one, download it and import it in another browser with the same workshop version.
- Given a broken or incompatible file, when I import it the current sound and library stay intact.
- Later, with compatible firmware, I want to audition in a temporary buffer over USB, read and back up a USER slot, compare the destination name, then confirm a write on the instrument. A disconnect before confirmation must leave the saved slot intact.

## Try it

1. Start on Juno-106 Brass. Choose **Cm chord** and press **Original**.
2. Select **FILTER** and drag the first dial down. Tap **Play edit**. Use **−** and **+** for single steps. Switch between **Original** and **Play edit** to hear how the attack changes.
3. Give your variation a name. **Save a copy** adds a new library entry. Try a second version with more chorus on **SUB**. Reopen either copy from the library.
4. **Download preset** writes a small JSON file. Keep the workshop HTML with it. Choose **Import preset** to audition it and **Save a copy** to keep it in the local library.

The same editor file can run without a server or a network. Browser storage depends on the origin, the file location and privacy settings. Back up important sounds as files. Browser downloads may be restricted on managed devices.

## Boundaries

This lab replays Sound Edit knob turns on a factory or INIT sound. A file contains a build identifier, name, engine, base index and up to 4096 turns. It is specific to the embedded engine build. Audio is a fresh stereo render per tap with a fixed note length, a short fade and reduced output level. Single notes do not demonstrate every parameter. Try the chord for polyphony. Changes to live performance controls such as pitch bend need a player. Only the built-in Grain sources are available. No user samples, FX chains, drum kits, song data or account storage are included.

## Reproduce

From the repository root with the Studio generated headers present, run the following commands. The lab uses a WebAssembly-capable Clang and wasm-ld only for rebuilding. Override their paths with CLANG and WASM_LD. No change to the firmware toolchain is required.

```sh
python3 docs/labs/preset-workshop/build.py
node docs/labs/preset-workshop/check.mjs
```

The build copies Companion into the ignored build directory and observes page and dial captions there. It links the repository’s portable engines and Sound Edit with a memory-only backend, then packs the resulting module into Doinua.html with layout.html and workshop.js. Source and licensing follow the [project](../../../README.md). Edit the sources and regenerate the bundle.
