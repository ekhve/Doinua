# Study: effects and features other FM-1 firmwares have that Doinua could reuse

Status: **exploratory** (2026-12-17, the factory lead, at the owner's request: "make a study of other FX and features
we could reuse for efficiency etc."). Nothing here is agreed. Each idea becomes a story only when the owner picks it.

## How this was done

The latest sources of five other FM-1 firmwares were cloned and read. All of them are **GPL-3.0**, like Doinua, so
their code can be ported. A port keeps the original SPDX line and copyright, and cites the commit in the D-row.

| Firmware | What it is | Most relevant files |
|---|---|---|
| **Felucca** (hugelton) | The firmware most of the others build on | `perform.c` (FX hold layer), `eng_grain.c`, `motion.c`, `slicer.c`, `fx.c` (ROOM, SPRING, HALL) |
| **SLOOP** (kurogedelic) | Loop-based groovebox from Felucca | `punch.c`, `fx.c` (inserts, limiter, DUCK, DUST, TEXTURE), `cpu1.c`, `slicer.c`, `drum_synth.c`, the reverb we now use (D-287) |
| **Optimist** (fm1-base) | Felucca with many backports and modules | `fx/punch`, `fx/insfx`, `fx/master_comp`, `fx/junocho`, `fx/spring`, `fx/bassplus`, `fx/reverb` |
| **Melodee** (keremimo) | Melodic and chord-focused | `fx_sloop_insert.h`, `drum_808.c`, `drum_cr78.c`, `chord_auto.c`, `recording_undo.c` |
| **Skiff** | A minimal one-file firmware | No effects. Nothing to reuse. |

## The limit that decides most of this: memory

A Studio build of the reverb branch (`seq-150-reverb`) uses this much of each memory region:

| Region | Size | Used | Free | Largest users |
|---|---|---|---|---|
| RAM | 96 KB | 96,888 B | **~1.4 KB** | `uo_ring` 8 KB, `dr_pads` 6 KB, `rv_memory` (CLASSIC reverb) 5.9 KB, `lcd_seg_sum` 5.8 KB, `lz_win` 4 KB |
| POOL | 336 KB | 342,284 B | **~1.7 KB** | frame buffer 115 KB, `dly_buf` 64 KB, `seqs` 46 KB, Juno 26 KB, `sg_buf`/`pend` 16 KB each, `rv_pre` 8 KB |
| SRAM below RAM (`.lowram`, D-287) | 31.75 KB with `.ram_text` | 27,460 B | **~5 KB** | the SLOOP reverb tank, 19 KB |
| Flash (D-148 gate) | 564,117 B | Studio 494 KB, Learn about 564 KB | Studio 70 KB, **Learn ~0** | |

So any effect that needs its own audio buffer must first free memory somewhere. Effects that need only a few
words of state are cheap. The table below marks each idea with what it costs.

**Ways to free memory**, best first:
1. **Retire CLASSIC once the SLOOP tank is approved.** `rv_memory` (5.9 KB RAM) goes. The tank already lives in
   `.lowram`. The owner chooses (question Q1 below).
2. **Share the two 16 KB save buffers.** `songsave.c` `sg_buf` and `bank.c` `pend` are both 16,320 B and both only
   hold a record on its way to flash. If they are never in use at the same time (to be proven), one can go:
   16 KB. With a 22 kHz mono ring (as SLOOP's slicer stores), 16 KB is 0.37 s of loop. Halving the delay instead is
   **not** a good source: `dly_buf` is 0.74 s, a 1/4 note at 80 BPM, and halving it would cut quarter-note echoes
   at slow tempos.
3. **Learn's flash**: inline less, or move tables to the RAM text only when used. Every new feature for Learn needs this first.

## What is worth reusing

Cost: **S** = less than 1 day and no buffer; **M** = 1–3 days or a small buffer; **L** = a story of its own, or memory must be freed.

### A. Punch-in FX (the owner's wish list): from Felucca `perform.c`, SLOOP and Optimist `punch.c`

All three do it the same way. Hold FX and press a key: the whole mix goes through that effect while the key is held.
Let go and the mix comes back. The effects follow the tempo, and every change crossfades over 64 samples.
Optimist adds **LATCH** (press once to turn on, press again to turn off).
SLOOP has 27 effects. Felucca has 14 and a key map the user can edit.

| Effect | Needs a ring? | Cost | Note |
|---|---|---|---|
| LOW / HIGH (sweeping filters), KILL LOW/MID/HIGH, PHONE | no | S | One SVF per side, already in Doinua (the drums' filter) |
| CRUSH, ALIAS (down-sample), GATE 1/16, MONO, AUTO-PAN, FADE OUT | no | S | A few words of state each |
| **REV THROW / ECHO THROW** (Felucca 1.5.1) | no | **S** | Turns every send to full while held. Uses the existing buses: no RAM, no new DSP. The biggest effect for the least work |
| **FREEZE** (SLOOP) | no | S | Holds the reverb tank: loop gain exactly 1, no damping. Works with the tank of D-287 as is |
| FLANGER, PHASER, WOBBLE | small line | M | 256-sample line (Melodee `IL_LEN`), fits in what `.lowram` has left |
| LOOP 4/8/16/32, STUTTER, REVERSE, TAPE STOP, HALF, REWIND, OCT UP | **yes** (0.37–0.74 s) | L | Needs memory freed first (option 2 above) |

Doinua's PERFORM page already does some of this on K3/K4 (FILTER, WAH, DUB, SPACE, DIRT, WOBBLE). What the others
add is **one key per effect, held or latched, while you keep playing**, and the effects that need the tempo (GATE, the loops).
The no-ring effects can reuse PERFORM's DSP (`kit_perform_fx`), so they cost little more than the key layer.

**Suggestion:** a first story with the no-ring effects plus the THROWs and FREEZE: 12 effects at almost no memory.
The loops come in a second story, once the owner picks where their memory comes from. This could also close #54
(PERFORM X and Y effects).

### B. Per-track inserts: from SLOOP `fx.c` 428–650 and Melodee `fx_sloop_insert.h`

One effect per track after its DIST. Types: SOFT/HARD/FUZZ drive, CRUSH, PHASER (4 all-pass stages, two notches),
FLANGER and CHORUS (a 256-sample line each), with RATE, DEPTH and FEEDBACK. All stereo. Melodee made the arithmetic
bounded (no overflow at full drive), so port Melodee's version.
Cost **M** per track: about 1 KB per track for the lines, so 4 KB for four tracks. That fits once CLASSIC is retired.

### C. The master output: from SLOOP `fx.c` 58–200 and Optimist `master_comp` and `bassplus`

- **Look-ahead peak limiter** (SLOOP 2.6): a 0.73 ms look-ahead, a 35 ms hold, then about 46 ms release, in front
  of the soft clip. It stops the "whistle on loud basses". Doinua has a tanh soft clip only (`synth.c` SOFT).
  Cost **S/M**. This matters for the bass presets (#209): loud 808 subs are what clip.
- **DC blocker with error feedback** (2 Hz): cost **S**. Doinua has DC blockers inside the Juno engine only.
- **BASS+ for the FM-1's own speaker** (Felucca 1.0, Optimist `bassplus.c`): a 4-pole low-pass and a lift that
  plays the bass the small speaker cannot as harmonics. The owner and children hear Doinua mostly on that speaker.
  Cost **S**. Worth listening to first.
- **Master COMP** (Optimist, 413 lines, tables checked by a test): cost **M**. Only if the limiter is not enough.

### D. DUCK, sidechain from the kick: from SLOOP `fx.c` 331

Every kick dips the synth parts, which come back over an eighth note with the curve (1 − t/T)². That is about
10 lines and one gain per block. Cost **S**. This is exactly #49 (kick-triggered ducking for the bass).

### E. Reverb types: from Felucca and Optimist `spring.c`

Our SPRING (D-287) is the SLOOP tank with other settings. Felucca's real SPRING is a chain of stretched
all-passes (a + z⁻⁴)/(1 + a z⁻⁴), which gives the "boing" chirp of a spring tank. It runs in the ROOM's own
buffers, so it needs no RAM of its own. Cost **M**. It would make SPRING sound like a spring rather than a short room.

### F. Granular from samples (#142): from Felucca and SLOOP `eng_grain.c`

The grains read the ADPCM straight from flash. A seek index holds the decoder state every 256 source samples
(3 B per entry), so there is **no RAM copy of the sample**. The index is built one entry per block, the sounding
zones first. Doinua's samples are IMA ADPCM too (`smp.c`, `drums.c` `rv_pool`), so this design fits as is.
Cost **L**. It is the story, but the hard part is already solved and proven on the FM-1.

### G. Slicer: from SLOOP and Felucca `slicer.c`

A per-track 16-step gate or stutter, with 16 preset patterns, synced to the tempo. It needs 8 KB per track at
22 kHz (186 ms). Cost **M**, with memory. Most of this can be done with **gate-only** patterns, which need no buffer.

### H. Drum sounds and presets (#130, #172): from SLOOP `drum_synth.c` and Melodee `drum_808.c` / `drum_cr78.c`

SLOOP's synth kit costs about 50–60 integer operations per voice and sample, with a click, a second partial, noise
and filters per hit. Melodee models the TR-808 voice circuits (671 lines) and the CR-78. Our kits are samples plus
`drums.c` synth voices. Their **settings** (the numbers that make a good 808 kick, a CR-78 hat) can be taken as
presets with no code change. Cost **S** per kit. Porting a voice model is **M**.

### I. Efficiency: the second core

Doinua already runs FMini on core 1 (D-254), from felucca-bsp's `fm1_cpu1.h` (D-247). SLOOP gives core 1 **the
last part and the drums** each block and measures both cores' time (`cpu1.c`, `fx.c` 812–930). Moving the drums
(or the reverb tank) to core 1 when FMini is idle would give core 0 back room for punch-in and inserts.
Cost **M**. It needs the CPU gate run on both cores. Studied separately in #213.

### Already in Doinua, nothing to take

PERFORM's X/Y pairs (FILTER, WAH, DUB, SPACE, DIRT, WOBBLE on K3/K4: `soundfx.c`, `kit_perform_fx`), MOTION and parameter locks (#250, after Felucca's `motion.c`), recording undo (reclayer, like Melodee's), auto chords
(`chauto.c`), delay and chorus buses, the Juno chorus (fm-106), the second core, and the reverb tank in `.lowram`.

## Suggested order (for the owner)

1. **Punch-in FX, story 1** (A without loops): 12 effects, no memory, with LATCH. This is the owner's wish and the best
   value for the work.
2. **Look-ahead limiter and DUCK** (C, D): small, and they make the bass presets (#209) louder without clipping.
3. **Bass presets #209**, using C and D.
4. **Granular #142** (F), the Felucca design.
5. **Inserts** (B) and **a real SPRING** (E), once CLASSIC is retired.
6. **Punch-in loops** (A, ring), once the owner picks the memory.

## Questions for the owner

- **Q1. Retire the CLASSIC reverb** once you have heard the SLOOP tank on your FM-1? It frees 5.9 KB of RAM, the
  room for inserts and the punch-in filters. *Recommendation: yes, and ROOM becomes the default type.*
- **Q2. Punch-in FX, first story without the loops** (no memory needed), and loops later? *Recommendation: yes.*
- **Q3. Memory for the punch-in loops**, later: (a) share the two save buffers (16 KB, a 0.37 s ring at 22 kHz:
  loops up to a 1/8 at 80 BPM); (b) loops of 1/16 and shorter only (a 4 KB ring); (c) no loops.
  *Recommendation: (a), if the shared buffer proves safe.*
