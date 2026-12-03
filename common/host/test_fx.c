/* v2.0 host test: the 303 EQ, the delay and the reverb (tb303_fx.c) on their own, against what they should do.
 * gcc -O2 -std=c11 -o /tmp/test_fx common/host/test_fx.c -lm && /tmp/test_fx */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static uint32_t host_step_q8 = 1411200u;            /* a 16th at 120 BPM: 5512.5 samples, Q8 */
static uint32_t tbc_step_q8(void) { return host_step_q8; }
#define DINGHY_HOST 1
#include "../tb303_fx.c"
static int fails;
static void check(int ok, const char *what) { printf("%s %s\n", ok ? "PASS" : "FAIL", what); if (!ok) fails++; }
static int32_t buf[512];
/* one block of the 303 through the EQ (out[2i]) */
static void eq_block(const int32_t *in, int32_t *o, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) buf[2 * i] = in[i]; if (tbeq_on) tbeq_run(buf, n); for (i = 0; i < n; i++) o[i] = buf[2 * i]; }
static double eq_gain_db(double f)
{
    static int32_t x[256], y[256];
    double ei = 0, eo = 0, ph = 0; uint32_t b, i;
    memset(tbeq_b, 0, sizeof tbeq_b); tbfx_dirty = 1; tbfx_prep();
    for (b = 0; b < 400; b++) {                       /* 2.3 s, the last 1.2 s measured */
        for (i = 0; i < 256; i++) { x[i] = (int32_t)(8000.0 * sin(ph)); ph += 2 * M_PI * f / 44100.0; }
        eq_block(x, y, 256);
        if (b >= 200) for (i = 0; i < 256; i++) { ei += (double)x[i] * x[i]; eo += (double)y[i] * y[i]; }
    }
    return 10 * log10(eo / ei);
}
int main(void)
{
    static const double FC[10] = {31.25, 62.5, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};
    char msg[200]; uint32_t k, i, b;
    tbfx_defaults(); tbfx_prep();
    check(tbeq_on == 0 && !tbeq_live(), "EQ flat (defaults): no band live, the EQ does not run");
    /* each band alone at +12 and -12 dB: the gain at its centre */
    for (k = 0; k < 10; k++) {
        double gp, gm, nb;
        tbfx_defaults(); tbfx_set.eq[k] = 24; gp = eq_gain_db(FC[k]);
        nb = eq_gain_db(k < 5 ? FC[k] * 8 : FC[k] / 8);     /* three octaves away: (nearly) untouched */
        tbfx_set.eq[k] = 0; gm = eq_gain_db(FC[k]);
        if (k == 0 || k == 9) {                              /* first-order shelf: +-6 dB at the corner, +-12 far out */
            double far = (tbfx_set.eq[k] = 24, eq_gain_db(k ? 21000 : 4));
            snprintf(msg, sizeof msg, "EQ %s shelf: %+.2f / %+.2f dB at %g Hz (want ~+-6), %+.2f dB at %s (want -> +12), %+.2f dB 3 oct away",
                     k ? "16 kHz high" : "31 Hz low", gp, gm, FC[k], far, k ? "21 kHz" : "4 Hz", nb);
            check(fabs(gp - 6) < 1.0 && fabs(gm + 6) < 1.0 && far > 10.0 && fabs(nb) < 1.0, msg);
        } else {
            snprintf(msg, sizeof msg, "EQ %g Hz bell: %+.2f dB / %+.2f dB at the centre (want +-12), %+.2f dB three octaves away", FC[k], gp, gm, nb);
            check(fabs(gp - 12) < 0.8 && fabs(gm + 12) < 0.8 && fabs(nb) < 1.0, msg);
        }
    }
    tbfx_defaults(); tbfx_set.eq[5] = 18; tbfx_set.eq_on = 0;
    check((tbfx_dirty = 1, tbfx_prep(), tbeq_on == 0) && !tbeq_live(), "EQ OFF (bypass) with a band at +6 dB: the EQ does not run, the band is kept");
    {   /* every band +12 (worst headroom) with a full-scale 303: no wrap, bounded */
        static int32_t x[256], y[256]; int32_t mx = 0; double ph = 0;
        tbfx_defaults(); memset(tbfx_set.eq, 24, 10); tbfx_dirty = 1; tbfx_prep();
        for (b = 0; b < 200; b++) { for (i = 0; i < 256; i++) { x[i] = (int32_t)(40000 * sin(ph)); ph += 2 * M_PI * 80 / 44100.0; } eq_block(x, y, 256); for (i = 0; i < 256; i++) if (abs(y[i]) > mx) mx = abs(y[i]); }
        snprintf(msg, sizeof msg, "EQ all +12 dB, 303 at 40000 peak (80 Hz): peak %d, finite (the limiter after it holds +-32767)", mx);
        check(mx > 40000 && mx < (1 << 22), msg);
    }
    /* the delay: an impulse, MIX 127, FEEDBACK 0 / 64; TIME each note value at 120 BPM */
    {
        static const double WANT[TB_DD_N] = {1, 4.0 / 3, 2, 3, 4, 6, 8};   /* 16ths */
        for (k = 0; k < TB_DD_N; k++) {
            static int16_t out[200000]; uint32_t n = 0, pk = 0, j; int32_t pv = 0;
            tbfx_defaults(); tbfx_set.time = (uint8_t)k; tbfx_set.mix = 127; tbfx_set.fb = 0; tbfx_set.tone = 0;
            memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1;
            for (b = 0; b < 700 && n < 200000 - 256; b++) {
                tbfx_block(256);
                for (i = 0; i < 256; i++) { int32_t o = (n == 1000) ? 20000 : 0; tbfx_apply(&o, 0); out[n++] = (int16_t)o; }
            }
            for (j = 1100; j < n; j++) if (abs(out[j]) > pv) { pv = abs(out[j]); pk = j; }
            snprintf(msg, sizeof msg, "DELAY %s at 120 BPM: first repeat %u samples after the hit (want %.0f), %d of 20000", TB_DD_NAME[k], pk - 1000, WANT[k] * 5512.5, pv);
            check(fabs((double)(pk - 1000) - WANT[k] * 5512.5) <= 2 && pv > 3000, msg);
        }
    }
    {   /* feedback: successive repeats fall; MIX 0 and both sends 0: the dry sample passes untouched */
        static int16_t out[120000]; uint32_t n = 0; double r[4] = {0}; int32_t o;
        tbfx_defaults(); tbfx_set.time = TB_DD_8; tbfx_set.mix = 127; tbfx_set.fb = 100; tbfx_set.tone = 0;
        memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1;
        for (b = 0; b < 400; b++) { tbfx_block(256); for (i = 0; i < 256; i++) { o = (n == 0) ? 20000 : 0; tbfx_apply(&o, 0); out[n++] = (int16_t)o; } }
        for (k = 0; k < 4; k++) { uint32_t c = 11025 * (k + 1), j; for (j = c - 50; j < c + 50; j++) if (abs(out[j]) > r[k]) r[k] = abs(out[j]); }
        snprintf(msg, sizeof msg, "DELAY FEEDBACK 100: repeats %.0f %.0f %.0f %.0f (falling, still there)", r[0], r[1], r[2], r[3]);
        check(r[0] > r[1] && r[1] > r[2] && r[2] > r[3] && r[3] > 500, msg);
        tbfx_defaults(); memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1; tbfx_block(256);
        check(!tbf.dlive && !tbf.rlive && !tbeq_on, "defaults: delay and reverb not live, EQ not run (tb_mix keeps the v1.9 early-out)");
    }
    {   /* TONE: an 80 Hz tone's repeats with TONE 0 vs 127 (the high-pass in the feedback) */
        double e[2]; uint32_t t;
        for (t = 0; t < 2; t++) {
            uint32_t n = 0; double ph = 0; int32_t o;
            tbfx_defaults(); tbfx_set.time = TB_DD_8; tbfx_set.mix = 127; tbfx_set.fb = 0; tbfx_set.tone = t ? 127 : 0;
            memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1; e[t] = 0;
            for (b = 0; b < 200; b++) { tbfx_block(256); for (i = 0; i < 256; i++) { int32_t d = n < 11025 ? (int32_t)(10000 * sin(ph)) : 0; ph += 2 * M_PI * 80 / 44100.0; o = d; tbfx_apply(&o, 0); if (n >= 13000 && n < 22000) e[t] += (double)(o - d) * (o - d); n++; } }
        }
        snprintf(msg, sizeof msg, "DELAY TONE: an 80 Hz repeat is %.1f dB lower at TONE 127 than at TONE 0", 10 * log10(e[0] / e[1]));
        check(10 * log10(e[0] / e[1]) > 12, msg);
    }
    {   /* FEEDBACK 127, MIX back to 0 after 2 s: the delay keeps running until its line is quiet, then stops (no stuck DC) */
        uint32_t n = 0, stop = 0; int32_t o;
        tbfx_defaults(); tbfx_set.mix = 127; tbfx_set.fb = 127; memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1;
        for (b = 0; b < 20000 && !stop; b++) {
            if (n >= 88200 && tbfx_set.mix) tbfx_set.mix = 0, tbfx_dirty = 1;
            tbfx_block(256); if (!tbf.dlive) stop = n;
            for (i = 0; i < 256; i++) { o = (n % 22050 == 0 && n < 88200) ? 20000 : 0; if (tbf.dlive) tbfx_apply(&o, 0); n++; }
        }
        snprintf(msg, sizeof msg, "DELAY FEEDBACK 127 then MIX 0: the line rang down and the delay stopped at %.1f s", stop / 44100.0);
        check(stop > 88200, msg);
    }
    /* the reverb: noise for 1 s then silence. Levels, saturation of the lines, the tail dies; pad send only reaches it via p */
    {
        uint32_t s, d;
        for (s = 0; s < 3; s++) {
            static const uint8_t DEC[3] = {56, 127, 0}, SZ[3] = {48, 127, 0};
            double ein = 0, ewet = 0, etail = 0; int32_t sat = 0, o; uint32_t n = 0, seed = 1;
            tbfx_defaults(); tbfx_set.s303 = 127; tbfx_set.decay = DEC[s]; tbfx_set.size = SZ[s];
            memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1;
            {   uint32_t stop = 0;
            for (b = 0; b < 3445; b++) {        /* 20 s: 1 s of noise, then the sends go to 0 */
                if (n >= 44100) tbfx_set.s303 = 0, tbfx_dirty = 1;
                tbfx_block(256);
                if (!tbf.rlive && !stop) stop = n;
                for (i = 0; i < 256; i++) {
                    int32_t x = 0;
                    if (n < 44100) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)(seed >> 16) - 32768) / 3; }
                    o = x; if (tbf.rlive) tbfx_apply(&o, 0);
                    if (n < 44100) { ein += (double)x * x; ewet += (double)(o - x) * (o - x); }
                    if (n > 44100 && n < 2 * 44100) etail += (double)o * o;
                    if (stop && o) sat += 1000000;   /* anything after the stop would be a cut tail */
                    n++;
                }
                for (d = 0; d < TB_RV_MAX; d++) if (abs(tbfx_rv[d]) >= 32767) sat++;
            }
            etail = stop ? stop / 44100.0 : -1; }
            snprintf(msg, sizeof msg, "REVERB SIZE %u DECAY %u, 303 SEND 127, 1 s of noise at -10 dBFS then SEND 0: wet %.1f dB re dry, %d saturated line samples, the tail rang out and the reverb stopped at %.2f s (quiet, not cut)",
                     SZ[s], DEC[s], 10 * log10(ewet / ein), sat, etail);
            check(ewet / ein > 0.02 && ewet / ein < 2.0 && sat == 0 && etail > 1.0, msg);
        }
        {   /* PAD SEND only: the 303 gets no reverb, the pad does */
            double e3 = 0, ep = 0; int32_t o; uint32_t n = 0, seed = 7;
            tbfx_defaults(); tbfx_set.spad = 127; memset(&tbf, 0, sizeof tbf); tbfx_dirty = 1;
            for (b = 0; b < 400; b++) { tbfx_block(256); for (i = 0; i < 256; i++) { int32_t x = 0, p = 0; seed = seed * 1664525u + 1013904223u;
                if (n < 22050) x = ((int32_t)(seed >> 16) - 32768) / 4; else if (n > 44100 && n < 66150) p = ((int32_t)(seed >> 16) - 32768) / 4;
                o = x; tbfx_apply(&o, p); if (n < 22050) e3 += (double)(o - x) * (o - x); if (n > 44100) ep += (double)o * o; n++; } }
            snprintf(msg, sizeof msg, "REVERB PAD SEND only: the 303's wet energy %.0f (want 0), the pad's reverb returns (energy %.3g)", e3, ep);
            check(e3 == 0 && ep > 1e9, msg);
        }
    }
    printf(fails ? "FAIL, %d failed\n" : "ALL PASS\n", fails);
    return fails != 0;
}
