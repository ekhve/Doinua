# Which FM-1 firmware fits the way you make music?

**Try Doinua if you can hear one part of a song in your head and want help finding the others.** You might already play bass well and know very little about chords. You can play the bass freely, use the recording to audition harmony, then practise the chord shapes yourself. The help is different on each track.

[Hear the difference](#one-note-two-possible-songs) · [Compare by task](#choose-by-the-job-you-want-to-do) · [Playing with children](#when-the-player-is-a-child) · [Know the limits](#what-to-check-before-switching)

## One note, two possible songs

Suppose your tune ends on **E**. A scale light can tell you that E belongs in C major. What it can't decide for you is how that ending should feel.

1. In a C major song, record a long E on **MELODY**. Leave the loop playing and switch recording off.
2. On **CHORDS → PLAY**, select **Pads** and **Follow melody**. Choose **melody** with SELECT and press **F5 NEXT** while E sounds. Listen to **C major** under it.
3. Turn SELECT to **Mel 7**. On the next pass, press F5 over the same E. Listen to **Am7**. Try singing E all the way through.

[Listen to the two takes on the FM-1 hosts (WAV)](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/melody-note.wav) · [See the controls](manual/studio/ref-chord-play.md#follow--put-two-chords-under-one-tune)

| What stayed the same | What changed | What you can hear |
|---|---|---|
| The recorded E | C major contains C, E, G | E sits a third above the root |
| The very same E | Am7 contains A, C, E, G | E is now the fifth. The extra A changes the harmony underneath it |

The melody alone cannot tell you which chord you meant. Doinua offers a choice based on the note sounding at that moment and the song key. Press a different pad if you hear a better answer. You still decide **which chord, when it starts and how long it lasts**.

That distinction matters in a gap. If you ask for a chord when the source track is silent, you may hear the home chord. Try again during the note. For a chromatic passage, choose chords by hand and use your ears.

## What connects the tracks?

There are three different jobs here. You can ask for a **hint**, **audition an alternative**, or **let a part play**. They have different consequences for your recording.

| Start with | Try this | What you still control |
|---|---|---|
| Chords you recorded | On **MELODY PLAY**, select **Chord**. The bright keys change with the chord, over the dimmer scale. On **BASS PLAY**, **Key+root** highlights the current root. | You play every note. Leave space, anticipate a change or deliberately play outside the lights. |
| A bass riff | On **CHORDS PLAY**, compare **Follow bass** with **Bass 7**. [Hear Dm become Dm7 over a recorded D](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/bass-note.wav). | Press NEXT for a suggestion. The letter pads are still available for your own chords. |
| A progression you like | In **Pads**, jump between the written chords. Use a spare pad for a detour, AGAIN to repeat it and NEXT to return. | You choose the order and rhythm. The display remembers the next written change. |
| A kick pattern and chords | On **BASS AUTO**, compare **chords**, **+ kick** and **+ fills**. | Choose a bass pattern and decide how busy it gets. Record when you like the result. |

![A borrowed B flat is under the player's finger while the blue bubble still points to C major seventh](manual/img/play-borrow.png)

[Listen to the detour and return](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/detour.wav) · [Try it on the keys](manual/studio/ref-chord-play.md#pads--step-outside-the-four-chords)

### A test for beatmakers

Play [three passes of the same backing](https://github.com/ekhve/Doinua/blob/f99b3048a68abb74fbf3e2979b4d825208a0d401/docs/labs/manual-listening/kick.wav). Tap along with the kick the whole time.

- **0:00** — Follow the pitch of the bass through the chord change.
- **0:05.4** — Listen for the bass attacks landing with the kick. This changes when notes start. A compressor that ducks the bass would change its volume instead.
- **0:10.8** — Listen between the kicks for extra notes leading into the next change.

For a sparse verse you might keep the second pass. For the last bar before a chorus you might prefer the third. **REC keeps the notes AUTO plays.** You can open STEPS and quieten one hit or shorten one note. If you change the backing later, audition FOLLOW again to make a new take. A recorded take keeps the choices you made at the time.

### A test for someone learning keys

On CHORDS, try **Shapes** before **Pads**. In C major, choose Pop I–V–vi–IV, no colour and Root voicing. Hold C and E and find the missing G. When you move from C major to G major, see if you can keep G under the same finger.

Now play C major from one pad and concentrate on rhythm. Then open **IDEAS** and slow a progression down. Give the guide a turn, then take your own. The practical difference between IDEAS and AUTO matters here. In a bass IDEAS exercise, the guide stays out of your take. In AUTO, you can record the generated notes and edit them.

[Try Shapes and Pads in the lesson](manual/studio/05-map.md#two-routes-to-the-same-chord) · [Try the bass lesson](manual/studio/ref-bass.md#ideas--catch-the-g-funk-slide)

## Choose by the job you want to do

These are different starting points on the same hardware. Several projects cover more than one row. Follow a project name to the exact documentation reviewed for this guide.

### I want to write or perform chords

| Firmware | A good reason to choose it |
|---|---|
| [CoralFlower][CoralFlower] | You want to play chord types and roots with a bass underneath, strum them and build a song from patterns. Its sequencer includes chords, bass, drums and a layer. |
| [fm1-chord][fm1-chord] | You want to choose a scale degree on the left and sweep the fingers of your other hand across a dedicated strum area on the right. |
| [ChordBoy][chordboy-firmware] | You want to prepare a set for performance. Each key gets its own chord memory, with voicings, strumming and manual strings. |
| **Doinua** | You want to move between fingering a chord yourself, triggering it from a pad and finding chords for a bassline or tune you already recorded. |

**The deciding question:** do you want to spend this session playing a chord instrument, preparing specific changes for a set, or finding out which changes fit another part? CoralFlower is a particularly close comparison because it also takes chords into a song. Try the melody-first example above to see whether Doinua’s approach helps you.

### I want help creating a whole arrangement

| Firmware | A good reason to choose it |
|---|---|
| [Pocket Band][pocketband] | Choose a genre town to get a four-piece sketch. Audition replacements for individual band members and let them jam. |
| [COMPOSER][fm1-composer] | Generate drums, bass, chords and melody together. Use EVOLVE to hear the music change over time, then play or edit a part. |
| [JAZZY][jazzy] | Start by exploring a large palette of sounds. Its GEN tools can also draft bass, chords and melody or make a drum pattern. |
| **Doinua** | Bring a part you want to keep. Decide separately where you need a suggestion, a part to practise or an automatic accompaniment. |

If you want a complete backing before touching a key, try Pocket Band or COMPOSER first. If you already have a bass riff whose timing you love, a useful test is whether you can keep that riff intact while auditioning different harmony. Doinua lets you do that from the chord track. You can also start from an empty song with IDEAS or AUTO.

### I want to program beats, arrange or play live

| Firmware | A good reason to choose it |
|---|---|
| [r10.groove][r10.groove] | You want a hip-hop groovebox with 12 tracks, 64 patterns, ratchets and parameter locks. A lock sets a control value on a particular step. |
| [SLOOP][sloop-fm1] | You want to perform arrangements live with three synths and a drum machine, work with samples, edit individual notes and use chord voicing and strum tools. |
| [Melodee][melodee] | You want to run external instruments alongside internal parts. Its stable documentation describes four synth/MIDI parts, four dedicated MIDI tracks and 64-section songs. |
| [Felucca][Felucca] and [Fune][Fune] | Already have Felucca projects? Check backup and transfer options before moving. Fune, its successor, offers piano roll, step, drum and tracker views, per-step locks and conditions. Check the FM-1 row of its platform table for hardware-specific features. |
| **Doinua** | You want an instrument that can help you play in a part first. Record a take, edit the notes and knob movements, copy the backing and arrange when each part enters. |

For a beatmaker, the trade-off is easy to test. Do you want several independent drum lanes with a different parameter value on each hit, or would you get more use from asking a bass player to follow the kick you just played? Try the relevant workflow before comparing track counts. One Doinua DRUMS track carries a whole kit.

### I want a particular sound

| Firmware | A good reason to choose it |
|---|---|
| [FMini-1][fmini-1] or [FM-106][fm-106] | Spend a session with a Minimoog Model D style instrument or a Juno-106 style synth. FM-106 also documents a dedicated patch librarian. |
| [OberVave][obervave] or [Bass Something 2][bass-something-2] | Explore an analog-style polysynth with cross-modulation and four tracks, or a Bass Station II inspired mono instrument with patch exchange. |
| [April OS][april-os] | Build around recordings, with a sample and loop editor, multiple sample slots and an eight-track sequencer. |
| **Doinua** | Keep the notes and change the instrument. Use the same melody to compare a lead, an organ and, in Studio, a pad made from a slice of your own recording. |

**Try one sample in four roles.** [Listen to a 12-second comparison](https://github.com/ekhve/Doinua/blob/4df35235986a0148a02647f6dc986aab3c5409df/docs/labs/manual-listening/one-slice.wav) recorded in the Studio simulator. First hear the drum slice on its own. Grain sustains a moment from the hit, the vocoder uses its rhythm to shape a piano chord, then Scratch moves it back and forth. [See how the same MY KIT key supplies each sound](manual/studio/10-one-slice.md). Both editions can sample over USB and resample their own output. The last three examples require Studio.

Doinua shares code or sounds with several projects here. Its [credits](../README.md#licence) explain which parts came across. Sharing an engine doesn't imply the same controls, voice count, file formats or preset library. If a particular patch editor is essential to you, check its own firmware first.

## When the player is a child

**Doinua Learn has a Game mode for children.** In Unicorn Jump the child controls the pace. Any key advances the song in Easy. In Key, the child looks for the lit note. An adult can record a familiar sequence of notes into a MY SONG slot, then hand the FM-1 back. The game waits at each fence, so a pause to find a key is fine.

- For a small child who wants to press anything and hear something straight away, [PurpleMonkey][PurpleMonkeyFM1] offers pentatonic notes, drums, a backing beat and animal friends without menus.
- For focused study, [FM1 Pocket Tutor][fm1-pocket-tutor] uses lit keys and lesson pages for notes, scales, chords and progressions.
- For a family sharing one instrument, [Doinua Learn](manual/learn/README.md) lets a child play a game, an adult try a guided first lesson and either of them make a song in Producer. The games are optional and only in Learn.

[Try Unicorn Jump](manual/learn/ref-game-unicorn.md) · [Try the Guided lesson](manual/learn/ref-guided.md)

## What to check before switching

- **Song storage.** Doinua keeps one song with up to 16 sequences. You can repeat a sequence in the arrangement. If you need a library of independently saved songs on the device, weigh that limit carefully.
- **Edition.** Studio has six tracks and 13 pitched engines. Learn has four and ten respectively. Keep shared parts on tracks 1–4 and choose engines in both editions. [See the build differences](VARIANTS.md).
- **Voice budget.** Tracks and notes are different counts. A chord uses multiple voices. The tracks share a maximum of 12 sounding notes, with lower limits for some engines and demanding combinations. [Read about polyphony](manual/studio/ref-sound-browser.md#how-many-notes-at-once).
- **Your existing music.** Firmware projects can use the same flash storage. Back up with your current firmware’s tools first. Use the [browser emulator](../README.md#play-it-in-the-browser) to try a package without replacing the firmware on your instrument.

## How this comparison was made

This is a guide by the Doinua project to a selection of community firmwares for the M-VAVE FM-1. It compares documented ways of working. The project links point to the README revisions reviewed, so later releases may differ. The Doinua examples use the [manual’s key sequences](manual/shots.json) and [listening tests](manual/play_examples.py) on the Studio and Learn hosts. No side-by-side hardware measurements of sound quality, timing, reliability or battery life were made. For features outside these examples, check the project’s current manual.

[Felucca]: https://github.com/hugelton/Felucca/blob/b8e9fde1197b7491d96a0f1cd992a5b0729f3ff4/README.md
[Fune]: https://github.com/hugelton/Fune/blob/03dfa85cfabd401a3e1e0d555a0b2df69d267d56/README.md
[melodee]: https://github.com/keremimo/melodee/blob/1ddfeaaf3a86d5516bbb5880c4406cb343f85d20/README.md
[r10.groove]: https://github.com/r10makesbeats/r10.groove/blob/b113bb2e266ff27e1f32e2ab68c780b4c28557ca/README.md
[sloop-fm1]: https://github.com/isod89/sloop-fm1/blob/bac9c05ea7627449405aa10e48da21d75b6c8c56/README.md
[CoralFlower]: https://github.com/FicusFicusov/CoralFlower/blob/c87f7a947cea205cab21125a6e0b64a8a0ff497b/README.md
[fm1-chord]: https://github.com/math0ne/fm1-chord/blob/377235d9f39a362e673f8fd60a26f0b1748218e7/README.md
[chordboy-firmware]: https://github.com/boydotdev/chordboy-firmware/blob/4acbdb8e68ed34b4f31ff778fdbc9ac189105a92/README.md
[jazzy]: https://github.com/jazzyrhythmer/jazzy/blob/560978a9e8ea0880621b0bbb3708829f1bd51a14/README.md
[pocketband]: https://github.com/elpabl0/pocketband/blob/b5ebb06164017918afd567ac6bca5cd272dc2763/README.md
[fm1-composer]: https://github.com/cindulasai/fm1-composer/blob/f2bab89e047054f2d93b8ba57c17833b983f76bc/README.md
[fm1-pocket-tutor]: https://github.com/wellingtonsaam/fm1-pocket-tutor/blob/1eedb7e61f81fb2d11a9096ee79d0fd998660f39/README.md
[PurpleMonkeyFM1]: https://github.com/Quixotic7/PurpleMonkeyFM1/blob/1fa36453a4d61db60fe0842dbe5cd61de2971368/README.md
[fmini-1]: https://github.com/ruppert/fmini-1/blob/1feeb80e1fbb5898c724dac1cc9f67b0b4f5ed1f/README.md
[fm-106]: https://github.com/PatttF/fm-106/blob/a17aeb58bb248933faab1075954cdc2753f8f344/README.md
[april-os]: https://github.com/beashoko/april-os/blob/7f569219daefecd117c05eed0eebc597b31c6d27/README.md
[obervave]: https://github.com/zvenson/obervave/blob/f90e541a7748b0922be3ff7a2c43deafe7660dbf/README.md
[bass-something-2]: https://github.com/imijes/bass-something-2/blob/5638d6cb102d827c4b6f2c8e0c9babde8aa2eff9/README.md
