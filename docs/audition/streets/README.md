# STREETS 1.0 (DanZai): the study and the audition

Studied 2027-01-01 for the owner, from its [manual](https://danzaimusic.com/firmware/streets/readme/) and its
[browser version](https://danzaimusic.com/firmware/streets/play/). The audition: [STREETS audition](https://claude.ai/artifact/PLaKRajWkjFk6LxF8gJ4Ke)
(private to the owner), 222 clips: 30 basses, 42 keys, 50 leads, 37 strings, 42 drum kits, 16 crate bands, 5 cuts.

## What we may use

STREETS is closed source, "All rights reserved", built on fm1-base (MPL-2.0). We copy no code, presets or sound, and no
clip of it is in this repository. Ideas are free to rebuild; a sound the owner keeps is made again on our engines by ear.
Its recordings are credited to VSCO 2, VCSL, Virtuosity Drums, Karoryfer and Sonic Pi (CC0), jRhodes3d (CC BY 4.0) and
the Salamander Grand (CC BY 3.0). We take recordings from the original libraries only. Checked on their own pages or the
SFZ instruments list, 2027-01-01: VCSL, VSCO 2 CE and Karoryfer's free libraries CC0, Salamander CC BY 3.0, and
**jRhodes3d CC BY-NC 4.0**, not what STREETS credits: not usable in our GPL-3.0 firmware unless its author says otherwise.
Virtuosity Drums and Sonic Pi are not checked.

## The owner's picks (2027-01-01)

Keep, recordings (#485): Dust Finger, Bass Guitar, Concert Piano, Old Upright, Rhodes 77, Real Vibes.
Keep, made again on our engines (#486): 808 Dirt, FM Keys, Plugg Pluck, Pizz, Go Dumb, Whistle, Theremin, Bells, Ooh Vox.
Skip: Sub, 808 Short, 45 Bass, Mobb Piano, Drive Piano, Talk Box. The rest was left unmarked.

Ideas below: **yes** 1 (#481), 4 (#482), 5 (#483), 9 (#485, and instruments switched on or off per device, #484), 12 (#487);
**maybe** 3, 10, 11 (on the board under Later); **no** 2, 6, 7, 8.

## Ideas, against Doinua today

| # | In STREETS | Doinua today | Size (estimate) |
|---|---|---|---|
| 1 | The first hit starts the take | REC, then PLAY; a note up to an 8th early is caught (R-680) | S |
| 2 | Each song line has a way out (fill, drums drop, stop, tape stop, echo, spinback) and tracks that sit out | SONG blocks: repeats, move, sequence | M |
| 3 | 44 finished songs to take apart | A new song is empty | M |
| 4 | Drum rolls on keys: 1/8 to 1/64, flam, ruff, rising, falling | ARP repeats a held drum, groove shapes | S |
| 5 | Borrow one track's part from another song, moved into the key | Copy a whole sequence (#240) | M |
| 6 | MIC POCKET: one knob makes room for a voice | EQ on sampled keys only (#132) | S-M |
| 7 | A record written and played in the song's key and tempo, to chop | USB sampling, resample, CHOP, SHUFFLE | M |
| 8 | Passes as a list of layers, each on/off and with its own grid | Undo, four passes back | L |
| 9 | Sampled instruments from free libraries | Waiting for sources: #169, #404, #467, #285 | M |
| 10 | Hits that play sometimes or every second time; rolls in a step | Chance and repeats planned (#368) | M |
| 11 | Ten USB audio channels | Stereo both ways | L |
| 12 | The same firmware in a web page | On the board, Later | M |

Already in Doinua: undo and redo, quantise afterwards with strength, swing and drunk feels, punch-ins (GLITCH), DUCK,
scratching, sampling, count-in, one-finger chords.

## Recording it again

Tape 6 (Concrete), 96 BPM; DRUNK, DUST, KNOCK, SAMPLER, GLUE, TAPE, PUMP and WOW at 0; each preset keeps its own sends.
The phrases are `tools/audition/phrases.py`; the names in `names.json` were read from the screens (`*` = a recording).

```
mkdir -p work/streets && cd work/streets
curl -sLo play.html https://danzaimusic.com/firmware/streets/play/
node ../../tools/audition/streets/extract.mjs play.html
python3 -c "import sys,json;sys.path.insert(0,'../../tools/audition');import phrases as p;json.dump({'bass':p.bass(),'std':p.std(),'lead':p.lead()},open('ph.json','w'))"
node ../../tools/audition/streets/rec.mjs bass      # and keys, lead, strings, drums: wav/*.wav, rec_bass.png
node ../../tools/audition/streets/crate.mjs
```
