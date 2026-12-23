# MY KIT over USB (API 94, D-332)

A computer (the kits page, Web MIDI) reads the FM-1's three sample slots and loads MY KIT 1 or MY KIT 2 over USB MIDI
SysEx. The FM-1 asks on its screen before anything is replaced. The update, the loader and the UBOOT SysEx are not
touched: the frames ride the update's framing on commands the installer does not use.

## Framing

The same as felucca-bsp `chip/ota.c`:

```
F0  pack7( 00 59 cmd len0 len1 len2 body... ~sum(body) )  F7
```

- `len` is the body's length, 24 bits, little-endian; the last byte is the bitwise NOT of the body's byte sum (8 bits).
- `pack7` turns 8-bit bytes into 7-bit ones, least significant bit first: bits are shifted in 8 at a time and out 7 at
  a time; the last partial group goes out as one more byte.
- Numbers in bodies are little-endian. `u32` is 4 bytes.
- Commands 0x11 and 0x30 are the installer's: never send them.

## Commands

| cmd | Body | The FM-1 answers (same cmd) |
|---|---|---|
| 0x40 INFO | (none) | `[ver=1][slots=3]`, then for each slot (MY KIT 1, MY KIT 2, SAMPLE): `[capacity u32][used u32][crc32 u32][keys u8]` (used: the bytes its keys reach; the CRC of those) |
| 0x41 KEYS | `[slot]` | `[slot][n]`, then n times `[key u8][start u32][len u32]` (start and length in samples) |
| 0x42 READ | `[slot][offset u32][n u8]`, n at most 128 | `[slot][offset u32]` and the n bytes |
| 0x43 BEGIN | `[slot 0 or 1][total bytes u32]` | Nothing at once: the FM-1 asks "Load MY KIT n?". `[1]` after HOME (yes) and the erase; `[0]` at once if the slot is not 0 or 1, the total is 0 or more than the capacity, or the FM-1 is busy (a load or a take); `[0]` later on any other press |
| 0x45 WRITE | `[offset u32]` and up to 128 bytes, in order from 0 | `[ok][next offset u32]` |
| 0x46 END | `[crc32 u32]` of all the bytes written | `[ok]`: the CRC is computed from what the flash holds |
| 0x48 SET | `[slot][n]`, then n times `[key u8][start u32][len u32]` | `[ok]`: the keys play the new sounds |
| 0x47 CANCEL | (none) | `[1]`: before the yes nothing has changed; after it the load ends and MY KIT n is empty |

- Slots: 0 MY KIT 1, 1 MY KIT 2, 2 SAMPLE (read only). Keys: 0 is F3, 26 is G5.
- The data is IMA ADPCM, 4 bits a sample at 22,050 Hz, low nibble first, the whole slot as one stream from step 0: the
  FM-1 works out the decoder's state at each key's start itself.
- CRC-32 is zlib's (`zlib.crc32`, polynomial 0xEDB88320).

## A load

1. INFO: see the capacity of the slot.
2. BEGIN: wait for the answer (up to 60 s, the player decides). `[0]`: stop.
3. WRITE the bytes in order, each frame after the previous answer. A wrong offset is refused with `[0]`.
4. END with the CRC. `[0]`: the load failed and MY KIT n is empty.
5. SET the keys. `[ok]`: done; the FM-1 shows "MY KIT n loaded, k sounds".

If no frame comes for 5 s during a load the FM-1 ends it ("Load stopped: MY KIT n is empty"). The slot's keys are
cleared at the yes and come back only with SET after a good END: a broken load leaves an empty kit, never a wrong one.
The other MY KIT, SAMPLE and the song are never touched.

## Testing

`factory/run.py` scenarios take `"usb_send": [[ms, "F0..F7"], ...]` and check answers with `usb_reply`
(`companion_usb_load`, `companion_usb_no`, `companion_usb_stop`); `factory/unit/test_smp_usb.c` covers the broken
cases. The host simulator reads `FM1_USB_SEND="ms:hex;..."` (or `@file`) and prints `usb in:` lines, as the emulator
does with `--shot --usb`.

## The Samples page

`docs/web/samples/` (published at `/samples/` with the board, `.github/workflows/board.yml`): connect, see the three
slots (click a key to hear it, save a slot as a WAV), add WAV files (one a key from F3, in order) or the test sounds
made on the page, see whether they fit, and send them to MY KIT 1 or 2. `smx.js` is the protocol; it is tested against
the host simulator by `factory/web/test_smx.mjs` (in `factory/check.sh`'s USB step). Kits to pick from come when the
owner's recordings do (#324: the owner's own or CC0 only).
