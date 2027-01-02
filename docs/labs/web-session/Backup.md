# A backup you can check offline

[Download the viewer](https://github.com/ekhve/Doinua/raw/refs/heads/codex-web-archive-503/docs/labs/web-session/Doinua-Backup.html) · [Get the demo archive](https://github.com/ekhve/Doinua/raw/refs/heads/codex-web-archive-503/docs/labs/web-session/example.json) · [Phone layout](backup-phone.png)

![Backup viewer](backup.png)

## Try without connecting anything

1. Save both files. If the browser shows the JSON as text, save that page as a file.
2. Open the viewer. Select **Choose backup**, then the demo JSON. This kit contains 27 short test pulses, one per key, from a simulator session.
3. Scroll to **Recover audio** and choose **Save WAV** beside F3 or another key. Only the chosen slice is exported. Try the WAV in the [Samples page](https://ekhve.github.io/Doinua/samples/).

## Read an instrument running D-503

1. Finish saving in Producer mode. Stop playback, release the keys and wait for any pending save or sample take. Close the other USB tools.
2. Connect one FM-1 with a USB data cable. Use desktop Chrome or Edge with MIDI and SysEx access. Choose **Connect and read**. Leave the instrument idle.
3. After verification, choose **Download backup**. Use **Choose backup** to open that file and check it again. Keep your original data on the instrument.

The file contains the saved song pieces, settings and USER record, MY KIT 1 and 2 including key maps and audio through the last mapped sample, and the SAMPLE take. Unsaved edits, firmware, factory banks and unreferenced audio beyond the last mapped key are excluded. WAV export decodes the stored ADPCM at 22,050 Hz. For SAMPLE, the stored byte count can include one extra final nibble.

**This preview cannot restore an entire device.** Do not erase your only copy. A complete restore needs compatibility checks and a recovery plan for interrupted sample erases. A valid checksum detects accidental damage and does not establish who created a file.

## How to verify

D-503 extends D-413 with read-only requests to 0x49. The body is 4, record ID, then little-endian offset (two bytes). ID 255 at offset zero returns 8, 255, archive version 1, song piece count 120, API 113 or 114, song version 1 and Guided flag. IDs 0–119 read the bank, 252 settings, 253 USER. A response carries 8, ID, offset, total length (two bytes each for offset and length) and up to 62 bytes. Zero means unavailable. D-332 reads sample metadata and audio. The page checks offsets, lengths, keys, sample CRCs and the metadata and records a second time before offering a file. The firmware does not lock the project during transfer.

Run the USB archive, mirror and preset scenarios with factory/run.py. Run `node factory/web/test_archive.mjs` after building Studio. To regenerate the test file append `build/companion/app-host docs/labs/web-session/example.json`. Run `python3 docs/labs/web-session/pack.py` and then `python3 docs/labs/web-session/test_backup.py` with Chromium and Playwright installed after building Studio. The browser test replays the simulator’s MIDI replies, drops the first response and compares the retry download with the original archive.

### Recover a whole kit

Open the example and tap **Listen** beside F3, then another key. Playback switches to
the new sound. **Save all WAVs** downloads a ZIP containing one mono 22,050 Hz WAV per
mapped key and the SAMPLE take if present. Unzip it before dragging sounds into Samples.
The ZIP contains audio only. Keep the JSON for the project records and key assignments.
