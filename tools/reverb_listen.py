"""Offline #150 listening targets. These impulse responses do not run on the FM-1."""
from pathlib import Path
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
