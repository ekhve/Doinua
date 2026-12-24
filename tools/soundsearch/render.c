/* SPDX-License-Identifier: GPL-3.0-only */
/* tools/soundsearch (D-348): a browser sound through the whole synth (its sends, the shared bus), with native
 * controls and sends overridden: render ENGINE PRESET 0 OUT.raw [eK=V ...] [sK=V ...] (OUT -d lists the controls).
 * Three chords of 1.5 s, 7 s of 44.1 kHz stereo int16. A development tool; never in the firmware */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "fm1kit.h"
int kit__eng_count(void); const char *kit__eng_name(int); int kit__eng_npresets(int); const char *kit__eng_preset_name(int,int);
void kit__synth_render_st(int16_t *out, int n);
void kit__synth_init(void);
int main(int argc, char **argv)
{   /* fr ENGINE PRESET NOTESET out.raw [k=v ...]  k: e0..e7 native, atk rel, sd sc sl sr (sends) */
    int eng = -1, pre = -1, set = atoi(argv[3]);
    for (int i = 0; i < kit_engine_count() && eng < 0; i++) for (int p = 0; p < kit_preset_count(i); p++)
        if (!strcmp(kit_preset_name(i, p), argv[2]) && !strcasecmp(kit_engine_name(i), argv[1])) { eng = i; pre = p; break; }
    if (eng < 0) { fprintf(stderr, "no %s/%s\n", argv[1], argv[2]); return 1; }
    kit__synth_init();
    kit_track_sound(0, eng, pre);
    if (!strcmp(argv[4], "-d")) { printf("engine %d %s preset %d\n", eng, kit_engine_name(eng), pre); for (int c = 0; c < 8; c++) { kit_native_control_t d; if (kit_track_native_of(0, c, &d))
        printf("e%d %s %d..%d = %d\n", c, d.label, d.min, d.max, d.value); }
        printf("sends %d %d %d %d\n", kit_track_send_of(0,0), kit_track_send_of(0,1), kit_track_send_of(0,2), kit_track_send_of(0,3)); return 0; }
    int sd[4] = {kit_track_send_of(0,0), kit_track_send_of(0,1), kit_track_send_of(0,2), kit_track_send_of(0,3)};
    for (int a = 5; a < argc; a++) {
        char k[8]; int v; if (sscanf(argv[a], "%7[^=]=%d", k, &v) != 2) continue;
        if (k[0] == 'e') kit_track_native(0, k[1] - '0', v);
        if (k[0] == 's') sd[k[1] - '0'] = v;
    }
    kit_track_sends(0, sd[0], sd[1], sd[2], sd[3]);
    static const int CH[3][4] = {{48,52,55,59},{53,57,60,64},{55,59,62,67}};
    static const int LN[4] = {48,55,60,63};
    FILE *o = fopen(argv[4], "wb");
    int16_t buf[64 * 2];
    const int N = 44100 * 7;
    for (int f = 0; f < N; f += 64) {
        int ms0 = f / 44.1, ms1 = (f + 64) / 44.1;
        for (int i = 0; i < 3; i++) for (int j = 0; j < (set ? 1 : 4); j++) {
            int on = 200 + i * 1800, off = on + 1500, n = set ? LN[i] : CH[i][j];
            if (on >= ms0 && on < ms1) kit_track_note_on(0, n, 100);
            if (off >= ms0 && off < ms1) kit_track_note_off(0, n);
        }
        kit__synth_render_st(buf, 64);
        fwrite(buf, 2, 128, o);
    }
    fclose(o);
    return 0;
}
