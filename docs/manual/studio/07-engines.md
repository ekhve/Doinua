<!-- Generated from ../07-engines.md -->
[Doinua Studio · Chapters](README.md)   ·   [← Previous](06-edit.md)   ·   [Next →](ref-getting-around.md)

## Which engine should I try?

> **Scene.** Take one note around the instrument. A whistle, a stack of saws and an organ can all play C4. What makes them sound different?

Start on **MELODY → PLAY** with **PLUS** off. Turn **PRESETS**, choose **INIT** with **K1**, then find the name with **PRESETS**. Press **HOME**, then **EDIT**. The pictures start from that plain sound. **SELECT** takes you from the left picture to the page named on the right. Try each change on C4 before playing a tune.

| I want to make… | Start here | What makes the sound |
|---|---|---|
| A clear whistle or a pitch to sing back | [Basic](#basic) | A sine wave on Init Basic |
| A springy funk bass | [Mini](#mini) | Three oscillators and a steep filter |
| A sliding rap bass | [BS2](#bs2) | Two oscillators, sub and noise, one note at a time |
| A warm layer under a singer | [Analog](#analog) | A pair of oscillators through a filter |
| A big synth chord or a dance lead | [VA](#va) | Four oscillator slots |
| A lead in fifths | [Trio](#trio) | Three computer-chip style oscillators |
| A bright electric key or bell | [Phase](#phase) | A wave bent out of shape |
| A soul organ | [Organ Wheel](#organ-wheel) | Nine tones added together |
| A falling arcade sound | [Lo-Fi](#lo-fi) | A chip voice with pitch and digital effects |
| A hi-hat or wind | [Noise](#noise) | A noise source through a filter |
| A wide chorus pad | [Juno](#juno) | One oscillator, a sub and chorus |
| A shimmering brass stab | [OberVave](#obervave) | Two oscillators with separate tuning |
| An atmosphere made from your voice | [Grain](#grain) | Overlapping pieces of a recording |

**Count layers and keys separately.** An oscillator makes a repeating wave. Three oscillators can sound together when you press **one** key. Polyphony counts how many **notes** can sound together. A sub adds a lower tone. **st** means semitones, the distance between neighbouring keys including the black ones. **ct** means cents, a hundredth of a semitone.

### Basic

> **Scene.** Can you sing the note after it stops?

![Init Basic opens straight on VOICE](../img/tone-basic.png)

Play C4, let go and hum it. **Init Basic** gives you a clean sine to check your pitch against. On **VOICE**, play C4 and G4 together in **K1 POLY**, then release both and try **MONO**. Now one takes over. Add **K2 GLIDE** to hear a slide. **K3** decides when to slide and **K4** sets how far the pitch wheel bends. Start here to learn what the keys do without a filter changing the sound.

### Mini

> **Scene.** Give a short bass note enough bite to answer the kick.

**OSC**

![Two saws with only the first audible](../img/tone-mini.png)

**FILTER**

![The filter trims the bright end](../img/tone-minidark.png)

**FMini** is based on the Minimoog design. Its three oscillators feed a mixer and a ladder filter that removes high frequencies. **OSC** lets you change the first two waves with **K1** and **K2**. The preset supplies the third oscillator’s settings.

1. Leave both on **SAW**. Bring **K4 MIX** from 0% towards halfway. Now you can hear the second oscillator.
2. Raise **K3 DETUNE** a few cents. Hold C4 and listen for a slow pulse. Return MIX to zero to hear it disappear.
3. [Shape the attack](06-edit.md#one-note-four-stages) and play two short notes in the gap after a kick.

### BS2

> **Scene.** Let the last bass note slide up to meet the next bar.

**OSC MIX**

![Oscillator 1 alone in the BS2 mixer](../img/tone-bs2.png)

**OSC 1**

![Saw at eight feet, zero semitones and zero cents](../img/tone-bs21.png)

**Bass Something 2** is a monophonic synth. On **OSC MIX**, **K1** and **K2** set the two oscillators’ levels. Bring **K3 SUB** up until the note has weight. **K4 NOISE** adds hiss. If the kick disappears, back the sub off first.

On **OSC 1** or **OSC 2**, choose a wave, octave range, semitones and fine tuning with **K1–K4**. To hear oscillator 2, raise its level on OSC MIX first. For a slide, find **VOICE**, add a little **K2 GLIDE** and hold C4 as you play G4. Compare with lifting C4 first. The preset determines when glide applies.

### Analog

> **Scene.** Let a chord move gently while your fingers stay still.

**OSC**

![Two waves at the same pitch with MIX at zero](../img/tone-analog.png)

**FILTER**

![Cutoff, resonance, drive and key tracking](../img/tone-analog1.png)

This two-oscillator synth shapes waves with a filter. Choose **SAW** with **K1**, centre **K3 MIX** and raise **K2 DETUNE** from zero to about 8 ct. Listen to the sound swell and dip. **K4 NOISE** adds air. On **FILTER**, lower **K1 CUTOFF** until the chord sits behind your voice. **K2 RESO** brings out the edge, **K3 DRIVE** roughens it and **K4 KEY TRK** lets the brightness follow your hand up the keyboard.

### VA

> **Scene.** Play a high answer to your lead with the same finger.

**OSC 1 … OSC 4**

![CoralFlower oscillator with wave, shape, level and pitch](../img/tone-va.png)

**MIX**

![Sync, ring modulation, detune and spread](../img/tone-va4.png)

**CoralFlower VA** is a virtual analog synth. Each of four oscillator pages has its own **K1 WAVE**, **K2** wave detail, **K3 LEVEL** and **K4 PITCH**. The second control changes with the wave.

1. Keep OSC 1. On **OSC 2** choose SAW, set pitch to **+12 st** and bring the level up from zero. Hear the same note an octave higher. Turn that level back down to check.
2. On **MIX**, try **K3 DETUNE** for movement. **K4 SPREAD** separates the left and right filter cutoffs. Try headphones with the filter partly closed. **K1 SYNC** restarts oscillator 2 with oscillator 1. **K2 RING** combines 4 and 3 for metallic tones. Try that last one with both 3 and 4 sounding.

### Trio

> **Scene.** Can one finger play C and G? Watch the middle line.

**OSC · Unison**

![Three parallel saw waves](../img/tone-trio.png)

**OSC · A fifth above**

![The middle wave repeats faster at plus seven semitones](../img/tone-triochange.png)

This engine takes its three oscillators from the style of early home computer sound chips. Leave **K1 WAVE** at **SAW3**. Turn **K2 OSC 2** from 0 to **+7 st**. Play C4, then D4. The extra pitch moves from G to A. **K3** tunes oscillator 3. **K4** detunes the pair in opposite directions.

[Hear the middle oscillator move up a fifth and back (6 s WAV)](https://github.com/ekhve/Doinua/blob/f59128f7b3a0afdd9a8a9ef78c3e1099bfa53652/docs/labs/manual-listening/fifth.wav)

![Trio TONE with low-pass mode selected](../img/tone-trio1.png)

On **TONE**, **K1** chooses the filter mode. Sweep **K2 CUTOFF** slowly and add a touch of **K3 RESO**. **K4 PW** changes pulse width when the wave set uses pulses.

### Phase

> **Scene.** Turn a round note into a bright strike that settles down.

**PHASE**

![A smooth wave with shape at zero](../img/tone-phase.png)

**LINE**

![Second line, sub and fold controls](../img/tone-phase1.png)

**Phase distortion** bends the way a wave plays through each cycle. On **PHASE**, leave **K1 WAVE** on SAW and turn **K3 SHAPE** slowly. Hear the extra brightness appear. Bring shape back down, then increase **K4 ENV AMT**. On **A.ENV** try a quick attack, short decay and low sustain. Play separated notes like a little mallet part.

**K2 WAVE 2** alternates a second shape with the first. On **LINE**, **K1** detunes another layer and **K2** mixes it or combines it by ring modulation. Try **K3 SUB** for a lower octave or **K4 FOLD** for a sharper, more complex tone.

### Organ Wheel

> **Scene.** Leave a hole for the singer. Put a short chord on beats two and four.

**BARS**

![The blue bars show the organ registration](../img/tone-organ.png)

**TONE**

![Percussion, key click, drive and rotor](../img/tone-organ1.png)

A tonewheel organ builds a note by adding nine sine tones. **K1 BARS** chooses a combination, called a registration. Hold C4 and E4. Compare two registrations, then use **K2 SUB**, **K3 BODY** and **K4 TOP** to balance the low, middle and high parts. If the bass already fills the low end, try less SUB.

On **TONE**, raise **K2 CLICK** and tap the chord instead of holding it. **K1 PERC** adds a pitched attack. **K3 DRIVE** gives it grit. Turn **K4 ROTOR** on, hold the chord and listen for the rotating speaker effect.

### Lo-Fi

> **Scene.** Make the last note of a phrase fall like an arcade sound.

**CHIP**

![Four-bit chip with a pulse wave](../img/tone-lofi.png)

**MOTION**

![Four ways to move a chip sound](../img/tone-lofi1.png)

**K1 CHIP** selects the chip behaviour. With **K2 WAVE** on PLS, **K3 DUTY** changes the width of the pulse. Try a narrow, nasal sound. **K4 CRUSH** makes it grainier. The labels can change with the chip and wave.

![A falling line at the left of the MOTION page with sweep at 28 percent](../img/tone-lofi1change.png)

On **MOTION**, tap C4 three times. Raise **K1 SWEEP** to about **28%** and repeat. Each note now bends down as it starts. Compare **K2 VIBRATO**, which keeps moving while you hold. **K3 ARP** cycles pitches and **K4 TONE** changes brightness.

[Hear the downward sweep appear and disappear (6 s WAV)](https://github.com/ekhve/Doinua/blob/f59128f7b3a0afdd9a8a9ef78c3e1099bfa53652/docs/labs/manual-listening/sweep.wav)

### Noise

> **Scene.** Make a hat pattern with one key on a spare melody track.

**SOURCE**

![Filtered noise with a frequency peak](../img/tone-noise.png)

**MOVE**

![Key tracking, density, drift and crush](../img/tone-noise1.png)

Start quietly. **K1 MODE** picks the noise source. On ANLG, adjust **K2 COLOR**, raise **K3 FREQ** for a brighter hiss and try a little **K4 RESO** to pick out a narrow band. On **A.ENV**, use a fast attack, short decay, zero sustain and short release. Tap C4 between kick and snare.

On **MOVE**, **K1** makes the filter follow the keys. Try DUST on SOURCE, then turn **K2 DENSITY** up on MOVE to go from occasional ticks to a shower of them. **K3 DRIFT** adds movement and **K4 CRUSH** adds digital grit.

### Juno

> **Scene.** Give a thin chord a floor, then let it spread out.

**DCO**

![Juno saw wave on the DCO page](../img/tone-juno.png)

**SUB**

![The SUB page before adding the lower octave](../img/tone-juno1.png)

The **Juno-106** design uses one digitally controlled oscillator per note. **K1 RANGE** selects the octave. For a moving sound choose a pulse with **K2 WAVE**, set **K4 PWM BY** to LFO and raise **K3 PWM**. The width of the pulse now changes on its own.

![Adding SUB changes the repeating pattern at 57 percent](../img/tone-juno1change.png)

Return to SAW. On **SUB**, raise **K1** to about halfway and listen for the lower octave. **K2** adds noise. If the bass feels crowded, raise **K3 HPF** to trim lows. Compare **K4 CHORUS** off and on with a held chord. **ENV** opens one shared envelope. Whether the volume follows it depends on the preset’s amplifier mode.

### OberVave

> **Scene.** Make a brass stab shimmer without playing a second key.

**OSC 1**

![First saw at 71 percent](../img/tone-ober.png)

**OSC 2**

![The second oscillator starts switched off](../img/tone-ober1.png)

This two-oscillator analog-style synth gives each wave its own page. Leave **OSC 1** as it is. On **OSC 2**, choose **SAW** with **K1** and bring **K3 LEVEL** near the first oscillator’s level. Keep **K4 SEMI** at 0. **K2 PW** shapes a pulse wave. On the first page **K4** adds noise instead of tuning the wave.

![SYNC with FINE at zero ready to detune the second wave](../img/tone-ober2.png)

Turn **SELECT** to **SYNC**. Leave sync and cross-modulation off. Raise **K4 FINE** to about **+8 ct** and hold C4. Listen for the two pitches beating. Return it to zero. Now try your favourite setting on short chords. **K1 SYNC** ties the cycles together, **K2 XMOD** lets one oscillator modulate the other and **K3 ENV→OSC2** moves the second pitch with the envelope.

### Grain

> **Scene.** Freeze a moment inside a piano note. Move from the hammer strike to the soft sound after it.

**GRAIN**

![Window over the felt piano and overlapping grains below](../img/tone-grain.png)

**MOTION**

![Scan, scatter, detune and shimmer](../img/tone-grain1.png)

**Granular synthesis** overlaps tiny pieces of a recording. Choose **FELT PIANO** on **SAMPLE**. On **GRAIN**, hold C4 and move **K1 POSITION** from the start towards the middle. Compare **K2 SIZE** at 30 and 180 ms. **K3 DENSITY** changes how many pieces start each second. **K4 SHAPE** changes how sharply each starts.

On **MOTION**, try **K1 SCAN** to move through the sample or **K2 SCATTER** to pick nearby places at random. **K3 DETUNE** varies each grain’s pitch slightly. **K4 SHIMMER** sends some up an octave. [Use a recording of your own](ref-sound-browser.md#play-a-slice-from-my-kit).

---

[Doinua Studio · Chapters](README.md)   ·   [← Previous](06-edit.md)   ·   [Next →](ref-getting-around.md)
