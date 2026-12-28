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
    p.click('#midibox summary')
    midi = p.locator('#midiFile')
    data = bytearray(b'MThd\0\0\0\6\0\1\0\2\0\x60')
    for ch, name in enumerate((b'Keys', b'Bass')):
        track = bytearray([0,255,3,len(name)]) + name + bytes([0,255,81,3,9,137,104])
        for i in range(8):
            track.extend([0,144+ch,60+i-24*ch,110 if i%2==0 else 76,60,60+i-24*ch,0,36,176+ch,1,0])
        track.extend([0,255,47,0])
        data.extend(b'MTrk'+len(track).to_bytes(4,'big')+track)
    def upload_midi(buf):
        midi.set_input_files(dict(name='Scale test.mid',mimeType='audio/midi',buffer=bytes(buf)))
    p.evaluate('window.beforeMidi=JSON.stringify(current)')
    upload_midi(data)
    p.wait_for_selector('#midiTools',timeout=3000)
    assert p.input_value('#tempo')=='96' and p.input_value('#note')=='midi'
    p.click('#midiPlay')
    p.wait_for_function('!!loop && loop.nodes.size > 0')
    p.select_option('#midiPart',value='1')
    p.select_option('#midiOct',value='+1')
    assert p.evaluate('phrases.midi[0][3]===48 && !!loop')
    p.click('#compare')
    p.wait_for_function('loop?.original')
    p.click('#midiStop')
    assert p.evaluate('!loop && window.beforeMidi===JSON.stringify(current)')
    p.set_viewport_size({'width':365,'height':825})
    assert p.evaluate('document.documentElement.scrollWidth<=365')
    p.set_viewport_size({'width':1100,'height':865})
    upload_midi(data[:-1])
    p.wait_for_selector('#midiError')
    assert 'Previous loop kept' in p.inner_text('#midiError')
    p.click('#midibox summary')
    p.click('#matchbox summary')
    demos = p.locator('#examples button')
    assert demos.count()==4
    demos.last.click()
    assert p.input_value('#pitch')=='57' and p.input_value('#holdTime')=='11008'
    p.click('#search')
    p.locator('#ab3').wait_for(timeout=90000)
    for button in ['#ab','#ab2','#ab3']:
        p.click(button)
        p.wait_for_function('!!player && player.buffer.duration>2')
    p.click('#stop')
    assert p.input_value('#name')=='Brass'
    p.set_viewport_size({'width':365,'height':825})
    assert p.evaluate('document.body.scrollWidth <= 365')
    p.set_viewport_size({'width':1100,'height':865})
    demos.first.click()
    assert p.locator('#matches button').count()==0
    assert p.input_value('#pitch')=='60' and p.input_value('#holdTime')=='32768'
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
    p.wait_for_function("!document.querySelector('#search').disabled")
    p.select_option('#pitch',value='60')
    p.click('#search')
    p.click('#search')
    assert p.locator('#matches button').count()==0
    p.click('#search')
    first = p.locator('#matches button').first
    first.wait_for(timeout=90000)
    assert p.locator('#matches button').count()==13
    assert 'Juno-106 / Brass' in first.inner_text()
    p.evaluate('window.beforeCompare=JSON.stringify(current)')
    p.click('#ab')
    p.wait_for_function('!!player && player.buffer.duration>2')
    assert p.evaluate('JSON.stringify(current)===window.beforeCompare')
    p.click('#stop')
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
    print('Browser loops, MIDI preview, knob edits, WAV search, invalid files, cancellation and mobile width passed.')
