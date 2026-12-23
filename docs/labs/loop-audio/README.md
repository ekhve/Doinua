# Lift · Three passes through the Studio engine

Listen to the same four bars at 100 BPM. These stereo clips come from Doinua Studio's host simulator on 1fac99a via scripted MIDI on channels 1, 2 and 10. The [workshop](https://github.com/ekhve/Doinua/tree/codex-loop-workshop/docs/labs/afterbeat) supplies the note choices. No FM-1 was recorded.

1. [Root positions](root-straight.wav) · Count four beats on each chord. Sing along with the highest note.
2. [Smooth voicing](smooth-straight.wav) · Listen again around 2.4 seconds. The first chord is identical. The keyboard now takes a shorter route into the second chord. Bass and drums stay put.
3. [Smooth with a late snare](smooth-late.wav) · Clap on beats two and four. The second snare in every bar lands 50 ms late, two ticks on Doinua's clock. Everything else is the same.

For a blind comparison, play clips 2 and 3 out of order. Which one makes you want to move? In GitHub use Download raw file if your browser has no inline audio player.

To repeat, build the Studio host simulator with python3 tools/build.py --host-only companion, then run this host.py from the workshop checkout with the path to build/companion/app-host. All three performances use the same velocities and output gain.
