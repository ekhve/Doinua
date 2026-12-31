<!-- Generated from ../ref-midi.md -->
[Doinua Studio · Chapters](README.md)   ·   [← Previous](ref-getting-around.md)   ·   [Next →](ref-drums.md)

## With other gear (MIDI)

The FM-1 talks MIDI over USB (in and out) and on its TRS jack (in only: the jack can't send).

| Comes in | Does |
|---|---|
| Notes | Each track's channel (GLO, SCL to MIDI): at first 1 the chords, 2 the bass, 3 the melody, 10 the drums. On CHORDS · PLAY they are named |
| **Start / Continue / Stop** | Play the song from the top, play on from where it stopped, stop it. While the other gear's clock runs, the song follows it exactly, and the top line shows its tempo. PLAY on the FM-1 takes the lead back |
| **Pitch bend** | Two semitones up or down, on the channel's track |
| **Mod wheel** | A vibrato, up to half a semitone |
| **Sustain pedal** | Notes keep sounding after you let go, until the pedal lifts |
| **All notes off** | Silence on that track (reset controllers puts bend, vibrato and pedal back) |

| Goes out (USB) | When |
|---|---|
| Notes | What you play, on the track's channel (the drums on 10) |
| **Start, clock, Stop** | PLAY sends Start and then the clock at the song's tempo (24 a beat), so a computer or a drum machine follows; stopping sends Stop |

### MY KIT from a computer

A web page on the computer (or a phone with a Web MIDI browser) can send a kit into MY KIT 1 or MY KIT 2 over the
USB cable. The FM-1 asks first: **Load MY KIT 1?** with how long the sounds are. **HOME** says yes; any other button
or key says no, and nothing changes. After the yes a bar shows the load (keep the cable in); at the end the card
says **MY KIT 1 loaded** and how many sounds, and the keys play them.

If the cable comes out or the computer stops for 5 seconds, the card says **Load stopped: MY KIT 1 is empty**: the kit
has no sounds of its own until it is loaded again (never half a kit). A press puts the card away. The other MY KIT,
the SAMPLE take and your song are never touched; the computer can read all three slots to keep a copy. How it works:
[SAMPLES-USB.md](../../SAMPLES-USB.md).

---

[Doinua Studio · Chapters](README.md)   ·   [← Previous](ref-getting-around.md)   ·   [Next →](ref-drums.md)
