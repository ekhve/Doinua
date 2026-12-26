<!-- Generated from ../ref-installing.md -->
[Doinua Studio · Chapters](README.md)   ·   [← Previous](ref-song-kept.md)

## Installing, and the two flash chips

FM-1s are made with one of two 1 MiB flash chips: the original **Puya P25Q80H** (JEDEC ID 0x856014) and, on newer units,
the **UCUN UC25HQ80** (0xB36014). fm1-scales saves and updates on both (D-010), as Felucca 1.8.2 (its stable line),
Melodee 1.6.0 and CoralFlower 0.7 do. Not yet tried on a unit with the newer chip.

If a unit with the newer chip runs a firmware that does not know it (Felucca 1.8.1 or older, for example), that firmware
cannot start an update: hold **OCT−** and **OCT+** for 5 seconds to reach the chip's own update mode, put the official
M-VAVE V15 back with a tool such as M-Flasher, then install fm1-scales.

---

[Doinua Studio · Chapters](README.md)   ·   [← Previous](ref-song-kept.md)
