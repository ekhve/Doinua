# Show the FM-1 display

[Six browser exercises (PDF)](Doinua-Web.pdf) · [Backup demo](Backup.md)

[Download the mirror](https://github.com/ekhve/Doinua/raw/refs/heads/codex-web-live-501/docs/labs/web-session/Doinua-Mirror.html) · [Phone layout](phone.png) · [Desktop layout](desktop.png)

The demo works with no hardware. The USB view needs Doinua firmware with D-501.
Existing releases cannot answer a mirror request. No firmware is installed by this page.

![Desktop mirror with the Chord Pads example](desktop.png)

1. Open the download in a Web MIDI browser. Start with desktop Chrome or Edge. If MIDI access is blocked for downloaded files, serve `docs/web` on localhost and open `/mirror/`.
2. Tap the demo to enlarge it. Tap again to return. **Save PNG** exports just the 240 × 240 image.
3. With one compatible FM-1 connected by a data cable, choose **Connect FM-1** and allow MIDI and SysEx. The label changes from **DEMO** to **LIVE** only on a complete scan. A phone needs USB host support and a browser that permits MIDI SysEx.
4. Try changing pages and turning knobs while playing a busy song. Check whether audio or keys lag with the mirror on. A scan reads the LCD progressively, so let moving controls settle before saving a screenshot. Pause to freeze the view without stopping music.
5. Start a sampler take. The mirror should wait until the screen is available. Unplug to check that the last image freezes. No background stream continues when the page stops asking.

## What was checked

The simulator test compares a whole scan with the LCD file. The firmware scenario runs on host and emulator. The Chromium test uses simulated ports. Actual USB refresh time, phone compatibility and the effect on audio need a physical instrument.

D-501 uses the existing SysEx envelope. Command 0x4a takes a little-endian 16-bit pixel offset and one tag byte. The reply echoes these and contains up to 44 runs of count, RGB565 low byte, high byte. A single zero byte after the echo means busy. Invalid offsets have no reply. No update, storage or audio command is required. There is no second framebuffer or device-side session.

Run `python3 docs/labs/web-session/pack.py` after editing the web sources. Run `node factory/web/test_mirror.mjs` after building Studio and `python3 docs/labs/web-session/test_browser.py` with Chromium and Playwright installed.
