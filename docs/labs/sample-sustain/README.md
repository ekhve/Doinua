# Sample sustain on a recorded key

[Listen to the sampler output](Piano.wav?raw=true) · [Firmware PR #199](https://github.com/ekhve/Doinua/pull/199)

The first note is the one-second recording. At 1.5 seconds the same key plays again with Auto and stays down for four seconds. The recording uses a synthetic piano and the Studio host sampler, including the recorder, kit, mixer and release. No normalization was applied.

On a sample key, set **SOUND → PLAY → NOTE ON**. Tap EDIT past TRIM to LOOP. Turn K1 to Auto and hold the key. K2 and K3 move the markers. K4 switches to Forward and blends the join.

| Off | Auto chose Ping-pong | Manual Forward |
|---|---|---|
| ![Off](Off.png) | ![Auto](Auto.png) | ![Manual](Manual.png) |

## Factory screen review

The test records a steady A3 onto F4. The Auto frame matches the frame after reboot. These captures come from the host simulator. The same test on Studio and Learn produced identical images.

| Off | Auto | After reboot | Adjusted |
|---|---|---|---|
| ![Off](Tone-off.png) | ![Auto](Tone-auto.png) | ![Restored](Tone-recalled.png) | ![Manual](Tone-forward.png) |

## Piano sustain · reversal comparison

- [Revised WAV](Sustain-refined.wav?raw=true)
- [Earlier WAV](Sustain-AB.wav?raw=true)

Both clips start with the same one-second synthetic piano note. At 1.5 seconds the C loop reader holds it for four seconds, then plays out the tail. Compare the held portions at the same volume.

The original file stayed below digital full scale. At each Ping-pong turn the direction changes, so even a short steep slope can sound like a tick. The revised search checks the actual decoded adjacent samples and selects gentler turns. For this fixture the jumps dropped from 123 and 43 PCM counts to 10 and 3. This is a host render. Listening on the physical FM-1 remains open.
