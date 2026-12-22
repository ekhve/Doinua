# SPDX-License-Identifier: GPL-3.0-only
"""Run from a Doinua checkout with the Part 2 shots and a Studio app-host."""
import json
from pathlib import Path
import subprocess
import tempfile
import wave

import numpy as np


shots = json.loads(Path("docs/manual/shots.json").read_text())["shots"]
keys = next(s["keys"] for s in shots if s["id"] == "lesson-show")
# Turn off the metronome on the first REC card. The four count-in clicks remain.
keys = keys.replace("3000:e5:+1", "3000:e5:+1,3100:e4:-6")
with tempfile.TemporaryDirectory() as out:
    subprocess.run(["build/companion/app-host", "--ms", "64000", "--keys", keys,
                    "--out", out, "--snap", "59700"], check=True)
    with wave.open(str(Path(out) / "audio.wav"), "rb") as src:
        rate, channels = src.getframerate(), src.getnchannels()
        assert src.getsampwidth() == 2
        samples = np.frombuffer(src.readframes(src.getnframes()), dtype="<i2").reshape(-1, channels)


def excerpt(name, start, beats):
    audio = samples[start * rate // 1000:][:round(beats * rate * 60 / 90)].astype(float)
    assert len(audio) == round(beats * rate * 60 / 90)
    print(name, np.abs(audio).max(), np.round(np.sqrt(np.mean(audio**2, axis=0))))
    # Preserve the mix. Fade only the cut at the end of the loop.
    audio[-rate // 50:] *= np.linspace(1, 0, rate // 50)[:, None]
    with wave.open(str(Path(__file__).with_name(name + ".wav")), "wb") as dst:
        dst.setparams((channels, 2, rate, 0, "NONE", "not compressed"))
        dst.writeframes(audio.astype("<i2").tobytes())


excerpt("01-beat", 6667, 8)
excerpt("02-chords", 18367, 8)
excerpt("03-bass", 29667, 8)
excerpt("04-song", 53000, 16)
