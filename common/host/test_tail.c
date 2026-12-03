/* SPDX-License-Identifier: GPL-3.0-only */
/* v2.1.1 regression test: the tail after STOP. v1.8 .. v2.1 left a faint tone sounding for ever after an accented note:
 * the accent sweep capacitor (tbv.vc) stopped draining once tb_mul24(vc, sw_aoff) rounded to 0 (vc stuck near 4880), the sweep
 * wiper kept the VCA ~0.7 % open and the oscillator leaked through (-54 dBFS with the default pattern, up to -20 dBFS at some knob settings).
 * 120 trials with random knobs (both models, both waves, VOLUME 60..127), a random 24-note phrase (3 of 4 trials with accents, slides on 1 note
 * in 3), then the gate closes and the voice runs 15 s. Pass: the limited output (what the mix sends on) is a constant line
 * (peak-to-peak 0) for the last second of 15 in every trial, and the last change comes within 12 s of STOP (the slowest trial is a DF with the longest decay knobs: a real envelope, 7.8 s). With -DTB_LEGACY_ACC_DRAIN=1 (the old drain) the same sweep must FIND the tone: that run
 * proves the test can see it ("EXPECT TONE").
 *   cc -O2 -I.. -o test_tail test_tail.c -lm && ./test_tail            (the shipped drain: expect 0 trials with a tone)
 *   cc -O2 -DTB_LEGACY_ACC_DRAIN=1 -I.. -o test_tail_legacy test_tail.c -lm && ./test_tail_legacy   (expect many)
 * A constant DC level may remain (the output coupling caps' rounding): it is not a tone and is reported, not failed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../tb303_dsp.c"
#include "../tb303_seq.c"

static uint8_t kn[TBK_N];
static uint32_t rs = 12345;
static uint32_t rnd(void) { rs = rs * 1664525u + 1013904223u; return rs >> 8; }
/* render n samples (events split the chunks, as app_audio does); returns the last limited sample, tracks the min / max and the last change */
static int32_t last_o;
static void render(uint32_t n, int32_t *mn, int32_t *mx, int64_t *lastchg, int64_t *t)
{
    while (n) {
        uint32_t k = tb_voice_until(n), j;
        for (j = 0; j < k; j++) {
            int32_t b[2], o;
            tb303_render(b, 1);
            o = tb_limit(b[0]);
            if (o < *mn) *mn = o;
            if (o > *mx) *mx = o;
            if (o != last_o) *lastchg = *t;
            last_o = o; (*t)++;
        }
        tb_voice_advance(k);
        n -= k;
    }
}
int main(void)
{
    const int N = 120;
    int t, tone = 0, nonzero = 0, accented = 0;
    int64_t worst_settle = 0;
    int worst_pp = 0; double worst_dc = 0;
    for (t = 0; t < N; t++) {
        int acc = (t % 4) != 0, n, k, sec;
        int32_t mn, mx;
        int64_t lastchg = 0, tm = 0, tend = 0;
        for (k = 0; k < TBK_N; k++) kn[k] = (uint8_t)(rnd() % 128u);
        kn[TBK_VOLUME] = (uint8_t)(60u + rnd() % 68u); kn[TBK_MODEL] = (uint8_t)(rnd() & 1u); kn[TBK_WAVE] = (uint8_t)(rnd() & 1u);
        tb_coef_publish(kn); tb_voice_reset(); last_o = 0;
        mn = 1 << 30; mx = -(1 << 30);
        for (n = 0; n < 24; n++) {
            int32_t cv = TB_CV_LOWC_Q16 + (int32_t)(rnd() % (3u * 65536u)) - 65536;
            tb_note(cv, acc && (rnd() & 1u), (rnd() % 3u) == 0);
            render(3000u + rnd() % 8000u, &mn, &mx, &lastchg, &tm);
            if (rnd() % 3u) { tb_gate_off(); render(2000u + rnd() % 4000u, &mn, &mx, &lastchg, &tm); }
        }
        tb_gate_off();
        tend = tm;                                           /* STOP */
        lastchg = tm;
        for (sec = 0; sec < 15; sec++) {
            int32_t a = 1 << 30, b = -(1 << 30);
            render(44100u, &a, &b, &lastchg, &tm);
            if (sec == 14) { mn = a; mx = b; }
        }
        if (acc) accented++;
        {
            int pp = mx - mn; int64_t settle = lastchg - tend;
            if (pp > 0) tone++;
            if (pp > worst_pp) worst_pp = pp;
            if (mn != 0 || mx != 0) nonzero++;
            if (mn == mx && fabs((double)mn) > worst_dc) worst_dc = fabs((double)mn);
            if (settle > worst_settle) worst_settle = settle;
        }
    }
#ifdef TB_LEGACY_ACC_DRAIN
    printf("%s test_tail EXPECT TONE (the v1.8 .. v2.1 drain): %d of %d trials still sounding 15 s after STOP, worst peak-to-peak %d (%.1f dBFS)\n",
           tone > N / 4 ? "PASS" : "FAIL", tone, N, worst_pp, 20.0 * log10((worst_pp + 1e-9) / 32768.0));
    return tone > N / 4 ? 0 : 1;
#else
    printf("%s test_tail: %d trials (%d accented): %d with a tone 15 s after STOP (peak-to-peak %d); worst settle time %.2f s after STOP; %d not exactly 0 (constant level, worst |DC| %.0f = %.1f dBFS: not a tone)\n",
           tone == 0 && worst_settle <= 12 * 44100 ? "PASS" : "FAIL", N, accented, tone, worst_pp, (double)worst_settle / 44100.0, nonzero, worst_dc, 20.0 * log10((worst_dc + 1e-9) / 32768.0));
    return tone == 0 && worst_settle <= 12 * 44100 ? 0 : 1;
#endif
}
