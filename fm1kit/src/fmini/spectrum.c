/* SPDX-License-Identifier: GPL-3.0-only */
/* Included by engines.c. Fill one window on the audio side; calculate the spectrum on the app side. */
enum { SPECTRUM_SIZE = 256, SPECTRUM_DECIMATION = 4 };
static int spectrum_track = -1;
static unsigned spectrum_count;
static int16_t spectrum_samples[SPECTRUM_SIZE];
static int16_t spectrum_real[SPECTRUM_SIZE], spectrum_imag[SPECTRUM_SIZE];
static const uint8_t spectrum_edges[KIT_SPECTRUM_BANDS + 1] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 17, 20, 24, 29, 34, 41, 49, 59, 70, 83, 99, 118, 129
};

void kit_track_spectrum(int pt)
{
    uint32_t lock;
    int target = okp(pt) && (fmx[pt] || kit__juno_on(pt) || part[pt].cur == &ENG_CF_VA) ? pt : -1;
    if (target == spectrum_track) return;
    lock = kit__lock();
    spectrum_track = target;
    spectrum_count = 0;
    kit__unlock(lock);
}

int kit__spectrum_wants(int pt)
{
    return pt == spectrum_track && spectrum_count < SPECTRUM_SIZE;
}

void kit__spectrum_capture(const int32_t *out, int count)
{
    int i;
    /* Both renderers deliver complete groups of four samples. NULL supplies silence. */
    for (i = 0; i + 3 < count && spectrum_count < SPECTRUM_SIZE; i += SPECTRUM_DECIMATION) {
        int32_t sum = out ? (out[i] >> 2) + (out[i + 1] >> 2) + (out[i + 2] >> 2) + (out[i + 3] >> 2) : 0;
        spectrum_samples[spectrum_count++] = clamp(sum, -32767, 32767);
    }
}

static void spectrum_fft(void)
{
    unsigned i, step;
    for (step = 2; step <= SPECTRUM_SIZE; step <<= 1) {
        unsigned half = step / 2, phase_step = 1024 / step;
        for (i = 0; i < SPECTRUM_SIZE; i += step) {
            unsigned j;
            for (j = 0; j < half; j++) {
                unsigned a = i + j, b = a + half, phase = j * phase_step;
                int32_t cosine = KIT_SINE[phase + 256], sine = -KIT_SINE[phase];
                int32_t re = (cosine * spectrum_real[b] >> 15) - (sine * spectrum_imag[b] >> 15);
                int32_t im = (cosine * spectrum_imag[b] >> 15) + (sine * spectrum_real[b] >> 15);
                int32_t ar = spectrum_real[a], ai = spectrum_imag[a];
                spectrum_real[a] = (ar + re) >> 1; spectrum_real[b] = (ar - re) >> 1;
                spectrum_imag[a] = (ai + im) >> 1; spectrum_imag[b] = (ai - im) >> 1;
            }
        }
    }
}

int kit_track_spectrum_read(uint8_t bands[KIT_SPECTRUM_BANDS])
{
    uint32_t lock;
    unsigned i, reversed = 0;
    if (!bands) return 0;
    lock = kit__lock();
    if (spectrum_count < SPECTRUM_SIZE) {
        kit__unlock(lock);
        return 0;
    }
    memcpy(spectrum_real, spectrum_samples, sizeof spectrum_real);
    spectrum_count = 0;
    kit__unlock(lock);
    for (i = 0; i < SPECTRUM_SIZE; i++) {
        int32_t weight = (32767 - KIT_SINE[(256 + i * 4) & 1023]) >> 1;
        spectrum_real[i] = (spectrum_real[i] * weight) >> 15;
    }
    for (i = 0; i < SPECTRUM_SIZE; i++) {
        unsigned bit;
        if (i < reversed) {
            int16_t sample = spectrum_real[i];
            spectrum_real[i] = spectrum_real[reversed];
            spectrum_real[reversed] = sample;
        }
        for (bit = SPECTRUM_SIZE >> 1; bit && (reversed & bit); bit >>= 1) reversed ^= bit;
        reversed |= bit;
    }
    memset(spectrum_imag, 0, sizeof spectrum_imag);
    spectrum_fft();
    for (i = 0; i < KIT_SPECTRUM_BANDS; i++) {
        unsigned j, peak = 0, level = 0;
        for (j = spectrum_edges[i]; j < spectrum_edges[i + 1]; j++) {
            int re = spectrum_real[j], im = spectrum_imag[j];
            unsigned r = re < 0 ? -re : re, m = im < 0 ? -im : im;
            unsigned magnitude = r > m ? r + m / 2 : m + r / 2;
            if (magnitude > peak) peak = magnitude;
        }
        if (peak > 4) {
            while (peak >= 16) { peak >>= 1; level += 8; }
            level += peak - 4;
        }
        bands[i] = (uint8_t)(level > 100 ? 100 : level);
    }
    return 1;
}

static unsigned exp2_q16(int oct_q8)            /* 2^(oct_q8 / 256) in Q16, for -16..15 octaves (32-bit only) */
{
    static const uint32_t S12[13] = { 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072 };
    int o = oct_q8 >> 8, f = (oct_q8 & 255) * 12, s = f >> 8;
    uint32_t r = S12[s] + (uint32_t)((S12[s + 1] - S12[s]) * (uint32_t)(f & 255) >> 8);
    return o >= 0 ? r << o : r >> -o;
}

int kit_track_cutoff_hz(int pt, int cutoff)
{
    int c = clamp(cutoff, 0, 127);
    if (!okp(pt)) return 0;
    if (kit__juno_on(pt)) return (int)(kit__juno_cutoff_bin(c) * 11025u >> 16);   /* bins of 11025 / 256 Hz, Q8 */
    if (kit__bs2_on(pt)) return (int)((40u * exp2_q16(c * 2253 / 127) + 32768u) >> 16);   /* 40 Hz x 2^(c 8.8 / 127) */
    if (kit__obv_on(pt)) return (int)((440u * exp2_q16((c - 61) * 64 / 3) + 32768u) >> 16);   /* the dial + 8 is a MIDI note */
    if (part[pt].cur == &ENG_CF_VA) return kit_native_cutoff_hz(c);   /* 30 Hz to 16 kHz, as Felucca's */
    if (fmx[pt]) return (int)(((pitch_inc((uint32_t)clamp(FMINI_CUT[c], 0, 2047)) >> 16) * (uint32_t)KIT_FS) >> 16);
    return 0;
}

int kit_track_spectrum_position(int pt, int cutoff)
{
    unsigned i, bin_q8;
    if (!okp(pt)) return 0;
    if (kit__juno_on(pt)) bin_q8 = kit__juno_cutoff_bin(cutoff);
    else if (fmx[pt]) {
        uint32_t inc = pitch_inc((uint32_t)clamp(FMINI_CUT[clamp(cutoff, 0, 127)], 0, 2047));
        /* 256 FFT points with 4:1 decimation gives frequency in bins as phase increment * 1024 / 2^32. */
        bin_q8 = inc >> 14;
    } else if (part[pt].cur == &ENG_CF_VA) {
        /* VA's cutoff table is logarithmic from 30 Hz to 16 kHz. */
        int pitch = 358 + clamp(cutoff, 0, 127) * 1740 / 127;
        bin_q8 = pitch_inc((uint32_t)clamp(pitch, 0, 2047)) >> 14;
    } else return 0;
    for (i = 0; i < KIT_SPECTRUM_BANDS; i++) {
        unsigned lower = spectrum_edges[i] * 256u, upper = spectrum_edges[i + 1] * 256u;
        if (bin_q8 < lower) return 0;
        if (bin_q8 < upper)
            return (int)((i * 100u + (bin_q8 - lower) * 100u / (upper - lower)) / KIT_SPECTRUM_BANDS);
    }
    return 100;
}
