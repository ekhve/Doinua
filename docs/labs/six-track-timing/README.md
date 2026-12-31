# Six-track timing on d4b74a4c

**Prioritize the render pass experiment #461.** The two FX patches together lower measured instruction rates in four windows on this main snapshot. The late-buffer counts remain high. Keep #437 and #448 separate pending the live USB and voice-allocation checks.

## Where the time goes

The first ladder at six tracks, nine seconds from boot, strict fm1-emu. Counts include startup. Each row is a single run.

| Configuration | Late audio halves | Stolen voices | Lost notes |
|---|---:|---:|---:|
| Scene 25, six tracks | 345 | 652 | 0 |
| Scene 26, only drive and track sends | 628 | 669 | 0 |
| Scene 26, only whole-mix reverb | 940 | 669 | 0 |
| Scene 26, both as shipped in the stress app | 1216 | 665 | 0 |

The two middle rows are isolated diagnostic builds. In the first, keep the sends and omit the global reverb call for this ladder step. In the second, keep global reverb at 60 and skip the track sends call. Voice stealing changes the subsequent workload. These differences are clues, not additive CPU costs.

In [synth.c](../../../fm1kit/src/synth.c), D-384 runs send-only reverb alongside the FX buses on the second core. Whole-mix reverb needs the output of those buses. Simply enabling the parallel path would change the sound. A candidate experiment is to overlap the delay-line reads and feedback filter work in [fxbus.c](../../../fm1kit/src/fxbus.c) with the buses, then apply the current input before saturation. Check ring wraps, modulation, silence, tails, fallback and RAM cost before considering it. Repeat the ladder with #461 first.

## Integration order

1. Reconcile #461 with the tempo-synced LFO work in #459. Preserve clock timing at the control block boundary. Check the real FM-1 late counter.
2. On top of #461 at a9158b14, [05e91ccd](https://github.com/ekhve/Doinua/commit/05e91ccd) adapts #450 and [49531000](https://github.com/ekhve/Doinua/commit/49531000) adapts #458. Both retain the offset of each control block in the new send buffers. Use these in order only on the matching buffer layout. Do not apply both versions of either patch.
3. The 32/64 pass test produced 8b860f04 on #461 alone, then again with each patch in sequence. The delay comparison passed all four types, and the gain probe passed all 128 gains. These checks cover the compatibility branch only. Rebase and rerun full Factory including CPU and scene sweeps on the actual integration base.

## Paired measurements before #461

Merged each candidate locally with d4b74a4c, keeping the same version stamp for all stress images. #458 includes #450. All four candidates matched the baseline stereo bytes in 14 host scenes each (0–6, 25, 26, 32, 35, 38, 53 and 58, 392512 stereo frames each). Fixed input does not reproduce the live voice allocator's response to missed deadlines.

| Build | Image bytes | Static RAM bytes |
|---|---:|---:|
| Main | 577668 | 97924 |
| #450 b493416f | 577732 | 97924 |
| #458 4a323a14 | 577604 | 97924 |
| #448 b262f9ef | 577636 | 97924 |
| #437 fdee89a9 | 577412 | 96772 |

Strict emulator, scene selected at 800 ms. Scenes 4 and 6 use USB connected, shot at 5800 ms and 280 whole ISR periods. REC means USB audio recording enabled. Other scenes use 9000 ms without USB. M is millions of interrupt instructions per second in the measured window. The counters cover the whole shot. No run reported lost notes. Physical USB latency remains unverified.

| Scene | Build | M | Late halves | Stolen voices |
|---|---|---:|---:|---:|
| 4 | Main | 64.461 | 1035 | 403 |
| 4 | #450 | 64.632 | 1034 | 396 |
| 4 | #458 | 64.075 | 1033 | 396 |
| 4 REC | Main | 66.116 | 1034 | 396 |
| 4 REC | #450 | 65.937 | 1034 | 396 |
| 4 REC | #458 | 65.387 | 1034 | 396 |
| 6 | Main | 83.424 | 1027 | 312 |
| 6 | #450 | 83.106 | 1028 | 281 |
| 6 | #458 | 82.033 | 1024 | 293 |
| 6 | #448 | 82.94 | 1025 | 312 |
| 6 | #437 | 83.469 | 1025 | 293 |
| 6 REC | Main | 84.745 | 1022 | 293 |
| 6 REC | #450 | 84.741 | 1027 | 293 |
| 6 REC | #458 | 84.125 | 1027 | 293 |
| 6 REC | #448 | 84.729 | 1024 | 293 |
| 6 REC | #437 | 84.955 | 1030 | 293 |
| 26 | Main | — | 1216 | 665 |
| 26 | #450 | — | 1252 | 669 |
| 26 | #458 | — | 1201 | 665 |
| 26 | #448 | — | 1209 | 665 |
| 26 | #437 | — | 1232 | 678 |
| 58 | Main | — | 343 | 474 |
| 58 | #450 | — | 341 | 439 |
| 58 | #458 | — | 324 | 458 |
| 58 | #448 | — | 342 | 460 |
| 58 | #437 | — | 334 | 474 |
