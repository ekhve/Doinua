"""Check the downloadable backup viewer using a simulator export."""
from pathlib import Path
from playwright.sync_api import sync_playwright

here = Path(__file__).resolve().parent
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path='/usr/bin/chromium')
    p = browser.new_page(viewport={'width': 1150, 'height': 850})
    p.set_default_timeout(6000)
    errors = []
    p.on('pageerror', lambda e: errors.append(str(e)))
    p.route('http://localhost/**', lambda r: r.fulfill(
        path=here/'Doinua-Backup.html', content_type='text/html'))
    p.goto('http://localhost/')
    p.screenshot(path=str(here/'backup.png'))
    p.set_input_files('#file', here/'example.json')
    p.wait_for_selector('#results:visible')
    assert p.locator('#content button').count()==27
    with p.expect_download() as download:
        p.locator('#content button').first.click()
    wav = download.value.path().read_bytes()
    assert wav[:4]==b'RIFF' and len(wav)==44+2206*2
    with p.expect_download() as archive:
        p.click('#save')
    assert archive.value.path().read_bytes()==(here/'example.json').read_bytes()
    p.set_viewport_size({'width':390,'height':844})
    assert p.evaluate('document.documentElement.scrollWidth <= innerWidth')
    p.screenshot(path=str(here/'backup-phone.png'))
    p.set_input_files('#file',dict(name='broken.json',mimeType='application/json',buffer=b'{}'))
    p.wait_for_selector('#message:text("Stopped")')
    assert p.is_hidden('#results') and not errors
    browser.close()
    print('PASS: offline import, 27 keys, WAV extraction, unchanged archive, mobile width and corrupt file')
