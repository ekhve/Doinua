# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
from playwright.sync_api import sync_playwright
import os

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM','/usr/bin/chromium'))
    p=browser.new_page(viewport={'width':1000,'height':750})
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.route('http://localhost/**',lambda r:r.fulfill(path=Path('Keys.html').resolve(),content_type='text/html'))
    p.goto('http://localhost/')
    assert not errors,errors
    assert p.locator('#keys button').count()==25
    assert p.locator('#bank option').count()==16
    p.click('#chord')
    p.keyboard.down('d')
    p.wait_for_function('synth.active()===4 && sources.size>0',timeout=4000)
    p.screenshot(path='/tmp/keys.png',full_page=True)
    p.keyboard.up('d')
    p.wait_for_function('!timer')
    p.click('#motion')
    p.get_by_label('Drive',exact=True).fill('77')
    p.click('#reset')
    assert p.get_by_label('Drive',exact=True).input_value()=='0'
    p.click('#play')
    for i in range(16):
        p.select_option('#bank',value=str(i))
        p.wait_for_function('!!timer && sources.size>0')
        assert p.evaluate('index')==i
    p.click('#tone')
    p.get_by_label('Bite',exact=True).fill('99')
    p.click('#next')
    assert p.evaluate('index===0 && !!loop')
    p.keyboard.press('Escape')
    assert p.evaluate('!timer && !synth.active() && !loop')
    p.set_viewport_size({'width':365,'height':850})
    p.click('#motion')
    p.select_option('#bank',value='2')
    p.screenshot(path='/tmp/keys-phone.png',full_page=True)
    assert p.evaluate('document.documentElement.scrollWidth<=365')
    p.locator('#keys button').nth(1).click()
    p.wait_for_function('!timer')
    assert not errors,errors
    print('Browser passed. Bank, sustained four-note chord, reset, all loops, stop and phone layout.')
