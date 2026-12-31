# Try Bluetooth on your SMK-37 Elite with chad37 (Windows)

A full backup, then [chad37](https://github.com/superqix/chad37) 0.3, then the test with your iPhone. chad37 is another
maker's firmware: its author uses it daily on an Elite. The files were downloaded and checked here on 2026-12-31; the steps
come from its own guides and have not been run by us on a keyboard.

**Do parts 2 to 4 in one sitting.** Use a USB cable that carries data, straight into the PC, and don't unplug it while
something is running.

## 1. Get ready (nothing touches the keyboard yet)

1. Photograph or write down your knob and pad assignments: the first install clears them. The calibration is kept.
2. Open PowerShell (Windows key, type `powershell`, Enter) and install Python 3.12:

   ```powershell
   winget install -e --id Python.Python.3.12
   ```

3. **Close PowerShell and open it again**, then paste all of this:

   ```powershell
   mkdir $HOME\smk37 -Force; cd $HOME\smk37
   $ProgressPreference = 'SilentlyContinue'
   $r = 'https://github.com/superqix/chad37/releases/download/v0.3'
   Invoke-WebRequest "$r/chad37-smk37-elite-0.3.fwsc" -OutFile chad37-elite.fwsc
   Invoke-WebRequest "$r/fm1_install.py" -OutFile fm1_install.py
   Invoke-WebRequest 'https://raw.githubusercontent.com/superqix/chad37/v0.3/tools/smk_backup.py' -OutFile smk_backup.py
   Invoke-WebRequest 'https://github.com/kagaimiq/jl-uboot-tool/archive/adb3f18.zip' -OutFile jl.zip
   Expand-Archive jl.zip -DestinationPath . -Force
   Rename-Item (Get-Item jl-uboot-tool-*).Name jl
   py -3.12 -m venv env
   .\env\Scripts\python -m pip install mido python-rtmidi -r jl\requirements.txt
   (Get-FileHash chad37-elite.fwsc).Hash
   ```

   The last line must be `6677BF6ECE754B97D1AC4CF3EB9BF3785E032D32BABDFE6BCE973D00520A8C3C`. If it isn't, stop.

## 2. Check the keyboard

1. Quit everything that uses MIDI: your DAW, M-VAVE's Midi Suite, browser tabs.
2. Plug the keyboard in, switch it on, and run:

   ```powershell
   cd $HOME\smk37
   .\env\Scripts\python fm1_install.py --info
   ```

It should say `SMK-37 Elite_016  [running]`. **If it says anything else, stop and send the text to Claude.** The tool's messages
say "FM-1"; that is only its name for the keyboard.

## 3. The backup

1. Restart the keyboard in its USB mode:

   ```powershell
   .\env\Scripts\python fm1_install.py chad37-elite.fwsc --check-only --uboot
   ```

   Answer `y`. It ends with `left USB MIDI`, and Windows finds a disk called `WL82 UBOOT`.

   > **If Windows offers to format the disk, press Cancel. Never format it.**

2. Open PowerShell **as administrator** (right-click the Start button, Terminal (Admin)) and run:

   ```powershell
   cd $HOME\smk37
   .\env\Scripts\python smk_backup.py --tool "$HOME\smk37\jl\jluboottool.py"
   ```

   It only reads. It reads everything twice and compares.
3. You need this line: `ok   both reads 1048576 bytes ... 'trimdat' at 0xc1224`. If you see `FAIL`, run it again. **Don't
   go on without the `ok`.**
4. The backup is in the folder `smk37-backups` in your user folder. Copy it to a second place, such as a USB stick. It holds data
   that is only your keyboard's: keep it private and never put it on GitHub.

No disk, or a read that hangs: switch the keyboard off and on, run `.\env\Scripts\python fm1_install.py --uboot`, and repeat
step 2. If that says it is not in the update mode, start part 3 again.

## 4. Install chad37

1. Switch the keyboard off and on. It may look stuck in an update mode: that is expected.
2. In the normal PowerShell:

   ```powershell
   .\env\Scripts\python fm1_install.py chad37-elite.fwsc
   ```

   Answer `y` and wait for `done`. If it is interrupted, run the same command again.

## 5. The Bluetooth test with your iPhone

1. If the iPhone was paired with this keyboard before, forget it first in the iPhone's Bluetooth settings.
2. Connect **from inside a music app**, not from the iPhone's Bluetooth settings: GarageBand, Settings, Advanced, Bluetooth MIDI
   Devices, **Chad37**. The square at the top right of the keyboard's screen lights up.
3. Try each one and note what happens:

| Test | What to look for |
|---|---|
| Play fast notes for 2 minutes | Does it feel late? Compare with the USB cable if you can |
| **CHORD** twice (Easy Chord), one key at a time | Full chords, no missing or stuck notes |
| **ARP** on, hold a chord for 10 minutes | Steady, no dropouts |
| Switch the keyboard off and on | Does it reconnect by itself, and how fast? |
| Walk 5 metres away | Still steady? |

Also useful for Doinua: what you like, what is missing, and which control you reached for that did something else.
[chad37's manual](https://superqix.github.io/chad37/manual/) has every button.

## Going back to the factory firmware

Open [M-VAVE's workbench](https://open.m-vave.com/smk37-workbench) in Chrome or Edge, choose **Elite**, tick **Force flash**, press
**Restore factory V16**, and check that the target is `SMK-37 Elite_016`. chad37's author did this on an Elite and its calibration
was as before. The backup is the extra safety net; restoring from it is a last resort we would do together.
