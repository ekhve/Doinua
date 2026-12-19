#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the TAKE codec and two higher-quality options without changing firmware."""
import argparse
import base64
import html
import io
import json
import math
import struct
import wave
from pathlib import Path

from gen_images import IMA_IDX, IMA_STEP, ima_encode

RATE = 44100
ROOT = Path(__file__).resolve().parents[1]


def pcm16(value):
    return min(32767, max(-32768, round(value)))


def read_source(path):
    with wave.open(str(path), "rb") as src:
        channels, width, rate = src.getnchannels(), src.getsampwidth(), src.getframerate()
        if width not in (2, 3) or rate < 1:
            raise ValueError(f"{path}: expected a 16- or 24-bit PCM WAV")
        frames = src.readframes(min(src.getnframes(), rate * 2))
    values = [int.from_bytes(frames[i:i + width], "little", signed=True) / (1 << (8 * width - 16))
              for i in range(0, len(frames), width)]
    mono = [sum(values[i:i + channels]) / channels for i in range(0, len(values), channels)]
    if not mono:
        raise ValueError(f"{path}: empty WAV")
    if rate == RATE:
        return [pcm16(v) for v in mono], rate
    # Match the audition clock across files. The stock hits and the recommended
    # submission rate are checked in the listening report.
    out = []
    for i in range(round(len(mono) * RATE / rate)):
        at = i * rate / RATE
        a = min(int(at), len(mono) - 1)
        b = min(a + 1, len(mono) - 1)
        out.append(pcm16(mono[a] + (mono[b] - mono[a]) * (at - int(at))))
    return out, rate


def bass_fixture():
    out = []
    for i in range(RATE * 3 // 4):
        t = i / RATE
        phase = 2 * math.pi * 55 * t
        tone = math.sin(phase) + .27 * math.sin(2 * phase) + .18 * math.sin(3 * phase)
        attack = .24 * math.sin(2 * math.pi * 780 * t) * math.exp(-t * 85)
        out.append(pcm16(17500 * (tone + attack) * min(1, t / .004) * math.exp(-t * 5)))
    return out


def adpcm_roundtrip(pcm):
    packed = ima_encode(pcm)
    pred, idx = 0, 0
    decoded = []
    for i in range(len(pcm)):
        nib = (packed[i // 2] >> (4 * (i % 2))) & 15
        step = IMA_STEP[idx]
        delta = (step >> 3) + (step if nib & 4 else 0)
        delta += (step >> 1) if nib & 2 else 0
        delta += (step >> 2) if nib & 1 else 0
        pred = pcm16(pred + (-delta if nib & 8 else delta))
        idx = min(88, max(0, idx + IMA_IDX[nib]))
        decoded.append(pred)
    return decoded


def current_take(pcm):
    # TAKE averages pairs before encoding. At root pitch, the drum
    # renderer interpolates between the resulting 22.05 kHz points.
    down = [(pcm[i] + pcm[i + 1]) >> 1 for i in range(0, len(pcm) - 1, 2)]
    decoded = adpcm_roundtrip(down)
    out = []
    for i, sample in enumerate(decoded):
        second = decoded[min(i + 1, len(decoded) - 1)]
        out.extend((sample, (sample + second) >> 1))
    return out


def rms(pcm):
    return math.sqrt(sum(x * x for x in pcm) / len(pcm))


def level_match(versions):
    # Match RMS within each sound, keeping every peak below full scale.
    target = min(min(rms(pcm), 30000 * rms(pcm) / max(map(abs, pcm))) for pcm in versions)
    gains = [target / rms(pcm) for pcm in versions]
    return [[pcm16(x * gain) for x in pcm] for pcm, gain in zip(versions, gains)]


def wave_bytes(pcm):
    data = io.BytesIO()
    with wave.open(data, "wb") as w:
        w.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        w.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))
    return data.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--kick", type=Path, default=ROOT / "kits/user/01-kick1.wav")
    parser.add_argument("--snare", type=Path, default=ROOT / "kits/user/03-snare1.wav")
    parser.add_argument("--bass", type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    kick, kick_rate = read_source(args.kick)
    snare, snare_rate = read_source(args.snare)
    bass, bass_rate = read_source(args.bass) if args.bass else (bass_fixture(), RATE)
    sections = []
    labels = ["Current TAKE · 22.05 kHz ADPCM", "Candidate · 44.1 kHz ADPCM",
              "Reference · 44.1 kHz 16-bit PCM"]
    for name, pcm, source_rate, order in (
        ("Kick", kick, kick_rate, (2, 0, 1)),
        ("Snare", snare, snare_rate, (1, 2, 0)),
        ("Bass", bass, bass_rate, (0, 1, 2)),
    ):
        pcm = pcm[:len(pcm) // 2 * 2]
        versions = [current_take(pcm), adpcm_roundtrip(pcm), pcm]
        if len(pcm) < 4 or len({len(v) for v in versions}) != 1 or any(rms(v) <= 0 for v in versions):
            raise ValueError(f"{name}: silent, incomplete, or unmatched render")
        matched = level_match(versions)
        if max(map(rms, matched)) - min(map(rms, matched)) > 1:
            raise ValueError(f"{name}: RMS mismatch")
        if any(max(map(abs, v)) > 30001 for v in matched):
            raise ValueError(f"{name}: insufficient headroom")
        print(f"{name}: source {source_rate} Hz, {len(pcm) / RATE:.3f} s, "
              f"RMS {[round(rms(v), 1) for v in matched]}")
        encoded = []
        for letter, index in zip("ABC", order):
            take = matched[index]
            # Three identical hits per button make transient comparison easier.
            data = wave_bytes((take + [0] * (RATE // 3)) * 3)
            (args.out / f"{name.lower()}-{letter}.wav").write_bytes(data)
            encoded.append(f'<label>{letter}<audio controls preload="none" '
                           f'src="data:audio/wav;base64,{base64.b64encode(data).decode()}"></audio></label>')
        legend = " · ".join(f"{letter} = {labels[i]}" for letter, i in zip("ABC", order))
        sections.append(f"<section><h2>{name}</h2><p>Source rate {source_rate:,} Hz</p>"
                        + "".join(encoded) + f"<details><summary>Reveal formats</summary>{html.escape(legend)}</details></section>")
    browser = (Path(__file__).with_name("sample_quality_upload.js")).read_text(encoding="utf-8")
    tables = f"const IMA_STEP={json.dumps(IMA_STEP)}; const IMA_IDX={json.dumps(IMA_IDX)};"
    (args.out / "sample-quality.html").write_text(
        '<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width">'
        '<title>Doinua sample quality audition</title><style>:root{color-scheme:dark;font:16px system-ui}'
        'body{max-width:760px;margin:2rem auto;padding:0 1rem;background:#131722;color:#eef1f7}'
        'section{padding:1rem;margin:1rem 0;border:1px solid #536078;border-radius:.65rem}'
        'label{display:flex;align-items:center;gap:1rem;margin:.5rem 0}audio{max-width:90%}</style>'
        '<h1>Sample quality audition</h1><p>Compare A, B and C for each sound, then reveal the formats. '
        'Each button repeats the same hit at matched level. Listen to the kick attack, snare crack and bass tail.</p>'
        '<p>Software renders using the existing USER kit kick and snare by default, with a synthesized bass fixture. '
        'The render isolates the rate and codec. It leaves out device output, playback effects and USB transport.</p>'
        + '<section><h2>Try your recording</h2><p>The file stays in this browser. Compare up to five seconds at a time. A, B and C keep the same formats as you change the start time. Reopen the file to shuffle them.</p>'
          '<label>Open audio <input id="upload-file" type="file" accept="audio/*,.wav"></label>'
          '<label>Start (seconds) <input id="upload-start" type="number" step=".01" min="0" value="0">'
          '<button id="upload-render" disabled>Compare again</button></label>'
          '<p id="upload-status" role="status"></p><div id="upload-clips"></div>'
          '<details id="upload-reveal" hidden><summary>Reveal formats</summary><p id="upload-formats"></p></details></section>'
        + "".join(sections)
        + '<script>for(const a of document.querySelectorAll("audio"))a.onplay=()=>'
          'document.querySelectorAll("audio").forEach(b=>{if(a!==b){b.pause();b.currentTime=0}});</script>'
        + '<script id="upload-js">' + tables + browser + '\ninitUpload();</script></html>',
        encoding="utf-8")


if __name__ == "__main__":
    main()
