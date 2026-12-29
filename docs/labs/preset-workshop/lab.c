// SPDX-License-Identifier: GPL-3.0-only
// In-memory backend for Sound Edit. No device, flash, MIDI or filesystem access.
#include "kit_internal.h"
static uint16_t screen[KIT_W * KIT_H];
uint16_t *kit__fb = screen;
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) {}
static uint8_t samples[65*4096];
const uint8_t *kit__smp_base(void) { return samples; }
void *memcpy(void *to, const void *from, unsigned n) {
    for (unsigned i=0;i<n;i++) ((char*)to)[i]=((const char*)from)[i];
    return to;
}
void *memset(void *to, int v, unsigned n) {
    for (unsigned i=0;i<n;i++) ((char*)to)[i]=v;
    return to;
}

static char captions[9][64];
static int percents[4];
static void caption(int i, const char *s) {
    int j=0;
    while (*s && j<63) captions[i][j++]=*s++;
    captions[i][j]=0;
}
static void observe(int x, const char *label, const char *value, int pct) {
    int k=x/60;
    if (k>=0 && k<4) {
        caption(k,label);
        caption(k+4,value);
        percents[k]=pct;
    }
}
#include "app.c"
#define API(name) __attribute__((export_name(#name)))
API(init) void web_init(void) {
    memset(samples,255,sizeof samples);
    kit__synth_init();
    mode=MODE_PRODUCER;
    track=KIT_TRACK_MELODY;
    sb_init();
}
API(count) int web_count(void) { return kit_engine_count(); }
API(engine) const char *web_engine(int e) { return e==KIT_ENGINE_DRUMS ? 0 : kit_engine_name(e); }
API(size) int web_size(int e) { return kit_preset_count(e); }
static int base_id(int e,int p) { return p==kit_preset_count(e)?kit_init_preset(e):p; }
API(preset) const char *web_preset(int e,int p) { return kit_preset_name(e,base_id(e,p)); }
static int original_gate;
API(load) unsigned web_load(int e,int p) {
#if FM1_FEAT_VOCODER
    vp_stop(track);
#endif
    kit_track_sound_local(track,e,base_id(e,p));
    sound_mod_reset(track);
    ar_clear();
    ar_track=track;
    ar_factory[track]=ar_factory_gate[track]=ar_factory_swing[track]=ar_factory_fmini[track]=0;
    arps[track]=(arp_t)ARP0;
    ar_load_preset(track,e,base_id(e,p));
    original_gate=ar_factory_gate[track];
    return sed_pages();
}
API(draw) uint16_t *web_draw(int page) {
    memset(captions,0,sizeof captions);
    memset(percents,0,sizeof percents);
    sed_page=page;
    sound_edit_draw();
    return screen;
}
API(label) const char *web_label(int i) { return captions[i]; }
API(percent) int web_percent(int i) { return percents[i]; }
API(turn) void web_turn(int page,int k,int delta) {
    sed_page=page;
    kit_event_t ev={.type=KIT_EV_ENC,.id=KIT_ENC_KNOB1+k,.delta=delta};
    sound_edit_event(&ev);
}
static int16_t pcm[2*65536];
API(play) int16_t *web_play(int note) {
    int chord=note>127;
    note &= 127;
    kit_track_note_on(track,note,96);
    if(chord) {
        kit_track_note_on(track,note+3,84);
        kit_track_note_on(track,note+7,80);
    }
    for(int i=0;i<65536;i+=KIT_BLOCK) {
        if(i==32768) kit_track_notes_off(track);
        kit__synth_render_st(pcm+2*i,KIT_BLOCK);
    }
    return pcm;
}
int kit__core2_on(void) { return 0; }
int kit__core2_run(kit_job_fn fn, uint32_t arg) { return 0; }
int kit__core2_wait(void) { return 0; }
void kit__core_sync(void) {}
int kit__pot(void) { return 900; }
static uint32_t elapsed, fraction;
uint32_t kit_ms(void) { return elapsed; }
int kit__tracks_test(void) { return 0; }
void kit__midi_send_rt(uint8_t b) {}

// The browser schedules note events, while the firmware owns voices and tails.
API(key) void web_key(int note, int velocity) {
    if (arps[track].on) {
        if (velocity) ar_note_down(note,velocity);
        else ar_note_up(note);
        return;
    }
    if (velocity) kit_track_note_on(track,note,velocity);
    else kit_track_note_off(track,note);
}
API(block) int16_t *web_block(int frames) {
    if (frames<=0 || frames>65536 || frames%KIT_BLOCK) return 0;
    for (int i=0;i<frames;i+=KIT_BLOCK) {
        if (arps[track].on) ar_frame(elapsed);
        kit__synth_render_st(pcm+2*i,KIT_BLOCK);
        fraction+=KIT_BLOCK*1000;
        elapsed+=fraction/KIT_FS;
        fraction%=KIT_FS;
    }
    return pcm;
}

// Rehearse a transfer in memory using Companion's USER preset format.
static preset_record_t staged;
API(capture) int web_capture(void) {
    memset(&staged,0,sizeof staged);
    return preset_patch_capture(track,&staged) ? staged.data_len : 0;
}
API(payload) const uint8_t *web_payload(void) { return staged.data; }
API(recall) int web_recall(void) { return preset_patch_recall(track,&staged); }
void kit__midi_send(uint8_t status, uint8_t d1, uint8_t d2) {}

// Browser copies at most PRESET_DATA_MAX bytes into the staging area. Validate
// against the same codec as the device before touching the editor voice.
API(accept) int web_accept(int e, int p, int len) {
    preset_patch_view_t view;
    if (len < 1 || len > PRESET_DATA_MAX) return 0;
    staged.engine = e;
    staged.base = base_id(e,p);
    staged.data_len = len;
    return preset_patch_open(&staged,&view);
}
void kit_log(const char *message) { (void)message; }

// The workshop uses Companion's melodic ARP clock, preset metadata and display order.
API(bpm) void web_bpm(int tempo) { if(tempo>=40 && tempo<=240) song.bpm=tempo; }
API(arp) int web_arp(int i) {
    arp_t a=arps[track];
    int v[]={a.on,a.mode,a.rate,a.oct,ar_factory_gate[track]?AR_NGATES:a.gate,ar_position(a.rhythm),ar_factory[track],original_gate};
    return v[i];
}
API(arpName) const char *web_arp_name(int field,int index) {
    if(field==1) return AR_MODES[index];
    if(field==2) return AR_RATES[index];
    return ar_pattern(ar_position(index))[0];
}
API(configure) void web_configure(int on,int order,int rate,int oct,int gate,int pattern) {
    if(order<0 || order>=AR_NMODES || rate<0 || rate>=AR_NRATES || oct<1 || oct>4 ||
       gate<0 || gate>AR_NGATES || pattern<0 || pattern>=28) return;
    arp_t *a=&arps[track];
    a->on=!!on;
    a->mode=order;
    a->rate=rate;
    a->oct=oct;
    ar_factory_gate[track]=gate==AR_NGATES ? original_gate : 0;
    if(gate<AR_NGATES) a->gate=gate;
    a->rhythm=ar_position(pattern);
}
API(sounding) int web_sounding(void) { return ar_non ? ar_on[0].note : -1; }
API(scaleName) const char *web_scale_name(int i) { return i<KIT_NSCALES ? KIT_SCALES[i].name : 0; }
API(degree) int web_degree(int i,int tonic,int note) { return kit_scale_degree(&KIT_SCALES[i],tonic,note); }
API(fx) int web_fx(int i) {
    kit_dirt_t d;
    kit_track_dirt_of(track,&d);
    return i<4 ? kit_track_send_of(track,i) : i==4 ? d.crush : i==5 ? d.tone : d.mix;
}
API(setFx) void web_set_fx(int drive,int chorus,int delay,int reverb,int crush,int tone,int mix) {
    kit_track_sends(track,drive,chorus,delay,reverb);
    kit_track_dirt(track,&(kit_dirt_t){crush,tone,mix});
}
