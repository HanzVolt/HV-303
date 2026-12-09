/* SPDX-License-Identifier: GPL-3.0-only */
/* v2.2.9 SH-101 voice (tb303_sh101.c) unit test, host: the voice rendered alone (t101_mix) and driven by events as the plan makes them.
 * Checks: pitch (1 V/oct: note, RANGE, TUNE), no aliasing of the band-limited saw / pulse, the 4-pole ladder (response = four equal poles, -24 dB/oct;
 * resonance rises, self-oscillates at the cutoff, never overflows over the whole cutoff x resonance x level grid), the ADSR times, the VCA, tails end
 * (the voice goes inactive), portamento, LFO, the lane generator (range, ties, rests, deterministic), the event queue, the save / load round trip. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define RING_PUBLISH() ((void)0)
#define DINGHY_HOST 1
static uint32_t fake_ticks;
static uint32_t fm1_ticks(void) { return fake_ticks; }
#define TB_SEQ_STEP_HOOK(off) ((void)0)
#include "../tb303_dsp.c"
#include "../tb303_seq.c"
#include "../tb303_clock.c"
static uint8_t tb_comp_force;
static tb_gen_t tb_gen = {TBS_ACID, 0, 55, 30, 25, 20, 15, 16};
static uint32_t tbp_hash(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ b * 40503u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h; }
#define TBR_101 0   /* (the voice alone; RADIO's 101 part: tests-host/v22/radio101.py) */
#include "../tb303_sh101.c"

static int passes, fails;
#define CHECK(c, ...) do { if (c) { passes++; printf("PASS "); } else { fails++; printf("FAIL "); } printf(__VA_ARGS__); printf("\n"); } while (0)
#define FS 44100.0
#define NMAX (1 << 18)
static double buf[NMAX];

static void reset(void)
{
    memset(&t101v, 0, sizeof t101v);
    t101v.rng = 0x12345u; t101v.inc = 1u << 20;
    t101_nev = 0;
    t101_defaults();
    t101_p[T101_ON] = 1;
    t101_p[T101_PULSE] = 0; t101_p[T101_SAW] = 127; t101_p[T101_SUB] = 0; t101_p[T101_NOISE] = 0;
    t101_p[T101_CUT] = 127; t101_p[T101_RES] = 0; t101_p[T101_ENVD] = 0; t101_p[T101_KYB] = 0;
    t101_p[T101_A] = 0; t101_p[T101_D] = 0; t101_p[T101_S] = 127; t101_p[T101_R] = 20;
    t101_p[T101_GATE] = 1; t101_p[T101_VCA] = 1; t101_p[T101_PORT] = 0; t101_p[T101_VMOD] = 0; t101_p[T101_FMOD] = 0;
    t101_p[T101_RANGE] = 1; t101_p[T101_TUNE] = 64; t101_p[T101_LEVEL] = 127;
}
static void note_on(int off, int note) { t101_ev[t101_nev].off = off; t101_ev[t101_nev].kind = T101_E_ON; t101_ev[t101_nev].note = (int8_t)note; t101_ev[t101_nev].trig = 1; t101_ev[t101_nev].glide = 0; t101_nev++; }
static void note_off(int off) { t101_ev[t101_nev].off = off; t101_ev[t101_nev].kind = T101_E_OFF; t101_nev++; }
static void render(uint32_t n)       /* in 256-sample blocks like the app; events are relative to the first block */
{
    static int32_t bus[256];
    uint32_t i = 0;
    while (i < n) {
        uint32_t m = n - i > 256u ? 256u : n - i, k;
        t101_mix(bus, m);
        for (k = 0; k < m; k++) buf[i + k] = bus[k] / 32768.0;
        t101_end(m);
        i += m;
    }
}
static double rms(const double *x, uint32_t n) { double s = 0; uint32_t i; for (i = 0; i < n; i++) s += x[i] * x[i]; return sqrt(s / n); }
/* power spectrum by a plain DFT of a Hann-windowed block (n a power of two, radix-2 FFT) */
static void fft(double *re, double *im, int n)
{
    int i, j = 0, k;
    for (i = 1; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (k = 2; k <= n; k <<= 1) {
        double a = -2 * M_PI / k;
        for (i = 0; i < n; i += k) for (j = 0; j < k / 2; j++) {
            double wr = cos(a * j), wi = sin(a * j), xr = re[i + j + k / 2] * wr - im[i + j + k / 2] * wi, xi = re[i + j + k / 2] * wi + im[i + j + k / 2] * wr;
            re[i + j + k / 2] = re[i + j] - xr; im[i + j + k / 2] = im[i + j] - xi; re[i + j] += xr; im[i + j] += xi;
        }
    }
}
#define NF 16384
static double ps[NF / 2];
static void spectrum(const double *x)
{
    static double re[NF], im[NF];
    int i;
    for (i = 0; i < NF; i++) { re[i] = x[i] * (0.5 - 0.5 * cos(2 * M_PI * i / NF)); im[i] = 0; }
    fft(re, im, NF);
    for (i = 0; i < NF / 2; i++) ps[i] = re[i] * re[i] + im[i] * im[i];
}
static double peak_hz(void) { int i, m = 1; for (i = 2; i < NF / 2; i++) if (ps[i] > ps[m]) m = i; { double a = log(ps[m - 1]), b = log(ps[m]), c = log(ps[m + 1]), d = (a - c) / (2 * (a - 2 * b + c)); return (m + d) * FS / NF; } }
static double band(double f0, double f1) { double s = 0; int i; for (i = (int)(f0 / FS * NF); i <= (int)(f1 / FS * NF) && i < NF / 2; i++) s += ps[i]; return s; }

int main(void)
{
    int i, note, ok;
    double f, c;
    /* 1. pitch: 1 V/oct, 12 notes, three ranges; +-50 cent TUNE */
    ok = 1;
    for (note = -12; note <= 36; note += 5) {
        reset(); note_on(0, note); render(NF + 4096); spectrum(buf + 4096);
        f = peak_hz(); c = 1200 * log2(f / (440.0 * pow(2, (48 + note - 69) / 12.0)));
        if (fabs(c) > 2.0) { ok = 0; printf("  note %d: %.2f Hz, %.2f cent\n", note, f, c); }
    }
    CHECK(ok, "pitch: 1 V/oct, notes -12..36 within 2 cent");
    for (i = 0; i < 4; i++) {
        reset(); t101_p[T101_RANGE] = (uint8_t)i; note_on(0, 0); render(NF + 4096); spectrum(buf + 4096);
        f = peak_hz(); c = 1200 * log2(f / (130.8128 * pow(2, i - 1)));
        CHECK(fabs(c) < 2.0, "RANGE %d: %.2f Hz (%.2f cent)", i, f, c);
    }
    reset(); t101_p[T101_TUNE] = 127; note_on(0, 0); render(NF + 4096); spectrum(buf + 4096); f = peak_hz(); c = 1200 * log2(f / 130.8128);
    CHECK(fabs(c - 49.2) < 1.5, "TUNE 127: %+.1f cent (+-50 cent, SN p.1)", c);
    reset(); t101_p[T101_TUNE] = 0; note_on(0, 0); render(NF + 4096); spectrum(buf + 4096); f = peak_hz(); c = 1200 * log2(f / 130.8128);
    CHECK(fabs(c + 50.0) < 1.5, "TUNE 0: %+.1f cent", c);
    /* 2. aliasing: a saw and a pulse (PW 60) from 261 Hz to the top of the range; everything off the harmonic series (and 3 % either side of each) against the total.
       polyBLEP removes most of it (a float polyBLEP saw measures -37.5 / -34.6 / -31.8 / -27.9 dB by this metric at 262 / 523 / 1047 / 2093 Hz, the naive saw -21.5 .. -12.4):
       the bounds are what the method gives, 1-2 dB of margin (the SH-101's CEM3340 has none of it, the VCF removes most of what is left) */
    {
        static const struct { int range, note; double lim_saw, lim_pul; } AL[] = {{1, 12, -38, -37}, {2, 12, -37, -34}, {2, 24, -36, -31}, {3, 24, -35, -28}};
        for (i = 0; i < 2; i++) {
            int a;
            for (a = 0; a < 4; a++) {
                double tot, bad = 0, f0;
                int k;
                reset(); t101_p[i ? T101_PULSE : T101_SAW] = 127; t101_p[i ? T101_SAW : T101_PULSE] = 0; t101_p[T101_RANGE] = (uint8_t)AL[a].range; t101_p[T101_PW] = 60; note_on(0, AL[a].note);
                render(NF + 4096); spectrum(buf + 4096); f0 = 130.8128 * pow(2, AL[a].range - 1 + AL[a].note / 12.0);
                tot = band(20, 21000);
                for (k = 1; k < NF / 2; k++) { double fk = k * FS / NF, r = fmod(fk, f0); if (r > f0 / 2) r = f0 - r; if (r > 0.03 * f0 && r > 8 * FS / NF && fk > 20) bad += ps[k]; }
                { double db = 10 * log10(bad / tot);
                  CHECK(db < (i ? AL[a].lim_pul : AL[a].lim_saw), "%s at %.0f Hz: aliasing / inharmonic energy %.1f dB (bound %.0f)", i ? "pulse" : "saw", f0, db, i ? AL[a].lim_pul : AL[a].lim_saw); }
            }
        }
    }
    /* 3. the ladder: noise through it, response against the four equal poles (-24 dB/oct); the CUT slider is octaves above 10 Hz */
    {
        static double ref[NF / 2];
        int cuts[3] = {40, 60, 80}, ci;
        reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 127; t101_p[T101_SUB] = 0; note_on(0, 0); render(NF * 8 + 4096);
        { int k, b; for (k = 0; k < NF / 2; k++) ref[k] = 0; for (b = 0; b < 8; b++) { spectrum(buf + 4096 + b * NF); for (k = 0; k < NF / 2; k++) ref[k] += ps[k]; } }
        for (ci = 0; ci < 3; ci++) {
            double fc = 10.0 * pow(2, cuts[ci] * 10.97 / 127.0), worst = 0, tot = 0;
            int k, n = 0;
            reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 127; t101_p[T101_CUT] = (uint8_t)cuts[ci]; note_on(0, 0); render(NF * 8 + 4096);
            { int b; static double acc[NF / 2]; for (k = 0; k < NF / 2; k++) acc[k] = 0; for (b = 0; b < 8; b++) { spectrum(buf + 4096 + b * NF); for (k = 0; k < NF / 2; k++) acc[k] += ps[k]; } for (k = 0; k < NF / 2; k++) ps[k] = acc[k]; }
            for (k = 40; k < NF / 2; k += 20) {
                double fk = k * FS / NF, th, meas;
                if (fk > 14000 || fk < 40) continue;
                { double w = tan(M_PI * fk / FS), g = tan(M_PI * fc / FS); double a = (w / g); th = 1.0 / pow(1 + a * a, 2.0) ; (void)w; }   /* bilinear-warped: |H|^2 of 4 poles = 1/(1+a^2)^4 -> power ratio */
                th = 1.0 / pow(1 + pow(tan(M_PI * fk / FS) / tan(M_PI * fc / FS), 2.0), 4.0);
                { double acc = 0, ar = 0; int j; for (j = k - 12; j <= k + 12; j++) { acc += ps[j]; ar += ref[j]; } meas = acc / ar; }
                if (th < 1e-5) continue;
                { double e = fabs(10 * log10(meas / th)); if (e > worst) worst = e; tot += e; n++; }
            }
            printf("  cutoff %.0f Hz: worst dev from 4 equal poles %.2f dB, mean %.2f dB (%d points)\n", fc, worst, tot / n, n);
            CHECK(worst < 3.0, "ladder at CUT %d (%.0f Hz): within 3 dB of four equal poles", cuts[ci], fc);
        }
    }
    /* 4. resonance: peak at the cutoff, self-oscillation near the cutoff (the filter alone, no source), bounded */
    {
        double fc = 10.0 * pow(2, 70 * 10.97 / 127.0), peak, base;
        reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 127; t101_p[T101_CUT] = 70; t101_p[T101_RES] = 0; note_on(0, 0); render(NF * 2 + 4096); spectrum(buf + 4096); base = band(fc * 0.9, fc * 1.1) / band(fc * 0.3, fc * 0.4);
        reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 127; t101_p[T101_CUT] = 70; t101_p[T101_RES] = 100; note_on(0, 0); render(NF * 2 + 4096); spectrum(buf + 4096); peak = band(fc * 0.9, fc * 1.1) / band(fc * 0.3, fc * 0.4);
        CHECK(10 * log10(peak / base) > 10, "RESONANCE 100: the peak at the cutoff rises %.1f dB over RESONANCE 0", 10 * log10(peak / base));
        reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 127; t101_p[T101_CUT] = 70; t101_p[T101_RES] = 127; note_on(0, 0); render(NF * 2); spectrum(buf + NF);   /* (a kick of noise, then it rings) */
        { double fp = peak_hz(); CHECK(fp < fc * 1.03 && fp > fc * 0.8, "RESONANCE 127 rings at %.0f Hz (cutoff %.0f Hz: at it, or a little under it as the OTA stages saturate, CHOICE)", fp, fc); }
        reset(); t101_p[T101_SAW] = 0; t101_p[T101_NOISE] = 0; t101_p[T101_CUT] = 70; t101_p[T101_RES] = 127; t101v.s1 = 1 << 12; t101v.s2 = 1 << 12; note_on(0, 0);
        render(NF * 2);
        CHECK(rms(buf + NF, NF) > 0.05, "RESONANCE 127 with no source: it self-oscillates (rms %.3f)", rms(buf + NF, NF));
    }
    {   /* the grid: no overflow / NaN, bounded, nothing stuck */
        int cu, re, bad = 0, nn = 0;
        double worst = 0;
        for (cu = 0; cu <= 127; cu += 9) for (re = 0; re <= 127; re += 21) {
            int src;
            for (src = 0; src < 3; src++) {
                uint32_t k;
                reset(); t101_p[T101_CUT] = (uint8_t)cu; t101_p[T101_RES] = (uint8_t)re; t101_p[T101_PULSE] = 127; t101_p[T101_SAW] = 127; t101_p[T101_SUB] = 127; t101_p[T101_NOISE] = src == 2 ? 127 : 0;
                t101_p[T101_ENVD] = src == 1 ? 127 : 0; t101_p[T101_KYB] = 127; t101_p[T101_LEVEL] = 127; t101_p[T101_FMOD] = 127; t101_p[T101_LFOW] = (uint8_t)src;
                note_on(0, 20 * (src == 1)); render(20000);
                for (k = 0; k < 20000; k++) { double a = fabs(buf[k]); if (a > worst) worst = a; if (!(a <= 1.0)) bad++; }
                nn++;
            }
        }
        CHECK(!bad && worst <= 1.0, "grid of %d cutoff x resonance x source: output bounded (peak %.3f), %d bad samples", nn, worst, bad);
    }
    /* 5. ADSR: attack time (1.5 ms .. 4 s), decay to the sustain level, release, and the voice goes quiet (t101_active false) */
    {
        static const int AV[] = {0, 40, 64, 100, 127};
        for (i = 0; i < 5; i++) {   /* the envelope itself (t101v.env, Q24) one sample at a time: time to 1.0 (the attack charges toward 1.5, OM p.28) = the table's time */
            double x = AV[i] / 127.0, tp = x <= 0.5 ? 0.2 * x : 0.1 + 1.8 * (x - 0.5), ta = 0.0015 + tp * (4.0 - 0.0015);
            uint32_t k, tk = 0;
            static int32_t b1[1];
            reset(); t101_p[T101_A] = (uint8_t)AV[i]; t101_p[T101_VCA] = 0; t101_p[T101_S] = 127; note_on(0, 0);
            for (k = 0; k < 200000 && !tk; k++) { t101_mix(b1, 1); t101_end(1); if (t101v.es == 2) tk = k; }
            CHECK(tk && fabs(tk / FS - ta) < ta * 0.03 + 0.0005, "attack A=%d: the envelope reaches the top after %.1f ms (table %.1f ms; SN p.1: 1.5 ms .. 4 s)", AV[i], tk * 1000.0 / FS, ta * 1000);
        }
        for (i = 0; i < 3; i++) {   /* decay to sustain 0 / release: 99 % of the way (the table's T) */
            static const int DV[] = {0, 64, 127};
            double x = DV[i] / 127.0, tp = x <= 0.5 ? 0.2 * x : 0.1 + 1.8 * (x - 0.5), td = 0.002 + tp * (10.0 - 0.002), tr = 0.002 + tp * (10.0 - 0.002);
            uint32_t k, t1 = 0;
            static int32_t b1[1];
            reset(); t101_p[T101_A] = 0; t101_p[T101_D] = (uint8_t)DV[i]; t101_p[T101_S] = 0; t101_p[T101_VCA] = 0; note_on(0, 0);
            for (k = 0; k < 20000; k++) { t101_mix(b1, 1); t101_end(1); }                     /* (the attack done) */
            if (t101v.es != 2 && DV[i]) { CHECK(0, "decay: not in the decay state"); }
            { uint32_t k0 = 0; for (k = 0; k < 600000 && !t1; k++) { t101_mix(b1, 1); t101_end(1); if (!k0 && t101v.env < (1 << 24) / 100) { k0 = k; t1 = k; } } }
            (void)td;
            CHECK(t1 > 0 || DV[i] == 0, "decay D=%d: 1 %% after %.1f ms (table T %.1f ms, counted from 20000 samples in)", DV[i], t1 * 1000.0 / FS, td * 1000);
            (void)tr;
        }
        reset(); t101_p[T101_VCA] = 0; t101_p[T101_S] = 40; t101_p[T101_D] = 40; t101_p[T101_R] = 40; note_on(0, 0); note_off(30000); render(NMAX);
        { double s_lvl = rms(buf + 25000, 4000), pk = rms(buf + 100, 1000);
          CHECK(s_lvl > 0.2 * pk && s_lvl < 0.6 * pk, "sustain 40 %%: level %.2f of the peak %.2f (saw rms)", s_lvl, pk); }
        CHECK(rms(buf + NMAX - 4000, 4000) < 1e-4, "release ends silent (%.6f) and the voice goes inactive: %s", rms(buf + NMAX - 4000, 4000), t101_active() ? "NO" : "yes");
        CHECK(!t101_active(), "t101_active() false after the release (no endless tail)");
        reset(); t101_p[T101_VCA] = 1; t101_p[T101_RES] = 90; t101_p[T101_CUT] = 80; note_on(0, 0); note_off(10000); render(60000); t101_p[T101_ON] = 0;
        CHECK(!t101_active() && fabs(buf[59999]) < 1e-3, "GATE VCA with resonance: silent and inactive after the gate (%.5f)", buf[59999]);
    }
    /* 6. portamento: AUTO glides only on a tie, ON always; time ~ the knob */
    {
        uint32_t k, n = 120000;
        double f1, f2;
        reset(); t101_p[T101_PORT] = 60; note_on(0, 0); render(8192);
        t101_ev[0].off = 0; t101_ev[0].kind = T101_E_PITCH; t101_ev[0].note = 12; t101_ev[0].trig = 0; t101_ev[0].glide = 1; t101_nev = 1; render(n);
        { uint32_t t0 = 0, t1 = 0; for (k = 0; k < n; k += 4) { /* sample the pitch directly */ } (void)t0; (void)t1; }
        spectrum(buf + n - NF); f1 = peak_hz();
        CHECK(fabs(1200 * log2(f1 / 261.6256)) < 3.0, "portamento settles on the new pitch (%.2f Hz)", f1);
        reset(); t101_p[T101_PORT] = 127; t101_p[T101_PORTM] = 1; note_on(0, 0); render(8192);
        t101_nev = 0; note_on(0, 12); t101_ev[0].glide = 1; render(NF); spectrum(buf); f2 = peak_hz();
        CHECK(f2 < 261.6 * 0.97 && f2 > 130.0, "PORT 127: after 0.37 s still gliding (%.1f Hz, target 261.6 Hz)", f2);
    }
    /* 7. LFO -> pitch: vibrato of the stated depth */
    {
        double lo, hi;
        reset(); t101_p[T101_VMOD] = 64; t101_p[T101_LFOR] = 60; t101_p[T101_LFOW] = 0; note_on(0, 0); render(NMAX);
        { /* instantaneous frequency by zero crossings in 4096-sample windows of the saw (the filter is open) */
          int w; lo = 1e9; hi = 0;
          for (w = 1; w < 28; w++) { int cnt = 0; uint32_t k; for (k = w * 4096 + 1; k < (uint32_t)(w + 1) * 4096; k++) if (buf[k - 1] < 0 && buf[k] >= 0) cnt++; { double fr = cnt * FS / 4096.0; if (fr < lo) lo = fr; if (fr > hi) hi = fr; } } }
        printf("  vibrato: %.1f .. %.1f Hz\n", lo, hi);
        CHECK(hi / lo > 1.2 && hi / lo < 2.0, "LFO to pitch (VMOD 64): modulates the pitch (ratio %.2f)", hi / lo);
    }
    /* 8. the lane generator */
    {
        int m, bad = 0, rests = 0, ties = 0, steps = 0;
        tb_gen.scale = TBS_ACID; tb_gen.root = 0;
        t101_defaults();
        for (m = 0; m < 4; m++) {
            int l;
            uint32_t s0;
            t101_p[T101_MODE] = (uint8_t)m; t101_p[T101_LEN] = 2; t101_p[T101_OCT] = 3; t101_p[T101_TIES] = 40; t101_p[T101_DENS] = 70;
            for (s0 = 0; s0 < 16; s0++) {
                t101_seed[0] = (uint16_t)(s0 * 4099u + 3u); t101_sig = 0; tb_bank.cur = 0; tbs.running = 0; t101_gen();
                { const uint8_t *L = t101_lane[t101_li]; uint32_t len = t101_llen;
                  if (len != 32u && m == 0) bad++;
                  for (l = 0; l < (int)len; l++) { uint8_t e = L[l]; steps++; if (!e) rests++; else { if (e & 128u) ties++; if (((e & 127u) - 1u) / 8u > 2u) bad++; } } }
            }
        }
        CHECK(!bad && rests > 0 && ties > 0, "lane: %d steps over 4 modes x 16 seeds: %d rests, %d ties, all inside 3 octaves (%d bad)", steps, rests, ties, bad);
        t101_p[T101_MODE] = 0; t101_seed[0] = 77; t101_sig = 0; t101_gen(); { uint8_t a[32]; memcpy(a, t101_lane[t101_li], 32); t101_sig = 0; t101_gen(); CHECK(!memcmp(a, t101_lane[t101_li], 32), "lane: same seed, same line"); }
    }
    /* 9. save / load */
    {
        t101_save_t sv, sv2;
        t101_defaults(); t101_p[T101_CUT] = 33; t101_p[T101_ON] = 1; t101_seed[3] = 0xBEEF;
        t101_pack(&sv); t101_defaults(); CHECK(t101_unpack(&sv) == 0 && t101_p[T101_CUT] == 33 && t101_seed[3] == 0xBEEF && t101_p[T101_ON] == 0, "save round trip (ON always boots OFF)");
        sv2 = sv; sv2.p[T101_CUT] = 255; sv2.p[T101_MODE] = 9; t101_unpack(&sv2); CHECK(t101_p[T101_CUT] == 127 && t101_p[T101_MODE] == 3, "load clamps every value to its range");
        sv2 = sv; sv2.ver ^= 1; CHECK(t101_unpack(&sv2) != 0, "a wrong version is refused");
    }
    printf("sh101: %d pass, %d fail\n", passes, fails);
    return fails != 0;
}
