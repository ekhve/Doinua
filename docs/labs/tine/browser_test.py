# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
from playwright.sync_api import sync_playwright
import os

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM','/usr/bin/chromium'))
    p=browser.new_page(viewport={'width':1024,'height':940})
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.route('http://localhost/**',lambda r:r.fulfill(path=Path('Tine.html').resolve(),content_type='text/html'))
    p.goto('http://localhost/')
    assert not errors,errors
    p.screenshot(path='/tmp/tine.png',full_page=True)
    p.click('#ref')
    p.wait_for_function('run && kind()===5')
    p.wait_for_function('position()>.25')
    p.keyboard.press('b')
    p.wait_for_function('run && selected===1')
    assert p.evaluate('position()>.2')
    p.click('#pick')
    p.click('#play')
    assert p.evaluate('!run')
    p.reload()
    assert p.evaluate('votes[0]==="B"')
    for s in range(4):
        p.locator('#tabs button').nth(s).click()
        for m in ['1','2','0']:
            p.select_option('#mode',index=int(m))
            assert p.evaluate('tracks.every(x=>Math.abs(weighted(x)/weighted(tracks[0])-1)<.00001 && x.every(y=>Math.abs(y)<.781))')
            for k in range(5):
                p.locator('#cards button').nth(k).click()
                p.wait_for_function('!!run')
                assert p.evaluate('selected')==k
            p.keyboard.press('Escape')
            assert p.evaluate('!run')
        p.click('#pick')
    p.click('#reveal')
    assert p.evaluate('revealed && votes.every(x=>x==="E")')
    for btn in ['save','wav']:
        with p.expect_download() as file:
            p.click('#'+btn)
        assert file.value.path().stat().st_size>40
    p.set_viewport_size({'width':365,'height':850})
    p.locator('#tabs button').first.click()
    p.screenshot(path='/tmp/tine-phone.png',full_page=True)
    assert p.evaluate('document.documentElement.scrollWidth<=365')
    assert not errors,errors
    print('All 60 blind clips, reference, switching, picks, reveal, levels, downloads and mobile width passed')
