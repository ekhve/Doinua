# Doinua on the SMK-37: the port

The owner, 2026-12-31: Bluetooth MIDI first, then the most basic Doinua as a controller, then sounds in the room that is
left. The owner's keyboard is an **SMK-37 Elite**. This page is the working plan; nothing here has run on an Elite yet.

## What exists already (read 2026-12-31)

| Part | Source | Licence | State |
|---|---|---|---|
| Board layer: keys, 18 buttons, 8 encoders, pads, faders, screen, flash map | felucca-bsp [PR #30](https://github.com/hugelton/felucca-bsp/pull/30), `boards/smk37/` | MPL-2.0 | Open. Keys, buttons, encoders, pads, faders and panel ran on an Elite; wheels, pedal, LEDs, battery and TRS out not yet checked by it |
| Update loader for the SMK-37 | the same PR, `loader/ldr_smk37.h` | MPL-2.0 | Never writes the calibration, pairing or key areas |
| Bluetooth radio driver | felucca-bsp main, `chip/fm1_ble.h`, `fm1_ble_rf.h` | GPL-3.0-only or MPL-2.0 | Already in the version we pin (78cf51b) |
| Bluetooth MIDI stack | [Optimist](https://github.com/w0ts/optimist) `firmware/src/ble/`; [fm1-base](https://github.com/tidelands/fm1-base) `bt/` | GPL-3.0-only or MPL-2.0 | Ran on an FM-1 with a Mac and an iPhone (fm1-base's README) |
| The two together on an Elite | [Saadet](https://github.com/keremimo/saadet) | MPL-2.0 | Released for the Elite with Bluetooth in the build; its notes do not record a Bluetooth test on an Elite |

### Bluetooth MIDI on the SMK-37: who has it (read in their code and notes, 2026-12-31)

| Firmware | Its Bluetooth | Reported on a keyboard | Use to us |
|---|---|---|---|
| [chad37](https://github.com/superqix/chad37) 0.3, MPL-2.0, on fm1-base and felucca-bsp | JieLi's closed libraries, through fm1-base: +124 KB of flash, +45 KB of RAM | Its owner's Elite, daily; Windows, macOS and iOS | The first trial on the Elite; the board code and the backup steps. Its radio is too big for us: Basic has about 17 KB of RAM left |
| [Stage 37](https://github.com/williamteclado/stage37) 1.3 beta 10, GPL-3.0, on the same base | The open stack (Optimist's, by way of fm1-base), only in its controller mode | Fixes for the Pro and Elite in its notes; its README calls the Elite build new and still in test | **The nearest to our plan:** sounds, a controller and the open stack in one firmware. `app/radio/ble_own.c` shows how the radio starts on the SMK-37 |
| [SMKSYNTH](https://github.com/4t59m4f784-creator/SMKSYNTH), GPL-3.0 | The same open stack | Its changelog says the Pro | Stage 37's radio start came from here |
| [SMK37 OPEN](https://github.com/m-vave/smk37_open) V01, M-VAVE | In its closed library | M-VAVE's own | A trial; its drivers in `app/board/` (keys, pads, wheels, screen, audio pins) are GPL-3.0 source we may read and reuse |
| Saadet | The open stack | Not measured, by its notes | - |
| Snoop37 (SLOOP) | None: "never switches the radio on" | - | Its SMK-37 control layout |

Stage 37 turns the radio on only while its sounds are quiet, because the two compete for the processor and RAM. Doinua's
sounds and Bluetooth at the same time are therefore the thing to prove first.

So we do not write a driver, a stack or a board layer: we take these, and give fixes back.

**One link at a time.** The stack is a peripheral (a phone or computer connects to it) or, with its central part, connects
out to another Bluetooth MIDI device; not both at once.

## The room (measured, `tools/build.py`)

| | Image | RAM | Pool |
|---|---|---|---|
| Studio | 573,556 B | 97,908 B | 343,704 B |
| Learn | 573,180 B | 97,284 B | 320,828 B |
| **Basic** (D-490) | **425,912 B** | **81,332 B** | **306,412 B** |
| Room for an app, FM-1 | 581,564 B | 98,304 B | 344,064 B |
| Room for an app, SMK-37 | 622,524 B | not measured | not measured |
| Bluetooth MIDI (Optimist's measured cost) | 28,704 B | 6,332 B | 0 |
| .. pairing | 3,752 B | 456 B | 0 |
| .. connecting out to other devices | 19,684 B | 2,252 B | 0 |

Basic with all three of the Bluetooth parts leaves about 144 KB of the SMK-37's app room, for sounds. Its board code is not
counted yet. Basic is not small yet: the app's own pages are 220 KB of it, and the sampler and Sound Edit are still in.

## What stands on what

Checked by `tools/variants.py` ("requires" in `variants/features.json`): a variant with a feature but not what it needs does
not build.

| Feature | Needs | Why |
|---|---|---|
| Vocoder, EDIT SILENCE | the sampler | they work on a MY KIT key |
| Grain | nothing for its built-in sample; the sampler for a sample of your own | `GRAIN_SRC0`, 19 KB |
| Scratch | nothing for the built-in record; the sampler for a MY KIT key | `ahhh.h`; it shares its work memory with the vocoder |
| Sound Edit | each engine's own pages | the engine switches reach Grain's and Tine's pages; the others' pages stay in the image when the engine is out |
| Vibe | nothing, and nothing needs it | it listens |

Next to untangle: a switch for the sampler (`drumpage.c`, `envpage.c`, `usbkit.c` call it), and Sound Edit's pages by engine.

## The controls

30 app files name FM-1 buttons and encoders directly, about 490 times, and `KIT_NKEYS` is 27. The change, in this order:

1. **A layer of actions** between the kit's events and the app: "next chord", "value 1", "choose sound", "play". Each board has
   one table from its controls to actions. On the FM-1 the table gives exactly today's behaviour, and every approved scenario
   and screen must pass unchanged: that is the proof.
2. **The board describes itself:** how many keys, value knobs, pads and faders, and whether the keys have lights. The Elite has
   none under its keys, so what Doinua shows there needs the pads or the screen: a design for the owner, lab first.
3. **The SMK-37's own table and pages**, from a lab the owner approves.

## The prototype (D-491, 2026-12-31): the emulator only

`python3 tools/build.py companion-smk37` builds it; `python3 factory/smk37.py` and `python3 factory/run.py
factory/scenarios/smk37_*.json` check it. 550 KB of 622 KB, RAM 93,948 of 98,304 B, with six tracks,
both cores and Bluetooth.

| On the keyboard | Does |
|---|---|
| PATCH held | Synth or Controller (D-492). Controller: no sound here; K1-K4 send CC 24 to 27, SELECT the channel, GLOBE the MIDI and Bluetooth info. Bluetooth is on (D-493). PLAY sends the song, each track on its channel; MIDI INFO's K1 chooses every track, this one or none (D-496) |
| Pads, bank KEY | the key's chords: triads on the bottom row, sevenths on the top. Blue home, green away, orange wants to go back |
| `<` `>` | KEY, then 16 banks of your own chords |
| CHORD held + a pad | puts the held keys on it; no key held: the last chord on an empty pad, a full pad is emptied |
| CHORD tapped | Easy Chord: a key plays a chord, the keys just below it make it minor, 7, sus4, 9 ... |
| NOTE REPEAT tapped | HOLD: a pad's chord goes on until the next pad |
| ARP | arpeggiates the pads too |
| Pads on DRUMS | the kit's first 16 sounds |
| Faders, wheels | CC 20 to 23; pitch bend and CC 1, on Doinua's sound too |
| PATCH, GLOBE, PARA, SCALE | HOME, GLO, EDIT, SCL |
| BT, KNOB BANK, FADER BANK | SAVE, ENV, LFO |
| K1-K4, K5, K6, K7, K8 | KNOB1-4, volume, SELECT, PRESETS, ALGORITHM |

All of these places are a first proposal, for the owner to change after trying it.

**Not in it:** Bluetooth while it is a synth, pairing, connecting out to another Bluetooth keyboard, your own samples, the sustain pedal, page help for the pads. **Not known until a keyboard runs it:** the
CPU load and late audio, the feel of the pads and wheels, the pads' lights and colours, the TRS MIDI out, **and the radio itself**: the emulator has none.

## Order of work

1. **Bluetooth on the Elite.** Pin a felucca-bsp with the board layer; build the smallest firmware that connects to an iPhone,
   sends notes and plays a sound at once. Pass: MIDI both ways, no audio half late for 10 minutes, reconnects after power-off.
2. **Basic**, measured (done here), then smaller: the sampler's switch, Sound Edit by engine.
3. **The actions layer**, on the FM-1, with nothing changed for the player.
4. **Basic on the Elite** with Bluetooth: chords, progressions, arps, sequencer, and a few sounds.
5. **More sounds** until the room is full: the owner's favourites first.

## Before anything is installed on the owner's Elite

Needs the owner's say-so (CLAUDE.md rule 3: update path, loader). From fm1-to-smk37 `docs/02-update-and-recovery.md`:

1. Back up the whole 1 MiB twice, before the first install, in the chip's own USB mode; the two must be the same, and hold
   `trimdat` at 0xC1224. Its author verified the method on one unit.
2. Have M-VAVE's own package for the Elite ready: the way back to stock.
3. Never write 0x0000-0x3FFF, 0xC0000-0xC1FFF (pairing, calibration), 0xF4000-0xFDFFF or 0xFF000-0xFFFFF. The board's flash
   map refuses them; `factory/smk37.py` checks it (D-491).
4. The first install clears the stock firmware's settings (and another port's songs), not its calibration.
   Checked in the emulator with the real packages (D-494, `factory/update.py`): chad37 to Doinua and back, Doinua to Doinua,
   power cuts in the middle, the boot guard. **Not checkable there:** M-VAVE's own firmware taking the package to the end, and
   its loader writing itself back. chad37's package has the same layout and went both ways on its author's Elite.
   **The safest order on the Elite: stock to chad37 (the trial), then chad37 to Doinua,** the step that was run whole here.
   The steps for Windows: [SMK37_INSTALL.md](SMK37_INSTALL.md).
5. Open: the USB key dongles that rescue an FM-1 have not been tried on an SMK-37 by that guide's author.

## Open questions

- Room for samples of your own: the prototype has none (`board_smk37.h`).
- Our emulator does not model the radio. The stack and what Doinua does with it are tested against a simulated phone; the
  radio's start runs in the emulator as code, not as radio.
