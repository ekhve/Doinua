/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef DOINUA_MPC_CORE_H
#define DOINUA_MPC_CORE_H
#include <stdint.h>
#define DC_BLOCK 32
#ifdef __cplusplus
extern "C" {
#endif
void dc_init(void);
void dc_sound(int engine, int preset);
void dc_reverb(int send);                       /* 0..127 */
void dc_on(int note, int vel);
void dc_off(int note);
unsigned dc_lost(void);                         /* notes the engines' budget could not play */
void dc_render(int16_t *lr);
#ifdef __cplusplus
}
#endif
#endif
