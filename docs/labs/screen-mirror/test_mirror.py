# SPDX-License-Identifier: GPL-3.0-only
"""Browser checks for both the self-contained demo and local live transport."""
import base64
import io
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageChops
from playwright.sync_api import sync_playwright
from mirror import HERE, REFS, SCENES


def compare(page, ref):
    data = page.locator("canvas").evaluate("c => c.toDataURL().split(',')[1]")
    got = Image.open(io.BytesIO(base64.b64decode(data))).convert("RGB")
    assert not ImageChops.difference(got, Image.open(ref).convert("RGB")).getbbox(), ref


def test_browser(browser, tmp):
    page = browser.new_page(viewport={"width": 1240, "height": 830})
    errors = []
    page.on("pageerror", lambda exc: errors.append(str(exc)))
    page.set_content((HERE / "index.html").read_text())
    page.click("#back")
    page.screenshot(path=str(tmp / "desktop.png"))
    for name, (scenario, times) in SCENES.items():
        page.select_option("#scene", name)
        for t in times:
            compare(page, REFS / f"companion_{scenario}_{t}.png")
            page.click("#next")
    page.click("#play")
    page.wait_for_function("document.querySelector('#counter').textContent.startsWith('2')")
    page.click("#play")
    page.set_viewport_size({"width": 390, "height": 844})
    page.select_option("#scene", "Chord pads")
    page.click("#back")
    assert page.evaluate("document.body.scrollWidth <= innerWidth")
    page.screenshot(path=str(tmp / "phone.png"), full_page=True)
    with page.expect_download() as save:
        page.click("#save")
    assert Image.open(save.value.path()).size == (240, 240)
    page.click("#expand")
    page.wait_for_function("document.fullscreenElement || document.querySelector('#stage.focus')")
    page.click("canvas")
    page.wait_for_function("!document.fullscreenElement && !document.querySelector('#stage.focus')")
    page.evaluate("document.querySelector('#stage').requestFullscreen = undefined")
    page.click("#expand")
    assert page.is_visible("#stage.focus")
    page.keyboard.press("Escape")
    assert not page.is_visible("#stage.focus")

    path = tmp / "lcd.ppm"
    proc = subprocess.Popen([sys.executable, HERE / "mirror.py", "--watch", path, "--port", "0"],
                            stdout=subprocess.PIPE, text=True)
    try:
        page.goto(proc.stdout.readline().strip(), wait_until="domcontentloaded")
        assert page.is_disabled("#save")
        for t in [1250, 1500, 1900]:
            ref = REFS / f"companion_pads_colour_labels_{t}.png"
            before = page.locator("canvas").evaluate("c => c.toDataURL()")
            Image.open(ref).save(tmp / "next.ppm")
            (tmp / "next.ppm").replace(path)
            page.wait_for_function("s=>document.querySelector('canvas').toDataURL()!==s", arg=before)
            compare(page, ref)
        page.reload(wait_until="domcontentloaded")
        page.wait_for_selector("#status.live")
        compare(page, ref)
        path.unlink()
        page.wait_for_selector("#save:disabled")
        assert not errors, errors
    finally:
        proc.terminate()
        proc.wait()
        page.close()


if __name__ == "__main__":
    with sync_playwright() as pw, tempfile.TemporaryDirectory() as work:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        try:
            test_browser(browser, Path(work))
            if "--screens" in sys.argv:
                for name in ("phone.png", "desktop.png"):
                    shutil.copyfile(Path(work) / name, HERE / name)
        finally:
            browser.close()
    print("PASS: 15 full and delta LCD captures, playback, PNG, fullscreen, feed updates and reconnect")
