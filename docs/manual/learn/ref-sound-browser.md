<!-- Generated from ../ref-sound-browser.md -->
[Doinua Learn · Chapters](README.md)   ·   [← Previous](ref-seq-steps.md)   ·   [Next →](ref-arp.md)

## Choosing a sound: the Sound Browser

Turn **PRESETS** on a track's page: the list of sounds opens over the page, on the track's group (CHORDS on Keys, BASS on
Bass, MELODY on Lead). PRESETS goes through the sounds one at a time, and on into the next group at the end of one.
While the list shows, **K1** jumps a whole group (K1 GROUP), back to the sound you were on in it. Play the keys to hear a
sound: the list stays open while a key is held, and closes by itself 2 seconds after you stop turning or playing (or
press HOME). For a blank starting point, choose **INIT**. [Compare the engines](07-engines.md#which-engine-should-i-try) to find one that suits your part. The DRUMS track's PRESETS still chooses its kit.

The browser shows group names in uppercase and factory preset names in title case. Acronyms such as VA, FM and ARP
stay uppercase. USER names appear as saved.
Save As starts with the displayed name, including its capitalization. The name editor supports uppercase and lowercase letters.

**Clean Punch**, near the end of Bass, is an original dry mono preset with a sine sub and a short glide between
overlapping notes.

**Sub Bass** and **Bass Guitar** come near the end of the Bass group. Sub Bass is a clean sine sub with its octave and twelfth, so the
line still reads on a small speaker; overlapping notes stay one note. Bass Guitar is a plucked electric bass that fades
like a string. Both follow r10.groove's SUB and BASS at their defaults. **Moog Bass** follows: a fat, dark synth
bass made to sound like a Moog, which keeps its weight on the lowest notes.

**Trap 808** ends the Bass group: the long, distorted 808 bass under a trap beat; its notes slide into each other.
Its drums are the **TRAP** kit on the drum track (PRESETS, after USER): a heavy 808 kick on F3, a bright snare and
clap, hats, and a log drum on the three tom keys C4, D4 and E4, three close notes for a log drum figure.

### Starting a sound from scratch

Open **PRESETS** on a synth track and use **K1** to go to **INIT**. Each available pitched engine has an Init sound.
Turn **PRESETS** to choose an engine, press **HOME** to close the browser, then press **EDIT** to shape the sound.
Basic starts with a sine. Mini and VA start with a single saw and an open filter. Reselect the Init sound
to get its initial settings back.

### Saving an edited preset

1. Open **EDIT** on a pitched Producer track and adjust the sound. Press **SAVE** to open the preset options.
2. Use **SELECT** to choose **Save As**, then press **SAVE**. Turn **SELECT** to move through the name and **K1** to change the current character. Names can use up to 12 characters. Press **SAVE** to keep it or **HOME** to cancel.
3. Wait for **Preset saved** before switching off. Press **PLAY** to stop playback if storage is waiting for the sound to go quiet.
4. Turn **PRESETS** to open the Sound Browser. Use **K1** to reach **USER** and **PRESETS** to select your sound. Press **SAVE** from Sound Edit on a user preset to choose **Overwrite**, **Save As**, or **Cancel**. **Cancel** is selected when the options open.

The preset keeps the edited sound, its track sends and DIRT settings. Shared chorus, delay and room settings belong to the song. Live performance effects stay temporary.

### Effects

Every sound brings its own effects, as it was made: its chorus, its echo and its reverb (and some a little drive), so
it sounds like it did in the audition. The echo and the reverb ring on a moment after you let go.

On a Producer sound track, tap **FX** to step through PERFORM, DELAY, REVERB and DIRT. Hold **FX** to return to
PERFORM and press **HOME** to return to playing. On PERFORM, **SELECT** changes the X/Y pair and **K3/K4** move
its two controls. For WOBBLE, **K3** sets the cutoff sweep speed and **K4** sets its depth. Turn depth to zero to
bypass the sweep. The sweep is temporary and applies to the selected track. In **DUB**, **K3** adds echo and **K4** changes
its delay time. Turning K4 while the echo sounds bends its pitch continuously.

| FX page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| PERFORM | BEND | MOD | X | Y |
| DELAY | TIME | FEEDBACK | SEND | TONE |
| REVERB | SIZE | SEND | DAMP | PRE-DELAY |
| DIRT | DRIVE | CRUSH | TONE | MIX |

DELAY and REVERB sends apply to the selected track. Their other controls shape the shared effects. DIRT shapes
the selected track. Zero MIX bypasses the crush and tone blend. On the FX pages after PERFORM, SELECT moves between pages.

In Studio, a fifth tap opens **GLITCH**: effects locked to the song, on any mix of tracks. **SELECT** switches
its two views. **PATTERN**: the white keys are the 16 steps of a bar; hold steps and turn **SELECT** to give them a
move (cut, repeats and rolls, grain, shuffle, octave, reverse, tape stop, crush, downsample, low-pass, gate, band,
MP3). **K2** turns through named patterns (TURNAROUND, BAR-END FILL, MACHINE GUN ...) and past the last one each click
rolls the dice; OFF plays the song as written. **K4 WHERE** plays the pattern every bar, at the end of each bar, every
second bar or in the turnaround. The pattern keeps playing when you leave the page. **PLAY**: hold white keys for
repeats, riser, tape stop, reverse, scratch, crush, sweeps and more; **K2 LATCH** keeps them on until tapped again.
The first six black keys take tracks in and out; **K3 TRACKS** picks a set.

In Studio, a sixth tap opens **VOCODER**: the track's own synth sings a sample. First put a slice of a take on a MY
KIT key (Sampler, CHOP, PUT). **K1 VOICE** picks that key; play the keys and the synth sings the words on the notes you
play, chords too. **K2 START** picks where the words begin, **K3 PLAY** sings them **ONCE** a note or in a **LOOP**
while the track sounds (a long vocal over the song's chords), **K4 STYLE** sets the tone (CLASSIC, ROBOT, CHOIR,
GIANT, CHIPMUNK, BREATHY, BLEND). **SELECT** shows **TONE**: **FORMANT** makes the voice bigger or smaller, **RELEASE**
blurs the words, **AIR** keeps the sample's own s, t and breath, **DRY VOICE** mixes in the sample itself. One track
sings at a time; for now the song does not keep it after a power cycle.

On a DRUMS track, **FX → SPACE**, **K3** chooses the song's shared reverb type (room, plate, hall or spring).
That choice also affects pitched tracks that send to reverb. The DRUMS **PUNCH** compressor applies to the kit.

### Finding a control in Sound Edit

Tap **EDIT** to open the first page. Tap it again or turn **SELECT** to change pages. Hold **EDIT** and release to return to the first page. **HOME** returns to playing.

| Init sound | First page |
|---|---|
| Basic | VOICE |
| Mini, Analog, Trio | OSC |
| VA | OSC 1 |
| BS2 | OSC MIX |
| Phase, Lo-Fi, Organ Wheel, Noise | PHASE, CHIP, BARS, SOURCE respectively |

On an FMini sound, the four knobs on OSC change the first two waves, oscillator 2 detune and their
balance. On FILTER they change cutoff, resonance, envelope amount and key tracking. The cutoff and resonance
also appear on PERFORM FILTER. **HOME** returns to playing.
On Mini and VA the FILTER bars show the track before shared delay and reverb. On Mini, BS2 and VA you can also use **K3** for cutoff and **K4** for resonance in PERFORM FILTER. On VA and BS2 a negative envelope amount reverses the filter movement. BS2 has eight key tracking steps.

Press **ENV** for F.ENV and again for A.ENV. The four knobs change attack, decay, sustain and release. An FMini
preset's release follows its decay until you turn RELEASE. On that envelope, release then has its own time.
VA has separate **F.ENV** and **A.ENV** pages for its filter and amplifier contours. The four knobs edit ADSR
without changing the original preset's hold stage. Bass Something 2 also has separate **F.ENV** and **A.ENV** pages.
F.ENV changes its native modulation envelope, which can affect other destinations assigned by the preset.


On VOICE, choose POLY, MONO or LEGATO, then set the glide time, when it slides, and the pitch-bend range. Bend defaults
to two semitones. Changing the mode releases the track's currently sounding notes. VOICE is available for Basic, the
shared Felucca engines, FMini and VA. Bass Something 2 has one voice. Set its original glide dial on **VOICE**
with **K2**. The editor displays milliseconds or seconds, and the preset determines when that glide applies.
On **OSC MIX**, K1–K4 set the native levels of oscillator 1, oscillator 2, sub and noise.
**OSC 1** and **OSC 2** each expose wave, octave range, semitone tuning and fine tuning in cents.
Use **SAVE → Save As** to keep edited mode, glide and envelopes in a USER preset.

On FMini, press **LFO** to edit rate, depth, target and wave. Pitch, cutoff and volume are available as targets on
the mono FM-1. At zero depth only the preset's original modulation routes apply.

On FMini's **MOD** page, choose two destinations and their signed amounts. PERFORM MOD and MIDI CC1 apply the
same routes. Bringing MOD to zero returns the sound to its base settings. Reselecting the sound restores the
original vibrato route.


### How many notes at once

The FM-1 plays up to 12 notes at once across all tracks, as long as they fit its processor. Some sounds take more
of it than others. Bass Something 2 plays one note per track: a second key takes over the same voice. An FMini sound plays up to four notes.
 When everything plays at
once and there is no room left, the newest note takes the place of the oldest one (a note that is fading out first,
then a track with two or more notes, the song's before yours); a track never loses its last note. GLO, TRACKS shows the
notes in use and how busy the processor is.

---

[Doinua Learn · Chapters](README.md)   ·   [← Previous](ref-seq-steps.md)   ·   [Next →](ref-arp.md)
