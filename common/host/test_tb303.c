/* SPDX-License-Identifier: GPL-3.0-only */
/* Host checks and WAV renders of the TB-303 model (the same C the firmware compiles). Not the target link.
 *   cc -O2 -I.. -o test_tb303 test_tb303.c && ./test_tb303 OUTDIR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "../tb303_dsp.c"
#include "../tb303_seq.c"

static int fails, passes;
#define CHECK(c, ...) do { if (c) { passes++; printf("PASS "); } else { fails++; printf("FAIL "); } printf(__VA_ARGS__); printf("\n"); } while (0)

static uint8_t kn[TBK_N];
static void knobs_default(int df)
{
    memset(kn, 0, sizeof kn);
    kn[TBK_CUTOFF] = 64; kn[TBK_RESO] = 96; kn[TBK_ENVMOD] = 64; kn[TBK_DECAY] = 48; kn[TBK_ACCENT] = 80;
    kn[TBK_TUNE] = 64; kn[TBK_WAVE] = 0; kn[TBK_VOLUME] = 100;
    /* DFM p.8 "stock-sound" DF settings on a 0..10 scale -> 0..127 */
    kn[TBK_DF_DRIVE] = 25; kn[TBK_DF_TRACK] = 0; kn[TBK_DF_SOFTATK] = 25; kn[TBK_DF_SLIDE] = 0;
    kn[TBK_DF_NDECAY] = 64; kn[TBK_DF_ADECAY] = 34; kn[TBK_DF_VEGDECAY] = 0; kn[TBK_DF_MUFFLER] = 0;
    kn[TBK_DF_SWEEP] = 1; kn[TBK_DF_ACCSW] = 2; kn[TBK_MODEL] = (uint8_t)df;
    tb_coef_publish(kn);
}
/* ---- recording ---- */
#define MAXN (44100 * 40)
static int16_t wavbuf[MAXN];
static float trace_meg[MAXN], trace_vw[MAXN], trace_cv[MAXN], trace_veg[MAXN], trace_y[MAXN];
static uint8_t trace_gate[MAXN];
static uint32_t ph_prev, wraps[MAXN];
static int nrec;
static void rec1(void)
{
    int32_t o[2];
    tb303_render(o, 1);
    o[0] = tb_limit(o[0]);                  /* v1.4: the limiter is in the mix stage now, as app_audio does */
    if (nrec < MAXN) {
        wavbuf[nrec] = (int16_t)o[0];
        trace_meg[nrec] = tbv.meg / 16777216.0f;
        trace_vw[nrec] = 0;
        trace_cv[nrec] = tbv.cv / 65536.0f;
        trace_veg[nrec] = tbv.veg / 16777216.0f;
        trace_y[nrec] = o[0];
        trace_gate[nrec] = tbv.gate;
        wraps[nrec] = tbv.ph < ph_prev;
        ph_prev = tbv.ph;
        nrec++;
    }
}
/* the envelope events run between chunks, as in tb_block */
static void run(int n)
{
    while (n > 0) {
        uint32_t k = tb_voice_until((uint32_t)n), j;
        for (j = 0; j < k; j++) rec1();
        tb_voice_advance(k);
        n -= (int)k;
    }
}
/* sequencer-driven render, exactly like app_audio (chunks split at events) */
static void run_seq(int n)
{
    while (n > 0) {
        uint32_t k = tb_voice_until(tb_seq_until((uint32_t)n)), j;
        for (j = 0; j < k; j++) rec1();
        tb_voice_advance(k);
        tb_seq_advance(k);
        n -= (int)k;
    }
}
/* v1.2: the level-sensitive MODEL checks run at VOLUME 25, which is exactly v1.1's output gain at its default
   VOLUME 100 (25 x 16384 / 127 = 100 x 4096 / 127 = 3225), so they test the model as before; the WAVs and the
   OUTPUT checks run at the device default VOLUME 100 (v1.2 output, +12 dB, then the soft limiter) */
#define VOL_V11 25
static int max_step(int a, int b) { int m = 0; for (int i = a + 1; i < b; i++) { int d = abs(wavbuf[i] - wavbuf[i - 1]); if (d > m) m = d; } return m; }
static double dbfs(double v) { return 20.0 * log10(v / 32768.0 + 1e-12); }
static void wav_write(const char *dir, const char *name, int from, int to)
{
    char path[512];
    FILE *f;
    uint32_t n = (uint32_t)(to - from), bytes = n * 2u, v[] = {16, 0x00010001u, 44100u, 88200u, 0x00100002u};
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fwrite("RIFF", 1, 4, f); bytes += 36; fwrite(&bytes, 4, 1, f); bytes -= 36;
    fwrite("WAVEfmt ", 1, 8, f); fwrite(v, 4, 5, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    fwrite(wavbuf + from, 2, n, f);
    fclose(f);
    printf("     wav %s (%.2f s)\n", path, n / 44100.0);
}
static double peak(int a, int b) { double m = 0; for (int i = a; i < b; i++) if (fabs(trace_y[i]) > m) m = fabs(trace_y[i]); return m; }
static double rms(int a, int b) { double s = 0; for (int i = a; i < b; i++) s += trace_y[i] * (double)trace_y[i]; return sqrt(s / (b - a)); }
static double freq_of_wraps(int a, int b) { int c = 0, first = -1, last = -1; for (int i = a; i < b; i++) if (wraps[i]) { if (first < 0) first = i; last = i; c++; } return c > 1 ? 44100.0 * (c - 1) / (last - first) : 0; }
/* dominant period of the output by zero crossings (rising) */
static double freq_zc(int a, int b) { int c = 0, first = -1, last = -1; for (int i = a + 1; i < b; i++) if (trace_y[i - 1] < 0 && trace_y[i] >= 0) { if (first < 0) first = i; last = i; c++; } return c > 1 ? 44100.0 * (c - 1) / (last - first) : 0; }

/* Goertzel scan (Hann window): the strongest frequency in [fmin, fmax] of trace_y[a..b) */
static double spec_peak(int a, int b, double fmin, double fmax)
{
    double best = 0, bf = 0;
    for (double f = fmin; f <= fmax; f *= 1.002) {
        double w = 2 * M_PI * f / 44100, c = 2 * cos(w), s1 = 0, s2 = 0;
        for (int i = a; i < b; i++) { double h = 0.5 - 0.5 * cos(2 * M_PI * (i - a) / (b - a)); double s0 = trace_y[i] * h + c * s1 - s2; s2 = s1; s1 = s0; }
        double m = s1 * s1 + s2 * s2 - c * s1 * s2;
        if (m > best) { best = m; bf = f; }
    }
    return bf;
}
static tb_pat_t mkpat(const char *time, const char *notes)
{
    /* time: 'x' note 'o' tie '-' rest; notes: tokens like C, C#, D+, A-, with suffix a (accent) s (slide) */
    tb_pat_t p;
    int i = 0, k = 0;
    memset(&p, 0, sizeof p);
    for (; time[i] && i < 16; i++) p.time[i] = time[i] == 'x' ? TB_NOTE : time[i] == 'o' ? TB_TIE : TB_REST;
    p.len = (uint8_t)i;
    while (*notes && k < 16) {
        static const char *NM = "C D EF G A BC";
        int key = 0, oct = 1, acc = 0, sld = 0;
        while (*notes == ' ') notes++;
        if (!*notes) break;
        if (*notes == '^') { key = 12; notes++; } else { key = (int)(strchr(NM, *notes) - NM); notes++; }
        for (; *notes && *notes != ' '; notes++) {
            if (*notes == '#') key++;
            if (*notes == '+') oct = 2;
            if (*notes == '-') oct = 0;
            if (*notes == 'a') acc = 1;
            if (*notes == 's') sld = 1;
        }
        p.pitch[k++] = TBP_MAKE(key, oct, acc, sld);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    int a, b, i;
    /* 1. expo converter: A key (2.75 V) = 110 Hz; 1 V/oct */
    knobs_default(0);
    kn[TBK_CUTOFF] = 127; kn[TBK_RESO] = 0; tb_coef_publish(kn);
    tb_voice_reset(); nrec = 0;
    tb_note(TB_CV_LOWC_Q16 + 65536 * 9 / 12, 0, 0);
    run(44100);
    {
        double f = freq_of_wraps(1000, 44100);
        CHECK(fabs(f - 110.0) < 0.2, "VCO: A key (2.75 V) -> %.3f Hz (110 Hz, SN p.7)", f);
    }
    tb_voice_reset(); nrec = 0;
    tb_note(TB_CV_LOWC_Q16 + 65536 + 65536 * 9 / 12, 0, 0);
    run(44100);
    { double f = freq_of_wraps(1000, 44100); CHECK(fabs(f - 220.0) < 0.4, "VCO: +1 V -> %.3f Hz (1 V/oct)", f); }
    /* 2. VCF calibration [3.2 SN p.7]: CUTOFF centre, RES full CW, ENV MOD min, DECAY min, ACCENT min, saw, low C:
     *    resonant ring period 2 ms (500 Hz) */
    knobs_default(0);
    kn[TBK_CUTOFF] = 64; kn[TBK_RESO] = 127; kn[TBK_ENVMOD] = 0; kn[TBK_DECAY] = 0; kn[TBK_ACCENT] = 0; tb_coef_publish(kn);
    tb_voice_reset(); nrec = 0;
    tb_note(TB_CV_LOWC_Q16, 0, 0);
    run(44100);
    {
        /* the SN watches the ring that follows each saw reset; to read the ring itself (not the note's harmonics)
           the same settings are excited by a very low saw (8 Hz, isolated resets) */
        knobs_default(0);
        kn[TBK_CUTOFF] = 64; kn[TBK_RESO] = 127; kn[TBK_ENVMOD] = 0; kn[TBK_DECAY] = 0; kn[TBK_ACCENT] = 0; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        tb_note(TB_CV_LOWC_Q16 - 3 * 65536, 0, 0);
        run(44100);
        int rs = 0; for (i = 22050; i < 44100; i++) if (wraps[i]) { rs = i; break; }
        double f = spec_peak(rs + 44, rs + 44 + 1764, 100, 5000);
        CHECK(f > 470 && f < 530, "VCF: ring at the SN calibration point = %.0f Hz (period %.2f ms; SN p.7: 2 ms)", f, 1000.0 / f);
        tb_voice_reset(); nrec = 0;
        tb_note(TB_CV_LOWC_Q16, 0, 0);
        run(44100);
    }
    wav_write(dir, "cal_ring_lowC_res_max", 0, 44100);
    /* resonance survey (information): ring growth after an isolated saw reset, res full, env min */
    for (int df = 0; df < 2; df++) {
        printf("     %s res full: ring decay ratio (40-60 ms vs 5-25 ms after reset) at cutoff 0/32/64/96/127:", df ? "DF hi-res" : "ORIGINAL ");
        for (int cu = 0; cu <= 128; cu += 32) {
            knobs_default(df);
            kn[TBK_CUTOFF] = (uint8_t)(cu > 127 ? 127 : cu); kn[TBK_RESO] = 127; kn[TBK_ENVMOD] = 0; kn[TBK_DECAY] = 127; kn[TBK_DF_ACCSW] = 1; tb_coef_publish(kn);
            tb_voice_reset(); nrec = 0;
            tb_note(TB_CV_LOWC_Q16 - 3 * 65536, 0, 0);
            run(30000);
            int rs = 0; for (i = 15000; i < 30000; i++) if (wraps[i]) { rs = i; break; }
            double e1 = 0, e2 = 0;
            for (i = rs + 220; i < rs + 1100; i++) { double d = trace_y[i] - 2 * trace_y[i - 1] + trace_y[i - 2]; e1 += d * d; }
            for (i = rs + 1764; i < rs + 2646; i++) { double d = trace_y[i] - 2 * trace_y[i - 1] + trace_y[i - 2]; e2 += d * d; }
            printf(" %.2f", e1 > 0 ? sqrt(e2 / e1) : 0);
        }
        printf("  (>= ~1: self-oscillation)\n");
    }
    /* 3. accent: repeated accents sweep higher (C13 carries charge) [6.2.6], res CW */
    for (int res = 0; res < 2; res++) {
        knobs_default(0);
        kn[TBK_RESO] = res ? 127 : 0; kn[TBK_ACCENT] = 127; kn[TBK_ENVMOD] = 32; kn[TBK_CUTOFF] = 40; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = mkpat("xxxxxxxx", "Ca Ca Ca Ca Ca Ca Ca Ca");
        tb_bank.next = 0xFF; tb_bpm = 125;
        tb_seq_start();
        {
            int step = (int)(44100.0 * 60 / 125 / 4), k;
            double pk[8], vcpk[8];
            for (k = 0; k < 8; k++) {
                double m = 0, mv = 0;
                for (i = 0; i < step; i++) { int before = nrec; run_seq(1); (void)before; if (tbv.vc > mv) mv = tbv.vc; }
                for (i = nrec - step; i < nrec; i++) if (fabs(trace_y[i]) > m) m = fabs(trace_y[i]);
                pk[k] = m; vcpk[k] = mv / 65536.0;
            }
            printf("     res %s: C13 peak volts per accented step:", res ? "CW " : "CCW");
            for (k = 0; k < 8; k++) printf(" %.3f", vcpk[k]);
            printf("\n");
            CHECK(vcpk[3] > vcpk[0] * 1.15, "ACCENT: consecutive accents sweep higher (C13 step 4 %.3f V > step 1 %.3f V), res %s", vcpk[3], vcpk[0], res ? "CW" : "CCW");
        }
        wav_write(dir, res ? "accent_run_res_cw" : "accent_run_res_ccw", 0, nrec);
    }
    /* 3b. accent vs no accent: louder, MEG decay forced short, tail after gate-off, pitch unchanged */
    {
        knobs_default(0);
        kn[TBK_DECAY] = 127; kn[TBK_ACCENT] = 127; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = mkpat("x---x---x---x---", "C Ca C Ca");
        tb_bank.next = 0xFF; tb_bpm = 120;
        tb_seq_start();
        run_seq(44100 * 2);
        int st = (int)(44100.0 * 60 / 120 / 4);
        double pn = peak(0, 4 * st), pa = peak(4 * st, 8 * st);
        CHECK(pa > pn * 1.4, "ACCENT: accented note peak %.0f vs plain %.0f (VCA boost via R119/C36)", pa, pn);
        /* MEG at 150 ms after the note start: accented decays to ~200 ms/10 %, plain DECAY max (2.5 s) much higher */
        double mn = trace_meg[(int)(0.15 * 44100)], ma = trace_meg[4 * st + (int)(0.15 * 44100)];
        CHECK(ma < 0.25 && mn > 0.8, "ACCENT: MEG 150 ms in: accented %.3f (forced ~200 ms decay) vs plain %.3f (DECAY max)", ma, mn);
        /* tail: gate falls at 3.5/6 of the step; 20 ms after gate-off the accented note is still sounding (MEG drives VCA) */
        int goff = 4 * st + (int)(st * 3.5 / 6) + 2;
        double tailA = rms(goff + 882, goff + 1764), tailN = rms((int)(st * 3.5 / 6) + 2 + 882, (int)(st * 3.5 / 6) + 2 + 1764);
        CHECK(tailA > 4 * tailN + 1, "ACCENT: tail 20-40 ms after gate-off: accented rms %.0f vs plain %.0f", tailA, tailN);
        double fA = freq_of_wraps(4 * st + 200, 4 * st + 3000), fN = freq_of_wraps(200, 3000);
        CHECK(fabs(fA - fN) < 0.5, "ACCENT: pitch unchanged by accent (%.2f vs %.2f Hz)", fA, fN);
        wav_write(dir, "accent_vs_plain", 0, nrec);
    }
    /* 4. slide [7]: glide starts at the next step's tick 0, tau 22 ms, no retrigger; equal pitch = tie;
     *    slide into rest = nothing; works across the pattern boundary */
    {
        knobs_default(0);
        tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = mkpat("xx--xx--x-x-xx--", "Cs C+ C C Cs - Cs C D");
        tb_bank.pat[0] = mkpat("xx--xx--x-x-xx--", "Cs C+ Cs C Cs Cs E F");   /* see expectations below */
        tb_bank.next = 0xFF; tb_bpm = 120;
        tb_seq_start();
        run_seq(44100 * 2 + 4410);
        int st = (int)(44100.0 * 60 / 120 / 4 + 0.5);
        /* step 0 C slides into step 1 C+ */
        int b1 = st;   /* step 1 start */
        double cv_before = trace_cv[b1 - 5], cv_at = trace_cv[b1 + 1];
        CHECK(fabs(cv_before - 2.0) < 1e-3 && cv_at < 2.05, "SLIDE: CV still %.4f V just before step 2, %.4f V at its start (glide starts at the next step, not before)", cv_before, cv_at);
        double tau_v = 2.0 + 1.0 * (1 - exp(-1.0));
        int j = b1; while (j < b1 + st && trace_cv[j] < tau_v) j++;
        double tau_ms = (j - b1) * 1000.0 / 44100;
        CHECK(fabs(tau_ms - 22.0) < 2.0, "SLIDE: 63 %% of the octave glide after %.1f ms (C35 0.22uF x 100k = 22 ms)", tau_ms);
        int k95 = b1; while (k95 < b1 + st && trace_cv[k95] < 2.95) k95++;
        printf("     slide reaches 95 %% after %.1f ms (audible ~60 ms per DFM)\n", (k95 - b1) * 1000.0 / 44100);
        int gate_low = 0; for (i = 1; i < b1 + st / 2; i++) if (!trace_gate[i]) gate_low = 1;
        double megB = trace_meg[b1 - 1], megA = trace_meg[b1 + 50];
        CHECK(!gate_low && megA <= megB + 1e-6, "SLIDE: gate held across the slid pair, MEG not retriggered (%.3f -> %.3f)", megB, megA);
        /* steps 4,5: C slide into C (equal pitch = tie): no retrigger at step 5 */
        double m4 = trace_meg[5 * st - 1], m5 = trace_meg[5 * st + 50];
        CHECK(m5 <= m4 + 1e-6 && trace_gate[5 * st + 10], "SLIDE: equal pitches = tie (gate held, no retrigger at step 6)");
        /* step 5 C(s) is followed by a REST: slide into rest does nothing: gate falls at 3.5/6 */
        int g_end = 5 * st + (int)(st * 3.5 / 6);
        CHECK(trace_gate[g_end - 20] && !trace_gate[g_end + 20], "SLIDE: into a REST does nothing (gate falls at 3.5/6 of the step)");
        /* steps 12,13: E then F: last note F has no slide; across the boundary: put a slide on the last note */
        wav_write(dir, "slide_rules", 0, nrec);
    }
    {
        knobs_default(0);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = mkpat("x--x", "C G-s");                 /* the last note slides into the first */
        tb_bank.next = 0xFF; tb_bpm = 120;
        tb_seq_start();
        run_seq(44100);
        int st = (int)(44100.0 * 60 / 120 / 4 + 0.5);
        double m0 = trace_meg[4 * st - 1], m1 = trace_meg[4 * st + 50];
        CHECK(trace_gate[4 * st + 10] && m1 <= m0 + 1e-6 && trace_cv[4 * st + 300] < 2.0 - 0.0 && trace_cv[4 * st + 300] > 1.6,
              "SLIDE: across the pattern boundary the first note receives the slide (cv %.3f V gliding to 2.0)", trace_cv[4 * st + 300]);
        wav_write(dir, "slide_across_boundary", 0, nrec);
    }
    /* 5. sequencer gate timing: 3.5 of 6 ticks */
    {
        knobs_default(0);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = mkpat("x-xoo-", "C D");
        tb_bank.next = 0xFF; tb_bpm = 100;
        tb_seq_start();
        run_seq(44100);
        double st = 44100.0 * 60 / 100 / 4;
        int on = 0; for (i = 0; i < (int)st; i++) on += trace_gate[i];
        CHECK(fabs(on / st - 3.5 / 6) < 0.01, "SEQ: gate high %.4f of a step (3.5/6 = %.4f)", on / st, 3.5 / 6);
        on = 0; for (i = (int)(2 * st); i < (int)(5 * st); i++) on += trace_gate[i];
        CHECK(fabs(on / st - (2 + 3.5 / 6)) < 0.02, "SEQ: NOTE + 2 TIEs: gate %.3f steps (2 + 3.5/6)", on / st);
    }
    /* 6. Devil Fish toggle: same pattern, both models */
    {
        tb_pat_t p = mkpat("xxoxx-xxx-xxoxx-", "C C+as D#-a Gs G# Ca C+s A# C- Fa F#s");
        for (int df = 0; df < 2; df++) for (int vp = 0; vp < 2; vp++) {
            knobs_default(df);
            kn[TBK_CUTOFF] = 50; kn[TBK_RESO] = 110; kn[TBK_ENVMOD] = 80; kn[TBK_DECAY] = df ? 40 : 50; kn[TBK_ACCENT] = 100;
            kn[TBK_VOLUME] = vp ? 100 : VOL_V11;
            if (df) { kn[TBK_DF_DRIVE] = 70; kn[TBK_DF_TRACK] = 50; kn[TBK_DF_SLIDE] = 50; kn[TBK_DF_ADECAY] = 50; kn[TBK_DF_SWEEP] = 2; kn[TBK_DF_ACCSW] = 1; kn[TBK_DF_MUFFLER] = 1; }
            tb_coef_publish(kn);
            tb_voice_reset(); nrec = 0;
            memset(&tb_bank, 0, sizeof tb_bank);
            tb_bank.pat[0] = p; tb_bank.next = 0xFF; tb_bpm = 128;
            tb_seq_start();
            run_seq(44100 * 8);
            double pk = peak(0, nrec), r = rms(0, nrec);
            if (!vp) { CHECK(pk < 32767 && r > 500, "MODEL %s: 8 s pattern peak %.0f rms %.0f (no overflow, audible; at the v1.1 gain)", df ? "DEVILFISH" : "ORIGINAL", pk, r); continue; }
            CHECK(pk >= 29205 && pk <= 32767 && max_step(0, nrec) < 32768, "OUTPUT v1.2 %s: 8 s pattern at VOLUME 100 peaks %.2f dBFS (>= -1.0), rms %.2f dBFS, bounded, no wrap (largest step %d)",
                  df ? "DEVILFISH" : "ORIGINAL", dbfs(pk), dbfs(r), max_step(0, nrec));
            wav_write(dir, df ? "pattern_devilfish" : "pattern_original", 0, nrec);
        }
    }
    /* 6a. the toggle live: 4 bars ORIGINAL, GLO pressed mid-pattern, 4 bars DEVILFISH (same knobs, same pattern) */
    for (int vp = 0; vp < 2; vp++) {
        tb_pat_t p = mkpat("xxoxx-xxx-xxoxx-", "C C+as D#-a Gs G# Ca C+s A# C- Fa F#s");
        knobs_default(0);
        kn[TBK_CUTOFF] = 50; kn[TBK_RESO] = 110; kn[TBK_ENVMOD] = 80; kn[TBK_DECAY] = 50; kn[TBK_ACCENT] = 100;
        kn[TBK_VOLUME] = vp ? 100 : VOL_V11;
        kn[TBK_DF_DRIVE] = 70; kn[TBK_DF_TRACK] = 40; kn[TBK_DF_SLIDE] = 50; kn[TBK_DF_ADECAY] = 50; kn[TBK_DF_NDECAY] = 70;
        kn[TBK_DF_SWEEP] = 2; kn[TBK_DF_ACCSW] = 1;
        tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        tb_bank.pat[0] = p; tb_bank.next = 0xFF; tb_bpm = 128;
        tb_seq_start();
        int bar = (int)(44100.0 * 60 / 128 * 4);
        run_seq(bar * 4);
        double r0 = rms(0, nrec);
        kn[TBK_MODEL] = 1; tb_coef_publish(kn);
        a = nrec;
        run_seq(bar * 4);
        double r1 = rms(a, nrec), pk = peak(0, nrec);
        if (!vp) CHECK(pk < 32767 && r0 > 300 && r1 > 300, "TOGGLE: ORIGINAL -> DEVILFISH mid-pattern, no glitch to full scale (rms %.0f -> %.0f, peak %.0f; at the v1.1 gain)", r0, r1, pk);
        else wav_write(dir, "df_toggle_original_then_devilfish", 0, nrec);
        tb_seq_stop();
        /* muffler: same DF pattern, muffler off / 1 / 2: the top is limited, the bass is not */
        double pkm[3];
        for (int m = 0; m < 3; m++) {
            kn[TBK_DF_MUFFLER] = (uint8_t)m; kn[TBK_DF_DRIVE] = 110; tb_coef_publish(kn);
            tb_voice_reset(); nrec = 0; tb_seq_start(); run_seq(bar * 2); tb_seq_stop();
            pkm[m] = peak(0, nrec);
            if (m == 2 && vp) wav_write(dir, "df_muffler_hard", 0, nrec);
        }
        if (!vp) CHECK(pkm[1] < pkm[0] && pkm[2] < pkm[1], "DEVILFISH: muffler lowers the peaks (off %.0f, 1 %.0f, 2 %.0f; at the v1.1 gain)", pkm[0], pkm[1], pkm[2]);
    }
    /* 6b. DF specifics: hi-res self-oscillation, VEG sustain, slide time range */
    {
        knobs_default(1);
        kn[TBK_RESO] = 127; kn[TBK_DF_ACCSW] = 1; kn[TBK_CUTOFF] = 64; kn[TBK_ENVMOD] = 0; kn[TBK_DECAY] = 127; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        tb_note(TB_CV_LOWC_Q16, 0, 0);
        run(22050);
        tb_gate_off();
        double fo; (void)fo;
        double r1v = rms(11025, 22050);
        knobs_default(0); kn[TBK_RESO] = 127; kn[TBK_CUTOFF] = 64; kn[TBK_ENVMOD] = 0; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0; tb_note(TB_CV_LOWC_Q16, 0, 0); run(22050);
        double r0v = rms(11025, 22050);
        CHECK(r1v > r0v, "DEVILFISH: Hi-Res (2x feedback) rings louder than stock at full resonance (%.0f vs %.0f rms)", r1v, r0v);
        knobs_default(1); kn[TBK_DF_SLIDE] = 127; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0; tb_note(TB_CV_LOWC_Q16, 0, 0); run(100); tb_note(TB_CV_LOWC_Q16 + 65536, 0, 1);
        a = nrec; run(44100);
        b = a; while (b < nrec && trace_cv[b] < 2.0 + (1 - exp(-1.0))) b++;
        double t = (b - a) * 1000.0 / 44100;
        CHECK(fabs(t - 132.7) < 8, "DEVILFISH: slide pot max: tau %.1f ms ((100k+3.3k+500k) x 0.22uF = 132.7 ms; ~360 ms audible)", t);
        knobs_default(1); kn[TBK_DECAY] = 127; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0; tb_note(TB_CV_LOWC_Q16, 0, 0); run(44100 * 3);
        CHECK(trace_veg[44100 * 3 - 1] > 0.95, "DEVILFISH: Decay knob full = VEG infinite sustain (VEG %.3f after 3 s)", trace_veg[44100 * 3 - 1]);
        knobs_default(1); kn[TBK_DF_TRACK] = 127; kn[TBK_RESO] = 127; kn[TBK_DF_ACCSW] = 1; kn[TBK_ENVMOD] = 0; kn[TBK_CUTOFF] = 40; tb_coef_publish(kn);
        double fr[2];
        for (int q = 0; q < 2; q++) {
            tb_voice_reset(); nrec = 0; tb_note(TB_CV_LOWC_Q16 + q * 65536, 0, 0); run(22050);
            fr[q] = spec_peak(11025, 22050, 150, 8000);
        }
        printf("     DF tracking full: ring %.0f Hz at 2 V, %.0f Hz at 3 V\n", fr[0], fr[1]);
        CHECK(fr[1] > fr[0] * 1.2, "DEVILFISH: filter tracking raises the cutoff with the note");
        knobs_default(0); kn[TBK_RESO] = 127; kn[TBK_ENVMOD] = 0; kn[TBK_CUTOFF] = 40; tb_coef_publish(kn);
        for (int q = 0; q < 2; q++) {
            tb_voice_reset(); nrec = 0; tb_note(TB_CV_LOWC_Q16 + q * 65536, 0, 0); run(22050);
            fr[q] = spec_peak(11025, 22050, 150, 8000);
        }
        printf("     ORIGINAL: ring %.0f Hz at 2 V, %.0f Hz at 3 V (no key tracking)\n", fr[0], fr[1]);
    }
    /* 7. random acid generator */
    {
        tb_gen_t g = {TBS_MINPENT, 0, 60, 30, 25, 25, 20, 16};
        static const char *TN = "-xo";
        int tot_acc = 0, tot_sld = 0;
        knobs_default(0);
        kn[TBK_CUTOFF] = 45; kn[TBK_RESO] = 112; kn[TBK_ENVMOD] = 85; kn[TBK_DECAY] = 40; kn[TBK_ACCENT] = 100; tb_coef_publish(kn);
        tb_voice_reset(); nrec = 0;
        memset(&tb_bank, 0, sizeof tb_bank);
        for (int q = 0; q < 4; q++) {
            tb_generate(&tb_bank.pat[q], &g, 0x1234u + (uint32_t)q * 977u);
            tb_pat_t *p = &tb_bank.pat[q];
            int notes = 0, acc = 0, sld = 0, k = 0;
            printf("     gen %d time ", q);
            for (i = 0; i < p->len; i++) { putchar(TN[p->time[i]]); notes += p->time[i] == TB_NOTE; }
            printf("  pitch");
            for (k = 0; k < notes; k++) {
                uint8_t pe = p->pitch[k];
                printf(" %s%s%s%s%s", (const char *[]){"C","C#","D","D#","E","F","F#","G","G#","A","A#","B","^C"}[TBP_KEY(pe)],
                       TBP_OCT(pe) == 2 ? "+" : TBP_OCT(pe) == 0 ? "-" : "", pe & TBP_ACC ? "a" : "", pe & TBP_SLD ? "s" : "", "");
                acc += !!(pe & TBP_ACC); sld += !!(pe & TBP_SLD);
            }
            printf("\n");
            tot_acc += acc; tot_sld += sld;
            CHECK(p->time[0] == TB_NOTE && notes >= 6, "GEN: pattern %d: %d notes, %d accents, %d slides", q, notes, acc, sld);
        }
        CHECK(tot_acc >= 4 && tot_sld >= 4, "GEN: accents (%d) and slides (%d) across 4 patterns", tot_acc, tot_sld);
        for (int vp = 0; vp < 2; vp++) {
            kn[TBK_VOLUME] = vp ? 100 : VOL_V11; tb_coef_publish(kn);
            tb_voice_reset(); nrec = 0;
            tb_bank.next = 0xFF; tb_bpm = 132;
            tb_seq_start();
            for (int q = 0; q < 4; q++) { tb_bank.next = (uint8_t)q; run_seq((int)(44100.0 * 60 / 132 * 4 * 2)); }
            tb_seq_stop();
            if (!vp) { CHECK(peak(0, nrec) < 32767, "GEN: 4 generated patterns x 2 bars render without clipping (peak %.0f; at the v1.1 gain)", peak(0, nrec)); continue; }
            CHECK(peak(0, nrec) >= 29205 && max_step(0, nrec) < 32768, "OUTPUT v1.2 GEN: 4 patterns at VOLUME 100 peak %.2f dBFS (>= -1.0), rms %.2f dBFS, no wrap",
                  dbfs(peak(0, nrec)), dbfs(rms(0, nrec)));
            wav_write(dir, "acid_generated_4patterns", 0, nrec);
        }
    }
    /* 7b. v1.8 EVOLVE: TIME row kept, notes stay in SCALE/ROOT, a few neighbour moves */
    {
        tb_gen_t g = {TBS_ACID, 0, 70, 30, 25, 25, 20, 16};   /* ACID: 0,1,3,7,10 over C */
        tb_pat_t orig, ev, ev2;
        uint32_t i, notes, changed, outsc, same_time, n;
        int deg, ndeg, ok_nb, a0, a1, pc;
        const uint8_t *sc = TB_SCALES[TBS_ACID];
        tb_generate(&orig, &g, 0xC0FFEEu);
        notes = 0;
        for (i = 0; i < orig.len; i++) notes += orig.time[i] == TB_NOTE;
        ev = orig;
        tb_rng = 0xA5A5A5A5u;
        tb_evolve(&ev, &g, 2);
        same_time = 1;
        for (i = 0; i < 16; i++) if (ev.time[i] != orig.time[i]) same_time = 0;
        CHECK(same_time && ev.len == orig.len && ev.trip == orig.trip, "EVOLVE: TIME row, length and triplet unchanged");
        changed = 0; outsc = 0; ok_nb = 1;
        for (i = 0; i < notes; i++) {
            uint8_t a = orig.pitch[i], b = ev.pitch[i];
            int in = 0;
            pc = (tb_evo_abs(b) % 12 + 12) % 12;
            for (n = 0; n < sc[0]; n++) if ((unsigned)((sc[1 + n] + g.root) % 12) == (unsigned)pc) in = 1;
            if (!in) outsc++;
            if ((a & ~(TBP_ACC | TBP_SLD)) != (b & ~(TBP_ACC | TBP_SLD))) {
                changed++;
                a0 = tb_evo_abs(a); a1 = tb_evo_abs(b);
                deg = tb_evo_degree((a0 % 12 + 12) % 12, &g, 0);
                ndeg = tb_evo_degree((a1 % 12 + 12) % 12, &g, 0);
                /* neighbour, snap-to-scale, or a one-octave ornament (|d| == 12) */
                if (!(a1 == a0 || (a1 - a0 == 12) || (a0 - a1 == 12) || (a1 - a0 <= 5 && a0 - a1 <= 5) || deg < 0))
                    ok_nb = 0;
                (void)ndeg;
            }
        }
        CHECK(outsc == 0, "EVOLVE: every pitch is in the ACID scale over C (%u out)", outsc);
        CHECK(changed >= 1 && changed <= 3, "EVOLVE: 2 requested notes (+ maybe 1 octave ornament) changed %u pitches", changed);
        CHECK(ok_nb, "EVOLVE: changed pitches are scale neighbours, a snap, or a one-octave ornament");
        ev2 = ev; tb_rng = 0x11111111u; tb_evolve(&ev2, &g, 1);
        same_time = 1;
        for (i = 0; i < 16; i++) if (ev2.time[i] != ev.time[i]) same_time = 0;
        CHECK(same_time, "EVOLVE: a second pass still keeps the TIME row");
        /* NOTES = 1 changes at most 2 pitch encodings (the note + possible ornament) */
        ev = orig; tb_rng = 0x33333333u; tb_evolve(&ev, &g, 1);
        changed = 0;
        for (i = 0; i < notes; i++)
            if ((orig.pitch[i] & ~(TBP_ACC | TBP_SLD)) != (ev.pitch[i] & ~(TBP_ACC | TBP_SLD))) changed++;
        CHECK(changed <= 2, "EVOLVE: NOTES=1 changes at most two sounding pitches (got %u)", changed);
        /* pattern-end: a queued next-pattern is applied at wrap; we only check tb_evolve itself here.
           The wrap hook / queue is exercised in tests-host/v18_checks.sh. */
    }
    /* 8. robustness: random knobs and notes for 20 s, both models */
    {
        uint32_t r = 1;
        double pk = 0; int bad = 0;
        knobs_default(0); tb_voice_reset(); nrec = 0;
        for (int blk = 0; blk < 44100 * 20 / 256; blk++) {
            if (blk % 20 == 0) {
                for (int q = 0; q < TBK_N; q++) { r = r * 1664525u + 1013904223u; kn[q] = (uint8_t)((r >> 16) % 128u); }
                kn[TBK_DF_MUFFLER] %= 3; kn[TBK_DF_SWEEP] %= 3; kn[TBK_DF_ACCSW] %= 3; kn[TBK_MODEL] &= 1; kn[TBK_WAVE] &= 1;
                tb_coef_publish(kn);
            }
            if (blk % 7 == 0) { r = r * 1664525u + 1013904223u; tb_note(TB_CV_LOWC_Q16 + (int32_t)((r >> 8) % (3u * 65536u)) - 65536, (r >> 3) & 1, (r >> 4) & 1); }
            if (blk % 7 == 4) tb_gate_off();
            nrec = 0;
            run(256);
            for (i = 0; i < 256; i++) { if (fabs(trace_y[i]) > pk) pk = fabs(trace_y[i]); }
            if (tbv.v3 > (1 << 28) || tbv.v3 < -(1 << 28)) bad++;
        }
        CHECK(!bad, "FUZZ: 20 s of random knobs / notes / both models: ladder bounded (peak out %.0f)", pk);
    }
    /* 9. v1.2 output limiter: identity below the knee, monotone, odd, bounded, C1 at both joins */
    {
        int bad = 0, x; int32_t prev = tb_limit(-200000);
        for (x = -200000; x <= 200000; x++) {
            int32_t y = tb_limit(x);
            if (y < prev || y > 32767 || y < -32767 || y != -tb_limit(-x) || (x >= -TB_LIM_K && x <= TB_LIM_K && y != x)) bad++;
            prev = y;
        }
        double s0 = tb_limit(TB_LIM_K + 64) - tb_limit(TB_LIM_K), s1 = tb_limit(TB_LIM_K + 2 * TB_LIM_R) - tb_limit(TB_LIM_K + 2 * TB_LIM_R - 64);
        CHECK(!bad && fabs(s0 / 64 - 1) < 0.01 && s1 / 64 < 0.01, "LIMITER: identity to %d (-2.5 dBFS), monotone, odd, |y| <= 32767, slope %.3f at the knee, %.3f at the top (%d bad)",
              TB_LIM_K, s0 / 64, s1 / 64, bad);
    }
    printf("%d PASS, %d FAIL\n", passes, fails);
    return fails != 0;
}
