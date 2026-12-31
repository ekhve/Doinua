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
    # Synthetic Web MIDI events exercise the real browser synth, no hardware required.
    p.evaluate("""() => {
      window.access = new EventTarget();
      window.keyboard = Object.assign(new EventTarget(), {
        id:'kbd', name:'Studio controller', state:'connected'
      });
      access.inputs = new Map([['kbd', keyboard]]);
      window.requests = [];
      navigator.requestMIDIAccess = async options => {
        requests.push(options);
        return access;
      };
      window.sendKey = (...data) => keyboard.dispatchEvent(
        new MessageEvent('midimessage', {data:new Uint8Array(data)}));
    }""")
    p.click('#midiEnable')
    p.select_option('#midiSource',value='kbd')
    assert p.evaluate('requests')==[{'sysex':False}]
    p.evaluate('sendKey(176,64,127); sendKey(144,60,37); sendKey(144,60,0)')
    assert p.evaluate('velocities.get(60)===37')
    p.evaluate('sendKey(144,60,92); sendKey(128,60,0); sendKey(145,60,45); sendKey(176,64,0)')
    assert p.evaluate('activeNotes.get(60)===1')
    p.evaluate('sendKey(177,123,0)')
    assert p.evaluate('!activeNotes.size')
    p.click('#chordMode')
    p.evaluate('sendKey(144,61,55)')
    assert p.evaluate('!activeNotes.size')
    p.evaluate('sendKey(144,60,55)')
    assert p.evaluate('[...activeNotes.keys()]')==[60,64,67]
    p.click('#arp')
    assert p.evaluate('loop.voice.arp(0) && velocities.get(64)===55')
    p.keyboard.down('e')
    p.evaluate("keyboard.state='disconnected'; access.dispatchEvent(new Event('statechange'))")
    assert p.evaluate('[...activeNotes.keys()]')==[64,67,71]
    p.keyboard.up('e')
    p.evaluate("keyboard.state='connected'; access.dispatchEvent(new Event('statechange'))")
    p.select_option('#midiSource',value='kbd')
    p.click('#hold')
    p.evaluate('sendKey(144,60,55); sendKey(128,60,0)')
    assert p.evaluate('activeNotes.size===3')
    p.click('#midiEnable')
    p.evaluate('sendKey(144,60,55)')
    assert p.evaluate('!activeNotes.size')
    p.reload()
    pads = p.locator('#keybed .pad')
    assert pads.count()==27
    p.click('#scaleMode')
    assert pads.nth(8).is_disabled()
    p.select_option('#root', value='1')
    assert pads.nth(9).is_disabled() and pads.nth(8).is_enabled()
    p.select_option('#root', value='0')
    p.click('#chordMode')
    p.select_option('#voicing', value='4')
    p.keyboard.down('q')
    assert p.evaluate('[...activeNotes.keys()]')==[60,64,67,71]
    p.keyboard.down('e')
    p.keyboard.up('q')
    assert p.evaluate('[...activeNotes.keys()]')==[64,67,71,74]
    p.keyboard.up('e')
    p.click('#hold')
    pads.nth(7).click()
    p.click('#arp')
    p.select_option('#pattern', value='22')
    p.click('#fxbutton')
    p.locator('#effects input').nth(3).fill('99')
    assert p.evaluate('loop.voice.fx(3)===99 && loop.voice.arp(5)===22 && activeNotes.size===4')
    p.keyboard.press('Escape')
    assert p.evaluate('!loop && !activeNotes.size')
    p.click('#save')
    p.select_option('#engine', label='FMini')
    assert p.evaluate('api.arp(0) && api.arp(6)')
    p.click('#open')
    assert p.evaluate('api.fx(3)===99 && api.arp(5)===22 && api.arp(0)')
    p.evaluate('localStorage.clear()')
    p.reload()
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
    # A browser-side mock checks selection, editor reset and post-write verification.
    # factory/web/test_presets.mjs separately drives the real device handler.
    p.on('dialog', lambda d: d.accept())
    p.click('#usb summary')
    p.evaluate('''() => {
      const row=base(engine,0);
      row.name='My Brass';
      row.turns=[[page,0,1]];
      window.bank=[encodeUser(row)];
      let queued;
      port={ask:async(cmd,b)=>{
        if(cmd!==0x49) throw Error('Unexpected MIDI command');
        if(b[0]===0) return bank[b[1]]?[1,...bank[b[1]]]:[2];
        if(b[0]===1) {
          const n=5+b[5]+b[6];
          queued=b.slice(2,2+n);
          if(b.length===2+n) queued[0]=bank.length+1;
          else if(JSON.stringify(bank[queued[0]-1])!==JSON.stringify(b.slice(2+n))) return [0];
          return [3,queued[0]];
        }
        if(b[0]!==2) throw Error('Unexpected action');
        bank[queued[0]-1]=queued;
        return [5,queued[0]];
      }};
      return scan().then(usbControls);
    }''')
    p.click('#read')
    assert p.input_value('#name')=='My Brass'
    p.click('#restore')
    assert p.input_value('#name')=='Brass'
    assert p.evaluate('userPatch(bank[0]).name')=='My Brass'
    p.click('#copy')
    p.wait_for_function("document.querySelector('#message').textContent.includes('Verified USER 2')")
    p.select_option('#slots',value='1')
    p.click('#replace')
    p.wait_for_function("document.querySelector('#message').textContent.includes('Verified USER 1')")
    assert p.evaluate('bank.length===2 && userPatch(bank[0]).name==="Brass"')
    p.set_viewport_size({'width':365, 'height':825})
    assert p.evaluate('document.body.scrollWidth <= 365')
    assert not errors, errors
    browser.close()
    print('MIDI controller, pedal, disconnect, browser loops, knob edits, WAV search, invalid files, cancellation and mobile width passed.')
