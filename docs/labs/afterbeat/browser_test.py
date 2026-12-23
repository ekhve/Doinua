# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import tempfile
import json
import sys
import shutil
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parent
with sync_playwright() as pw, tempfile.TemporaryDirectory() as tmp:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"), args=['--no-sandbox'])
    p = browser.new_page(viewport={'width': 1000, 'height': 850})
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.set_content((root/'Doinua.html').read_text())
    assert not errors, errors
    assert p.locator('#bars button').count()==4
    def click(selector):
        p.locator(selector).first.click(timeout=3000)
    def save(selector, filename):
        with p.expect_download(timeout=4000) as event:
            click(selector)
        path=Path(tmp)/filename
        event.value.save_as(path)
        return path
    def shot(name):
        if '--pictures' in sys.argv:
            p.screenshot(path=str(root/(name+'.png')),full_page=True)
    shot('harmony')
    click('#live')
    p.keyboard.press('a')
    assert p.evaluate('draft[0][0]')==60
    click('#stop')
    assert p.evaluate('state.melody[0][0]') is None
    click('#live')
    p.keyboard.press('d')
    p.wait_for_function('!live',timeout=15000)
    assert p.evaluate('state.melody[0][0]')==64
    click('#play')
    click('#root')
    click('#smooth')
    click('#record')
    for i in [1,5,8,12]:
        click(f'#keys button:nth-child({i})')
    before=p.evaluate('JSON.stringify(state.melody)')
    before_chords=p.evaluate('JSON.stringify(state.chords)')
    click('#auto')
    assert p.evaluate('Array.isArray(trial)')
    click('#cancel')
    assert before_chords==p.evaluate('JSON.stringify(current().chords)')
    click('#choices button')
    click('#keep')
    click('#restore')
    assert before==p.evaluate('JSON.stringify(state.melody)')
    click('#stop')
    click('[data-tab=timing]')
    p.locator('#offset').fill('2')
    assert p.evaluate('state.offsets.snare12')==2
    shot('timing')
    click('[data-tab=custom]')
    p.locator('#knobs select').first.select_option('2')
    assert p.evaluate('assignments')==[2,1,0,3]
    click('#stop')
    click('[data-tab=kit]')
    click('#take')
    click('#put')
    assert 'Over budget' in p.inner_text('#status')
    p.locator('#end').fill('22050')
    click('#chop')
    assert p.locator('#pads .filled').count()==4
    assert '11025 /' in p.inner_text('#budget')
    shot('kit')
    click('#pads button')
    click('#edit')
    clip=save('#trimWav','trim.wav')
    assert clip.read_bytes()[:4]==b'RIFF'
    kit=save('#save','kit.json')
    old=p.evaluate('Array.from(packed.packed)')
    p.locator('#file').set_input_files(clip)
    p.wait_for_function('sources.length===2')
    click('#take')
    click('#put')
    assert old==p.evaluate('Array.from(packed.packed)')
    p.goto('about:blank')
    p.set_content((root/'Doinua.html').read_text())
    p.locator('#load').set_input_files(kit)
    p.wait_for_function('slots[0]!==null')
    assert old==p.evaluate('Array.from(packed.packed)')
    bad=json.loads(kit.read_text())
    bad['slots'][0]['end']=10**8
    kit.write_text(json.dumps(bad))
    p.locator('#load').set_input_files(kit)
    p.wait_for_function('document.querySelector("#status").textContent.startsWith("Could not")')
    assert old==p.evaluate('Array.from(packed.packed)')
    p.set_viewport_size({'width':375,'height':810})
    for tab in ['harmony','timing','custom','kit']:
        click('[data-tab='+tab+']')
        assert p.evaluate('document.documentElement.scrollWidth <= innerWidth'),tab
    assert not errors, errors
    browser.close()
    print('PASS: offline audio, melody, timing, controls, kit budget, WAV import, project round-trip, mobile width')
