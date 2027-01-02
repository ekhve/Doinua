"""Offline demo, editing, size limits and simulated MIDI on the downloadable page."""
import io, wave, json, subprocess
from tempfile import TemporaryDirectory
from pathlib import Path
from playwright.sync_api import sync_playwright
here=Path(__file__).resolve().parent
def clip(name,n):
    out=io.BytesIO()
    with wave.open(out,'wb') as w:
        w.setparams((1,2,22050,0,'NONE',''))
        w.writeframes(b'\x11\x01'*n)
    return dict(name=name,mimeType='audio/wav',buffer=out.getvalue())
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium')
    p=browser.new_page(viewport={'width':1360,'height':1000})
    p.set_default_timeout(5000)
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.route('http://localhost/**',lambda r:r.fulfill(path=here/'Doinua-Kits.html',content_type='text/html'))
    p.goto('http://localhost/')
    click=p.click
    click('#demo')
    click('#clone')
    click('#keys button:nth-child(3)')
    click('#pads button:nth-child(3)')
    click('[data-source="2"]')
    click('#pads button:nth-child(10)')
    click('#copy')
    click('[data-source="0"]')
    p.screenshot(path=str(here/'desktop.png'),full_page=True)
    p.set_viewport_size({'width':390,'height':840})
    assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
    p.screenshot(path=str(here/'phone.png'),full_page=True)
    p.set_viewport_size({'width':1360,'height':1000})
    p.set_input_files('#one',clip('long.wav',8*22050))
    p.wait_for_selector('#budget.over')
    assert p.is_disabled('#review')
    click('#trim')
    click('#fit')
    click('#apply')
    assert '77,824 / 77,824' in p.inner_text('#budget')
    assert p.is_enabled('#review')
    with p.expect_download() as save:
        click('#save')
    saved=save.value.path()
    click('[data-draft="1"]')
    assert p.locator('#pads .has').count()==0
    p.set_input_files('#json',saved)
    p.wait_for_selector('#pads .has')
    click('#review')
    click('#back')
    assert p.locator('#keys .has').count()==3
    click('#review')
    click('#send')
    assert p.locator('#keys .has').count()==8
    click('[data-draft="0"]')
    assert p.locator('#keys .has').count()==7
    click('#pads button:nth-child(3)')
    click('#remove')
    assert p.locator('#pads button:nth-child(4).has').count()==1
    click('#undo')
    assert p.locator('#pads button:nth-child(3).has').count()==1
    click('#clear')
    p.set_input_files('#files',[clip('first.wav',155647),clip('<b>test.wav',1)])
    p.wait_for_selector('#pads .has')
    assert p.is_enabled('#review')
    p.set_input_files('#files',clip('extra.wav',1))
    p.wait_for_selector('#budget.over')
    assert '77,825' in p.inner_text('#budget') and p.is_disabled('#review')
    click('#clear')
    p.set_input_files('#files',[clip(str(i)+'.wav',200) for i in range(28)])
    p.wait_for_selector('#status:text("Skipped 1")')
    assert p.locator('#pads .has').count()==27
    # Connect the page to the simulator's recorded messages, including
    # a real empty map and a single HOME-confirmed transfer.
    with TemporaryDirectory() as temp:
        fixture=Path(temp)/'replies.json'
        subprocess.run(['node',here/'transfer.mjs',fixture],cwd=here.parents[2],check=True)
        p.evaluate("""async ({requests,replies})=>{
          const input={name:'FM-1',state:'connected'};
          // The old slot is empty. The transfer log includes its empty KEYS
          // reply and the empty first and third slots after the transfer.
          const firstMap=requests.lastIndexOf(requests[1])+1;
          const order=[1,firstMap,2,requests.length-1,...requests.keys()];
          const output={...input,send(data){
            const hex=Array.from(data,x=>x.toString(16).padStart(2,'0')).join('');
            const i=order.shift();
            if(hex!==requests[i])throw Error('Unplanned MIDI command '+i);
            queueMicrotask(()=>input.onmidimessage({data:new Uint8Array(replies[i])}));
          }};
          navigator.requestMIDIAccess=async()=>({inputs:[input],outputs:[output]});
          window.remaining=order;
        }""",json.loads(fixture.read_text()))
        click('#connect')
        p.wait_for_selector('#mode:text("CONNECTED")')
        click('[data-draft="1"]')
        click('#clear')
        # Generate the same short test pulses as transfer.mjs.
        def hit(i):
            f=clip('hit'+str(i)+'.wav',101+i)
            f['buffer']=f['buffer'][:44]+b''.join((n*71).to_bytes(2,'little') for n in range(101+i))
            return f
        p.set_input_files('#files',[hit(i) for i in range(27)])
        p.wait_for_selector('#status:text("27 added")')
        click('#review')
        click('#send')
        p.wait_for_selector('#status:text("verified")')
        assert p.locator('#keys .has').count()==27
        assert p.evaluate('remaining.length')==0
    assert not errors,errors
    print('PASS: desktop and phone, two drafts, SAMPLE, trim, saved draft, demo replace/cancel, undo, exact limit, odd lengths and key overflow')
    browser.close()
