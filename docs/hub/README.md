# The Firmware Hub card

`fmhub.json` (repository root) describes Doinua on [The Firmware Hub](https://thefirmwarehub.com/). The hub reads it from
`main` every few hours. `card.png` (240×240) is its picture: Studio's MIX screen, an approved frame
(`factory/approved/companion_mix_custom_1800.png`). `card-learn.png` is Learn's (the unicorn game), for when Learn has
a card of its own.

A release (`.github/workflows/release.yml`) attaches `doinua-studio.fwsc` and `doinua-learn.fwsc`; the hub offers
the newest release with a `.fwsc`.
