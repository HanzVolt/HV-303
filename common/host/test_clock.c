/* SPDX-License-Identifier: GPL-3.0-only */
/* v1.4 MIDI clock follow test (host): a simulated clock stream (24 PPQN, stamped in 24 MHz wall ticks like TIMER5)
 * drives tbc_begin / tbc_seq_plan exactly as app_audio does, half by half (256 frames). Checks: lock and latency,
 * jitter reduction, tempo changes (ramp and jump), Start / Stop / Continue, Song Position Pointer, AUTO timeout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define RING_PUBLISH() ((void)0)
static uint32_t fake_ticks;
static uint32_t fm1_ticks(void) { return fake_ticks; }
#define TB_SEQ_STEP_HOOK(off) step_hook(off)
static void step_hook(uint32_t off);
#include "../tb303_dsp.c"
#include "../tb303_seq.c"
#include "../tb303_clock.c"

static int passes, fails;
#define CHECK(c, ...) do { if (c) { passes++; printf("PASS "); } else { fails++; printf("FAIL "); } printf(__VA_ARGS__); printf("\n"); } while (0)
#define MAXS 20000
static double step_at[MAXS]; static int step_ix[MAXS], nsteps;
static void step_hook(uint32_t off) { if (nsteps < MAXS) { step_at[nsteps] = tbc.S + off; step_ix[nsteps] = tbs.play_step; nsteps++; } }

/* the event list: wall time (s), status, value */
#define MAXE 400000
static double ev_t[MAXE]; static uint8_t ev_st[MAXE]; static uint16_t ev_v[MAXE]; static int nev, evr;
static void ev(double t, uint8_t st, uint16_t v) { ev_t[nev] = t; ev_st[nev] = st; ev_v[nev] = v; nev++; }
static double clk_t[MAXE]; static int nclk;      /* the true (unjittered) tick times */
static double urand(void) { return rand() / (double)RAND_MAX; }

/* clocks from t0 for `beats` at bpm(t) (piecewise via callback), with uniform jitter +-jit s */
static double gen_clocks(double t0, double beats, double (*bpm)(double), double jit)
{
    double t = t0;
    int n = (int)(beats * 24 + 0.5);
    for (int i = 0; i < n; i++) {
        clk_t[nclk++] = t;
        ev(t + (urand() * 2 - 1) * jit, 0xF8, 0);
        t += 60.0 / (bpm(t) * 24.0);
    }
    return t;
}
static int cmp_ev(const void *a, const void *b) { double x = ev_t[*(const int *)a], y = ev_t[*(const int *)b]; return x < y ? -1 : x > y; }
static int order[MAXE], sorted_n = -1;
static void run_until(double tend)
{
    if (nev != sorted_n) { for (int i = 0; i < nev; i++) order[i] = i; qsort(order, nev, sizeof order[0], cmp_ev); sorted_n = nev; }
    for (;;) {
        double tb = tbc.S / 44100.0;                 /* this half starts (wall) at its sample position */
        if (tb >= tend) break;
        while (evr < nev && ev_t[order[evr]] < tb) {
            int i = order[evr++];
            fake_ticks = (uint32_t)(ev_t[i] * 24e6);
            tbc_rx(ev_st[i], ev_v[i]);
        }
        fake_ticks = (uint32_t)(tb * 24e6);
        tbc_begin(fake_ticks, 256);
        tb_plan_begin();
        tbc_seq_plan(256);
        tb_plan_end();
    }
}
static void reset_all(void)
{
    memset(&tbc, 0, sizeof tbc); tbc_rw = tbc_rr = 0;
    memset(&tbs, 0, sizeof tbs);
    nev = evr = nclk = nsteps = 0; sorted_n = -1;
}
static double c_bpm;
static double bpm_const(double t) { (void)t; return c_bpm; }
static double bpm_ramp(double t) { return t < 2 ? 120 : t < 6 ? 120 + (t - 2) * 5 : 140; }
static double bpm_jump(double t) { return t < 4 ? 125 : 90; }

/* step k (since the start) vs clock 6k: latency mean / sd / max deviation, in samples */
static void step_stats(int first_clk, int nst, double *mean, double *sd, double *mx)
{
    double s = 0, s2 = 0, m = 0; int n = 0;
    for (int k = 0; k < nst && k < nsteps; k++) {
        int c = first_clk + 6 * k;
        if (c >= nclk) break;
        double d = step_at[k] - clk_t[c] * 44100.0;
        s += d; s2 += d * d; n++;
    }
    *mean = s / n; *sd = sqrt(s2 / n - *mean * *mean);
    for (int k = 0; k < n; k++) { double d = step_at[k] - clk_t[first_clk + 6 * k] * 44100.0 - *mean; if (fabs(d) > m) m = fabs(d); }
    *mx = m;
    if (getenv("DBG")) for (int k = 0; k < n; k++) printf("k%d ix%d d%.1f\n", k, step_ix[k], step_at[k] - clk_t[first_clk + 6 * k] * 44100.0);
}
int main(void)
{
    double mean, sd, mx;
    tb_bank.pat[0].len = 16; for (int i = 0; i < 16; i++) tb_bank.pat[0].time[i] = TB_NOTE;
    tb_bank.next = 0xFF; tb_bpm = 125;
    srand(303);
    tbc_mode = TBC_AUTO;

    /* 1. Start + steady 125 BPM, no jitter */
    reset_all(); c_bpm = 125;
    ev(0.5, 0xFA, 0); run_until(gen_clocks(0.5005, 32, bpm_const, 0) + 0.1);
    step_stats(0, 120, &mean, &sd, &mx);
    printf("steady 125 BPM, no jitter: %d steps, latency %.1f samples (%.2f ms), sd %.2f, max dev %.1f\n", nsteps, mean, mean / 44.1, sd, mx);
    CHECK(nsteps == 32 * 4, "Start: one step per 6 clocks (%d steps for 32 beats)", nsteps);
    CHECK(step_ix[0] == 0 && step_ix[16] == 0 && step_ix[5] == 5, "Start: step 1 on the first clock after FA, then in order");
    CHECK(mean > 0 && mean < 2 * 256 + 2, "latency is constant, under 2 halves (%.1f samples)", mean);
    CHECK(mx <= 2.0, "no-jitter step timing within 2 samples of the clock (%.2f)", mx);
    CHECK(abs((int)tbc_bpm_x10() - 1250) <= 2, "tempo read 125.0 BPM (%.1f)", tbc_bpm_x10() / 10.0);

    /* 2. jitter +-1 ms (USB frames + the 2 kHz poll) */
    reset_all(); c_bpm = 125;
    ev(0.5, 0xFA, 0); run_until(gen_clocks(0.5005, 64, bpm_const, 0.001) + 0.1);
    step_stats(0, 250, &mean, &sd, &mx);
    {   /* input jitter of the clocks themselves, for comparison */
        double s2 = 0; int n = 0;
        for (int i = 0; i < nev; i++) if (ev_st[i] == 0xF8) { double d = (ev_t[i] - clk_t[n]) * 44100.0; s2 += d * d; n++; }
        printf("jitter +-1 ms in: input sd %.1f samples; step sd %.1f samples, max %.1f (%.2f ms)\n", sqrt(s2 / n), sd, mx, mx / 44.1);
        CHECK(sd < sqrt(s2 / n) * 0.6, "the PLL cuts the jitter (step sd %.1f vs clock sd %.1f samples)", sd, sqrt(s2 / n));
        CHECK(mx < 44.1, "worst step error under 1 ms with +-1 ms clock jitter (%.1f samples)", mx);
        CHECK(abs((int)tbc_bpm_x10() - 1250) <= 3, "tempo with jitter 125 BPM (%.1f)", tbc_bpm_x10() / 10.0);
        CHECK(tbc.jumps == 0 && tbc.resyncs == 0, "jitter: no false tempo jumps or resyncs (%u, %u)", tbc.jumps, tbc.resyncs);
    }
    /* 2b. tempo extremes with +-1 ms jitter, plus 2 kHz poll quantization (0.5 ms) */
    {
        static const double bp[] = { 40, 90, 174, 300 };
        for (int b = 0; b < 4; b++) {
            reset_all(); c_bpm = bp[b];
            ev(0.5, 0xFA, 0);
            double te = gen_clocks(0.5005, 16, bpm_const, 0.001);
            for (int i = 0; i < nev; i++) ev_t[i] = ceil(ev_t[i] / 0.0005) * 0.0005;
            run_until(te + 0.05);
            step_stats(0, 60, &mean, &sd, &mx);
            CHECK(nsteps == 64 && mx < 44.1 * 1.5 && abs((int)tbc_bpm_x10() - (int)(bp[b] * 10)) <= (int)(bp[b] / 25 + 2),
                  "%3.0f BPM, jitter + 0.5 ms polls: %d steps, worst step %.1f samples (%.2f ms), tempo %.1f, jumps %u",
                  bp[b], nsteps, mx, mx / 44.1, tbc_bpm_x10() / 10.0, tbc.jumps);
        }
    }

    /* 3. tempo ramp 120 -> 140 over 4 s, then hold */
    reset_all();
    ev(0.5, 0xFA, 0); run_until(gen_clocks(0.5005, 40, bpm_ramp, 0.0005) + 0.1);
    step_stats(0, 150, &mean, &sd, &mx);
    printf("ramp 120->140: step sd %.1f, max dev %.1f samples; final %.1f BPM\n", sd, mx, tbc_bpm_x10() / 10.0);
    CHECK(mx < 44.1 * 1.5, "ramp: every step within 1.5 ms of its clock (%.1f samples)", mx);
    CHECK(abs((int)tbc_bpm_x10() - 1400) <= 5, "ramp: tempo settles at 140 (%.1f)", tbc_bpm_x10() / 10.0);
    CHECK(nsteps == 160, "ramp: no step lost or added (%d of 160)", nsteps);

    /* 4. tempo jump 125 -> 90 */
    reset_all();
    ev(0.5, 0xFA, 0); run_until(gen_clocks(0.5005, 24, bpm_jump, 0) + 0.1);
    CHECK(nsteps == 96, "jump: no step lost or added (%d of 96)", nsteps);
    CHECK(abs((int)tbc_bpm_x10() - 900) <= 3 && tbc.jumps >= 1, "jump: tempo 90 (%.1f), jumps detected %u", tbc_bpm_x10() / 10.0, tbc.jumps);
    step_stats(0, 96, &mean, &sd, &mx);
    CHECK(mx < 44.1 * 3, "jump: worst step %.1f samples (< 3 ms)", mx);

    /* 5. Stop / SPP / Continue (Cubase: stop, locate, play = SPP + Continue; no Start unless 'Always Send Start Message') */
    reset_all(); c_bpm = 120;
    {
        double t = 0.5;
        ev(t, 0xFA, 0); t = gen_clocks(t + 0.0005, 8, bpm_const, 0);        /* 8 beats = 2 bars */
        ev(t, 0xFC, 0);
        ev(t + 0.5, 0xF2, 10);                                                 /* locate to 16th #10 (bar 1, step 11) */
        ev(t + 1.0, 0xFB, 0);
        int c0 = nclk;
        run_until(gen_clocks(t + 1.0005, 4, bpm_const, 0) + 0.1);
        int s0 = 32;
        CHECK(nsteps >= s0 + 1 && step_ix[s0 - 1] == 15, "Stop: the sequencer stopped after 2 bars (%d steps before stop)", s0);
        CHECK(step_ix[s0] == 10 && step_ix[s0 + 1] == 11, "SPP 10 + Continue: resumes on step 11 (index %d, then %d)", step_ix[s0], step_ix[s0 + 1]);
        CHECK(fabs(step_at[s0] - clk_t[c0] * 44100.0 - mean) < 300, "Continue: the first step lands on the first clock (%.0f samples)", step_at[s0] - clk_t[c0] * 44100.0);
        CHECK(nsteps == s0 + 16, "Continue: 4 beats = 16 steps (%d)", nsteps - s0);
    }
    /* 5b. Cubase 'Always Send Start Message': stop, locate, then FA (SPP is not sent) -> step 1 */
    reset_all(); c_bpm = 120;
    {
        double t = 0.5;
        ev(t, 0xFA, 0); t = gen_clocks(t + 0.0005, 5, bpm_const, 0);
        ev(t, 0xFC, 0); ev(t + 0.7, 0xFA, 0);
        run_until(gen_clocks(t + 0.7005, 2, bpm_const, 0) + 0.1);
        CHECK(nsteps == 28 && step_ix[20] == 0 && step_ix[21] == 1, "Stop + Start: restarts from step 1 (%d steps, index %d after the restart)", nsteps, step_ix[20]);
    }
    /* 5c. SPP while running is ignored (MIDI 1.0: SPP is for a stopped sequencer) */
    reset_all(); c_bpm = 120;
    {
        double t = gen_clocks(0.5005, 4, bpm_const, 0);
        ev(0.5, 0xFA, 0); ev(1.0, 0xF2, 3);
        run_until(t + 0.1);
        int ok = 1; for (int k = 0; k < nsteps; k++) ok &= step_ix[k] == k % 16;
        CHECK(ok && nsteps == 16, "SPP during play ignored: steps in order (%d)", nsteps);
    }
    /* 6. AUTO: the clock stops (cable pulled) while running -> internal goes on at the host's tempo */
    reset_all(); c_bpm = 133;
    {
        double t = gen_clocks(0.5005, 8, bpm_const, 0);
        ev(0.5, 0xFA, 0);
        run_until(t + 3.0);
        CHECK(tbs.running && !tbc.active && tb_bpm == 133, "AUTO: after 0.5 s without clock the internal clock runs on at 133 (bpm %u, running %u)", tb_bpm, tbs.running);
        CHECK(nsteps > 32 + 16, "AUTO: steps go on after the clock stopped (%d steps)", nsteps);
    }
    /* 7. EXT: no clock -> PLAY does not run anything */
    reset_all(); tbc_mode = TBC_EXT;
    tbc.start_pend = 1; run_until(2.0);
    CHECK(nsteps == 0 && !tbs.running, "EXT: without clock the sequencer waits (steps %d)", nsteps);
    /* 8. AUTO: Start with no clock at all -> internal start after 50 ms */
    reset_all(); tbc_mode = TBC_AUTO; tb_bpm = 125;
    ev(0.2, 0xFA, 0); run_until(2.0);
    CHECK(tbs.running && nsteps > 10, "AUTO: FA without clock starts the internal clock (%d steps)", nsteps);
    /* 9. Send MIDI Clock in Stop Mode: clocks while stopped do not start anything, then FA starts on the next clock */
    reset_all(); c_bpm = 128;
    {
        double t = gen_clocks(0.5, 8, bpm_const, 0);
        run_until(t);
        int n0 = nsteps;
        ev(t + 0.0001, 0xFA, 0);
        run_until(gen_clocks(t + 0.0003, 4, bpm_const, 0) + 0.1);
        CHECK(n0 == 0 && nsteps == 16 && step_ix[0] == 0, "clock in stop mode: no steps while stopped (%d), then 16 from step 1 after FA", n0);
    }
    printf("%d PASS, %d FAIL\n", passes, fails);
    return fails != 0;
}
