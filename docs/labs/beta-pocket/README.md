# Explore a loop several ways

[Story #330](https://github.com/ekhve/Doinua/issues/330) · [Screens, listening examples and proposed acceptance scenarios](https://github.com/ekhve/Doinua/tree/codex-pads-sustain-review/docs/labs/beta-pocket-review)

Build Studio and Learn with the pinned tools. From the repository root run

```sh
python3 docs/labs/beta-pocket/audition.py work/pocket
python3 factory/run.py --discard-passing-raw --no-build docs/labs/beta-pocket/*.json
python3 factory/run.py --discard-passing-raw --no-build --app companion-learn docs/labs/beta-pocket/*.json
sh docs/labs/check-chord-firmware.sh
node --test docs/labs/arp-grooves.test.cjs
python3 docs/labs/arp-host.py
```

The audition checks MIDI pitches, repeated voicings and matched attack times and velocities. It trims the setup from the WAVs and fades the last 500 frames. The original host MIDI logs and PNGs sit beside them. Use `--specs` after the output directory to regenerate the draft JSON files. They use Factory's normal runner while the owner reviews the scenarios. Existing Trap Burst references remain in force.
