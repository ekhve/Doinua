"""Smoke test for the download. Fake MIDI ports only, never touches hardware."""
from pathlib import Path
from playwright.sync_api import sync_playwright

here = Path(__file__).resolve().parent
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium')
    p = browser.new_page(viewport={'width': 1200, 'height': 820})
    p.set_default_timeout(5000)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.route('http://localhost/**', lambda r: r.fulfill(
        path=here/'Doinua-Mirror.html', content_type='text/html'))
    p.route('http://localhost/smx.js', lambda r: r.fulfill(
        path=here.parents[1]/'web/samples/smx.js', content_type='text/javascript'))
    p.goto('http://localhost/')
    p.wait_for_selector('#save:enabled')
    p.screenshot(path=str(here/'desktop.png'))
    p.set_viewport_size({'width':390,'height':844})
    assert p.evaluate('document.documentElement.scrollWidth <= innerWidth')
    p.screenshot(path=str(here/'phone.png'),full_page=True)
    p.click('#display')
    assert p.locator('body.zoom').count()
    p.keyboard.press('Escape')
    p.evaluate("""async () => {
      const {frame,unframe}=await import('/smx.js');
      const input = {name:'FM-1',state:'connected'};
      const output = {name:'FM-1',state:'connected',send(wire) {
        const {cmd,body} = unframe(wire);
        if (cmd !== 74) throw Error('Unexpected MIDI command');
        const b = [...body];
        let left = 57600 - (body[0] | body[1]<<8);
        for(let i=0;i<44 && left>0;i++,left-=255) b.push(Math.min(left,255),0,248);
        queueMicrotask(() => input.onmidimessage({data:frame(cmd,b)}));
      }};
      window.ports = {inputs:[input],outputs:[output]};
      navigator.requestMIDIAccess=async()=>ports;
    }""")
    p.click('#connect')
    p.wait_for_selector('#state:text-is("LIVE")')
    p.click('#pause')
    assert p.inner_text('#state')=='PAUSED'
    assert p.evaluate("Array.from(document.querySelector('canvas').getContext('2d').getImageData(239,239,1,1).data)")==[255,0,0,255]
    with p.expect_download() as download:
        p.click('#save')
    assert download.value.suggested_filename=='Doinua-LCD.png'
    p.click('#pause')
    p.wait_for_selector('#state:text-is("LIVE")')
    p.evaluate("ports.inputs[0].state='disconnected'; ports.onstatechange()")
    assert p.inner_text('#state')=='LAST FRAME' and not errors
    browser.close()
    print('PASS: offline example, narrow layout, zoom, live stream, pause, PNG, resume and disconnect')
