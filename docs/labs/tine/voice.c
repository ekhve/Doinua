// SPDX-License-Identifier: GPL-3.0-only
// One monophonic render kernel, 44.1 kHz. The host supplies pitch, buffers,
// a 1025-entry sine and (only for the hybrid) the selected attack.
typedef short i16;
typedef unsigned u32;
typedef struct { u32 phase, step; float gain, decay; } Op;
typedef struct { Op op[6]; float level, rise, release, feedback, pos; } Voice;
typedef struct {
    float ratio, index, ring, ringGain, bodyDecay, hitDecay, ringDecay, drive;
} Tone;
// Decays are per sample. Ratios above the audible band fade out by 18 kHz.
static const Tone tones[] = {
    {1, .32f,7.29f,.062f,.999991f,.99983f,.99967f,.19f},
    {2,1.30f,4.01f,.170f,.999976f,.99977f,.99945f,.40f},
    {1, .23f,2.01f,.120f,.999985f,.99991f,.99994f,.16f},
    {2.71f,1.40f,3.54f,.250f,.999963f,.99992f,.99993f,.04f}
};
static float limit(float x) { return x<0?0:x>1?1:x; }
static void set(Op *o,float hz,float gain,float decay) {
    o->step=(u32)(hz*97391.55f);
    o->phase=0;
    o->gain=gain*limit((18000-hz)/4000);
    o->decay=decay;
}
// Phase offsets are in cycles. Use the high 10 bits for the table address.
static float tick(Op *o,const i16 *sin,float offset) {
    u32 p=o->phase+(u32)(int)(offset*1073741824.f)*4u;
    u32 i=p>>22;
    float f=(float)(p&4194303u)/4194304;
    float y=(sin[i]+(sin[i+1]-sin[i])*f)*(o->gain/32768);
    o->phase+=o->step;
    o->gain*=o->decay;
    return y;
}
#ifndef ONLY
#define ONLY -1
#endif
void render(float *out,const i16 *sin,const i16 *attack,const float *fit,
            int count,int hold,int kind,int sound,float hz,float velocity) {
    if (ONLY>=0) kind=ONLY; // for the standalone object size probe
    Voice v={0};
    Op *o=v.op;
    const Tone *p=&tones[sound];
    float low=limit((180-hz)/80), high=limit((hz-180)/190);
    float hit=velocity*velocity, bite=.18f+1.35f*hit;
    float depth=p->index*bite, tail=sound==3?.99968f:.99893f;
    float decay=p->bodyDecay-(sound==0?high*.000002f:0);
    float ratio=sound==0?(hz<140?2:1):p->ratio;
    float body=sound==0?.09f+high*.19f:.11f;
    float rate=0, dc=0;
    v.level=velocity*(.78f+.22f*velocity);
    v.release=1;
    set(o,hz,1,decay);
    if(kind<3) {
        // A two-op pair, a parallel bell pair, then two nested modulators.
        set(o+1,hz*ratio,1,.999984f);
        // Tune the second carrier to the measured lower-note third or
        // upper-note second harmonic. Its modulator supplies a short tick.
        float ring=sound==0?(hz<140?3.003f:2.003f):p->ring;
        float ringLevel=sound==0?.21f:sound==1?.31f:sound==2?.25f:p->ringGain;
        set(o+2,hz*ring,ringLevel*bite,sound==0?.999958f:sound==1?.99989f:p->ringDecay);
        set(o+3,hz*(sound==0?5.29f:1.013f),1.4f*bite,p->hitDecay);
        set(o+4,hz*(sound==3?1.41f:3.006f),1.18f*bite,.99995f);
        set(o+5,hz*2.02f,1.65f*bite,.99991f);
    } else if(kind==3) {
        // Modal approximation of tine and tone bar, horizontal motion,
        // upper bending mode and hammer transient. Nonlinear pickup below.
        set(o+1,hz*(sound==3?2.71f:1.003f),sound==3?.5f:.18f,.999978f);
        set(o+2,hz*p->ring,p->ringGain*bite,p->ringDecay);
        set(o+3,hz*(sound==3?5.43f:12.37f),.115f*hit,.9981f);
        set(o+4,hz*(sound==1?3:2.002f),.06f*bite,.99994f);
        o[1].phase=1073741824u;
    } else {
        // Measured phase and strength of the first three partials at the splice.
        rate=hz/fit[0]*(16000.f/44100);
        for(int j=0;j<3;j++) {
            set(o+j,hz*(j+1),fit[1+j*2],decay-j*.000012f);
            o[j].phase=(u32)(fit[2+j*2]*4294967296.f);
        }
        set(o+3,hz*p->ring,p->ringGain*bite,p->ringDecay);
        set(o+4,hz*p->ratio,depth,p->hitDecay);
    }
    for(int i=0;i<count;i++) {
        float x;
        if(kind<3) {
            float a=kind==2?tick(o+4,sin,v.feedback*.036f):0;
            v.feedback=a;
            float m=tick(o+1,sin,a*.159155f);
            x=tick(o,sin,m*(body*velocity+depth)*.159155f);
            if(kind>0) {
                float b=kind==2?tick(o+5,sin,0):0;
                x+=tick(o+2,sin,tick(o+3,sin,b*.159155f)*.159155f);
            }
            depth*=p->hitDecay;
        } else if(kind==3) {
            float d=tick(o,sin,0)+tick(o+1,sin,0)+tick(o+2,sin,0)
                +tick(o+3,sin,0)+tick(o+4,sin,0);
            float bias=.23f*bite*(1-low);
            x=d*(1+bias*d)/(1+(.14f+.53f*low)*bite*d*d);
        } else {
            float m=tick(o+4,sin,0);
            float y=tick(o,sin,sound?m*.159155f:0)+tick(o+1,sin,0)+tick(o+2,sin,0);
            float w=limit((v.pos-816)/704);
            x=y;
            if(w<1) {
                int k=(int)v.pos;
                float s=attack[k]+(v.pos-k)*(attack[k+1]-attack[k]);
                x=w*y+(1-w)*s*(fit[7]/32768);
            }
            x+=tick(o+3,sin,0)*(sound?1:.25f);
            v.pos+=rate;
        }
        if(i>=hold) v.release*=tail;
        v.rise+=(1-v.rise)*.018f;
        // Block pickup bias before the release envelope.
        dc+=.002f*(x-dc);
        x=(x-dc)*v.level;
        out[i]=v.release*v.rise*x/(1+p->drive*x*x);
    }
}
