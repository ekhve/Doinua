# Study: what Doinua can reuse from SLOOP (and a little from the others)

Status: **exploratory** (2026-12-17, the factory lead, at the owner's request).
- The request: "make a study of other FX and features we could reuse for efficiency etc."
- Then: "I mean mostly from sloop, it seems to be very efficient".

Nothing here is agreed. Each idea becomes a story only when the owner picks it.

**Source.** SLOOP 2.8.5 (isod89/sloop-fm1 `bac9c05`, GPL-3.0 like Doinua), read in full, with its `DUALCORE.md` and
`RAM.md` (Andre Rezemini's dual-core and RAM series, now in SLOOP).
- A port keeps the original SPDX line and copyright, and its D-row cites the commit.
- Felucca, Optimist and Melodee are covered briefly at the end.

## Why SLOOP is efficient

SLOOP runs four tracks, twelve engines (FM6 and physical models included), 27 punch-in effects, an insert on
every track, three send buses and a limiter on the same FM-1.

- **Memory:** it does this with **40 KB of its 96 KB RAM free**.
- **CPU:** its idle load is 9 %; a test pattern measured 31 % on one core and 23 % on two.

Doinua has **1.4 KB of RAM and 1.7 KB of pool free** (Studio, reverb branch). The difference is almost all in how
memory is shared, not in the DSP.

| | SLOOP 2.8 | Doinua today |
|---|---|---|
| RAM region (96 KB) | 58 KB used | 96.9 KB used |
| Pool (336 KB) | 334 KB used | 342 KB used |
| SRAM below RAM (`.lowram`) | reverb lines, core 1's stacks, the render split's scratch | the reverb lines (D-287) |
| Screen | a 240×124 strip (59 KB), drawn and sent piece by piece | a whole 320×180 frame (115 KB) |
| Second core | whole tracks: the last synth track and the drums, any engine | inside two engines: half the Juno and FMini voices |

## Part 1: SLOOP's efficiency techniques, and what each would give Doinua

Gains are estimates from Doinua's map (`nm` of the Studio build); each must be measured on its branch.
Risk: **low** = placement or sharing only, the same samples and pixels; **medium** = code paths change, gates prove it.

### E1. One scratch for the main loop's short-lived buffers (SLOOP `scratch.h`)
SLOOP shares one buffer between the storage payload, the visualiser's snapshot and the scope, because they are never
alive together. The rule: only the main loop uses it, each use is filled and consumed within one call, and it is never
touched by the audio interrupt.

**Doinua:** the song save buffer `sg_buf` (16 KB) and the bank's queued record `pend` (16 KB) both only hold a record
on its way to flash. The image decoder's window `lz_win` (4 KB) and the sampler's pitch analysis `yin_buf` + `yin_df`
(5.8 KB) are short-lived too.
- **Gain:** about 16–26 KB, if the store's pacing allows. That is to check: a queued record may wait while the song is saved.
- **Risk:** low. **Cost:** S–M.

### E2. One engine arena per track (SLOOP `engines.c eng_arena_t`)
A track plays one engine at a time, so SLOOP keeps each track's engine state in one union sized for the biggest
engine (GRAIN, FM6, PHYS, DRAWBAR share it).

**Doinua:** each engine keeps its own state for every track, used or not. Examples:
- Juno `jn` 26.6 KB
- CoralFlower `kit_va` 6 KB
- BS2 `tracks` 2.9 KB
- OberVave `tracks` 2.2 KB
- the FMini's

- **Gain:** roughly the sum of all but the largest: about 10–15 KB, to measure.
- **Risk:** medium. An engine must start from a cleared state each time it is chosen; SLOOP notes one corner (DRAWBAR's phases).
- **Cost:** M.

### E3. The screen drawn in strips, not a whole frame (SLOOP `gfx.c`: "no full framebuffer")
SLOOP draws into a 240×124 strip and sends it to the LCD in one DMA transfer, a region at a time.

**Doinua** keeps the whole 320×180 frame (115 KB, the pool's biggest user) and sends the rows that changed (`lcd_seg_sum`).
- **Gain:** up to about 56 KB with a strip of half the screen; more with smaller strips.
- **Risk:** medium–high. Every screen must stay pixel for pixel the same: the screen gate proves it, but it touches every page and the vibe frame rate.
- **Cost:** L. The largest single gain, but the last to do.

### E4. Whole tracks on the second core (SLOOP `fx.c units_split`, `cpu1.c`)
SLOOP renders each track and the drums as a *unit* that adds into its own accumulators (dry and three sends). Core 1
takes the last synth track and the drums, whatever the engine. The result is bit-identical (integer sums), and it is
tested under every core mode on the host, a thread sanitizer included.

**Doinua** splits voices only inside the Juno and the FMini (D-247, D-254), so the drums and the other engines (OberVave,
CoralFlower, BS2, the natives) stay on core 0.
- **Gain:** core 0 freed by about the drums' and one track's share for every engine (SLOOP: 31 % to 23 % on a pattern). Room for punch-in FX, inserts and the 44.1 kHz reverb.
- **Risk:** medium. Doinua's fallback (D-247) already exists; the per-track state must be audited for sharing, as SLOOP did.
- **Cost:** M.

### E5. Read user banks in place from flash (SLOOP `storage.c st_xip`, `upreset.c`)
SLOOP reads the user preset banks through the flash's XIP window instead of keeping a RAM copy; a write stages them
in a buffer it already has.

**Doinua:** the same question for the user sounds (`companion_sounds_buf` 2 KB) and the bank code.
- **Gain:** a few KB, to check. **Risk:** low. **Cost:** S.

### E6. More into `.lowram` (SLOOP patch 5)
SLOOP's 29 KB below the RAM region holds the reverb lines, core 1's stacks and the render split's scratch, with a
pattern test at boot.

**Doinua (D-287)** has the reverb there (19 KB) and about 5 KB left. The split scratch of E4 would go there.
- **Risk:** low (placement only). **Cost:** S.

### E7. Screen code compiled for size (SLOOP `UI_SMALL`, clang `minsize`)
SLOOP compiles every screen and button function with `minsize` (−Oz) and leaves the audio at −Os. Its 2.7 note:
this gave back the flash it had overflowed, with nothing taken out.

**Doinua** compiles everything at −Os, and **Learn has no flash left** (D-285).
- **Gain:** a few KB of flash, enough for the next Learn features. To measure.
- **Risk:** low (the same pixels, slower code only in the UI). **Cost:** S.

### E8. An idle track costs nothing (SLOOP `mix_part`)
A track with no voice sounding costs SLOOP its LFO tick and a cleared buffer, once its DIST tail has run out.
Doinua should be checked for the same in every engine and in the per-track FX.
- **Gain:** CPU when tracks are silent. **Cost:** S to check.

## Part 2: SLOOP's features worth reusing

Each is cheap because SLOOP built it to share what is already there.

| Feature | SLOOP file | Memory | Cost | Note |
|---|---|---|---|---|
| **Punch-in FX**, 27 effects, hold FX + key | `punch.c` | most need none; the loops need a ring (SLOOP: 64 KB, 0.74 s) | M without loops, L with | Fades every change over 64 samples. Doinua's PERFORM X/Y (K3/K4) does some of this. The owner's wish list |
| **FREEZE** | `punch.c`, `fx.c` | none: holds the reverb tank | S | Our tank is SLOOP's (D-287), so this fits as is |
| **Look-ahead limiter** | `fx.c` 58–120 | 0.73 ms of look-ahead | S–M | Stops the "whistle on loud basses"; good for #209 basses |
| **DC blocker** with error feedback | `fx.c` 125 | none | S | |
| **DUCK** on the kick | `fx.c` 331 | none | S | Exactly #49 |
| **INSERT** per track: SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR | `fx.c` 428–650 | 256-sample line for the swept ones | M | Melodee made its arithmetic bounded (`fx_sloop_insert.h`): port that version |
| **SLICER** gate/stutter, 16 patterns | `slicer.c` | 8 KB per track (gate-only: none) | M | |
| **TEXTURE** bed (vinyl, tape, rain...) | `fx.c` 931 | none: samples in flash | M | |
| **DUST** (old sampler and record on the master) | `fx.c` 744 | none | S–M | about 25 operations a sample |
| **Drum synth** kits | `drum_synth.c` | none | M | 50–60 integer ops per voice and sample |
| **GRAIN** engine from samples | `eng_grain.c` (Felucca's) | a 3-byte seek index per 256 samples; no RAM copy of the sample | L | The design for #142 |

## Part 3: the others, briefly

- **Felucca** `perform.c`: **REV THROW / ECHO THROW**, every send full while a key is held. No RAM, no new DSP. Its
  **SPRING** is a chain of stretched all-passes in the ROOM's own buffers, a real spring sound for our SPRING type.
- **Optimist:** a **master COMP** (with tables its own test checks) and **BASS+** for the FM-1's small speaker, which
  plays the bass it cannot reproduce as harmonics.
- **Melodee:** the bounded INSERT, an 808 and a CR-78 drum model, recording undo (Doinua has its own).
- **Skiff:** no effects.

## Suggested order

1. **E7** (Learn's flash) and **E1** (the scratch): small, low risk, and they unblock the rest.
2. **E4** (tracks on core 1, any engine) with **E6** for its scratch: CPU for everything after.
3. **Punch-in FX without loops**, plus **FREEZE** and the **THROWs**: the owner's wish, no memory needed.
4. **Limiter and DUCK**, then the bass palette (#209 onwards).
5. **E2** (engine arena) and **INSERT**s.
6. **Punch-in loops**, once E1/E2 free the ring's memory.
7. **E3** (strip screen) only if more memory is still wanted.

## Questions for the owner

- **Q1. Start with SLOOP's memory and core techniques (E7, E1, E4)** before new effects?
  - Pros: room for everything after, and nothing changes what is heard or seen.
  - Cons: about a week with nothing new to play.
  - *Recommendation: yes, E7 and E1 first (small), then E4 alongside punch-in FX.*
- **Q2. Punch-in FX: a first story without the loops** (no memory needed), loops later? *Recommendation: yes.*
- **Q3. Retire the CLASSIC reverb** once you have heard SLOOP's tank on your FM-1? It frees 5.9 KB of RAM.
  *Recommendation: yes, with ROOM the default.*
