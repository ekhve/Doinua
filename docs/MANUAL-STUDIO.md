# Doinua Studio: the manual

<!-- Built by tools/manual.py from docs/manual/: edit the chapters there, not this file. -->

- **Part 1. Meet Doinua**
  - [What Doinua is](#what-doinua-is)
  - [The ideas in five pictures](#the-ideas-in-five-pictures)
  - [Templates: a job for each track](#templates-a-job-for-each-track)
- **Part 2. Make a song**
  - [Your first song in ten minutes](#your-first-song-in-ten-minutes)
- **Reference (the manual before the rewrite; Parts 3 to 5 replace it)**
  - [Getting around](#getting-around)
  - [Chord play (CHORDS · PLAY): what am I playing?](#chord-play-chords--play-what-am-i-playing)
  - [Chord auto (CHORDS · AUTO): the song's parts](#chord-auto-chords--auto-the-songs-parts)
  - [Chord ideas (CHORDS · IDEAS): play along with a progression](#chord-ideas-chords--ideas-play-along-with-a-progression)
  - [The bass (BASS)](#the-bass-bass)
  - [The melody (MELODY)](#the-melody-melody)
  - [With other gear (MIDI)](#with-other-gear-midi)
  - [The drums (DRUMS)](#the-drums-drums)
  - [Mixer · Hear each part of your loop](#mixer--hear-each-part-of-your-loop)
  - [Vibe · Watch the loop](#vibe--watch-the-loop)
  - [Sing and scratch: VOCODER and SCRATCH (Studio)](#sing-and-scratch-vocoder-and-scratch-studio)
  - [The sequencer: SONG (SEQ)](#the-sequencer-song-seq)
  - [The sequencer: SEQUENCE](#the-sequencer-sequence)
  - [The sequencer: STEPS](#the-sequencer-steps)
  - [Choosing a sound: the Sound Browser](#choosing-a-sound-the-sound-browser)
  - [ARP on every track](#arp-on-every-track)
  - [Your song is kept](#your-song-is-kept)
  - [Installing, and the two flash chips](#installing-and-the-two-flash-chips)

# Part 1. Meet Doinua

## What Doinua is

> **Scene.** Doinua turns the FM-1 into a small band that listens to you. Press one key and you hear a whole chord.
> Play a few notes and it tells you what they are. Then it helps the bass, the tune and the drums fit around them.

![One key plays a whole chord: A4 on the chord pads plays A minor, and the screen says it is chord vi of C major](manual/img/meet-pads.png)

*Doinua* is Basque for "melody". It is a new firmware for the FM-1: the program inside it. With Doinua the FM-1 is
still a synthesizer you play with its keys and knobs, and it is also four things more:

- **A band you can play one track at a time.** Chords, a bass, a melody and drums. Each plays in a loop, and you add one over the other.
- **A teacher that stays quiet until you ask.** Every track can help you, from not at all to a lot: it lights the
  notes that fit, names the chord you hold, or plays a whole part for you from one key.
- **A studio.** More than a hundred sounds, effects, a sampler for your own sounds, a sequencer that turns loops into a song,
  and a mixer. Everything you make stays when you switch off.
- **A way to learn music by making it.** Keys, chords, scales and rhythm, named while you play, never as homework.

![The FM-1 names the chord you hold: A3, C4 and E4 make A minor, vi in C major](manual/img/meet-name.png)

### Two editions: Studio and Learn

Look under **GLO › SETUP › SYSTEM** to check your edition. Learn opens the first four tracks of a Studio song.
If you want to play a song in both editions, keep the parts you need on tracks 1–4 and choose sounds both editions have.
A four-track song opens in Studio with tracks 5 and 6 empty.

| | **Studio** | **Learn** |
|---|---|---|
| For | producers and anyone who wants every sound | children, new players and their grown-ups |
| Tracks | 6 | 4 |
| Help, recording, sequencer, mixer, sampler, Sound Edit | yes | yes |
| Glitch, Vocoder and Silence | yes | no |
| Sounds | every engine, including the Juno-106, OberVave and Grain | the engines for playing: pads, bass, leads, keys (no Juno-106, OberVave or Grain) |
| Lessons (Guided) and games | no | yes |
| EXPLAIN: a knob says what its value does | no | yes |

This is the **Studio** manual. The Learn manual has the same chapters, plus the lessons and the games.

### How to read this manual

- **Part 1, Meet Doinua** (you are here): what it is and the ideas behind it. Ten minutes, no FM-1 needed.
- **Part 2, Get your hands dirty**: make a beat, add chords, a bass and a tune, and turn it into a song.
- **Part 3, The templates in depth**: each track's pages, and the sounds.
- **Part 4, The sequencer**: steps, sequences and the song.

Each section starts with a **scene**: a picture of the screen, what you pressed to get there (in yellow), and the
keyboard with its lights. Then the steps, one control each. **Try this** boxes are short things to play.

The buttons are written in capitals as they are printed on the FM-1: **PLAY**, **REC**, **GLO**. The four knobs under
the screen are **K1** to **K4**. **SELECT** and **ALGORITHM** are the two big knobs, **PRESETS** the one by the
screen. The keys are named by their note: **C4** is the C in the middle of the keyboard. "Hold" means press for half a
second; "tap" means press and let go.

If the manual and the FM-1 disagree, the FM-1 is wrong: tell us.

## The ideas in five pictures

> **Scene.** In a loop the tracks play together. You pick a track, play it, record it, and play the next
> one over it. Five ideas are all you need: the song, the tracks, the pages, the sounds and the recording.

To see how all the parts fit at once, open [the map](https://ekhve.github.io/Doinua/map/): tap a part to look inside, or play its tour.

### 1. The song

One **song** lives on the FM-1. It is a loop, 4 bars long at first, at 90 beats a minute, and it has a **key**: the
set of notes that sound right together. You don't need to choose the key: Doinua works it out from what you play
(**AUTO**). Or you can fix it yourself.

![The song page: the key, the tempo, the length and what each track has recorded](manual/img/meet-song.png)

**GLO** opens the mixer, and **GLO** again the song page: K1 the key, K2 the tempo, K3 the length (1 to 8 bars). The
big letters are the key, and "not sure yet" means Doinua is still listening.

### 2. The tracks

Studio has **six tracks**. Tracks 5 and 6 start as a second melody and a second drum kit.

Turn **ALGORITHM** to move between tracks. Look for the track name and colour at the top left.

| | |
|---|---|
| ![CHORDS](manual/img/meet-chords.png) | ![BASS](manual/img/meet-bass.png) |
| ![MELODY](manual/img/meet-melody.png) | ![DRUMS](manual/img/meet-drums.png) |

Each track has its own sound, its own notes and its own help. They play together, and **the help on each track
listens to the others**: the bass knows the chords you recorded, the melody knows the bass.

### 3. The pages: PLAY, IDEAS, AUTO

Every track has three **pages**, and **SCL** steps from one to the next. They are three ways to make music, from all you
to almost all Doinua:

| Page | Who plays | What it is for |
|---|---|---|
| **PLAY** | you | Play the keys. Doinua lights what fits and names what you play. Choose how much help with **K1 HELP** |
| **IDEAS** | you, with a guide | Doinua suggests: a progression, a bassline, a tune, a beat in a style. You play it along, or let it play |
| **AUTO** | one finger | Hold a key and a whole part plays: a section of a song, a bassline, a phrase, a beat |

![PLAY: you play and the FM-1 helps](manual/img/meet-play.png)

![IDEAS: the FM-1 suggests a progression in a style](manual/img/meet-ideas.png)

![AUTO: one key plays a whole part of the song](manual/img/meet-auto.png)

### 4. The sounds

Each track plays a **sound**: a piano, a pad, a bass, a lead, a drum kit. Turn **PRESETS** and the **Sound Browser**
opens over the page: the groups on the left, their sounds on the right. Play a key to hear one; it closes by itself.

![The Sound Browser: eleven groups of sounds](manual/img/meet-browser.png)

Every sound can be changed with **EDIT** (Sound Edit), given effects with **FX**, and saved as your own. On the drums,
**PRESETS** chooses the kit, and the **sampler** puts your own sounds on the keys.

### 5. Recording

Doinua records what you play exactly as you played it: when, how long and how hard.

1. Tap **REC**: its light breathes. Recording is ready.
2. Tap **PLAY**: the song starts, and what you play is recorded.
3. Tap **REC** again to stop recording. The song keeps playing.
4. Played something you don't like? **Hold SAVE** to undo it.

**Hold REC** for the **REC layer**: here you choose how what you record lands (the **GRID**), how the track plays back
(the **FEEL**, from straight to swing), the click and the count-in.

![The REC layer: GRID, FEEL, CLICK and COUNT-IN](manual/img/meet-reclayer.png)

### And then: the sequencer and the mixer

A loop becomes a **song** in the **sequencer**. Tap **SEQ** to see one track. Hold **SEQ** from the track page to see them together, then tap **SEQ** to arrange them. A song is made of up to 16 **sequences** (an intro, a verse,
a chorus), played in the order you choose, and each sequence can be edited note by note in **STEPS**.

![The sequencer](manual/img/meet-seq.png)

The **mixer** (**GLO**) sets each track's level, pan and effects, and mutes or solos a track.

![The mixer](manual/img/meet-mix.png)

## Templates: a job for each track

> **Scene.** The FM-1 has 27 keys and four knobs. A drummer needs them to be drums, a pianist needs chords, a bass
> player needs the root notes. A **template** gives a track the keys, pages and help for one job in the band.

![The TRACKS page: K1 picks a track and K2 sets its template](manual/img/meet-tracks.png)

Every track has a **template**: **CHORDS**, **BASS**, **MELODY** or **DRUMS**. The template decides:

- **what the keys do**: on CHORDS one key can play a whole chord; on DRUMS each key is a drum;
- **what PLAY, IDEAS and AUTO are**: progressions on CHORDS, basslines on BASS, phrases on MELODY, beats on DRUMS;
- **what help you get**: the chord's name, the bass's root, the notes of the scale, the drum's name;
- **the first sound**: a piano for chords, a bass, a bell for the melody, a drum kit.

| Template | The keys | PLAY | IDEAS | AUTO |
|---|---|---|---|---|
| **CHORDS** | a chord a key (**Pads**), or notes as on a piano | names your chord, lights the chords that fit | play along with a progression in a style | a song's parts (intro, verse, chorus) a key each |
| **BASS** | notes; the key's notes lit | lights the root of the chord playing | a style's bassline to learn | one finger, a whole bassline |
| **MELODY** | notes; the scale lit | names your note over the chords, in or outside | a figure to learn | hold a key, a phrase plays |
| **DRUMS** | a drum a key (kick, snare, hats...) | plays the kit | a style's beat to learn | hold a key, a whole beat |

### Why templates

- **The right keys for the job.** A drummer does not want a scale and a pianist does not want a kick on every key.
  Templates let the same 27 keys be the best instrument for each part.
- **Help that knows what it is helping.** A bassline and a chord need different help: the bass needs the root, the
  chords need the next chord. The template picks it.
- **Less to learn.** Each template uses the same three pages, PLAY, IDEAS and AUTO, and the same knobs for the same
  things. Learn one track and you know how to use the others.
- **A band that fits.** The help on each track listens to the notes of the others, whatever their template. You can
  have two MELODY tracks or no BASS: the help still works.

### Choosing the templates

A new song starts with CHORDS, BASS, MELODY and DRUMS on the first four tracks.

1. Tap **GLO** twice for the song page, then **SCL** for **TRACKS**.
2. Choose the track with **K1** and its template with **K2**. Two tracks can share a template, like **MELODY 1** and **MELODY 2**.
3. A track that already has notes asks first: **SAVE** changes it, any other button keeps it. Its notes stay.

You choose templates once, for a song, not while you play. That is why they live in **GLO**, with the song.

**Take care with SAVE.** Holding it on TRACKS clears the notes of your one song. Hold it again before leaving this page to undo.

# Part 2. Make a song

## Your first song in ten minutes

> **Scene.** The beat goes round twice. The second time, a tune comes in. Can you make someone listening guess when it will return?

You'll build this in layers. Stop after any lesson and play back what you have. If you're playing together, let one person count and the other play, then swap.

**Before recording**, use an empty song with the usual first four tracks. The FM-1 keeps one song, including your edits. If you have music you want to keep, leave **REC** off and try the parts live over it. Skip the copying exercise.

### 1 · Give yourself a count-in

> **Scene.** It's hard to press a button and play the first beat together. Let the FM-1 count you in.

![One bar of count-in with the click at 6](manual/img/lesson-count.png)

1. From a track, tap **GLO** twice. Set **K1 KEY** to C major, **K2 TEMPO** to 90 and **K3 LENGTH** to 2 bars.
2. Tap **HOME**. Turn **ALGORITHM** to track 4, **DRUMS**.
3. From PLAY, tap **SCL** twice for **AUTO**. Choose **Boom bap** with **K1** and turn **K2 FILLS** off.
4. Hold **REC** until the four cards change. Set **K3 CLICK** to 6 and **K4 COUNT-IN** to 1 bar.
5. Tap **REC** to close the cards.

**Count aloud.** Say “one, two, three, four” twice. That's the length of our loop. The four clicks before it give you time to get ready.

### 2 · Keep a beat going after you let go

> **Scene.** One finger plays the kick, snare and hats. See if you can hear the three sounds separately.

![The main beat playing with a red recording dot and separate rows for kick, snare and hats](manual/img/lesson-beat.png)

1. Tap **REC** to get ready. Tap **PLAY**. Count the four clicks.
2. On the fourth click, hold **F3**, the lowest white key. The kick lands on the next **one**. Keep the key down for both bars.
3. On the last beat of bar two, release **F3** and tap **REC** before the loop starts again.
4. Take your hands away. The red dot goes out. The drums carry on. Tap **PLAY** to stop.

**Missed the first kick?** Hold **SAVE** on the track to undo that take. Try again. The click stays out of the recording.

**Try this.** Before another take, hold REC and compare **K1 GRID** off with **1/16**. The grid moves new hits to the nearest step. **K2 FEEL** changes how the track plays back. Start with **Straight** so you can hear what changes when you add swing.

### 3 · Change the mood with two keys

> **Scene.** Keep the drums exactly the same. Change one chord and listen to what happens to the mood.

![A4 lights green and the large name reads Am](manual/img/lesson-pads.png)

1. Turn **ALGORITHM** to track 1, **CHORDS**. On PLAY set **K1 HELP** to **Pads** and **K2 PROGRESSION** to **1 None**. Wait for the list to close.
2. Tap **REC**, then **PLAY**. Count in as before.
3. Hold **C4** for the first four beats. Lift just before the next **one**.
4. Hold **A4** for the next four. Release it and tap **REC** before the loop repeats.
5. Listen once, then tap **PLAY** to stop.

C major has **C, E, G**. A minor has **A, C, E**. Sing an E across the change. It belongs to both chords. We'll use that trick for the tune.

### 4 · Give the bass a job

> **Scene.** Can the bass tell when you change chords? Leave your hands off the keys and listen.

![Bass AUTO playing C with FOLLOW set to chords](manual/img/lesson-follow.png)

1. Turn **ALGORITHM** to track 2, **BASS**. From PLAY, tap **SCL** twice for **AUTO**.
2. Set **K1 STYLE** to **Latin** and **K2 PATTERN** to **Tresillo**.
3. Set **K4 FOLLOW** to **chords**. Press **PLAY**. Listen for the low C moving to A in bar two.
4. Tap **PLAY** to stop. Tap **REC**, then **PLAY** to record that part. Let both bars play hands-free.
5. Tap **REC** just before the repeat, then **PLAY** to stop. Turn **ALGORITHM** to track 3, **MELODY**.

**Check by ear.** Press **PLAY** again. If you can still hear the bass on the melody page, you've caught the part.

### 5 · Ask a question with two notes

> **Scene.** Start both halves of a tune on the same note. Change only the ending.

![A green E above the lit melody keys](manual/img/lesson-note.png)

1. On MELODY PLAY, set **K1 HELP** to **Chord**. Leave **REC** off.
2. Play **E4** once over C and once over Am. Its name lights green both times.
3. Try this tune. Each dash is a beat of silence. Sing the answer before you play it.

| | One | Two | Three | Four |
|---|---|---|---|---|
| Question over C | E4 | G4 | — | — |
| Answer over Am | E4 | A4 | — | — |

**Try this.** End on E4 instead of A4. Which ending sounds more settled to you? Tap **PLAY** to stop when you've chosen.

### 6 · Leave space for the tune

> **Scene.** Let the listener get to know the backing first. Make a second copy for the tune.

![Two blocks with matching chords, bass and drums and an empty melody row](manual/img/lesson-copy.png)

1. With playback stopped, hold **SEQ** for half a second and release it. You see the tracks together.
2. Tap **SEQ** for **SONG**. The first white key, **F3**, holds your loop. Check that the next white key, **G3**, is dark. If it's already lit, stop here to keep your arrangement intact.
3. Hold **F3**, tap **G3**, then release **F3**. That copies the music into sequence 2.
4. Tap **G3** on its own. That puts sequence 2 after sequence 1 in the song.
5. Check that block **2** is selected. Tap **HOME** to return to MELODY.

**Read the picture.** Each row is a player. Each block is a turn through the loop. Both blocks have drums, bass and chords. The melody row is empty across both.

### 7 · Bring the tune in on the second pass

> **Scene.** The first time around, leave the listener guessing. The second time, give them your answer.

![The melody row has colour under block 2 only](manual/img/lesson-order.png)

1. Tap **REC**, then **PLAY**. After the count, play your question and answer from lesson 5.
2. Tap **REC** before the repeat. Tap **PLAY** to stop.
3. Hold **SEQ**, release it, then tap **SEQ**. Look for colour on the melody row under block **2** only.
4. Turn **K1 CURSOR** back to block **1**. Tap **PLAY** here to hear the song in order.

**Listen without looking.** Count two groups of four. Can you predict the first E before it comes in?

### 8 · Give someone a front-row seat

> **Scene.** Let the screen show the changes while you play the finished song for someone.

![The C chord written in stars above the moving lights](manual/img/lesson-show.png)

1. Leave the song playing and tap **HOME**.
2. Hold **SCL** for half a second to open **Vibe**.
3. Watch **C** change to **Am**. When C returns, listen for your melody. If the names are hidden, see **Vibe · Hide the labels** and choose **INFO**.
4. Tap **HOME** to return. Tap **PLAY** to stop and wait about three seconds with the keys up so the song is kept.

**Your turn.** Play the same backing for a friend. Let them answer E4–G4 with any two notes that light up over Am.

### If you lose your place

- **Which part am I playing?** Read the track and page at the top left. Hold **GLO** to see what the controls do here. Release it to go back.
- **I see a piano roll instead of the two blocks.** Tap **HOME**. Hold **SEQ**, release, then tap **SEQ**.
- **I'm hearing extra notes.** Check the red recording dot. Tap **REC** if it's on. Hold **SAVE** on the track to undo the most recent take.
- **I want to start again.** The FM-1 has one song. Only if you're ready to clear its notes, tap **GLO** twice, tap **SCL** for **TRACKS** and hold **SAVE**. Changed your mind? Hold **SAVE** again **before leaving TRACKS**. The sounds, tempo, key and mix stay.

# Reference (the manual before the rewrite; Parts 3 to 5 replace it)

## Getting around

| Control | Does |
|---|---|
| **ALGORITHM** | Picks the track: CHORDS, BASS, MELODY, DRUMS. The track's name is at the top left, in its colour |
| **SCL** | The track's pages, in turn: **PLAY** (you play, the FM-1 helps), **IDEAS** (it suggests), **AUTO** (one finger does more). Its light is on away from PLAY |
| **PLAY** | Starts or stops playback. On track and step pages, PLAY counts in if REC is armed and COUNT-IN is on. Press PLAY again to cancel the count-in |
| **REC (tap)** | Arms or disarms recording without starting playback. Its light breathes when armed and stays on while recording. In STEPS, arming also enables editing at the cursor |
| **REC (hold)** | The track's **REC layer**: GRID, FEEL, CLICK, COUNT-IN, and clearing the track (section 2.2) |
| **EDIT + key** | Erases that key's notes of the track as the song plays past them (section 2.2) |
| **SAVE (hold)** | Undoes the last recording, erase or clear (section 2.2). Tapped, it shows HOLD and undoes nothing |
| **PRESETS** | The track's sound, from the whole list |
| **OCT− / OCT+** | One octave down or up, two at most each way |
| **GLO (tap)** | The mixer, **MIX**. **GLO** again: the song page, **SONG**: K1 the key (AUTO, or lock one of the 24), K2 the tempo (40–240 BPM), K3 the length (1–8 bars), K4 TUNE (±50 cents, to play along with other instruments). It shows the key big and the loop's time. Nothing you played changes. **SCL** steps to **TRACKS**, then **SETUP**'s three groups: **MIDI**, **SYSTEM**, **USB AUDIO** (section 2.1). GLO again: back to MIX |
| **GLO (hold)** | Help for the page you are on. Let go to go back |
| **HOME (tap)** | Back to the track page, closing whatever is open over it: the song page, the REC layer, a question |
| **HOME (hold)** | The modes: Producer, Guided (the lessons, section 6g), Game (the games, section 6c); Guided and Game are in the Learn firmware only (Studio lists Producer alone). Turn SELECT to choose, press HOME, and HOME again to confirm (any other button: back). Your song is kept. The mode's colour is the line at the very top |
| **MASTER** | Volume (the FM-1 never goes above a safe level) |

### 2.1 The settings behind the song page (GLO twice, then SCL)

GLO twice opens the song itself; the rest waits a press of SCL away, on three tabs at the bottom: SONG, TRACKS and SETUP.
SETUP holds three groups, each a press of SCL: MIDI, SYSTEM and USB AUDIO (a dot shows which). The FM-1 keeps these settings when it is switched off.

| Page | Knobs |
|---|---|
| **TRACKS** | K1 picks the track. K2 sets its template to **CHORDS**, **BASS**, **MELODY** or **DRUMS**. Two tracks may share one (MELODY 1, MELODY 2). A track that has notes asks first: SAVE changes it, any other button keeps it; the notes stay. **SAVE held**: a new song (below). The help on every track listens to the other tracks' notes, whatever their template. At the bottom: the voices in use (up to 12) and the CPU they take |
| **The click** (in the REC layer: hold REC) | K3 **CLICK**: **Off**, or its level **1–10**: the click plays on every beat while the song plays. Fresh settings start at 6. With the click off, the count-in still counts (at 6). Changes are kept after power-off. K4 **COUNT-IN**: Off, 1 or 2 bars: On track and step pages, arm REC, then press PLAY to count in and record. The beats left show in red and PLAY breathes. PLAY with REC off starts immediately. PLAY during the count-in cancels it. The click is never recorded |
| **SETUP: MIDI** | K1 **TRACK**, K2 its **CHANNEL** (1–16; one row per track). K3 **IN**: **Channels** (each channel plays its track), **This track** (every channel plays the track on screen), **Follow** (each channel plays its track, and the screen goes to it). K4 **WAKE**: Panel (only a key or a knob wakes the screen) or +MIDI (a MIDI note too). What you play goes out on these channels |
| **SETUP: SYSTEM** | K1 **SCREEN OFF**: Never, 1, 5, 15, 30 or 60 minutes with nothing played, then the screen goes dark; the sound, the song, MIDI and the lights go on. The key, button or knob that wakes it does nothing else; a MIDI note that wakes it plays. (**TUNE** is SONG's K4: −50 to +50 cents, A4 between 427 and 453 Hz; the drums do not change.) K2 **VIBE**: INFO (the Vibe scene with the moon, the chord and the knob's value) or SCENE (the scene only). K3 **EXPLAIN** (Learn only): On (turning a knob shows, for under two seconds, what its new value does) or Off (as it starts). **Build**: the firmware, Studio or Learn, and its version |
| **SETUP: USB AUDIO** | **USB AUDIO**: the FM-1 is a sound card for a phone, an MPC or a computer, both ways, over its USB cable (16-bit stereo, 44.1 kHz; no driver needed). What you hear goes to the phone, to record it. **K1 MONITOR**: when you hear what the phone plays into the FM-1: **off**, **sampling** (only on the sampler's TAKE and CHOP pages), **on** (always: play along). **K2 IN LEVEL** −12 to +24 dB. **K3 SPEAKER** off: the FM-1's own speaker and headphones go silent while a computer records it (the computer still gets the sound), so you don't hear yourself twice. The page says whether a phone or computer has the FM-1's audio open. |

**The screen** has four parts, top to bottom:
1. **The song**: the track and the page, the key, the tempo, the octave, a red dot while REC is on, an amber dot for
   two seconds when the FM-1 was full and a note took another's voice, and the loop as a
   line: what the track has recorded, where it was played, and the playhead while the song plays. The colour of the
   very top line is the mode (blue: Producer).
2. **The knobs**: four cards, one above each knob, with what it sets.
3. **The chord**: big, with what it is.
4. **The keys**: on chord AUTO, the pads; elsewhere a piano.

**The song** is 4 bars of 4/4 at 90 BPM. Its key is **AUTO**: worked out from what you have recorded (C major while
the song is empty). The pads take the key when the song stops, so they never change while you play. Nothing is kept
when the FM-1 is switched off yet.

**Recording** keeps what you play exactly as you played it: when, how long, how hard. Nothing is moved onto the beat.
Press REC, then PLAY, and play. Press REC again to stop recording; the song keeps playing.

The FM-1 starts on **CHORDS · PLAY** (section 3): play some notes and it names the chord.

### 2.2 Recording: the REC layer, erasing and undo (every track)

GRID decides where what you play lands as you record it; FEEL decides how it plays back. Track by track.

**Hold REC** (half a second): the REC layer covers the screen with its own **REC** top line. **REC** again closes it.

| On the layer | Does |
|---|---|
| **K1 GRID** | **off** · **1/8** · **1/16** · **1/32** · **1/8T** · **1/16T**: each note you record lands on the nearest place of the grid. **off**: kept as you played it. It changes what you record from now on, not what is there |
| **K2 FEEL** | How the track plays back, from where each note was recorded: **Straight**, **Swing 55**, **Swing 62**, **MPC 66** (the off-sixteenths late), **Dilla** (kick swung hard, snare late, hats loose), **Laid back**, **Pushed**, **Dembow**, **Shatta**, **Drunk**. On a drums track each drum keeps its own part of the feel (C kick, D and E snare, F to B hats) |
| **K3 CLICK** | Off, or the click's level, 1–10 |
| **K4 COUNT-IN** | Off, 1 or 2 bars |
| **OCT+ (hold)** | Clear this track. A tap does nothing; hold for half a second. Hold **SAVE** afterwards if you need to undo it |

**Erase**: with **REC on** and the song playing, hold **EDIT** and the key whose notes you want gone: each of that
note's notes on this track (in any octave) is erased just before it would sound. Let go when they are gone. With REC
off nothing is erased, and the screen says **REC ON to erase**.

**Undo**: hold **SAVE** (half a second) to undo the last recording pass, erase or clear, up to four back. A tap shows
**HOLD: UNDO**. **Redo**: tap SAVE twice quickly (within 0.4 s) and what you undid comes back. A pass where you played
nothing is not counted.

**Practising slower**: on a melody's IDEAS page, **SPEED** slows the whole song (the top line shows, say, **63 of
90**). What you record then lands where it belongs in the song, which plays at its own tempo again when SPEED is back
at 100 %.

## Chord play (CHORDS · PLAY): what am I playing?

The keys play notes like a normal keyboard, and the FM-1 names the chord you hold. A MIDI keyboard on channel 1 counts
too: its notes are named with the keys'. Everything you play is recorded as played.

| You hold | The screen shows |
|---|---|
| A, C, E | **Am**, and **vi** (its place in the key); under it the notes, A C E |
| then add G and B | **Am9**, vi; A C E G B |
| a chord with a note outside the key | its name, and **outside** |
| one note | its name and octave (C4) |
| two notes | C + G |
| notes that make no chord (C C# D) | the notes, smaller; under them **closest** and the chord they are nearest to, with how many of its notes are missing (C E B: closest Cmaj7, 1 missing), or **no chord** |

| Knob | Does |
|---|---|
| **K1 HELP** | Four steps, from no help to the most: **Free**, **Key**, **Shapes**, **Pads** (below) |
| **K2 TRANSPOSE** (Free, Key) | **whites**: the white keys play the song's key, a major key from C, a minor key from A. In E-flat major, C E G plays E-flat G B-flat |
| **K2 PROGRESSION** (Shapes, Pads) | the progression to play: the styles' progressions, one after the other |
| **K3 COLOUR** (Key, Shapes) | none, sus2, sus4, 6, 7, maj7, 9, add9, 11, 13, dim: the chords suggested get it. 7 is the key's own seventh (G7, Dm7, Cmaj7) |
| **K4 VOICING** (Shapes) | Root, Inv 1, Inv 2, Open, Wide |
| **SELECT** | Key: another chord with the notes you hold. Shapes: the next chord. Pads with Follow: plain or seventh chords |

The HELP steps:

- **Free**: only what you hold lights.
- **Key**: the key's notes are dim and its home note half lit. Hold one note: the rest of a chord of the key with it lights full, and the screen says which (an arrow, then Am); SELECT gives the next chord that has your note (Am, F, Dm). The key's seven chords sit in a row on the screen: the one you hold is lit, the ones your note fits are half lit, and when you let go, the chords that usually come next.
- **Shapes**: the progression's chord lights full and its next chord half. Play it; the screen ticks it and shows the next chord. It starts on **5 Pop I-V-vi-IV**. SELECT moves on.
- **K2** offers 122 fixed progressions. Turn **K1** while browsing to jump groups. Longer progressions use two rows of chord bubbles. Jazz turns **Circle** has eight distinct chords, so they run once from F3 through F4.
- **Pads** with a fixed progression. Start on **F3** or play the same chords an octave higher from **F4**. Each distinct chord keeps its key, even if it appears twice in the strip. The strip spells out each chord. A short key label like FM7 means Fmaj7. Play in any order. **F5 NEXT** follows the written order, including repeats.
- The dimmer spare keys offer other chords. Try Neo soul IV–iii–ii–I in C major. **A4** plays Dm9. **D5** borrows B flat. **G5 AGAIN** repeats it and **F5 NEXT** continues to Cmaj7. **C5** plays C7 and shows where it leads.
- **Pads** with **None**, **Follow bass** or **Follow melody**: each white key plays a chord by its letter, in every key: **C** is I, **D** ii, **E** iii, **F** IV, **G** V, **A** vi, **B** vii, with roots rising left to right and each repeated pad an octave higher. In F major at Oct 0, the first seven pad roots are Bb3, C4, D4, E4, F4, G4 and A4.

**Keep a progression close together.** Select **125 Lift** in Pads and play F4, G4, A4, B4. Try **K3 Root**, then turn past Wide to **Smooth**. Smooth fits the notes into one octave so shared notes stay on the same keys. Listen to the last change from Fmaj7 to G. Press **G5 AGAIN** to hear the same voicing. Use the lower row to move the whole phrase down an octave.

**Find another harmony for your loop.** In C major, record a long D on BASS. Start playback, choose **K2 Follow bass** in Pads and press **F5 NEXT** over D. Turn **SELECT** right to **Bass 7** and play NEXT again. Dm becomes Dm7. Try **Follow melody** over a recorded E instead. Plain gives C and **Mel 7** gives Am7, keeping E in the chord. Turn SELECT left for plain chords. The choice is live and separate from AUTO. The white letter pads still play your own chords.

Hold a black key for a colour, then press a pad: F#3 sus2, G#3 sus4, A#3 6, C#4 7, D#4 maj7, F#4 9, G#4 add9, A#4 11, C#5 13, D#5 dim. **F5 NEXT** plays the progression's next chord, **G5 AGAIN** the last one again, **F#5 LOCK** keeps the colour held on every pad (again: off). The screen draws the keys with what each plays; the next chord's pads are half lit. K2 PROGRESSION, K3 VOICING, K4 FEEL.

Hold **GLO** on CHORDS PLAY to see the keys and knobs for the selected HELP mode. Outside the progression list, K1 still changes HELP when ARP is on and CHORDS PLAY is visible. Open ARP settings to adjust the arpeggiator mode with K1.

**FEEL** (Pads) is how the hand plays the chord: **Tight** (together), **Pianist** (the bass first, the inner notes a little after and softer, the top note sings), **Laid back** (the whole hand a little late), **Rolled** (a harp, getting louder), **Strum up** and **Strum down** (a guitar, low to high or high to low), **Sloppy** (anyone's first try).

**PROGRESSION** (Shapes and Pads): turn **K2** to browse. While the list is on screen, turn **K1** to jump between groups. After two seconds without a turn, the list closes and K1 controls HELP again. The list shows each progression’s style and numerals. The selected row also shows the chords in your song key. For example, in F major, ii9 V13 Imaj7 plays Gm9 C13 Fmaj7. Switching HELP after loading a song keeps the saved selection. First **None** (no progression: NEXT plays the last pad again), **Mine** (up to eight recent pad chords, kept unchanged while you play Mine), **Follow bass** and **Follow melody** (the key's chord on the bass or melody recorded at that moment), then the style groups and Sketchpad sets. The last two numbers are Funk progressions.

### Funk · Jump to the turnaround

> **Scene.** You want to hear the last chord early. The seven white keys from F4 to E5 put each change under a finger.

![Turn in D major with Bm7 on E5 highlighted in the strip and on the keyboard](manual/img/pads-turn.png)

1. From a track tap **GLO** twice. Set **K1** to D major and press **HOME**.
2. On CHORDS PLAY set **K1 HELP** to **Pads**.
3. Turn **K2 PROGRESSION** all the way right to **126 Turn**. Wait for the list to close.
4. Play **F4** for F#m, then **G4** for F#m7. Skip ahead to **E5** for Bm7.
5. Press **G5 AGAIN** to repeat Bm7. Press **F5 NEXT** to come back to F#m.

**Try this.** Play A4 and B4 for Dmaj7 and Dmaj9, then C5 and D5 for Gmaj7 and Gmaj9.
Listen for the extra note each time. The strip spells out the names above the shorter labels on the keys.

For a rising four-chord loop, set the song to E major and select **125 Lift**.
Play F4, G4, A4 and B4 for F#m7, G#m7, Amaj7 and B.

### Try this

1. Switch on: CHORDS · PLAY. Hold **A3 C4 E4**: Am. Add **G4** and **B4**: Am9.
2. Hold three keys side by side: the notes, and "no chord".
3. Plug in a MIDI keyboard and play a chord on channel 1.

## Chord auto (CHORDS · AUTO): the song's parts

**SCL** to AUTO. The white keys are the parts of a song in the style: press one and it plays, a chord a bar, by the
style's player. The low white keys play each part **calm**, the high ones with **energy** (busier, louder):

| Keys | F3 / F4 | G3 / G4 | A3 / A4 | B3 / B4 | C4 / C5 | D4 / D5 | E4 / E5 |
|---|---|---|---|---|---|---|---|
| Part | INTRO | VERSE | PRE (pre-chorus) | CHORUS | BRIDGE | BREAK | OUTRO |

Stopped, a part's key starts the song with that part. Playing, another part's key waits for the next bar (its key lights
half until then). Each part is 2 or 4 bars: one of the style's progressions, or a piece of one (the intro its first two
chords, the break one chord, the outro ends home on I).

Hold a black key to move the part while you hold it: **F#** fill (busy, the last beat in sixteenths), **G#** build (busier
and louder, up an octave after two seconds), **A#** half time, **C#** an octave up, **D#** stop. Both octaves do the same.

| Knob | Does |
|---|---|
| **K1 STYLE** | the 19 styles, each with its own three players (Neo soul: neo soul, pads, ballad; Funk: funk, house, pop piano; ...) |
| **K2 DENSITY** | sparse, normal, busy |
| **K3 SWING** | straight, light, medium, heavy |
| **K4 FOLLOW** | **off**, or **bass** / **melody**: the parts play the key's chord on the bass or melody you recorded, at each moment. **Bass 7** and **Mel 7** use seventh chords |

**Build a verse and a lift.** Turn K1 past Rock to **Trance**. Tap **G3** for a calm verse, let it cycle and tap **B4** to queue the chorus. Try **Ambient** with the same two keys. Listen for the space between attacks. For a dance groove, compare **Disco**, **House** and **E-Funk**. Try **Chill** with a sparse density to leave room for a melody. To keep your recorded bass as the guide while you change styles, turn **K4** to **Bass 7**.

With **REC** armed, what AUTO plays is recorded on the track.

### Try this

1. SCL to AUTO, Neo soul. Press **G3**: the verse starts. Press **B4**: the chorus comes in on the next bar, with energy.
2. Hold **G#4** for a few seconds: the build. Let go on the bar and press **C4** for the bridge.
3. Record a bass line, then K4 FOLLOW to bass: the parts play on your bass.

The chord pad that was here (the key's chords twice over the white keys) is retired (#108): it is PLAY's HELP **Pads** now,
with C = I in every key.

## Chord ideas (CHORDS · IDEAS): play along with a progression

**SCL** from PLAY to IDEAS. An idea is a style's progression with a rhythm, two or four bars long. Press **PLAY**: the
idea plays over the song (heard, never recorded), the chord to play now lights full on the keys, and the next one lights
half for the whole bar before it comes. Play along on the keys; the screen ticks it when you hold the chord.

| Control | Does |
|---|---|
| **K1 STYLE** | Pop, Neo soul, Hip hop, West coast, Funk, Electronic, Jazz, Reggae, Afrobeats, Shatta, Reggaeton, Drum & bass, Rock |
| **K2 IDEA** | each of the style's progressions in its two rhythms (bar, push, halves, hip hop, stabs): "1 / 6" |
| **K3 SPEED** | the whole song slower while you practise; back to full when you leave IDEAS |
| **K4 HEAR** | **on** (the idea plays every time), **once** (the first time round, then it is your turn), **off** |
| **SELECT** | the idea's next or previous chord, lit; stopped, you hear it once |

How long each chord lasts: one chord fills 4 bars; two chords go A B A B; three go A B C-C (the last one held for two
bars); four get a bar each.

### Try this

1. SCL to IDEAS: Neo soul, idea 1 (ii-V-I, push). PLAY: Dm9 lights, G13 half. Play the lit keys.
2. K4 HEAR to once: the first time round you listen, then it's your turn.
3. K3 SPEED to 70 %: practise slower; SCL away and it is back to the song's tempo.

The manual chord builder that was here (K1 root, K2 type, K3 colour, K4 voicing) is retired (#108): build chords on
PLAY with HELP Key or Shapes, K3 COLOUR and K4 VOICING.

## The bass (BASS)

ALGORITHM to BASS. Three pages, on **SCL**: **PLAY**, **IDEAS**, **AUTO**. One scale for the whole track: what PLAY
lights, what the white keys play on Whites, and what IDEAS and AUTO keep their notes inside. It sits on the song's key
(GLO).

### PLAY · Find the first note

> **Scene.** You have a beat and want a bass part you can play with one hand. Start with just two white keys.

![The first white key F3 sounds C3 with Whites in C major](manual/img/bass-whites.png)

1. Turn **ALGORITHM** to **BASS**. Start on **PLAY** in C major.
2. Turn **K1 HELP** to **Whites**.
3. Play **F3**, the lowest white key. You hear C3, the first note of the scale.
4. Play **G3**, the next white key. You hear D3.

**Try this.** Count four beats. Play F3 on one, rest on two, play G3 on three and F3 on four.
Repeat it with the drum loop running. In Whites, a black key gives you a rest.

The keys normally play the bass an octave down. **OCT** moves it.

| Knob | Does |
|---|---|
| **K1 HELP** | **Free** (no lights) · **Key** (the scale dim, its tonic breathing) · **Key+root** (while the song plays, the root of the chord recorded at that moment lights full over the dim scale: the safe note) · **Whites** (the white keys play the scale from its tonic, so nothing can sound wrong; the black keys rest) |
| **K2 SCALE** | With chords recorded: every scale, in the order it fits your chords (best first), and a pop-up lists the ones around your choice with how much of the chords each holds. Without chords: the scales that suit the key, its own first. Minor: natural minor, minor pentatonic, blues, dorian, phrygian, harmonic minor, melodic minor, hirajoshi, locrian. Major: major, major pentatonic, major blues, mixolydian, lydian, lydian dominant, phrygian dominant, whole tone |
| **K3 OUTSIDE** | A note outside the scale: **play**s, plays **soft**ly, or is **mute** |
| **K4 PLUS** | **off**, **octave** or **fifth**: a second note above each one you play |

With HELP **Free** the scale does nothing, so SCALE and OUTSIDE are greyed; turning them says so.

### IDEAS · Catch the G-funk slide

> **Scene.** First you hear a bass player. Then the bass drops out and the falling notes are yours to play.

![G-funk Slide line in the listening pass with a note approaching the keyboard](manual/img/bass-slide.png)

1. Tap **SCL** once from PLAY to open **IDEAS**.
2. Turn **K1 STYLE** to **G-funk**.
3. Turn **K2 LINE** to **Slide line**.
4. Set **K4 HEAR** to **listen/play**.
5. Press **PLAY**. Watch where the first falling note lands. On your turn, play just that note each time it comes around.

**Try this.** Turn **K3 SPEED** down to 75% and add the next note. The drums slow down with you.
When you leave IDEAS the song returns to its normal speed.

The line follows recorded chords. Without them it uses I–V–vi–IV in the song key. The next key pulses.
**REC** keeps your performance. The guide stays out of the recording.

| Knob | Does |
|---|---|
| **K1 STYLE** | G-funk, Boom bap, Latin, Disco, Blues, Shatta, Jazz walk, Reggae, Afrobeats, Reggaeton, Drum & bass, Electro funk, Soft funk, Electro |
| **K2 LINE** (or SELECT) | The style's lines |
| **K3 SPEED** | 50 to 100 %: the whole song slows while you learn, and is back when you leave |
| **K4 HEAR** | **listen/play** (the line plays one time round, then it is your turn), **on**, **off** |

### AUTO · Hold one key for a bassline

> **Scene.** The player keeps the rhythm going. You decide when to change the bass note.

![Latin Tresillo with the first degree held in C major](manual/img/bass-auto.png)

1. Tap **SCL** once from IDEAS to open **AUTO**.
2. Set **K1 STYLE** to **Latin**.
3. Choose **Tresillo** with **K2 PATTERN**.
4. Turn **K4 FOLLOW** to **off**.
5. Hold **F3** for one bar. In C major the bass starts on C. Release it and hold **G3** to hear the pattern on D.

The numbers on the white keys show the steps of the scale. With FOLLOW off, the pattern stops when you let go.
**REC** keeps the notes AUTO plays.

| Knob | Does |
|---|---|
| **K1 STYLE**, **K2 PATTERN** | The pattern (tresillo, octaves, boogie, ...) |
| **K3 FEEL** | Straight or swing |
| **K4 FOLLOW** | **off**: hold a pad. **chords**: with the song playing, the bass follows the recorded chords by itself. **+ kick**: and its notes move onto the kick of the drums you recorded, so bass and kick lock together. **+ fills**: and it plays what a bass player adds: a note that leads (and, on a gliding sound, slides) into the next chord, an octave pop on the "and" of 2, and soft ghost notes before the kick |

### Make room for the kick

> **Scene.** Your kick and bass sound like two people trying to lead. Give the bass your kick pattern and listen for the difference.

![The bar under the four knobs with FOLLOW set to + fills](manual/img/bass-fills.png)

1. Start with a song that has recorded chords and kick hits. Press **PLAY**.
2. On BASS AUTO turn **K4 FOLLOW** to **chords**. Listen through one loop without touching the keys.
3. Turn **K4** to **+ kick**. Listen for the bass attacks moving onto the kick hits.
4. Turn **K4** to **+ fills**. If the extra notes crowd your drums, turn back one step.

The row under the cards shows one bar. A bright square marks a note and a dim square marks a ghost note. **8** marks an octave pop and **/** leads into the next chord. The small marks underneath show your kicks. Try Electro funk's **Moog pops** on a gliding bass sound (Sub Bass or Bass Something) with **+ fills**.

## The melody (MELODY)

ALGORITHM to MELODY. Like the bass: **PLAY**, **IDEAS** and **AUTO** on **SCL**, one scale for the track, on the song's
key. Every track opens on PLAY.

### PLAY: play a tune, see what it does over the chords

The keys play at their own pitch. The notes you hold are named on the screen (no octave), and three or more that make a
chord show its name too.

| Knob | Does |
|---|---|
| **K1 HELP** | **Free** (only what you play lights) · **Key** (the scale at half light, its tonic full; the key's pentatonic first) · **Chord** (while the song plays, the chord sounding lights full over the scale at half light; the note you play is named green in the chord, amber outside the scale) · **Whites** (the white keys play the scale) |
| **K2 SCALE** | The scales for your chords, best first: each says **fits**, or which of the chords' notes it **lacks** (up to two). Without chords: the key's own, its pentatonic first |
| **K3 OUTSIDE** | A note outside the scale **play**s, or is **mute** |
| **K4 PLUS** | **off** · **3rd** or **6th** (a second voice above, in the key; the screen shows it, "+E") · **oct** · **echo** (two softer repeats, a dotted eighth apart) |

With HELP Free, SCALE and OUTSIDE are greyed and turning them says why.

### IDEAS: learn a figure

A figure from Sketchpad plays over your chords (or the key's I-V-vi-IV); its notes fall onto their keys and the next
one breathes.

| Knob | Does |
|---|---|
| **K1 STYLE** | Hip hop, Soul, Funk, House, West coast, Cinematic (Sketchpad's styles, each with its figures) |
| **K2 IDEA** | The figure (the screen's IDEA shows figure.version, "1.2") |
| **SELECT** | Another version: the same rhythm, other notes |
| **K3 SPEED** | 50 to 100 %: the whole song slows while you practise (the top line shows the tempo), and is back when you leave |
| **K4 HEAR** | **listen/play** (one time round, then your turn), **on**, **off** |

### AUTO: hold a pad, a phrase plays

The white keys are the degree pads. Hold one: the song starts and the style's phrase plays over that chord, its call one
bar and its answer the next, every note in the scale; let go and it stops.

| Knob | Does |
|---|---|
| **K1 STYLE**, **K2 PHRASE** (or SELECT) | Pop, G-funk, Ghibli, Neo soul, Reggaeton, Shatta, Afrobeats, Reggae, Cinematic, Boom bap, Disco, Drum & bass, and their phrases |
| **K3 FEEL** | Straight or swing |
| **K4 FOLLOW** | With the song playing, the phrase follows the recorded chords |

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
[SAMPLES-USB.md](../SAMPLES-USB.md).

## The drums (DRUMS)

ALGORITHM to DRUMS. Every key is its own sound: **27 a kit**, laid out on the **drum map**, the same on every kit. The
first octave, **F3 to E4**, holds the 12 sounds AUTO and IDEAS play, as on General MIDI and the MPC, so you can drum them
with one hand: **F3 kick**, **F#3 hat**, **G3 snare**, **G#3 open hat**, **A3 clap**, **A#3 shaker**, **B3 rim**, **C4 tom 1**,
**C#4 ghost**, **D4 tom 2**, **D#4 perc**, **E4 tom 3**. **F4 to G5** hold the rest: more kicks, snares and hats, the kit's
own percussion, a crash at the top. Play a key and the screen names it: its role on the first octave (KICK, with its
sound, kick1, under it), its sound above (kick2, conga1). The keys' colours show where each kind lives (red kicks, amber
snares and claps, teal hats and shakers, purple toms and percussion). OCT− and OCT+ do not move the drums.

| Control | Does |
|---|---|
| **PRESETS** | The kit: **Dusty**, **808**, **Live**, **Latin**, **USER** (recorded drums), **TRAP** (an 808 kick, and a log drum on C4, D4 and E4), then **MY KIT 1** and **2** (your own; an empty one starts as Dusty) and **SAMPLE** (your take, below). Its name is on the top line |
| **A key held + PRESETS** | Opens the drum sound list for that key, as the sound browser (K1: the next kit): build your own kit, as on an MPC. The top line says **My kit** |
| **K1 LEVEL** | Of the key played last: 0 to 10 (8 is the kit as it plays) |
| **K2 REVERB** | Of the key played last: how much of it goes to the reverb (0 to 10) |
| **K3 GRID**, **K4 FEEL** | The track's, as on the REC layer (section 2.2) |
| **FX** | The kit's effects, a page a tap: **PUNCH** (K1 COMP, a compressor: tighter, louder; K2 SPEED fast, medium, slow; K3 CLIP, rounds the peaks; K4 SHAPE soft or hard), **COLOR** (K1 TAPE, K2 LOFI, K3 DRIVE, K4 CRUSH: they add up), **SPACE** (K1 DELAY 1/16 to 1/4 dotted at the song's tempo, K2 FEEDBACK, K3 REVERB room, plate, hall, spring, K4 SIZE; the song's delay and reverb, shared with the other tracks). Each runs once for the whole kit; each key decides how much it sends (EDIT, PAD FX). HOME: back |
| **EDIT** | Builds the kit, a page a tap: **KIT** (PRESETS opens the drum sound list for the key played last, as the sound browser: each MY KIT's slices and the kits as groups, PRESETS a sound at a time, K1 a whole kit while it shows; it closes 2 s after the last turn, or with HOME; K1 LEVEL, K2 VELOCITY: fixed to 10), **SOUND** (K1 TUNE, a pitched sound names its note; K2 GAIN up to MAX, where a sample's loudest point is full scale, and K3 REVERSE, both a sample's; K4 PLAY: *ONE SHOT* plays through, *NOTE ON* sounds while you hold the key, so you can play only part of a long sample; SELECT its MUTE GROUP: keys of one group cut each other, the hats at first), **TRIM** (K1 START and K2 END of the part a sample plays; K3 ATTACK; K4 DECAY, a straight fade: from FULL, no fade, turn left for a short fade at the sound's end that grows to the left; on a NOTE ON key it is the fade after letting go, 5 ms to 3 s; SELECT: DECAY FROM *END*, the fade ends where the sound ends, as an MPC, or *START*, it starts after ATTACK), **PAD FX** (the key's sends: K1 PUNCH, K2 COLOR, K3 DELAY, K4 REVERB; 10, 10, 0, 0 at first, so a new kick and snare go through PUNCH and COLOR, and you take the hats out of COLOR; an effect that is off on FX shows *off*). A new sound on a key starts from its defaults; turning a knob plays nothing. A kit sound shows START, END, GAIN and REVERSE as *-*. HOME: back. The ARP repeats a held drum (hi-hat rolls) |
| **ENV** | One key across the keyboard (the key played last): **NOTES**: K1 **16 LEVELS** (the white keys play it soft to loud, or with K2 a semitone a key), **FREE** (each key its own note), **KEY** (the song's scale lit, its tonic full), **WHITES** (the scale on the white keys); K2 the song's key, K3 the scale, K4 the note the sound makes (found by itself in a sample). **ENV** again: **CHORDS**: the white keys play the key's chords (C is I), hold a black key for a colour, F5 the next chord, G5 again, F#5 LOCK; K1 triads, 7ths or power, K2 the progression, K3 the voicing, K4 major or minor. REC keeps every note with its pitch. HOME: back |

**Hold a recorded note.** On a sample key, set SOUND → PLAY to **NOTE ON**. Tap EDIT past TRIM to **LOOP**. Turn K1 once to **Auto**, then hold the key. The start of the recording plays once. The two markers show the part that repeats. Release the key to hear the tail. TRIM → DECAY sets the release time. If it was FULL, switching on a loop sets it to 150 ms.

Use K2 and K3 to move the start and end within the trim. Turning either takes over from Auto. **Ping** travels back and forth. **Fwd** repeats in one direction and K4 blends the join in milliseconds. Turning K4 selects Fwd. If Auto shows UNAVAILABLE, try Fwd and choose the markers by ear. Switch REVERSE off for looping. MY KIT remembers the settings per key. Looping starts off on older kits.

Once a beat is recorded, PLAY draws its bar: a row for each key you recorded, in the order you first recorded them,
sharing the height; each hit where it plays, taller the harder you hit, with a line back to where you recorded it, so
you see the feel (GRID and FEEL, section 2.2).

**Keep your kit**: on any EDIT page, hold **SAVE**: **MY KIT 1** and **2** show; K1 picks one, hold **SAVE** again and the
kit (every key's sound and settings) is kept there, also when the FM-1 is off. HOME: cancel. PRESETS then finds it after
the built-in kits.

### The sampler (LFO on DRUMS)

Sample from your phone or computer over USB (GLO, USB AUDIO). Everything you sample goes into the **SAMPLE kit**, never
into a kit you made; you copy what you want to keep into **MY KIT 1** or **MY KIT 2**. All three are kept when the FM-1
is off.

| Page | Does |
|---|---|
| **TAKE** (LFO) | The input's level, with marks at -6 and -1 dB. **REC** arms it: **K2 START** *on sound* starts on the first sound, *at once* at once, *next bar* on the song's next bar line (at once when the song is stopped: start the song before you open TAKE, because PLAY on TAKE plays the take); **REC** again stops it, and it stops by itself at 10 s. It says GETTING READY for a second first (the FM-1 clears room for it). **K1** the input's level. **K4 FROM**: *USB in* (your phone or computer) or *Doinua* (**RESAMPLE**: Doinua's own sound with its effects, reverb and delay included, never the click or the USB input; it plays back as loud as it played). After a take the **SAMPLE kit** has the whole take on **F3**. Under the meter TAKE says what it found: a single sound's **note** and its cents (NOTE A3 +1c), or, for a loop of 1.5 s or more, its **key** and its **tempo** (KEY A minor, 95 BPM), or "no clear note or key". With a key shown, **SELECT** asks to make it the song's key (**PLAY**: yes, **HOME**: no). A new take over one you have played or chopped asks first (REC: yes) |
| **CHOP** (LFO again) | **K4 SLICES**: 1 (the whole take), 2, 4, 8 or 16 equal slices, or **hits** (a slice at each hit). The keys from F3 up play the slices. **SELECT** the next slice; **K1** and **K2** its start and end; **K3** zoom. **OCT+** splits the slice you played where it is playing; **OCT-** joins it to the one before |
| **Put** (REC on CHOP) | **PRESETS** MY KIT 1 or 2, **K4 PUT** one or each; **K1**, **K2** and **K3** still move the slice's start and end and zoom. Press a key: it shows which (nothing plays); press it again: the slice is copied onto that key of that MY KIT (with PUT each: every slice, from that key up). A MY KIT holds 7 s of sound; past that it says it is full |

PRESETS reaches **MY KIT 1**, **MY KIT 2** and **SAMPLE** after the built-in kits. HOME closes the sampler.
If the track played MY KIT 1 or 2, HOME gives you that kit back (or the MY KIT you just put a slice on). Your take stays in
**SAMPLE**.

### IDEAS: learn a style's beat

**SCL** to IDEAS, then **PLAY**: the style's beat plays, and its hits fall onto the keys of their sounds; the next one
breathes. Play each as it lands.

| Knob | Does |
|---|---|
| **K1 STYLE** | Boom bap, Dilla, G-funk, Funk, Disco, Half-time, Reggaeton, Shatta, Afrobeats, Reggae, Drum & bass, Trap |
| **K2 BEAT** (or SELECT) | **main**, **busy**, **fill**, **break**, **drop** |
| **K3 SPEED** | 50 to 100 %: the whole song slows while you learn (the top line shows, say, **63 of 90**) |
| **K4 HEAR** | **listen/play** (once round, then your turn), **on**, **off** |

The keys the beat plays are lit, and coloured on the screen; before PLAY a list names each one's part. A **pink dot** marks a sound
you recorded. **To use your own sound in a beat**, choose MY KIT and put the sound on that part's key: hold the key on PLAY and
turn **PRESETS**, or put a slice there from the sampler. **GLO** held shows the key of all 12 parts.

### AUTO: hold a pad, a whole beat

**SCL** again to AUTO. Five keys are the beats: **F3 main**, **G3 busy**, **A3 fill**, **B3 break**, **C4 drop**. Hold
one: the song starts and the beat plays on your kit; let go and it stops. REC records it.
The lit keys are the ones the beat plays, as on IDEAS; the other pads are dim.

| Knob | Does |
|---|---|
| **K1 STYLE** (or SELECT) | The style |
| **K2 FILLS** | **off**, **4 bars**, **8 bars**: holding main, the last bar of each 4 or 8 is a fill |
| **K3 FEEL** | The track's feel, as on the REC layer: where each drum sits against the beat. The graph shows it |
| **K4 GHOSTS** | **off**, **soft**, **more**: the quiet snares between the beats |

A MIDI keyboard on channel 10 plays the drums too: its notes F3 to G5 are the 27 keys, and General MIDI's drum notes
(36 kick, 38 snare, 42 hat ...) play the kit's kick, snare and hat. **Your own kit**: put your sounds in `kits/user/` named `01-kick1.wav` (the number is the key on the drum map, 01 kick, 02 hat, 03 snare … for F3 to 27 for
G5; the rest is the name the screen shows) with a `LICENSE` file saying whose they are, and build the firmware. They
are the fifth kit, **USER**. Without the `LICENSE` file the build stops. `kits/user/README.md` has the details.
The firmware comes with a USER kit already: the owner's own kick (F3), snare (G3) and hat (F#3), free for anyone (CC0);
the other keys play Dusty's sounds. Replace or add files to make it yours.

## Mixer · Hear each part of your loop

> **Scene.** The bass sounded great on its own. Now the kick covers it up. Leave the loop running and bring the drums down a little.

![The outline shifts to tracks three through six when track five is selected](manual/img/mix-six.png)

1. Start a loop with **PLAY**.
2. Tap **GLO** once from a track to open **MIX**. Tap **SCL** until you see **VOLUMES**.
3. Turn **ALGORITHM** to track 1. Read the names above the four strips.
4. Turn **K4** down a little to lower track 4, the drums in a new song. Listen for the bass coming through.

**Try this.** Turn **ALGORITHM** to track 5. The outline moves from tracks 1–4 to tracks 3–6.
Now K1 controls track 3 and K4 controls track 6. Turn back to track 1 before repeating the first exercise.

### Listen to one part

> **Scene.** You hear a late note. Take the other players out for a moment and check whether it comes from the bass.

![The second track is solo while C4 is held](manual/img/mix-solo.png)

1. Turn **SELECT** left for mixer keys.
2. Hold **C4** for a beat or two. With the default tracks, you hear the bass on its own.
3. Release **C4**. The rest of the band comes back.
4. Tap **B3** briefly to hear the opposite, the whole band without bass. Tap it again to bring the bass back.

A tap flips a switch. Hold a key for at least 0.4 seconds and it returns to its old setting when you let go.
You can solo several tracks together. Solo wins over mute.

| Track | Mute | Solo |
|---|---|---|
| 1 | F3 | G3 |
| 2 | B3 | C4 |
| 3 | E4 | F4 |
| 4 | A4 | B4 |
| 5 | C5 | D5 |
| 6 | E5 | F5 |

**Try this.** Turn **SELECT** right to play notes again. **ALGORITHM** picks the track you play and record.
If the keys change the mix when you meant to play a tune, check SELECT first.

### Put your favourite controls together

> **Scene.** One hand plays the keys. The other can now add chorus to the drums without leaving the mixer.

![Assigning K2 to the chorus on the first drum track](manual/img/mix-custom.png)

1. Tap **SCL** until **TRACK** appears. **ALGORITHM** picks one track. K1 controls volume, K2 reverb, K3 delay and K4 pan.
2. Tap **SCL** again for **CUSTOM**.
3. Hold **EDIT**. Turn **K2** until its card reads **CHORUS**.
4. Keep holding **EDIT** and turn **ALGORITHM** to the drum track.
5. Release **EDIT**. Turn **K2** to hear the change.

Each knob can control volume, reverb, delay, chorus, drive or pan on any one track.
The song remembers the mix and the custom assignments. Mutes and solos are temporary.
Press **HOME** to return to the track.

## Vibe · Watch the loop

> **Scene.** The moon crosses the sky once per loop. When it comes round again, you know where to play the first note.

![The recorded A minor chord lights up in the sky over the Kursaal](manual/img/vibe-chord.png)

1. Play a loop with recorded chords and drums.
2. From a track or **MIX**, hold **SCL** for half a second. A quick tap changes pages instead.
3. Listen for the kick and snare as the lamps flash. Look for the chord name among the stars.
4. Turn a knob slightly. Its name and value appear in the water. It still controls the page underneath.
5. Tap **SCL** or **HOME** to return to that page.

**Try this.** Open Vibe from MIX with **SELECT** turned left. Hold **C4** to solo track 2.
Let go and watch the lamps as the drums come back.

### Hide the labels

> **Scene.** You are playing for someone else. Leave the music and the moving lights on screen.

![The VIBE knob set to SCENE in Studio](manual/img/vibe-info.png)

1. From a track, tap **GLO** twice to reach **SONG**.
2. Tap **SCL** three times to reach **SETUP SYSTEM**.
3. Turn **K2 VIBE** to **SCENE**. The moon, chord names and knob values disappear from Vibe.
4. Press **HOME**, then hold **SCL** to see the result.

The FM-1 remembers this choice after power-off. Choose **INFO** to bring the guides back.

## Sing and scratch: VOCODER and SCRATCH (Studio)

> **Scene.** Record your voice, and the synth sings your words in the chords you play. Or put a record on a track and
> scratch it, in time with the song, like a DJ.

Both are pages of **FX**, after GLITCH: tap **FX** six times for **VOCODER**, seven times for **SCRATCH**. They work on
the track you are on, and one track at a time: **VOCODER or SCRATCH**, the one you chose last takes over. Learn does not
have them.

### Your voice, ready for both

Both use a **slice on MY KIT**, a piece of something you recorded. SCRATCH also has its own record, **AHHH**, so you can
skip this to try it.

1. Tap **ALGORITHM** to **DRUMS** and tap **LFO**: the Sampler's **TAKE**. Plug a phone or a computer into USB audio, or
   sing into the input.
2. Tap **REC**, say a sentence with short pauses ("baby, baby, listen to the music"), tap **REC** again.
3. Tap **LFO** again for **CHOP**. Turn **K4 SLICES** to **hits**, or to 4: the keys from F3 up play the slices. Listen
   to them.
4. Tap **REC** for **Put**. **PRESETS**: **MY KIT 1**. **K4 PUT**: **each**. Press **A4** (it shows), press it again: the slices
   go on A4 and the keys above it (black ones too), in order.
5. **HOME** closes the Sampler. Go back to a **CHORDS** track (a piano is best to start).

### VOCODER: the synth sings your words

![The VOCODER page: the voice's wave, the key it comes from, its 16 bands](manual/img/sing-voice.png)

1. On the CHORDS track tap **FX** six times: **VOCODER**.
2. **K1 VOICE**: the MY KIT key holding your slice (**1 A4**). The wave shows it; the white line is where it starts.
3. Hold **C4**: the piano sings your words on C. The purple line runs over the wave and the bars move.
4. Hold a chord: the words are sung as that chord. Another key: the same words, higher or lower. Your own pitch does
   not matter: the keys give it.
5. **K2 START**: where the words begin (later: a later word).
6. **K3 PLAY**: **ONCE** (each key starts the words again, and they stop at the end of the slice), **LOOP** (the words
   go round while you play), **NEXT** (below).
7. **K4 STYLE**: CLASSIC, ROBOT, CHOIR, GIANT, CHIPMUNK, BREATHY, BLEND.
8. **SELECT** shows **TONE**: **K1 FORMANT** (-12: a giant, +12: a small voice), **K2 RELEASE** (long: blurred words),
   **K3 AIR** (the s, t and breath of your voice, as they are), **K4 DRY VOICE** (your plain voice under the sung one).
   **SELECT** again: VOICE.

The track's own sound is what sings: change it with PRESETS as always. A pad or a choir sings softly, a saw sings
clearly.

### NEXT: a sentence, a chord at a time

![NEXT: after a pause the next slice sings; the right line says which comes after it](manual/img/sing-next.png)

With your sentence in slices on A4 and up (in the picture: A4, B4 and C5):

1. **K1 VOICE**: the first slice (**1 A4**). **K3 PLAY**: **NEXT**. The right line says which key sings next (**NEXT B4**).
2. Play a chord, let go. After a short pause (a third of a second) the voice moves on: **K1** shows the next key, and the
   line the one after it.
3. Play the next chord: it sings the second slice. Keys held without a pause keep singing the same one.
4. After the last slice it starts again at the first.
5. Turn **K1 VOICE** while you play to jump to any slice: the next note sings it.

**Try this:** record "baby" four times and "listen to the music", chop at the hits, PLAY NEXT, and play
Am, F, C, G: a word a chord.

### SCRATCH: a track is a turntable

![The SCRATCH page: the knobs on top, the record, the pattern, the fader and the key map](manual/img/scratch-page.png)

1. Start the song (**PLAY**) so you scratch in time; on a stopped song the scratch keeps its own time.
2. On a track tap **FX** seven times: **SCRATCH**. **K1 RECORD**: **AHHH** (ours) or a MY KIT key holding a slice.
3. The keys no longer play the track's sound; they move your hand on the record. The map at the bottom shows them:
   - **White keys hold a pattern**, in time: **C** BABY 1/4, **D** BABY 1/8, **E** BABY 1/16, **F** PHRASE, **G** GROOVE,
     **A** CALL, **B** CHIRP. Hold one for as long as you want it.
   - **Black keys push the record by hand**: **C#** a flick ... **A#** a long push. Hold to keep it there, let go and it
     comes back. Press harder: a faster hand.
   - **PRESETS is the platter**: turn it to scratch by hand (**LIVE** lights up). Hold a white key while you turn it and
     the key gives you only its fader.
4. **K2 START**: where on the record the needle sits (the cue). **K3 STROKE**: how far each stroke moves the record.
   **K4 VINYL**: how dark and crackly a slow record sounds.

![While you scratch, the vinyl fills the screen](manual/img/scratch-big.png)

While you play, the vinyl fills the screen: the mark leaves a trail of where it was, the pattern's name and the fader
are under it. Turn a knob and the knobs come back; a key or the platter brings the vinyl back. A second after you stop,
the knobs are back.

### The feel of the scratch

![SELECT: FEEL, with SWING, HUMAN, HAND and the pattern drawn](manual/img/scratch-feel.png)

1. **SELECT** shows **FEEL**: **K1 SWING** (50 %: straight, 65 %: hip hop), **K2 HUMAN** (a little early or late, like a
   real hand), **K3 HAND** (how fast your hand moves on the black keys and the platter), **K4 PATTERN** (which pattern
   the picture draws, without playing it).
2. **SELECT** again: **RECORD**.

The notes you play are recorded like any track's: **REC** and play, and the scratch plays back in your song.

**Try this:** a beat on DRUMS, PLAY, then SCRATCH on another track with AHHH: hold **C** for a bar, **D** for a bar,
then **A** (CALL), and end with a long **A#** push.

## The sequencer: SONG (SEQ)

> **Scene.** You want a short intro before the tune. Put the backing first and the version with the melody second.

From a track, hold **SEQ** for half a second, release it, then tap **SEQ** for **SONG**. Tap **HOME** to return.
The two blocks in **Your first song in ten minutes** show how to play the same backing with two different endings.

A song is made of **sequences**: up to 16, each a section of
the tracks (what you record on the track pages goes into the sequence shown). On **SONG** the song is a row of
blocks, each a sequence, as wide as its bars; a block played more than once shows its repeats as dashed copies.

The 16 white keys are the 16 sequences: half lit when they hold notes, dark when empty, the one shown full. The screen shows the song as blocks (a bar wide each, repeats dashed) with a lane per track under them, coloured where that track plays in the block, and the 16 sequence keys below.

| Do | What happens |
|---|---|
| a lit key (stopped) | that sequence goes into the song after the cursor's block |
| a lit key (playing) | that sequence plays from the next bar |
| hold a lit key, press a dark one | the sequence is copied there |
| EDIT + a lit key | "Delete sequence n?"; EDIT + the same key again within 3 s deletes it and its blocks |
| EDIT tapped | the cursor's block goes |
| PLAY | the song from the cursor's block: each block its repeats, then the next, round to the top |

| Knob | Does |
|---|---|
| **K1** | the cursor (also SELECT) |
| **K2 REPEATS** | how many times the block plays (1 to 16) |
| **K3 MOVE** | the block one place left or right |
| **K4 SEQUENCE** | which sequence the block plays |

A new song is sequence 1, empty, as its only block. The tempo and the key are the song's: the same in every sequence;
each sequence keeps its own length (K3 on the song page).

## The sequencer: SEQUENCE

> **Scene.** The bass and drums nearly land together. Listen to the same bar twice and decide how close you want them.

1. Choose BASS with **ALGORITHM**. Hold **SEQ** from the track for half a second to see all the parts.
2. Turn **K4 CURSOR** to the beat you want to hear. Press **PLAY** to start there.
3. Set **K1 QUANTIZE** to **1/16**. Move **K3 STRENGTH** from 0% to 100%. Listen for the bass moving closer to the grid.
4. Back off the strength until the bass still feels like your playing. A faint mark shows where you played each note.

**Tap or hold?** From a track, a quick tap on **SEQ** shows just your track in a piano roll. Here **K1** sets swing, **K2** strength, **K3** quantize and **K4** the length in bars. Hold **SEQ** to see all tracks and use the controls below.

| Control | Does |
|---|---|
| **K1 QUANTIZE** | off, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/64: the notes play on that grid; what you played is kept |
| **K2 SWING** | **off** (straight), then 54 % to 75 % (66 %: the MPC's heavy swing) |
| **K3 STRENGTH** | how far the notes move toward the grid: 0 % as played, 100 % on it |
| **K4 CURSOR** | choose where playback starts, one beat per click |
| **SAVE held** | undoes the last take (or clear, or erase) |
| **EDIT + REC** | clears the track in this sequence (SAVE held brings it back); works on every page |

A note played just before the loop's end (under half a 16th) lands on the first step of the next loop.

## The sequencer: STEPS

> **Scene.** One note sticks out. Make that one quieter and leave the rest of the tune alone.

1. From a track, tap **SEQ** for its piano roll. Tap **SEQ** again for **STEPS**.
2. With recording off, turn **K2 STEP** until the note's key lights up. Tap the key to select it.
3. Turn **K4 VELOCITY** down a little. Press **PLAY** and listen for the softer note.

The page shows one bar of the track, its four beats numbered, with the cursor's beat split by the grid. The keys
always sound. With **REC** on, keys write at the cursor while stopped and record in time during playback. A count-in
allows you to hear the keys before recording starts.

| Control | Does |
|---|---|
| **K1 GRID** | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32: the cursor's step |
| **K2 STEP** (and SELECT) | the cursor, a step at a time, across the whole sequence |
| **K3 LENGTH** | the length of the selected note in grid steps |
| **K4 VELOCITY** | how hard the selected note sounds |
| **EDIT + a key** | removes that note at the cursor |

The keys of the notes at the cursor are lit.

## Choosing a sound: the Sound Browser

Turn **PRESETS** on a track's page: the list of sounds opens over the page, on the track's group (CHORDS on Keys, BASS on
Bass, MELODY on Lead). PRESETS goes through the sounds one at a time, and on into the next group at the end of one.
While the list shows, **K1** jumps a whole group (K1 GROUP), back to the sound you were on in it. Play the keys to hear a
sound: the list stays open while a key is held, and closes by itself 2 seconds after you stop turning or playing (or
press HOME). The list holds the sounds you picked in the audition, as their engines arrive: now FMini's 66, the Juno-106's 28
(FM-106's engine), the 11 Bass Something 2 patches, 19 OberVave programs, nine VA sounds, two Grain sounds (Studio) and five of ours. The DRUMS track's PRESETS still chooses its kit.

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

Open **PRESETS** on a synth track and use **K1** to go to **INIT**. Every pitched engine has an Init sound (Init Grain on Studio only).
Turn **PRESETS** to choose an engine, press **HOME** to close the browser, then press **EDIT** to shape the sound.
Basic starts with a sine. Mini, Juno and VA start with a single saw and an open filter. Reselect the Init sound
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

On FMini, Juno-106, Bass Something 2, OberVave and VA sounds, PERFORM FILTER uses **K3** for cutoff and **K4** for resonance. Reselect the preset to reload
its original settings. The X and Y values show dashes on sounds that do not have these controls mapped yet.

Tap **EDIT** to open the first page available for the selected sound. Tap **EDIT** again or turn **SELECT** to
move through its available pages. Hold **EDIT** and release to return to the first one. Basic Piano opens VOICE,
Juno-106, Bass Something 2, OberVave and VA open FILTER, and FMini opens OSC.
Analog, Phase, Lo-fi, Trio, Organ Wheel and Noise start on their own first parameter page.
They use two pages with the names and units from their engines, followed by VOICE. On an FMini sound, the four knobs on OSC change the first two waves, oscillator 2 detune and their
balance. On FILTER they change cutoff, resonance, envelope amount and key tracking. The cutoff and resonance
also appear on PERFORM FILTER. **HOME** returns to playing.
FILTER draws the selected FMini, Juno-106 or VA track's live spectrum before the shared delay and reverb. VA, OberVave and Bass Something 2 use a bipolar envelope amount. Zero leaves the cutoff unaffected by the filter envelope,
and negative values invert its direction. Bass Something 2 shows the native cutoff dial and tracks pitch in eight key-tracking steps.

Press **ENV** for F.ENV and again for A.ENV. The four knobs change attack, decay, sustain and release. An FMini
preset's release follows its decay until you turn RELEASE. On that envelope, release then has its own time.
On a Juno-106 sound, **ENV** opens one **SHARED ADSR** page for the filter and amplifier. The preset's VCA
mode determines whether the amp follows this envelope or the key gate.
VA has separate **F.ENV** and **A.ENV** pages for its filter and amplifier contours. The four knobs edit ADSR
without changing the original preset's hold stage. Bass Something 2 also has separate **F.ENV** and **A.ENV** pages.
F.ENV changes its native modulation envelope, which can affect other destinations assigned by the preset.
OberVave also has independent filter and amplifier envelopes.

On VOICE, choose POLY, MONO or LEGATO, then set the glide time, when it slides, and the pitch-bend range. Bend defaults
to two semitones. Changing the mode releases the track's currently sounding notes. VOICE is available for Basic, the
shared Felucca engines, FMini and VA. Bass Something 2 has one voice. Set its original glide dial on **VOICE**
with **K2**. The editor displays milliseconds or seconds, and the preset determines when that glide applies.
On **OSC MIX**, K1–K4 set the native levels of oscillator 1, oscillator 2, sub and noise.
**OSC 1** and **OSC 2** each expose wave, octave range, semitone tuning and fine tuning in cents.
OberVave's VOICE modes are POLY, DUAL, UNISON and MONO. K2 sets its native glide. K3 sets up to six voices
in UNISON, and K4 sets detune for DUAL and UNISON. Play a new note to hear changed stacking or detune.
On Juno-106, open **VOICE** and use **K1** to choose MONO, POLY I or POLY II. Use **K2** to set glide.
New polyphonic notes glide from the previous chord. In Mono, releasing the latest note glides back to a key
still held. Use **SAVE → Save As** to keep edited mode, glide and envelopes in a USER preset.

Press **LFO** for a sound's wobble. **K1 RATE** starts with note lengths, 4 bars to 1/16T, in time with the song; turn on
for a speed in Hz. On most sounds **K2** to **K4** set depth, target (pitch, cutoff or volume) and wave. At zero depth
only the sound's own movement is heard.

On Juno-106 sounds **LFO** opens the sound's own wobble first: RATE, how far it moves the PITCH and the CUTOFF, and
the DELAY before it starts. Press **LFO** again for **LFO 2**, the one added on top. For *Rolling Wah* once a beat, turn
RATE left to 1/4.

On FMini's **MOD** page, choose two destinations and their signed amounts. PERFORM MOD and MIDI CC1 apply the
same routes. Bringing MOD to zero returns the sound to its base settings. Reselecting the sound restores the
original vibrato route.

### Grain: a sound made of tiny pieces of a sample (Studio)

Grain does not play a sample from start to end. It takes very short pieces of it, **grains** of 16 to 180 ms, and plays
many of them, overlapping, one after another. Each grain fades in and out, so together they make a smooth, held sound:
a piano becomes a pad, a choir becomes a cloud. Every key plays the grains at its own pitch (C4 plays the sample's own
note), so a short sample becomes an instrument you play with chords.

Grain is on Doinua Studio only. Learn has no Grain and no Grain sounds.

**The sounds that ship with Doinua.** Both play one sample, **SOFT CHORDS**: two seconds of soft chords in A minor,
made for Doinua (CC BY 4.0, "Sounds from Doinua"). Their names say which kind of sample of your own each suits:

| Sound | Group in the Sound Browser | Made for | What it sounds like |
| --- | --- | --- | --- |
| **Piano Clouds** | GRAIN (after FX) | piano and keys | a slow, warm pad |
| **Choir Hymn** | GRAIN | voices and choirs | a sound that floats, with a little shimmer an octave up |
| **Init Grain** | INIT (the last one) | anything | plain grains, to start a sound of your own |

Init Grain keeps the sample the track already has.

**Tip: which samples work best.** Held, melodic sounds: a piano or Rhodes chord, a sung "aah", strings, a pad. Leave out
drums: a drum hit turns into clicks. A sample in C (or A minor) plays in tune on every key. Put your own on Grain with the
sampler (PUT, K4 on GRAIN) or pick a MY KIT slice on Grain's SAMPLE page.

**The pages.** Press **EDIT** on a Grain sound. EDIT again (or SELECT) goes through its pages: GRAIN, MOTION, A.ENV,
VOICE.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| GRAIN | POSITION 0–100 %: where in the sample the grains come from | SIZE 16–180 ms: how long each grain is | DENSITY 2–50 /s: how many grains start a second | SHAPE 0–100 %: soft grains (0) or grains with a quick attack (100) |
| MOTION | SCAN −35 … +35 %/s: the place moves through the sample while you hold the key (minus: backwards) | SCATTER 0–35 %: each grain starts up to that much away from the place, so it sounds less like a loop | DETUNE 0–20 ct: each grain a little out of tune, for a chorus-like width | SHIMMER 0–100 %: that share of the grains an octave up |

The screen draws what you hear:
- **GRAIN** shows the sample's outline. The window over it is where the grains are taken from, as wide as SIZE. Under
  it, one second of grains is drawn as they start.
- **MOTION** shows where the grains start, the place moving with SCAN, and one grain's fade in and out (SHAPE).
- **While a note sounds**, each grain playing is a bright mark where it reads, as tall as it is loud. A ring marks a
  grain an octave up (SHIMMER). The marks go when the note has faded.

A.ENV shapes each note as on every sound: Felt Clouds and Hymn start slowly and fade slowly. VOICE sets POLY, MONO or
LEGATO, glide and bend. **SAVE → Save As** keeps your changes as a USER sound.

**How many notes.** A Grain note costs more of the processor than most sounds. Felt Clouds plays up to four notes at
once with its echo on, more when nothing else plays. A fifth note takes the place of the oldest.

#### Try this: play the sounds that ship with Doinua

1. On CHORDS, turn **PRESETS**. Press **K1** until the list shows **PAD**, then turn **PRESETS** to the last sound,
   **Felt Clouds**.
2. Hold a chord: C, E, G and B. The pad grows slowly and floats on after you let go.
3. Press **EDIT**. On GRAIN, turn **K1 POSITION** slowly: each place in the piano chord has its own colour. Turn
   **K2 SIZE** down to about 30 ms for a grainy, buzzing sound, or up to 180 ms for a smooth one.
4. Press **EDIT** again for **MOTION**. Turn **K1 SCAN** to +8 %/s and hold a chord: the sound changes slowly while you
   hold it. Turn **K4 SHIMMER** to 30 % for a bright octave on top.
5. For a choir, turn **PRESETS**, **K1** to **STRINGS**, and **PRESETS** to the last sound, **Hymn**.
6. Add some space: tap **FX** three times for **REVERB** and turn **K2 SEND** up.
7. To keep it, press **SAVE**, choose **Save As**, name it and press **SAVE**.

For hip hop:
- **Dusty keys:** Felt Clouds with SIZE about 40 ms and SHAPE about 60 % gives short, dusty keys under a beat.
- **Stutter:** SIZE 16–30 ms with DENSITY 40–50 /s gives a stuttering texture.
- **Dark bed:** Hymn played low gives a dark choir bed.

#### Your own samples (coming next)

In this version, Grain plays the samples that ship with Doinua. Playing your own recordings is the next step, decided
by the owner (#286): a Grain track will play the slice on the **rightmost key of MY KIT**.
- **The idea:** record a sound with the sampler (LFO on DRUMS), cut the slice you like, and put it on that key.
- **The sample is shared, not copied:** the slice still plays normally from its key, and it takes no extra room.
- **If you record over the slice,** Grain plays the new sound.
- **If that key is empty,** Grain plays its preset's own sample.

What makes a good sample for Grain: 1–2 seconds of a steady sound (a sung "aah", a held chord, a hum), dry, with no
silence at the start. Root C helps: then C4 plays the sample's own note.


### How many notes at once

The FM-1 plays up to 12 notes at once across all tracks, as long as they fit its processor. Some sounds take more
of it than others. Bass Something 2 plays one note per track: a second key takes over the same voice. A Juno
sound plays up to five notes on its track (a Cm7 and its bass), an FMini sound up to four. When everything plays at
once and there is no room left, the newest note takes the place of the oldest one (a note that is fading out first,
then a track with two or more notes, the song's before yours); a track never loses its last note. GLO, TRACKS shows the
notes in use and how busy the processor is.

## ARP on every track

Tap **ARP** to turn the track's arpeggiator on (tap again: off); the page you are on stays, and what it plays (keys,
pads, chords) is sounded only by the ARP. **Hold ARP** to open its settings; there, tap **ARP twice** quickly for **latch**
(the notes keep playing after you let go, until you hold new ones). **HOME** returns to the track page with ARP still on (D-141). The settings:

| Control | What it does |
|---|---|
| **K1 MODE** | the order: up, down, up-down, down-up, as played, random, converge, diverge, pinky, thumb, chord |
| **K2 RATE** | 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, in time with the song |
| **K3 OCTAVES** | 1 to 4 |
| **K4 GATE** | how long each note sounds, short to legato |
| **SELECT** | choose from 28 rhythms on every track and six more on DRUMS |

On **CHORDS** each key arpeggiates its chord. On **DRUMS** ARP is note repeat: hold a sound and it repeats at RATE; K1
RAMP makes it grow or fade, K3 PITCH makes it rise or fall. **REC** stores the individual notes or hits ARP generates.
On playback, the track plays those notes through its current FX. Tap **ARP** on the track page to switch it off and
record extra notes on the same track. The notes from the arpeggio stay in the loop.

### Give a synth the drummer’s timing

1. On **DRUMS**, hold **ARP** and set **K2 RATE** to 1/16. Turn **SELECT** to **23 Hat Lift**. Hold **F#3** for two bars. Listen for the quiet pickup before the stronger hit.
2. Try **24 Brush Snare** on G3, **25 Ride Bell** on the open hat G#3, **26 Conga Talk** on the tom C4, **27 Rim Skip** on B3 or **28 Shaker Air** on A#3. The names suggest a way to play. Each pattern uses the sound you hold.
3. Switch to **MELODY**, open **ARP** there and choose **23 Hat Lift** again. Hold C, E and G together. The same accents now move between pitches. Try changing K1 MODE while keeping the rhythm.

On **DRUMS**, turn SELECT one step left from Straight for Broken Beat. Keep turning left for Afro Shake,
Trap Burst, Drunken Hats, Skippy Hats and Pocket Hats. Hold a hi-hat or shaker and listen to the accents.
Trap Burst squeezes four hits into steps 7 and 8 and six into steps 15 and 16. Try a triplet RATE for even spacing.
For the groove’s own timing, use GRID off and Straight. When you record with track swing, the player
adds the off-sixteenth delay once on playback. A coarse recording grid can pull several roll hits together.

Selecting an FMini patch with a factory arpeggio turns on the track's ARP with its factory settings. It follows the
song's tempo and keeps the preset's octave span, gate, swing and note order, including repeat and up + oct where used.
Selecting a sound without a factory arpeggio restores the track's previous ARP settings.

## Your song is kept

Switch the FM-1 off and on and your song is there: every sequence, the song's order, each track's sound, GRID and
FEEL, the drums' pads and each track's settings (ST-89). The song is kept **about 3 seconds after you press STOP**, with
no key held; while it plays, keeping waits, and two saves are at least 10 seconds apart. So stop the song and look at
**TRACKS** (GLO twice, SCL): switch off when it says **Saved** (it also says how full the song is). **Not saved yet** means wait a moment.

What you change in a sound (EDIT, LFO, FX) is kept with the song too, for each track. Save it in USER when you want the
sound in another song.

All 16 sequences full of notes fit (7,680 notes). Only with many changed drum keys or a lot of MOTION on top can a full
song grow too big: a red card says **Song full: not saved**, again each time you press STOP, and nothing new is kept until
you remove notes or a sequence. A repeat takes no room; a copied sequence counts again.

If the power goes while the song is being saved, each sequence is there as it was before or as it is now.

A song kept by an older Doinua loads as always. The other way round it does not: **an older Doinua cannot read a song kept
by this one, and cannot keep a new one either.** So do not go back to an older version if you want your songs kept.

**A new song** (GLO twice, SCL to TRACKS): hold **SAVE** and the notes of every sequence are gone, the song stops and its
order is sequence 1 alone. The sounds, templates, tempo, key and MIX stay. Changed your mind? Hold **SAVE** again before
you leave TRACKS and the song is back. The new song is kept once you leave TRACKS; until then the old one is.

There is one song. Other FM-1 firmwares (Felucca, SLOOP, Melodee, Optimist, LOOM-8) use the same flash for their own
projects and settings: Doinua writes over theirs, and they may write over your song. Back up what you made in another
firmware before you install Doinua. What the original M-VAVE firmware needs is never touched.

## Installing, and the two flash chips

FM-1s are made with one of two 1 MiB flash chips: the original **Puya P25Q80H** (JEDEC ID 0x856014) and, on newer units,
the **UCUN UC25HQ80** (0xB36014). fm1-scales saves and updates on both (D-010), as Felucca 1.8.2 (its stable line),
Melodee 1.6.0 and CoralFlower 0.7 do. Not yet tried on a unit with the newer chip.

If a unit with the newer chip runs a firmware that does not know it (Felucca 1.8.1 or older, for example), that firmware
cannot start an update: hold **OCT−** and **OCT+** for 5 seconds to reach the chip's own update mode, put the official
M-VAVE V15 back with a tool such as M-Flasher, then install fm1-scales.

**Coming from another custom firmware?** Doinua uses the whole of the flash that the original firmware leaves free, so it
writes over the projects, samples and settings of Felucca, SLOOP, Melodee, Optimist or LOOM-8. Back them up first with
that firmware's own tool. You can always go back to the original M-VAVE firmware.
