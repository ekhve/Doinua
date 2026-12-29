// SPDX-License-Identifier: GPL-3.0-only
// Tine. One four-note part at 44100 Hz. All changes happen between 32-frame blocks.
#include "bank.h"
#ifdef __wasm__
void *memset(void *dst,int c,unsigned n) { unsigned char *p=dst; while(n--) *p++=(unsigned char)c; return dst; }
#define API(name) __attribute__((export_name(#name)))
#else
#define API(name)
#endif

typedef struct {
    unsigned phase[4], step[4], age;
    int key, gate, zone;
    float amp, attack, bite, ring, pos, rate, lp, dc, old, last;
} TineVoice;
static TineVoice voices[4];
static unsigned count, lfo;
static int preset;
static float knobs[8], current[8];

static float sine(unsigned p) {
    unsigned i=p>>22;
    int a=KIT_SINE[i], b=KIT_SINE[i+1];
    return (a+((b-a)*(int)((p>>8)&16383)>>14))*(1.f/32768);
}
static float unit(float x) { return x<0?0:x>1?1:x; }
API(control) void tine_control(int i,int amount) {
    if((unsigned)i<8) knobs[i]=unit(amount*.01f);
}
API(select) void tine_select(int index) {
    if((unsigned)index>=BANK_SIZE) return;
    preset=index;
    for(int i=0;i<8;i++) current[i]=knobs[i]=patches[index].dial[i]*.01f;
    for(int i=0;i<4;i++) voices[i]=(TineVoice){0};
    count=lfo=0;
}
API(note) void tine_note(int key,int velocity) {
    if(key<24 || key>96 || velocity<0 || velocity>127) return;
    if(!velocity) {
        for(int i=0;i<4;i++) if(voices[i].key==key) voices[i].gate=0;
        return;
    }
    // Retrigger the same key first, then prefer an idle or released voice.
    TineVoice *v=voices;
    for(int i=0;i<4;i++) {
        TineVoice *q=&voices[i];
        if(q->key==key) {v=q;break;}
        if(!q->key || (v->key && (q->gate<v->gate ||
           (q->gate==v->gate && q->age<v->age)))) v=q;
    }
    const Patch *p=&patches[preset];
    float vel=velocity*(1.f/127);
    float hz=KIT_NOTE_INC[key]*(44100.f/4294967296.f);
    vel+= (knobs[4]-.5f)*1.8f*vel*(1-vel);
    float touch=.11f+1.23f*vel*vel;
    int zone=key<50?0:key<60?1:2;
    float ratio=p->ratio?p->ratio:(key<49?2.f:1.f);
    float edge=unit((96-key)/20.f);
    *v=(TineVoice){
        .age=++count,.key=key,.gate=1,.zone=zone,.old=v->last,
        .amp=vel*(.73f+.27f*vel)*p->gain,
        .bite=touch*edge,.ring=touch*unit((18000-hz*p->ring)/4000),
        .step={KIT_NOTE_INC[key],KIT_NOTE_INC[key]*ratio,
               KIT_NOTE_INC[key]*p->ring,KIT_NOTE_INC[key]*p->mod}
    };
    if(p->mode&1) {
        if(p->mode==3) {
            zone=key<51?3:key<63?4:5;
            v->zone=zone;
            v->ring=.54f+.44f*vel;
            v->amp*=zone==4?.78f:zone==5?1.32f:1.f;
        }
        const float *f=fit[zone];
        v->rate=hz*(16000.f/44100)/f[0];
        for(int j=0;j<3;j++) {
            v->phase[j]=(unsigned)(f[2+2*j]*4294967296.f);
            v->step[j]=KIT_NOTE_INC[key]*(j+1u);
        }
    }
}
API(active) int tine_active(void) {
    int n=0;
    for(int i=0;i<4;i++) n+=voices[i].key!=0;
    return n;
}
static float hybrid(TineVoice *v) {
    const float *f=fit[v->zone];
    const signed char *s=attacks[v->zone];
    float x=sine(v->phase[0])+v->ring*(f[3]*sine(v->phase[1])+f[5]*sine(v->phase[2]));
    if(v->pos<1520) {
        int n=(int)v->pos;
        float a=(s[n]+(s[n+1]-s[n])*(v->pos-n))*(1.f/128)*f[7];
        x=a+(x-a)*unit((v->pos-816)*(1.f/704));
        v->pos+=v->rate;
    }
    return x;
}
API(block) void tine_block(short *out) {
    float mix[32]={0};
    const Patch *p=&patches[preset];
    for(int i=0;i<8;i++) current[i]+=.12f*(knobs[i]-current[i]);
    float tone=.048f+.79f*current[0]*current[0];
    float fall=1-p->fall*(1.9f-1.72f*current[2]);
    float rel=.995f+.00486f*current[3];
    for(int j=0;j<4;j++) {
        TineVoice *v=&voices[j];
        if(!v->key) continue;
        float ampDecay=v->gate?fall:rel;
        float body=p->body*current[0];
        float bright=current[1]*p->index;
        float depth=bright*v->bite;
        float second=p->level*v->ring;
        for(int i=0;i<32;i++) {
            unsigned *ph=v->phase;
            float x;
            if(p->mode&1) {
                x=hybrid(v);
                x+=x*x*(.33f*depth);
            } else {
                float m=(body+depth)*sine(ph[1]);
                x=sine(ph[0]+(unsigned)(int)(m*683565276.f));
                if(p->mode==4) {
                    float b=depth*sine(ph[3]);
                    x+=second*sine(ph[2]+(unsigned)(int)(b*683565276.f));
                }
            }
            for(int k=0;k<4;k++) ph[k]+=v->step[k];
            depth*=p->strike;
            second*=p->fade;
            v->attack+=p->rise*(1-v->attack);
            v->amp*=ampDecay;
            v->dc+=.002f*(x-v->dc);
            v->lp+=tone*(x-v->dc-v->lp);
            // Fade out the displaced voice while the new hammer rises.
            v->old*=.965f;
            v->last=v->amp*v->attack*v->lp+v->old;
            mix[i]+=v->last;
        }
        v->bite*=p->strike32;
        v->ring*=p->fade32;
        if(v->amp<.00008f) *v=(TineVoice){0};
    }
    for(int i=0;i<32;i++) {
        float x=mix[i]*(1-.5f*current[5]*(1+sine(lfo)));
        lfo+=(unsigned)(97391.55f*(.5f+10*current[6]));
        // Smooth bounded output, including four hard, in-phase strikes.
        out[i]=(short)(x*(12500+8000*current[7])/(1+(.08f+.55f*current[7])*x*x));
    }
}
