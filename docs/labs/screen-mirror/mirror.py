# SPDX-License-Identifier: GPL-3.0-only
"""Build a portable display lab, or serve one simulator LCD file read-only."""
import argparse
import base64
import json
import secrets
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
REFS = HERE.parents[2] / "factory" / "approved"
SCENES = {
    "Chord pads": ("pads_colour_labels", [1250, 1500, 1900]),
    "Sound edit": ("sound_edit", [3830, 4160, 4550, 6200]),
    "FX chain": ("mix_chain", [1350, 1800, 2200, 2700]),
    "Sequence": ("seq_sequence", [3500, 3950, 6000, 6450]),
}


def panel(path):
    with Image.open(path, formats=("PPM", "PNG")) as image:
        if image.size != (240, 240):
            raise ValueError("Expected a 240 × 240 LCD capture")
        rgb = image.convert("RGB").tobytes()
    # Invert the host's floor(channel * 255 / max) exactly.
    return [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            for r, g, b in zip(rgb[0::3], rgb[1::3], rgb[2::3])]


def encode(frame, previous=None):
    """Address a 40-pixel strip. Bit 15 selects raw data instead of runs."""
    out = bytearray()
    for start in range(0, 57600, 40):
        line = frame[start:start + 40]
        if previous is not None and line == previous[start:start + 40]:
            continue
        runs = bytearray()
        for i, pixel in enumerate(line):
            if i and pixel == line[i - 1]:
                runs[-3] += 1
            else:
                runs.extend((1, pixel >> 8, pixel & 255))
        address = start // 40
        if len(runs) >= 80:
            address |= 0x8000
            runs = b"".join(v.to_bytes(2, "big") for v in line)
        out.extend(address.to_bytes(2, "big"))
        out.extend(runs)
    return base64.b64encode(out).decode("ascii")


def build():
    demos = {}
    for name, (scenario, times) in SCENES.items():
        previous = None
        demos[name] = []
        for ms in times:
            frame = panel(REFS / f"companion_{scenario}_{ms}.png")
            demos[name].append(encode(frame, previous))
            previous = frame
    page = (HERE / "template.html").read_text().replace("/*CAPTURES*/{}", json.dumps(demos))
    (HERE / "index.html").write_text(page)


def serve(path, bind, port):
    # Only the chosen LCD and the viewer are served. No directory listing or input commands.
    token = "/" + secrets.token_urlsafe(18) + "/"
    page = (HERE / "index.html").read_bytes().replace(b'data-feed=""', b'data-feed="lcd"')

    class Viewer(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            if self.path not in (token, token + "lcd"):
                self.send_error(404)
                return
            stream = self.path.endswith("/lcd")
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream" if stream else "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Referrer-Policy", "no-referrer")
            self.end_headers()
            if not stream:
                self.wfile.write(page)
                return
            stamp = previous = None
            try:
                while True:
                    try:
                        stat = path.stat()
                        current = (stat.st_ino, stat.st_mtime_ns, stat.st_size)
                        if current != stamp:
                            frame = panel(path)
                            data = encode(frame, previous)
                            if data:
                                self.wfile.write(f"data: {data}\n\n".encode())
                            previous, stamp = frame, current
                    except (OSError, ValueError):
                        if previous is not None:
                            self.wfile.write(b"event: missing\ndata: waiting\n\n")
                        stamp = previous = None
                    self.wfile.write(b": keepalive\n\n")
                    self.wfile.flush()
                    time.sleep(0.125)
            except (BrokenPipeError, ConnectionResetError):
                return

    with ThreadingHTTPServer((bind, port), Viewer) as server:
        print(f"http://{bind}:{server.server_port}{token}", flush=True)
        server.serve_forever()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--watch", type=Path, help="a 240x240 PPM or PNG panel file")
    parser.add_argument("--bind", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    opts = parser.parse_args()
    if opts.watch:
        serve(opts.watch, opts.bind, opts.port)
    else:
        build()
