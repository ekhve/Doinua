# What can Doinua learn from Karma FM-1?

For a hip-hop or soul sketch starting with a bass line, I’d choose Doinua. For arranging a pattern on a computer and recording separate tracks into a DAW, I’d choose Karma. This compares the [Karma 3.2 guide and source][guide] with the [Doinua Studio manual][studio] and this experimental workshop. I haven’t compared the two on hardware or judged their sound by ear.

| What I want to do | What stands out | What I’d take forward |
|---|---|---|
| Turn a bass idea into chords | [Doinua Pads and Shapes][pads] let me follow the bass, try a richer colour, replay the progression out of order and see how to finger it. [Karma GEN][gen] combines harmony with generated parts, including dedicated acid and drum generators. | Keep Doinua’s hands-on path. For a variation, let me keep the rhythm while trying a new voicing. |
| Find a sound for a part I already wrote | [Karma’s piano roll][roll] reports the consequences of importing before committing a pattern. This workshop can already compare a patch with its original and search from an isolated recording. | Try the same MIDI part on several candidates. The [first demo](midi-preview.png) gives a part selector and reports grid changes. A useful next test is a loose beat with and without snapping. |
| Switch between laptop and FM-1 | [Karma’s editor][editor] follows hardware knob turns and has a sequencer and drum grid. Its [backup][backup] covers projects and user sounds. Doinua’s [USER workflow](../../USB-PRESETS.md) covers individual patches. | Start with a read-only indication of the active device sound. Preserve an unsaved browser edit if someone changes patches on hardware. Check protocol support first. |
| Finish a beat in a DAW | [Karma STEMS][stems] sends four dry mono tracks, plus stereo effects and computer audio over an eight-channel USB interface. Doinua Studio documents stereo USB and lets me sample, [scratch and vocode][fx] on the box. | Prioritize a MIDI file export for editable parts. Multichannel audio needs its own USB bandwidth, CPU and host compatibility tests. |
| Explore Basque instruments | Karma’s [BLOW implementation notes][reed] describe filtered noise and a tuned reed pipe above two-thirds of the control, one note at a time. | For [the Basque story](https://github.com/ekhve/Doinua/issues/403), listen to one pipe against two independently tuned pipes for Alboka. Keep a separate detuned free-reed pair with a fast attack for Trikitixa. Measure flash and CPU before picking an engine. |
| Play without reading the small display | Karma documents a [screen reader bridge][reader] over USB. | Check whether Doinua can expose page, parameter and value changes as text. Start by testing the workshop with keyboard and speech. |

The most useful editor test is simple. Load a short bass part, compare two sounds at the same tempo, turn down the cutoff, then alternate **Play edit** and **Play original**. The musical phrase should stay put. Saving a sound should leave the MIDI file behind.

[guide]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md
[studio]: ../../MANUAL-STUDIO.md
[pads]: ../../manual/ref-chord-play.md
[fx]: ../../manual/ref-sing-scratch.md
[gen]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L464-L482
[roll]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L1190-L1196
[editor]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L1159-L1177
[backup]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L1228-L1233
[stems]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L1049-L1060
[reader]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/GUIDE.md#L1200-L1206
[reed]: https://github.com/eatyourgreensstudio-dotcom/karma-fm1/blob/0856dd05ab9a3ea094134bf2ab6a6f3d29221da7/firmware/src/eng_phys.c#L37-L40
