/* SPDX-License-Identifier: GPL-3.0-only */
/* tools/soundsearch: the backend the synth needs, doing nothing (no flash, no second core, no MIDI) */
#include <stdint.h>
#include <string.h>
#include "kit_internal.h"
void app_event(const kit_event_t *e){(void)e;}
int kit__bank_read(int s,int o,uint8_t*d,int n){(void)s;(void)o;memset(d,0xff,n);return n;}
int kit__bank_erase(int s){(void)s;return 0;}
int kit__bank_write_at(int s,int o,const uint8_t*d,int n){(void)s;(void)o;(void)d;return n;}
int kit__flash_read(int s,int o,uint8_t*d,int n){(void)s;(void)o;memset(d,0xff,n);return n;}
int kit__flash_erase(int s){(void)s;return 0;}
int kit__flash_write(int s,int o,const uint8_t*d,int n){(void)s;(void)o;(void)d;return n;}
int kit__core2_on(void){return 0;}
int kit__core2_run(kit_job_fn f,uint32_t a){(void)f;(void)a;return 0;}
int kit__core2_wait(void){return 0;}
void kit__core_sync(void) {}
void kit__light_set(int a,int b){(void)a;(void)b;}
uint32_t kit__lock(void){return 0;} void kit__unlock(uint32_t k){(void)k;}
void kit__midi_send(uint8_t a,uint8_t b,uint8_t c){(void)a;(void)b;(void)c;}
void kit__midi_send_rt(uint8_t b){(void)b;}
int kit__pot(void){return 512;}
uint32_t kit_ms(void){return 0;}
