# SPDX-License-Identifier: GPL-3.0-only
"""Isolated Studio link and emulator experiment only. No output for installation."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from build import bank, out, root, resources
sys.path.insert(0,str(root/'tools'))
import importlib.util
spec=importlib.util.spec_from_file_location('device_build',root/'tools/build.py')
b=importlib.util.module_from_spec(spec)
spec.loader.exec_module(b)

resources()
source=Path(__file__).resolve().parent
emulator=root/'third_party/fm1-emu/target/release/fm1-live'
stock=root/'build/companion'
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)
    (path/'work').mkdir()
    b.ROOT=path
    b.KIT=path/'fm1kit'
    shutil.copytree(root/'fm1kit',b.KIT)
    shutil.copytree(root/'apps/companion',path/'apps/companion')
    work=path/'build/companion'
    shutil.copytree(stock/'gen',work/'gen')
    shutil.copyfile(out/'bank.h',work/'gen/bank.h')
    b.PORTABLE.append('tine.c')
    b.FPU_FLAGS['tine.c']=b.FPU_FLAGS['juno.c']
    shutil.copyfile(source/'keys.c',b.KIT/'src/tine.c')
    app=path/'apps/companion/app.c'
    text=app.read_text()
    names=','.join('"'+p[0]+'"' for p in bank)
    defaults=','.join('{'+','.join(map(str,p[4]))+'}' for p in bank)
    text=text.replace('void app_event(const kit_event_t *e)\n{','''
static unsigned char ti_page, ti_choice, ti_knob[8];
static const unsigned char ti_default[][8]={DEFAULTS};
static const char *const ti_name[]={NAMES};
volatile unsigned char ti_down[27],ti_req,ti_ctrl[8];
static void ti_load(int n) {
    ti_choice=(n+NUM)%NUM;
    for(int i=0;i<8;i++) ti_ctrl[i]=ti_knob[i]=ti_default[ti_choice][i];
    ti_req=ti_choice+1;
}
void app_event(const kit_event_t *e)
{
    if(e->type==KIT_EV_BTN_DOWN && e->id==KIT_BTN_EDIT) {
        if(!ti_page) ti_load(0);
        ti_page=ti_page==1?2:1;return;
    }
    if(ti_page) {
        if(e->type==KIT_EV_ENC) {
            int k=e->id-KIT_ENC_KNOB1;
            if(e->id==KIT_ENC_PRESETS) ti_load(ti_choice+e->delta);
            if(k>=0 && k<4) {
                k+=4*(ti_page-1);
                int x=ti_knob[k]+e->delta;
                ti_ctrl[k]=ti_knob[k]=x<0?0:x>100?100:x;
            }
        }
        if(e->id<27 && (e->type==KIT_EV_KEY_DOWN || e->type==KIT_EV_KEY_UP))
            ti_down[e->id]=e->type==KIT_EV_KEY_DOWN?e->vel:0;
        if(e->type==KIT_EV_BTN_DOWN && e->id==KIT_BTN_HOME) {
            ti_page=0;ti_req=0;
            for(int i=0;i<27;i++) ti_down[i]=0;
        }
        if(e->type!=KIT_EV_MIDI_NOTE_ON && e->type!=KIT_EV_MIDI_NOTE_OFF) return;
    }'''.replace('NUM',str(len(bank))).replace('DEFAULTS',defaults).replace('NAMES',names))
    text=text.replace('void app_frame(uint32_t now_ms)\n{','''
void app_frame(uint32_t now_ms)
{
    if(ti_page) {
        static const kit_color_t knob_colors[]={KIT_RGB(255,107,107),KIT_RGB(255,209,102),FX_CYAN,KIT_RGB(199,155,255)};
        static const char *const labels[]={"TONE","BITE","DECAY","TAIL","TOUCH","TREM","RATE","DRIVE"};
        kit_clear(BG);
        kit_text(8,8,"SOUND EDIT",KIT_FONT_XSMALL,KIT_ALIGN_LEFT,FG);
        kit_text(232,8,ti_page==1?"TINE 1/2":"MOTION 2/2",KIT_FONT_XSMALL,KIT_ALIGN_RIGHT,ACC);
        kit_rect(8,30,224,1,LINE);
        kit_text(120,49,ti_name[(ti_choice+NUM-1)%NUM],KIT_FONT_SMALL,KIT_ALIGN_CENTER,FX_DIM);
        kit_text(120,76,ti_name[ti_choice],KIT_FONT_MEDIUM,KIT_ALIGN_CENTER,ACC);
        kit_text(120,112,ti_name[(ti_choice+1)%NUM],KIT_FONT_SMALL,KIT_ALIGN_CENTER,FX_DIM);
        for(int i=0;i<4;i++){
            char s[10]={0};
            int k=i+4*(ti_page-1);
            cat_int(s,ti_knob[k]);
            fx_dial(30+i*60,labels[k],s,ti_knob[k],knob_colors[i]);
        }
        return;
    }'''.replace('NUM',str(len(bank))))
    assert 'ti_page' in text and 'labels[k],s,ti_knob' in text
    app.write_text(text)
    synth=b.KIT/'src/synth.c'
    start='void kit__synth_render_st(int16_t *out, int n) { synth_render(out, n, 1);'
    s=synth.read_text()
    assert start in s
    synth.write_text(s.replace(start,start+'''
    extern volatile unsigned char ti_down[27],ti_req,ti_ctrl[8];
    extern void tine_select(int),tine_control(int,int),tine_note(int,int),tine_block(short *);
    static unsigned char last,keys[27];
    unsigned char req=ti_req;
    if(req!=last){
        for(int i=0;i<27;i++) keys[i]=0;
        if(req) tine_select(req-1);
        last=req;
    }
    if(!req) return;
    for(int i=0;i<8;i++) tine_control(i,ti_ctrl[i]);
    for(int i=0;i<27;i++){
        unsigned char vel=ti_down[i];
        if(keys[i]!=vel) {tine_note(53+i,vel);keys[i]=vel;}
    }
    for(int i=0;i+32<=n;i+=32) {
        short mono[32];
        tine_block(mono);
        for(int j=0;j<64;j++){
            int y=out[2*i+j]+mono[j>>1];
            out[2*i+j]=y<-32768?-32768:y>32767?32767:y;
        }
    }
'''))
    tc=b.toolchain()
    binary=b.build_app('companion',work,root/'build/gen',tc)
    ota,digest=b.build_loader(work,tc)
    assert digest==(root/'factory/loader.sha256').read_text().split()[0]
    b.package('companion',work,binary,ota)
    print('Delta',binary.stat().st_size-(stock/'companion.bin').stat().st_size)
    assert binary.stat().st_size<=0x8DFBC*995//1000
    for name,p in [('idle',0),('hybrid',0),('fm2',1),('fm4',4),('band',4),('motion',2),('strike',0),('reed',12),('piano',14)]:
        keys=['900:EDIT','940:EDIT^']+[f'{965+i*20}:e6:+1' for i in range(p)]
        if name!='idle':
            keys+=['1300:F3@100','1320:A3@100','1340:C4@100','1360:E4@100']
        if name=='motion':keys+=['1500:EDIT','1540:EDIT^','1600:e3:+1']
        if name=='strike':keys=keys[:2]+['1940:F3@100','1941:A3@100','1942:C4@100','1943:E4@100']
        if name=='band':keys+=['1400:m912D64','1420:m924C64','1440:m924F64','1460:m992A64']
        r=subprocess.run([emulator,'--usb','--fwsc',work/'companion.fwsc','--shot','2000'],cwd=path,
            env=dict(os.environ,FM1_STRICT='1',FM1_ISR_WHOLE='14',FM1_BENCH_KEYS=','.join(keys)),
            check=True,capture_output=True,text=True)
        a,total,cycles,hz=map(int,re.search(r'^FM1_ISR_WHOLE (\d+) (\d+) (\d+) (\d+)$',r.stdout,re.M).groups())
        print(name,round(a*hz/cycles),flush=True)
        if not (path/'work/panel.ppm').exists():
            subprocess.run(r.args,cwd=path,env=dict(os.environ,FM1_BENCH_KEYS=','.join(keys)),check=True,capture_output=True)
        shutil.move(path/'work/panel.ppm',out/(name+'.ppm'))
