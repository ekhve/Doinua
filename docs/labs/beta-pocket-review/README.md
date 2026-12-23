# Pocket music for the 0.5 beta

These examples come from Studio at 90 BPM in C major. Open a WAV and use **View raw** or **Download** if GitHub doesn’t play it inline. The player in the HTML labs uses simplified sounds. The recordings here use the firmware’s host audio engine.

## Listen first

* Compare [Root](Root.wav) with [Smooth](Smooth.wav). Both play Lift on F4 G4 A4 B4 and repeat the G chord. In Smooth, the top B of G stays below the next C.
* [Bass line](Follow2.wav) gives Dm then Dm7. [Melody](Follow3.wav) gives C then Am7 under the same E.
* Play the same verse and queue the energetic chorus in [Trance](Trance.wav), [Ambient](Ambient.wav), [Disco](Disco.wav), [House](DeepHouse.wav), [E-Funk](Electrofunk.wav) and [Chill](Chill.wav).
* Compare [Hat Lift on F♯3](HatLift.wav) with [the same accents on C E G](Pluck.wav). The other five use [snare](BrushSnare.wav), [open hat](RideBell.wav), [tom](CongaTalk.wav), [rim](RimSkip.wav) and [shaker](ShakerAir.wav). These are quiet isolated drum hits at their in-song level.

## Proposed acceptance

1. On CHORDS PLAY in Pads, K3 shall offer Smooth after Wide. Within one pad row, chord notes shall fit the same tonic-based octave. AGAIN shall repeat the same notes.
2. With Pads following a recorded bass or melody, SELECT right shall request a diatonic seventh and left shall restore the original harmony. NEXT shall play the choice. Letter pads shall retain their existing function. AUTO K4 shall offer independent Bass 7 and Mel 7 choices.
3. AUTO K1 shall append Trance, Ambient, Disco, House, E-Funk and Chill. Each shall use the existing part keys and bar transitions.
4. ARP SELECT shall offer Hat Lift, Brush Snare, Ride Bell, Conga Talk, Rim Skip and Shaker Air on all tracks at positions 23–28. Existing DRUMS patterns shall retain their stored IDs and leftward shortcuts. STEPS and FEEL controls shall stay unchanged.

## Scenarios and screens

Each pair shows the interactive lab at left and the device emulator at right. The device uses its own fonts and spacing. The two Trap Burst frames are the only changed existing references. Three steps left still finds it. The counter changes from 26 of 28 to 32 of 34.

### Pocket Smooth

Given Lift in C major, when I set K3 to Smooth and play G4 after F4, then Em7 sounds in the same octave as Dm7.

![Lab](Smooth-4000-lab.png) ![Device](Smooth-4000.png)

### Pocket Follow2

Given a recorded D bass, when I play NEXT before and after turning SELECT right, then I hear Dm followed by Dm7.

![Lab](Follow2-6900-lab.png) ![Device](Follow2-6900.png)

![Lab](Follow2-7660-lab.png) ![Device](Follow2-7660.png)

### Pocket Follow3

Given a recorded E melody, when I play NEXT before and after turning SELECT right, then I hear C followed by Am7.

![Lab](Follow3-6900-lab.png) ![Device](Follow3-6900.png)

![Lab](Follow3-7660-lab.png) ![Device](Follow3-7660.png)

### Pocket Auto7

Given AUTO playing a verse without recorded guide notes, when I turn K4 to Bass 7 then Mel 7, then the card names each choice and the tonic sounds.

![Lab](Auto7-1800-lab.png) ![Device](Auto7-1800.png)

![Lab](Auto7-3450-lab.png) ![Device](Auto7-3450.png)

### Pocket Trance

Given AUTO in Trance, when I play G3, then the verse starts on Am(add9).

![Lab](Trance-1800-lab.png) ![Device](Trance-1800.png)

### Pocket Ambient

Given AUTO in Ambient, when I play G3, then the verse starts on Csus2.

![Lab](Ambient-1800-lab.png) ![Device](Ambient-1800.png)

### Pocket HatLift

Given DRUMS with Hat Lift at 1/16, when I hold F♯3, then the menu shows 23 of 34 and ten attacks sound between 1.8 and 4.6 seconds in the test.

![Lab](HatLift-2100-lab.png) ![Device](HatLift-2100.png)

![Lab](HatLift-4100-lab.png) ![Device](HatLift-4100.png)

### Pocket Pluck

Given MELODY with Hat Lift, when I hold C E G, then the menu shows 23 of 28 and the notes cycle with the same timing and accents as the closed hat.

![Lab](Pluck-2100-lab.png) ![Device](Pluck-2100.png)

![Lab](Pluck-4100-lab.png) ![Device](Pluck-4100.png)

### Trap Burst

Existing Trap Burst regression. Both rolls, the downbeat and the silence after release must still pass.

![Lab](companion_arp_trap_burst-1900-lab.png) ![Device](companion_arp_trap_burst-1900.png)

[Previous approved screen](companion_arp_trap_burst-1900-before.png)

![Lab](companion_arp_trap_burst-3600-lab.png) ![Device](companion_arp_trap_burst-3600.png)

[Previous approved screen](companion_arp_trap_burst-3600-before.png)

## Learn headers

Learn omits the track number. All nine chord captures match Studio pixel for pixel. These are the four ARP frames with the shorter header, paired with the same lab states.

![Lab](HatLift-2100-lab.png) ![Learn](HatLift-2100-learn.png)

![Lab](HatLift-4100-lab.png) ![Learn](HatLift-4100-learn.png)

![Lab](Pluck-2100-lab.png) ![Learn](Pluck-2100-learn.png)

![Lab](Pluck-4100-lab.png) ![Learn](Pluck-4100-learn.png)
