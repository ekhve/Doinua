"""Render the #150 acoustic targets and the companion firmware’s SPACE A/B."""
from pathlib import Path
import subprocess
import wave

import numpy as np


def read_host(name):
    with wave.open(f"work/{name}/audio.wav", "rb") as wav:
        assert wav.getsampwidth() == 2
        rate = wav.getframerate()
        samples = np.frombuffer(wav.readframes(wav.getnframes()), "<i2")
        mono = samples.reshape(-1, wav.getnchannels()).mean(axis=1)
    mono = mono[round(0.90 * rate):]
    assert np.max(abs(mono)) > 100
    return mono / np.max(abs(mono)), rate


def response(rate, decay, onset, reflections):
    """Early paths in ms, followed by a diffuse field with faster treble decay."""
    rng = np.random.default_rng(150)
    time = np.arange(round(rate * decay * 1.25)) / rate
    wet = np.zeros_like(time)
    for delay, gain in reflections:
        wet[round(rate * delay / 1000)] += gain
    age = np.maximum(0, time - onset)
    noise = rng.normal(size=len(time))
    low = np.convolve(noise, np.hanning(21) / 10, "same")
    mid = np.convolve(noise, np.hanning(7) / 3, "same")
    field = (low * 10 ** (-3 * age / decay)
             + (mid - low) * 10 ** (-4 * age / decay)
             + (noise - mid) * 10 ** (-7 * age / decay))
    field *= 1 - np.exp(-age / 0.012)
    wet += field / np.linalg.norm(field)
    return wet


def convolve(signal, impulse):
    size = 1 << (len(signal) + len(impulse) - 2).bit_length()
    product = np.fft.rfft(signal, size) * np.fft.rfft(impulse, size)
    return np.fft.irfft(product, size)[:len(signal)]


def write_clip(name, samples, rate):
    pcm = np.rint(samples * 32767)
    assert np.isfinite(pcm).all() and np.max(abs(pcm)) < 32767
    with wave.open(str(Path("work/listen") / (name + ".wav")), "wb") as wav:
        wav.setparams((2, 2, rate, 0, "NONE", "NONE"))
        wav.writeframes(np.repeat(pcm.astype("<i2"), 2).tobytes())


snare, rate = read_host("snare")
keys, key_rate = read_host("keys")
assert rate == key_rate
dry = np.concatenate((snare, keys))
clips = {"00-dry": dry}
spaces = {
    "01-room": (0.72, 0.013, [(5.3, .32), (8.7, -.21), (13.4, .18), (18.9, .14), (26.1, -.09)]),
    "02-plate": (1.43, 0.005, [(4.6, .08), (7.2, -.06)]),
    "03-hall": (2.18, 0.036, [(18.2, .22), (26.7, -.17), (38.3, .15), (53.4, -.12), (69.8, .10)]),
}
for name, parameters in spaces.items():
    impulse = response(rate, *parameters)
    wet = convolve(dry, impulse)
    wet *= 0.32 * np.linalg.norm(dry) / np.linalg.norm(wet)
    assert np.max(abs(wet[:round(.09 * rate)])) < 1e-6
    assert np.linalg.norm(wet[round(.45 * rate):rate]) > 0
    clips[name] = dry + wet

# One gain for the entire set keeps the direct sound identical.
gain = 0.8 / max(np.max(abs(clip)) for clip in clips.values())
for name, clip in clips.items():
    write_clip(name, clip * gain, rate)
    print(name, "peak", np.max(abs(clip * gain)), "RMS", np.mean((clip * gain)**2)**.5)


def render_firmware_snare(name, reverb_type, send):
    """Render the companion's actual SPACE routing and DSP, at unchanged gain."""
    keys = [
        "900:e1:+3", "1000:G3@100", "1050:G3^",
        "1100:EDIT", "1130:EDIT^", "1160:EDIT", "1190:EDIT^",
        "1220:EDIT", "1250:EDIT^", "1280:EDIT", "1310:EDIT^",
        f"1400:e5:{send:+d}",
        "1600:FX", "1650:FX^", "1750:FX", "1800:FX^",
        "1900:FX", "1950:FX^",
    ]
    # SPACE K3 selects reverb TYPE. K2 changes only delay feedback.
    keys += [f"{2100 + 80 * i}:K3:+1" for i in range(reverb_type)]
    keys += ["2600:G3@100", "2700:G3^"]
    out = Path("work") / name
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["build/companion/app-host", "--ms", "7600", "--keys", ",".join(keys),
         "--out", str(out), "--snap", "1500,2030,2450"],
        check=True,
    )
    with wave.open(str(out / "audio.wav"), "rb") as wav:
        params = wav.getparams()
        assert params.sampwidth == 2, params
        wav.setpos(round(2.5 * params.framerate))
        audio = wav.readframes(params.nframes - wav.tell())
    with wave.open(str(Path("work/listen") / (name + ".wav")), "wb") as wav:
        wav.setparams(params)
        wav.writeframes(audio)
    return np.frombuffer(audio, "<i2").reshape(-1, params.nchannels), params.framerate


def space_frame(name):
    """Check that the test enters SPACE and turns its type before the hit."""
    out = Path("work") / name
    before = (out / "lcd_2030.ppm").read_bytes()
    after = (out / "lcd_2450.ppm").read_bytes()
    assert before != after, f"{name}: changing SPACE type did not change the panel"
    return after


if __name__ == "__main__":
    dry, rate = render_firmware_snare("10-firmware-dry", 2, -10)
    plate, plate_rate = render_firmware_snare("11-firmware-plate", 1, 10)
    hall, hall_rate = render_firmware_snare("12-firmware-hall", 2, 10)
    assert rate == plate_rate == hall_rate
    assert space_frame("11-firmware-plate") != space_frame("12-firmware-hall"), (
        "Plate and Hall selected the same panel state"
    )
    attack = slice(round(.10 * rate), round(.105 * rate))
    assert np.max(np.abs(dry[attack].astype(np.int32))) > 100, "snare onset missing"
    assert np.array_equal(dry[attack], plate[attack]), "Plate changed the dry attack"
    assert np.array_equal(dry[attack], hall[attack]), "Hall changed the dry attack"
    tail = slice(round(.35 * rate), round(1.50 * rate))
    for name, wet in (("Plate", plate), ("Hall", hall)):
        delta = wet[tail].astype(np.float64) - dry[tail]
        rms = np.sqrt(np.mean(delta ** 2))
        print(f"Compiled {name} tail difference from dry: {rms:.2f} PCM RMS")
        assert rms > 1, f"{name} has no audible tail above dry"
    assert not np.array_equal(plate[tail], hall[tail]), "Plate and Hall produced the same tail"
