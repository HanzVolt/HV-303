/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 v1.4: external MIDI clock (24 PPQN), Start / Continue / Stop and Song Position Pointer, USB MIDI and the FM-1's
 * TRS jack. MIDI 1.0 (https://midi.org/summary-of-midi-1-0-messages): F8 Timing Clock "24 times per quarter note"; FA
 * Start "followed with Timing Clocks"; FB Continue "at the point the sequence was Stopped"; FC Stop; F2 Song Position
 * Pointer = MIDI beats (1 beat = 6 clocks = one 16th) since the start of the song, LSB first.
 *
 * Path: the USB / UART receivers run in TIMER5 (2 kHz polls) and call tbc_rx(), which stamps each byte with the 24 MHz
 * wall clock into a ring (single writer). The audio interrupt drains the ring at the start of every 256-frame half and
 * maps each stamp to a sample position one half later (a constant latency of one half, 5.8 ms, instead of the poll and
 * USB-frame jitter landing in the music). The clock ticks then go through a PLL:
 *   tempo   T = the mean tick interval over the last 24 ticks (one beat), then smoothed T += (Traw - T) / 4;
 *           a single interval outside T/2..2T, or 3 in a row off by > T/8 the same way, is a tempo jump (a tempo
 *           track step / a locate): the estimate restarts from the new interval.
 *   phase   tick k is placed at P(k) = P(k-1) + T + (A(k) - P(k-1) - T) / 4 (A = the stamped arrival): USB jitter
 *           is cut to a quarter per tick while the phase can never drift (any error decays by 3/4 a tick); an error
 *           over 2 T re-syncs at once.
 * The sequencer runs half ticks: tick k starts a half tick at P(k), its second half T/2 later; the next tick never
 * runs before its clock arrives, so the 303 and the drum lane (which counts the 303's steps) cannot run ahead of the
 * host. CLOCK mode (SETUP): INT = v1.3 (internal tempo; FA/FB/FC from the main loop still start and stop), EXT = follow
 * only the clock (PLAY waits for the host), AUTO (default) = the clock takes over while it arrives, internal resumes
 * at the last tempo after 0.5 s without clock. CHOICES: the PLL gain 1/4, the 24-tick window, the 0.5 s timeout,
 * the 50 ms wait for a first clock after FA/FB before AUTO starts on its own. */
#ifndef TB303_CLOCK_C
#define TB303_CLOCK_C
#include <stdint.h>

enum { TBC_INT, TBC_EXT, TBC_AUTO, TBC_NMODE };
#define TBC_RQ 128u
typedef struct { uint32_t t; uint16_t v; uint8_t st, pad; } tbc_rx_t;
static tbc_rx_t tbc_rq[TBC_RQ];
static volatile uint32_t tbc_rw, tbc_rr, tbc_drops;
static volatile uint8_t tbc_mode = TBC_AUTO;    /* main loop writes */

/* TIMER5 context (USB poll / TRS poll). st: F8 FA FB FC, or F2 with v = the 14-bit position */
static void tbc_rx(uint32_t st, uint32_t v)
{
    tbc_rx_t *e;
    if (tbc_rw - tbc_rr >= TBC_RQ) { tbc_drops++; return; }
    e = &tbc_rq[tbc_rw % TBC_RQ];
    e->t = fm1_ticks(); e->st = (uint8_t)st; e->v = (uint16_t)v;
    RING_PUBLISH();
    tbc_rw = tbc_rw + 1u;
}

#define TBC_TQ 32u
enum { TBQ_TICK = 1, TBQ_STOP = 2 };
static struct {
    uint32_t t_blk;             /* wall ticks at the previous half's start */
    uint32_t S;                 /* sample position of this half's start */
    uint8_t have_blk;
    uint32_t hist[25]; uint32_t nh;    /* the last 25 arrivals, Q8 samples (ring) */
    int32_t T;                  /* samples per clock tick, Q8 (0: no estimate yet) */
    uint32_t P;                 /* the last tick's placed position, Q8 */
    uint8_t placed;             /* P is valid */
    int8_t off_sg; uint8_t off_run;            /* consecutive intervals off by > T/8 the same way */
    uint32_t last_clk;          /* sample position of the last clock (timeout) */
    uint8_t active;             /* clock arriving (<= 0.5 s ago) */
    uint8_t start_pend, cont_pend, wait_n;     /* run at the next tick (FA: from step 1; FB: from here) */
    uint32_t pend_at;           /* when it was asked (sample position), for AUTO's fallback */
    uint8_t mid_pend; uint32_t mid_at;         /* the tick's second half tick */
    uint32_t qpos[TBC_TQ]; uint8_t qkind[TBC_TQ]; uint32_t qr, qw;   /* placed ticks / stops (FIFO) */
    uint32_t ticks, jumps, resyncs, spp_n;     /* statistics */
    int32_t last_err;           /* the last phase error, Q8 samples */
    uint16_t spp;               /* the last Song Position Pointer */
} tbc;

__attribute__((noinline)) static int tbc_follow(void) { return tbc_mode == TBC_EXT || (tbc_mode == TBC_AUTO && tbc.active); }
/* BPM x 10 shown on screen while following: 60 s x 44100 / 24 ticks x 256 (Q8) x 10 */
__attribute__((noinline)) static uint32_t tbc_bpm_x10(void) { int32_t T = tbc.T; return T > 0 ? (uint32_t)(282240000u / (uint32_t)T) : 0u; }
/* 16th-note length in samples (Q8) for the drum swing: the clock's while following, else the internal tempo */
static uint32_t tbc_step_q8(void)
{
    if (tbc_follow() && tbc.T > 0) return (uint32_t)tbc.T * 6u;
    return (uint32_t)(((uint64_t)tbs.per_q16 * 12u) >> 8);
}
static void tbc_q_put(uint32_t pos, uint8_t kind)
{
    if (tbc.qw - tbc.qr >= TBC_TQ) return;
    tbc.qpos[tbc.qw % TBC_TQ] = pos; tbc.qkind[tbc.qw % TBC_TQ] = kind; tbc.qw++;
}
__attribute__((noinline)) static void tbc_clock(uint32_t a)                /* a = arrival, Q8 samples */
{
    uint32_t nh = tbc.nh, prev = nh ? tbc.hist[(nh - 1u) % 25u] : 0u, m;
    int32_t one = nh ? (int32_t)(a - prev) : 0;
    int jump = 0;
    tbc.ticks++;
    tbc.last_clk = a >> 8;
    tbc.active = 1;
    if (nh && tbc.T > 0) {
        int32_t d = one - tbc.T;
        int8_t sg = d > tbc.T / 8 ? 1 : d < -tbc.T / 8 ? -1 : 0;
        tbc.off_run = sg && sg == tbc.off_sg ? (uint8_t)(tbc.off_run + 1u) : sg ? 1u : 0u;
        tbc.off_sg = sg;
        if (one > 2 * tbc.T || one < tbc.T / 2 || tbc.off_run >= 3u) {  /* a tempo jump: the estimate restarts */
            tbc.jumps++; tbc.T = 0; tbc.hist[0] = prev; nh = 1; jump = 1; tbc.off_run = 0;
        }
    }
    tbc.hist[nh % 25u] = a;
    nh++;
    tbc.nh = nh;
    if (nh >= 2u) {
        int32_t raw;
        m = nh - 1u > 24u ? 24u : nh - 1u;
        raw = (int32_t)((a - tbc.hist[(nh - 1u - m) % 25u]) / m);
        if (tbc.T <= 0) tbc.T = raw;
        else tbc.T += (raw - tbc.T) / 4;
    }
    if (tbc.T > 0 && tbc.placed && !jump) {      /* the PLL: predict, then take a quarter of the error */
        uint32_t pred = tbc.P + (uint32_t)tbc.T;
        int32_t err = (int32_t)(a - pred);
        tbc.last_err = err;
        if (err > 2 * tbc.T || err < -2 * tbc.T) { tbc.P = a; tbc.resyncs++; }
        else tbc.P = pred + (uint32_t)(err / 4);
    } else tbc.P = a;
    tbc.placed = 1;
    if ((int32_t)(tbc.P - (tbc.S << 8)) < 0) tbc.P = tbc.S << 8;     /* never before this half */
    tbc_q_put(tbc.P >> 8, TBQ_TICK);
}
/* the song position (16ths) -> the 303's step and the drum lane's (stopped only, as the spec intends) */
#ifndef TB_SEQ_SPP_HOOK
#define TB_SEQ_SPP_HOOK(steps) ((void)0)
#endif
__attribute__((noinline)) static void tbc_spp(uint32_t beats)
{
    const tb_pat_t *p = &tb_bank.pat[tbs.cur_pat < TB_NPAT ? tbs.cur_pat : 0];
    uint32_t clocks = beats * 6u, tps = p->trip ? 8u : 6u, st = clocks / tps;
    tbc.spp = (uint16_t)beats; tbc.spp_n++;
    if (tbs.running) return;
    tbs.cur_pat = tb_bank.cur < TB_NPAT ? tb_bank.cur : 0;
    p = &tb_bank.pat[tbs.cur_pat];
    tbs.step = (uint8_t)(st % tb_len(p));
    tbs.ht = (uint8_t)((clocks % tps) * 2u);
    {   /* the pitch pointer: the NOTE steps before this one */
        uint32_t i, k = 0;
        for (i = 0; i < tbs.step; i++) k += p->time[i] == TB_NOTE;
        tbs.pp = (uint8_t)k;
    }
    tbs.note_on = 0; tbs.note_slide = 0;
    TB_SEQ_SPP_HOOK(st);
}
/* start of a half (audio ISR, before the plan): drain the receive ring, place the ticks */
static void tbc_begin(uint32_t now, uint32_t n)
{
    uint32_t span = now - tbc.t_blk;
    if (!tbc.have_blk) { tbc.have_blk = 1; span = 0; }
    (void)n;
    while (tbc_rr != tbc_rw) {
        const tbc_rx_t *e = &tbc_rq[tbc_rr % TBC_RQ];
        uint32_t dt = e->t - tbc.t_blk, a;
        if ((int32_t)dt < 0 || !span) dt = 0;
        if (dt > span) dt = span;
        /* 24 MHz ticks -> samples Q8: x 44100 x 256 / 24e6 = x 294 / 625 (32-bit: dt <= span, clamped to 2 halves) */
        if (dt > 2u * 544u * n) dt = 2u * 544u * n;
        a = (tbc.S << 8) + dt * 294u / 625u;
        if (tbc_mode != TBC_INT) {
            switch (e->st) {
            case 0xF8: tbc_clock(a); break;
            case 0xFA: tbc.start_pend = 1; tbc.cont_pend = 0; tbc.pend_at = a >> 8; break;
            case 0xFB: if (!tbs.running) { tbc.cont_pend = 1; tbc.start_pend = 0; tbc.pend_at = a >> 8; } break;
            case 0xFC: tbc.start_pend = tbc.cont_pend = 0; tbc_q_put(a >> 8, TBQ_STOP); break;
            case 0xF2: tbc_spp(e->v); break;
            }
        }
        tbc_rr = tbc_rr + 1u;
    }
    if (tbc.active && (int32_t)(tbc.S - tbc.last_clk) > 22050) {   /* 0.5 s without clock */
        tbc.active = 0;
        if (tbc_mode == TBC_AUTO && tbc.T > 0) {                    /* internal goes on at the host's last tempo */
            uint32_t b = (tbc_bpm_x10() + 5u) / 10u;
            tb_bpm = (uint16_t)(b < 40u ? 40u : b > 300u ? 300u : b);
            tbs.acc_q16 = 0; tb_seq_tempo();
        }
        tbc.mid_pend = 0; tbc.qr = tbc.qw; tbc.T = 0; tbc.nh = 0; tbc.placed = 0;
    }
    tbc.t_blk = now;
}
/* the plan while following the clock */
static void tbc_plan(uint32_t n)
{
    uint32_t S0 = tbc.S, last = 0;
    for (;;) {
        uint32_t has_q = tbc.qr != tbc.qw, qp = has_q ? tbc.qpos[tbc.qr % TBC_TQ] : 0, p;
        int use_mid = tbc.mid_pend && (!has_q || (int32_t)(tbc.mid_at - qp) < 0);
        int32_t rel;
        if (!use_mid && !has_q) break;
        p = use_mid ? tbc.mid_at : qp;
        rel = (int32_t)(p - S0);
        if (rel < (int32_t)last) rel = (int32_t)last;
        if (rel >= (int32_t)n) break;
        tb_ev_off = (uint32_t)rel; last = (uint32_t)rel;
        if (use_mid) {
            tbc.mid_pend = 0;
            if (tbs.running) tb_half_tick();
            continue;
        }
        tbc.qr++;
        if (tbc.qkind[(tbc.qr - 1u) % TBC_TQ] == TBQ_STOP) { tbc.mid_pend = 0; if (tbs.running) tb_seq_stop(); continue; }
        if (tbc.mid_pend && tbs.running) tb_half_tick();            /* (the clock sped up: the late half first) */
        tbc.mid_pend = 0;
        if (tbc.start_pend) { tbc.start_pend = 0; tb_seq_start(); }
        else if (tbc.cont_pend) { tbc.cont_pend = 0; tbs.running = 1; tb_half_tick(); }
        else if (tbs.running) tb_half_tick();
        else continue;
        /* the second half T/2 later (Q8 -> samples); with no tempo yet (the first clock) it runs just before the next tick */
        tbc.mid_at = p + (tbc.T > 0 ? (uint32_t)(tbc.T >> 9) : 0x40000000u); tbc.mid_pend = 1;
    }
}
/* the whole sequencer plan for one half */
static void tbc_seq_plan(uint32_t n)
{
    if ((tbc.start_pend || tbc.cont_pend) && tbc_mode == TBC_AUTO && !tbc.active && (int32_t)(tbc.S - tbc.pend_at) > 2205) {
        tb_ev_off = 0;                                              /* AUTO: FA / FB with no clock: start internally */
        if (tbc.start_pend) tb_seq_start(); else { tbs.running = 1; tbs.acc_q16 = 0; tb_seq_tempo(); }
        tbc.start_pend = tbc.cont_pend = 0;
    }
    if (tbc_follow()) tbc_plan(n);
    else { tbc.qr = tbc.qw; tbc.mid_pend = 0; tb_seq_plan_int(n); }
    tbc.S += n;
}
#endif
