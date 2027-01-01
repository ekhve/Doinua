# Put Doinua on your SMK-37 Elite (Windows)

From chad37 to Doinua, and back. **Nobody has run Doinua on a real SMK-37 yet: yours is the first.** In the emulator this
update works whole, with the same files and the same kind of transfer, also when the power goes in the middle of it (D-494).

## Before you start

All of these must be true:

- [ ] You did [the chad37 trial](SMK37_TRIAL.md), and chad37 runs now.
- [ ] Its backup ended with `ok   both reads 1048576 bytes`, and you have it in two places.
- [ ] Claude sent you `companion-smk37.fwsc` and its checksum in the chat, and you said yes to installing it.

Use the same USB cable as in the trial, straight into the PC. Quit your DAW and close M-VAVE's browser tabs. Doinua does not
keep chad37's settings. The calibration and the Bluetooth pairing data stay.

## 1. Check the file

Save `companion-smk37.fwsc` in the folder `smk37` in your user folder, the one from the trial. In PowerShell:

```powershell
cd $HOME\smk37
(Get-FileHash companion-smk37.fwsc).Hash
.\env\Scripts\python fm1_install.py --info
```

The first answer must be the checksum from the chat. The second must be `SMK-37 Elite_5000300  [running]`: that is chad37. **If
either is different, stop and send the text to Claude.**

## 2. Install

```powershell
.\env\Scripts\python fm1_install.py companion-smk37.fwsc
```

It shows `package: SMK-37 Elite_971`. Answer `y`, wait for `done`, and don't unplug it. The messages say "FM-1": that is only the
tool's name for the keyboard.

**If it stops halfway:** unplug the USB cable, plug it in again and run the same command. The keyboard stays in its update mode
until the install is finished.

## 3. First check, in this order

| Do this | You should see or hear |
|---|---|
| Look at the screen | Doinua starts, the right way up, with normal colours |
| Play every key, softly and hard | A sound, louder when you hit harder |
| Press the pads | Chords |
| Turn the 8 knobs, move the 4 faders and both wheels | Something on the screen reacts to each |
| Hold **PATCH** | It changes to Controller, and the Bluetooth icon appears |
| Connect from GarageBand: Settings, Advanced, Bluetooth MIDI Devices | `Doinua SMK-37` is in the list, and its keys play |
| Back as a synth, record a few pads, hold **PATCH** again and press **PLAY** | The app plays what you recorded |

If your app plays one instrument at a time, press **GLOBE** and turn **K1** to `this track only`. An app with an instrument for each
MIDI channel can play the whole song: chords on 1, bass on 2, melody on 3, drums on 10.

Write down or photograph what is wrong and go on with the next one. The first try is to find out what the emulator could not
show: the screen, the feel of keys and pads, the sound and the radio.

## 4. Going back

- **To chad37:** `.\env\Scripts\python fm1_install.py chad37-elite.fwsc`, the same way.
- **To the factory firmware:** first to chad37, then the end of [the trial guide](SMK37_TRIAL.md). That way back has been done on
  a real Elite; straight from Doinua it has not.

## If it does not start

1. Switch it off and on, three times. After two failed starts it goes to update mode by itself.
2. Plug in the USB cable. If Windows shows a disk called `WL82 UBOOT`, **don't format it**, leave the keyboard on and write to
   Claude. That is the mode the backup was read in, and the backup can be put back from there. We do that together.
3. No disk: hold **OCTAVE-** and **OCTAVE+** together for 5 seconds, and look again.
