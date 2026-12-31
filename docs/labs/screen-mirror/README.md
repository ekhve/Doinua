# A bigger Doinua display

Use a phone as a close-up while teaching Chord Pads, or save the LCD for a manual page.
The prototype reads simulator images. Connecting a physical FM-1 over USB is still future work.

[Phone preview](phone.png) · [Desktop preview](desktop.png)

![Desktop viewer](desktop.png)

## Try it offline

Download [index.html](index.html) using GitHub's **Download raw file** button and open it in a browser.
Select **Chord pads**, then step through the chord changes with **Next**. Try **Play** to cycle
through a group while you explain it. Sound Edit, FX Chain and Sequence are included too.
Tap the display to enlarge it, then tap again to return. **Save PNG** exports just the
240 × 240 screen. These 15 frames come from the approved Studio captures.

## View on a phone over trusted Wi-Fi

From the repository root with Python and Pillow installed, start the viewer on the computer.
Replace the example address with the computer's Wi-Fi address.

```sh
mkdir -p work/mirror
python3 docs/labs/screen-mirror/mirror.py --watch work/mirror/panel.ppm --bind 192.168.1.23
```

Open the printed private link on the phone. Leave out `--bind` for computer-only viewing.
Anyone with the link on that network can see the screen over unencrypted HTTP.
Keep the URL private and press Ctrl+C when finished.

To try a sequence take, run this in another terminal from the repository root.
It renders four simulator snapshots and replays them one second apart.

```sh
python3 tools/build.py companion --host-only
keys=$(python3 -c 'import json; print(json.load(open("factory/scenarios/companion_seq_sequence.json"))["keys"])')
build/companion/app-host --out work/mirror --ms 6600 --keys "$keys" --snap 3500,3950,6000,6450
for t in 3500 3950 6000 6450; do
    cp "work/mirror/lcd_$t.ppm" work/mirror/frame.tmp && mv work/mirror/frame.tmp work/mirror/panel.ppm
    sleep 1
done
```

Any simulator can replace that one file with a complete 240 × 240 PPM or PNG.
The viewer checks up to eight times per second. It sends a full RGB565 image on connection
and then only changed 40-pixel strips. A missing file clears the display until it returns.
There is no audio, remote control or directory access.

## Rebuild and verify

Run `python3 mirror.py` here after editing `template.html` or the capture list.
Run `python3 test_mirror.py --screens` with Pillow, Playwright and Chromium to compare
every pixel, exercise the file stream and reconnect, and regenerate both previews.
The phone preview uses a simulated 390-pixel viewport. Physical phone testing is pending.

## Before device support

Measure USB traffic alongside MIDI and USB audio on six busy tracks. The BSP mirror's
default 4096-byte queue exceeds current free RAM. A device experiment needs bounded
buffering, must yield to audio and MIDI, and must exclude LCD rows lent to the sampler.
No device code or firmware settings change in this lab.
