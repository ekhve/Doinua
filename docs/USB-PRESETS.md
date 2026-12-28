# USB USER presets · D-413

The [workshop](labs/preset-workshop/README.md) auditions sounds in browser memory. Only the USER catalogue crosses USB. No preview changes a track, song, sample or factory sound. The FM-1 must run a compatible build. A timeout on an older build is not permission to retry a write.

A vocoder backup keeps the MY KIT slot and key. The recording itself lives on the FM-1. Back up the kit separately if you plan to change instruments. The browser uses its built-in voice for the preview and preserves the sample link when you edit the synth.

## Try it on a spare USER sound

1. Stop playback in Producer and release the keys. Open **FM-1 · USER presets over USB** and select **Connect / refresh**. Grant MIDI and SysEx access in desktop Chrome or Edge. Connect one FM-1.
2. Select a slot and **Back up sound**. Keep the downloaded JSON. **Open sound** loads that USER patch into the browser. Play a loop, adjust a dial, and give the edit a short name using up to 12 printable ASCII characters.
3. Choose **New USER copy**. Check the slot and name on the FM-1. HOME confirms. Keep the browser open until it reads the slot back. Saves close together can take a minute because Store spaces flash writes.
4. Select the new copy. Choose **Restore factory sound** to reset the editor to the base sound. Try **Replace selected…** and cancel on the FM-1 with EDIT. Refresh and verify that the copy is unchanged.
5. Repeat and check both names before pressing HOME. Refresh after restarting the instrument. To bring back the backup, import the JSON and choose a new copy or a confirmed replacement.

If communication stops after HOME, reconnect and inspect the slot before trying again. A write already accepted by Store can finish without a browser. Keep the instrument powered while saving.

![New copy, saving and replacement on the FM-1](labs/preset-workshop/usb-cards.png)

## Wire format

Use the [Samples framing](SAMPLES-USB.md) and command 0x49 only. API 103 delivers this command on the main loop in both backends. All fields below are bytes. A record is slot, engine, base, name length, payload length, name and payload. The same catalogue codec reads, validates and writes the record. Names are 1–12 printable ASCII bytes and payloads 1–48 bytes. INIT uses base 255. Slot identity is independent of list order.

| Request | Reply |
|---|---|
| 0, zero-based catalogue index | 1 followed by one record, or 2 for end |
| 1, request ID, new record | 3 and the assigned free slot. The record's nonzero slot is a placeholder. |
| 1, request ID, new record, exact previous record | 3 and the existing slot. Both records must identify that slot. |
| 2, request ID | State and slot. Poll every 250 ms. |
| 3, request ID | Cancel an uncommitted request. Returns state and slot. |

A zero reply rejects a request. The remaining states are 3 awaiting confirmation, 4 pending Store, 5 saved, 6 cancelled and 7 failed. Use one outstanding request at a time. IDs correlate polling with a request. They provide no authentication.

The device displays the slot, the previous name for a replacement and the proposed name. The panel must draw the prompt before accepting HOME. A held button cannot authorise the transfer. Any other button or key cancels. A request expires after 60 seconds or 1.5 seconds without a poll. After HOME a live poll is required to hand the sound to Store. The device checks the previous record again before writing. Copy and overwrite both use the existing USER save transaction. The workshop checks every returned byte after success.

## Checks

Run these commands after building both variants.

```sh
node factory/web/test_presets.mjs build/companion/app-host
node factory/web/test_presets.mjs build/companion-learn/app-host
python3 factory/run.py --no-build factory/scenarios/companion_usb_presets.json
python3 factory/run.py --no-build --app companion-learn factory/scenarios/companion_usb_presets.json
python3 docs/labs/preset-workshop/browser_test.py
```
