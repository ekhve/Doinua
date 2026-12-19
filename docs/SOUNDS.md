# fm1-scales — The sound list

The sounds the owner picked from the sound audition (1,001 sounds of ten FM-1 firmwares, recorded by each firmware's own
code playing the same phrases; the owner's first round, 2026-11-17: 167 picks). They are what the port stories (ST-67..ST-76)
bring in, grouped by the story that brings each. The owner may drop sounds later; a sound not on this list does not ship.
Sound data from Sequential's Prophet-5 and Casio's CZ-1 banks is copied as Melodee does, with the risk accepted (#100,
D-069). Everything else is GPL-3.0 (the firmwares' own sounds) or CC0 (samples).

| Story | Sounds |
|---|---|
| Engines we have: presets (ST-67) | 23 |
| fmini-1's Minimoog engine (ST-70) | 66 |
| The Prophet engine (ST-71) | 32 |
| The OberVave engine (ST-72) | 19 |
| The VA engine (ST-73) | 9 |
| The VOICE engine (ST-74) | 4 |
| Sampled drums (ST-75) | 2 |
| Our own designs, after the originals (ST-76) | 12 |

## Matching a sound you send (#170)

`tools/match_sound.py RECORDING.wav --note C4 --hold 1.2` renders every sound of the Sound Browser with the host simulator
(the FM-1's own code), the note held as long as in the recording, and ranks them by how close they are: the spectrum over
time in 40 bands and the loudness envelope, after the onset, the level taken out, noise 50 dB under the peak ignored. It
writes `work/match/ranking.md` (the closest five and the best of each engine) and `work/match/ab.wav` (the recording, a
pause, then the best). The owner decides by ear. `--selftest NAME` checks the tool on our own render of NAME: it must rank
first. This is the first step of #170; searching the chosen preset's own Sound Edit parameters comes next.

## Engines we have: presets (ST-67)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| 808 BOOM | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| 808 SLIDE | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| ACID 303 | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| CZ BASS | Bass | Synthesthetic | PHASE | GPL-3.0 |
| MONO BASS | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| SUB BASS | Bass | GHOULBOX | ANALOG | GPL-3.0 |
| SUB BASS | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| WOBBLE | Bass | Synthesthetic | ANALOG | GPL-3.0 |
| ANALOG BRASS | Brass & winds | Tessera | TRIO | GPL-3.0 |
| 8BIT ARP | Chip | Synthesthetic | LOFI | GPL-3.0 |
| ARP 8BIT | Chip | Ours | Lo-fi | GPL-3.0 |
| GAME LEAD | Chip | Synthesthetic | LOFI | GPL-3.0 |
| NES BASS | Chip | Synthesthetic | LOFI | GPL-3.0 |
| Dusty | Drums | Ours | Drums | GPL-3.0 |
| USER | Drums | Ours | Drums | the owner's, CC0 |
| FIFTH DRONE | Effects & drones | Tessera | TRIO | GPL-3.0 |
| WIND | Effects & drones | GHOULBOX | ANALOG | GPL-3.0 |
| G-FUNK LD | Lead | Synthesthetic | ANALOG | GPL-3.0 |
| HOOVER | Lead | Synthesthetic | TRIO | GPL-3.0 |
| FULL ORGAN | Organ | Ours | Organ wheel | GPL-3.0 |
| CZ STRING | Pad | Synthesthetic | PHASE | GPL-3.0 |
| STRINGS | Pad | Ours | Analog | GPL-3.0 |
| TRAP PLUCK | Pluck, bell & arp | Synthesthetic | ANALOG | GPL-3.0 |

## fmini-1's Minimoog engine (ST-70)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| GROWL | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MINI BASS | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| OCTAVE PUMP | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| RUBBER SUB | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SEQ BASS | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TUBE BASS | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| WOBBLE | Bass | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| BANKS | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| DREAM FLUTE | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| FRENCH HORN | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SAX BRASS | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SAX LEAD | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TIN WHISTLE | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TROMBONE | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TRUMPET | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| WHISTLE | Brass & winds | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| 8-BIT ARP | Chip | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| JET SWEEP | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| RAYGUN | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| RISER | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SIREN | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SPACE DRONE | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SUB DROP | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TELEPHONE | Effects & drones | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| CLAV SOFT | Keys | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| E.PIANO | Keys | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| HARPSICHORD | Keys | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MALLET KEY | Keys | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| ACID LEAD | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| BIG HOOK | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| EMERSON | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| FUZZ LEAD | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| G-FUNK | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| HONEY LEAD | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MELLOW MAN | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MONO SYNC | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| NUMAN | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| OVERDRIVE | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| PULSE HERO | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SINE SOLO | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TITAN | Lead | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| DREAMER | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| ECLIPSE | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| HAMMOND | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| HARP | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| HEAVEN | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| LUSH STRINGS | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MARIMBA | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MELLOW PULSE | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MIDNIGHT ST | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MOONLIGHT | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| NIGHT SWIM | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| NORTHERN SKY | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| PIZZICATO | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| PULSE PAD | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SAW WALL | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SOLINA | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SUNRISE | Pad | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| BELL LEAD | Pluck, bell & arp | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| CHIME BOX | Pluck, bell & arp | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| I FEEL ARP | Pluck, bell & arp | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| PLUCK ARP | Pluck, bell & arp | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| TICK PLK | Pluck, bell & arp | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| ALIEN CHOIR | Strings & voices | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| MELLOTRON | Strings & voices | fmini-1 | FMini (Minimoog) | GPL-3.0 |
| SOLO VIOLIN | Strings & voices | fmini-1 | FMini (Minimoog) | GPL-3.0 |

## The Prophet engine (ST-71)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| Bass Face | Bass | Melodee | Prophet | Sequential's (copied, #100) |
| BASS IN FIFTHS | Bass | Melodee | Prophet | Sequential's (copied, #100) |
| Bassment | Bass | Melodee | Prophet | Sequential's (copied, #100) |
| Regal Movement | Brass & winds | Melodee | Prophet | Sequential's (copied, #100) |
| 80s Sci Fi Drop | Effects & drones | Melodee | Prophet | Sequential's (copied, #100) |
| DRONE | Effects & drones | Tessera | ORACLE | GPL-3.0 |
| Riser Chord | Effects & drones | Melodee | Prophet | Sequential's (copied, #100) |
| RUMBLE | Effects & drones | Tessera | ORACLE | GPL-3.0 |
| Forever Keys | Keys | Melodee | Prophet | Sequential's (copied, #100) |
| KEYS | Keys | Tessera | ORACLE | GPL-3.0 |
| No Whining | Lead | Melodee | Prophet | Sequential's (copied, #100) |
| SYNC II | Lead | Melodee | Prophet | Sequential's (copied, #100) |
| Sync Swellpad | Lead | Melodee | Prophet | Sequential's (copied, #100) |
| UNISON GLIDE W RES | Lead | Melodee | Prophet | Sequential's (copied, #100) |
| Velocipeed | Lead | Melodee | Prophet | Sequential's (copied, #100) |
| Born in the 80's | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Celtic Moon | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| ChorusLayer | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Duotone | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Fantastic Five | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| GLASS PAD | Pad | Tessera | ORACLE | GPL-3.0 |
| House Mover | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| It's a Prophet 5 | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Midnight PWM | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Nice n Smooth | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| OCTAVE SAWTEETH | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Poly McFat | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| Ripples | Pad | Melodee | Prophet | Sequential's (copied, #100) |
| WARM PAD | Pad | Tessera | ORACLE | GPL-3.0 |
| Punchy Bells | Pluck, bell & arp | Melodee | Prophet | Sequential's (copied, #100) |
| RANDOM ARPEGGIATOR | Pluck, bell & arp | Melodee | Prophet | Sequential's (copied, #100) |
| Sparkle Ponies | Pluck, bell & arp | Melodee | Prophet | Sequential's (copied, #100) |

## The OberVave engine (ST-72)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| POLY BRASS | Brass & winds | OberVave | OberVave | GPL-3.0 |
| HIHAT | Drums | OberVave | OberVave | GPL-3.0 |
| DRONE UNI | Effects & drones | OberVave | OberVave | GPL-3.0 |
| SLOW SWEEP | Effects & drones | OberVave | OberVave | GPL-3.0 |
| SWEEP PAD | Effects & drones | OberVave | OberVave | GPL-3.0 |
| WIND RISE | Effects & drones | OberVave | OberVave | GPL-3.0 |
| SCREAM LD | Lead | OberVave | OberVave | GPL-3.0 |
| SOLO LEAD | Lead | OberVave | OberVave | GPL-3.0 |
| SYNC LEAD | Lead | OberVave | OberVave | GPL-3.0 |
| UNISON LD | Lead | OberVave | OberVave | GPL-3.0 |
| DARK PAD | Pad | OberVave | OberVave | GPL-3.0 |
| NEON PAD | Pad | OberVave | OberVave | GPL-3.0 |
| NIGHTDRIVE | Pad | OberVave | OberVave | GPL-3.0 |
| VINTAGE PD | Pad | OberVave | OberVave | GPL-3.0 |
| ARP CHORD | Pluck, bell & arp | OberVave | OberVave | GPL-3.0 |
| DARK ARP | Pluck, bell & arp | OberVave | OberVave | GPL-3.0 |
| DREAM ARP | Pluck, bell & arp | OberVave | OberVave | GPL-3.0 |
| GLASS ARP | Pluck, bell & arp | OberVave | OberVave | GPL-3.0 |
| SHADOW ARP | Pluck, bell & arp | OberVave | OberVave | GPL-3.0 |

## The VA engine (ST-73)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| PUNCH BASS | Bass | CoralFlower | VA (bass) | GPL-3.0 |
| SYNTH BRASS | Brass & winds | CoralFlower | VA | GPL-3.0 |
| CLOUD PAD | Pad | CoralFlower | VA | GPL-3.0 |
| HAZE | Pad | CoralFlower | VA | GPL-3.0 |
| LUSH PAD | Pad | CoralFlower | VA | GPL-3.0 |
| SHIMMER | Pad | CoralFlower | VA | GPL-3.0 |
| SLOW STRINGS | Pad | CoralFlower | VA | GPL-3.0 |
| WARM PAD | Pad | CoralFlower | VA | GPL-3.0 |
| ENSEMBLE STR | Strings & voices | CoralFlower | VA | GPL-3.0 |

## The VOICE engine (ST-74)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| LOW DRONE | Effects & drones | GHOULBOX | VOICE | GPL-3.0 |
| TALKBOX | Lead | Synthesthetic | VOICE | GPL-3.0 |
| SOUL OOH | Pad | Synthesthetic | VOICE | GPL-3.0 |
| VOX PAD | Pad | Synthesthetic | VOICE | GPL-3.0 |

## Sampled drums (ST-75)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| 808 KIT | Drums | Melodee | Drums | GPL-3.0 |
| KIT 80 | Drums | Felucca | Drums | CC0 |

## Our own designs, after the originals (ST-76)

| Sound | Category | From | Engine there | Licence |
|---|---|---|---|---|
| ARP BASS | Bass | Melodee | SID | GPL-3.0 |
| BASS | Bass | ChoralRoot | FM TONE | GPL-3.0 |
| DIRTY BASS | Bass | Melodee | SID | GPL-3.0 |
| WOBBLE | Bass | ChoralRoot | FM TONE | GPL-3.0 |
| BRASS 2 | Brass & winds | Melodee | CZ-1 | Casio's (copied, #100) |
| EP | Keys | ChoralRoot | FM TONE | GPL-3.0 |
| SQUARE LEAD | Lead | ChoralRoot | FM TONE | GPL-3.0 |
| SYNC LEAD | Lead | Melodee | FM6 | GPL-3.0 |
| CLOUD PAD | Pad | ChoralRoot | GRAIN | GPL-3.0 |
| SOFT PAD | Pad | Tessera | FM6 | GPL-3.0 |
| RIN | Pluck, bell & arp | Tessera | FM6 | GPL-3.0 |
| STR CLOUD | Strings & voices | Synthesthetic | GRAIN | GPL-3.0 |
