# Pack a kit for a walk

[Download Kit planner](https://github.com/ekhve/Doinua/raw/refs/heads/codex-kit-drafts-515/docs/labs/kit-planner/Doinua-Kits.html) · [Desktop](desktop.png) · [Phone](phone.png)

## Try the whole flow with no cables

1. Open the downloaded HTML. Choose **Try demo**. The right side now represents an example FM-1. Tap a lit key to hear it.
2. **Copy kit to draft**. On the left choose G3 (Snare) and drop in a new WAV. Listen to both G3 pads. The original on the right should still sound the same.
3. Drop several sounds into the large box. They fill empty pads. Try adding an eight-second recording. The editor keeps it in the draft and reports how much to remove. Shorten it or undo. The send button stays disabled while over budget.
4. Save the draft to your computer. Reopen it later in either draft slot. In demo mode, review the replacement and apply it to the example. The other kit should be untouched.
5. The first 12 roles follow the drum map used by AUTO and IDEAS. Try keeping a kick, hat and snare in place and filling the higher keys with short pitched hits or a voice.

## With your FM-1

Use desktop Chrome or Edge with a data cable and Web MIDI SysEx. Connect one FM-1, stop playback and wait for saves. Choose **Connect FM-1** to read both kits and SAMPLE. Download a copy of the original kit before replacing it. The draft stays on your computer until you send it. Each MY KIT has its own capacity. Review one complete replacement at a time, then confirm with HOME on the FM-1. Any other button declines. Stay connected until verification finishes. After HOME, an interrupted erase or transfer can leave that kit empty.

SAMPLE is a read-only take. Copy it onto a draft pad to use part of it in a kit. The kit draft stores pad assignments and audio, not project settings, presets or songs. Edited kits are encoded together as one ADPCM stream, so a change can slightly affect later sounds. Save the original first. A browser refresh clears unsaved drafts.

## What to listen for

A lit draft key previews the encoded kit when it fits. During trimming or while over budget, it plays uncompressed audio. Files are converted to 22,050 Hz mono. Choose clips of up to 30 seconds and 32 MB each. The editor counts the continuous encoded stream, rounding up only after the final sample. Each kit can hold 77,824 bytes (155,648 samples). The two budgets are independent.

The FM-1 receives raw key assignments. Loading resets sample tuning. **Save original kit** keeps the decoded samples and assignments for another draft. It does not preserve pad parameters or provide a byte-exact firmware backup. Use the [project backup](../web-session/Backup.md) if you need the original stored records. For maps above 15 keys the planner checks for the larger reply buffer in the D-503 firmware. Use Producer mode and let any save finish.

## Reproduce the checks

After building Studio, run `python3 docs/labs/kit-planner/pack.py` and `python3 docs/labs/kit-planner/test.py` with Chromium and Playwright installed. The latter runs `node docs/labs/kit-planner/transfer.mjs` to obtain USB replies from Studio's host simulator. It then exercises the downloadable HTML against those replies, including a complete 27-pad replacement. No physical FM-1 is involved.
