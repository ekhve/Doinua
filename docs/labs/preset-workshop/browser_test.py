# SPDX-License-Identifier: GPL-3.0-only
"""Optional Chromium smoke test with Playwright, serving the standalone file in memory."""
from pathlib import Path
import io
import wave
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium')
    p = browser.new_page(viewport={'width': 1100, 'height': 865})
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.route('http://localhost/**', lambda r: r.fulfill(
        path=Path(__file__).with_name('Doinua.html'), content_type='text/html'))
    p.goto('http://localhost/')
    p.select_option('#note', value='bass')
    p.click('#play')
    p.wait_for_function('!!loop && loop.nodes.size > 0')
    p.evaluate('window.started=loop')
    p.locator('#dials button[value="1"]').first.click()
    assert p.evaluate('loop===window.started')
    p.click('#undo')
    for mode in ('chords', 'lead'):
        p.select_option('#note', value=mode)
        assert p.evaluate('loop.nodes.size>0')
    p.click('#stop')
    p.select_option('#note', value='60')
    p.click('summary')
    raw = p.evaluate('Array.from(render(current,60,true))')
    wav = io.BytesIO()
    with wave.open(wav, 'wb') as f:
        f.setparams((2, 2, 44100, 0, 'NONE', ''))
        f.writeframes(b''.join(n.to_bytes(2, 'little', signed=True) for n in raw))
    def upload(data):
        p.set_input_files('#wav', dict(name='brass.wav', mimeType='audio/wav', buffer=data))
    upload(b'bad file')
    p.wait_for_function("document.querySelector('#progress').textContent.includes('RIFF')")
    assert p.locator('#search').is_disabled()
    upload(wav.getvalue())
    p.click('#search')
    p.click('#search')
    assert p.locator('#matches button').count()==0
    p.click('#search')
    first = p.locator('#matches button').first
    first.wait_for(timeout=90000)
    assert p.locator('#matches button').count()==13
    assert 'Juno-106 / Brass' in first.inner_text()
    p.select_option('#note', value='chords')
    first.click()
    p.wait_for_function('!!loop && loop.nodes.size > 0')
    p.click('#stop')
    p.set_viewport_size({'width':365, 'height':825})
    assert p.evaluate('document.body.scrollWidth <= 365')
    assert not errors, errors
    browser.close()
    print('Browser loops, knob edits, WAV search, invalid files, cancellation and mobile width passed.')
