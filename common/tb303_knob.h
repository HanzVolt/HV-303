/* SPDX-License-Identifier: GPL-3.0-only */
/* v1.3-3030: knob acceleration for the parameter encoders (main loop only; the audio render does not see it).
 *
 * The real TB-303's knobs are single-turn pots (service notes p.5 / p.8: VR3 CUTOFF 50K(A), VR4 RESONANCE dual
 * 50K(B), VR5 ENV MOD, VR6 DECAY 1M(A), VR7 ACCENT), so one twist sweeps the whole range. The FM-1 and SMK-37
 * encoders give one step a detent, which made 0..127 take over six turns. Here the step grows with the turn speed:
 *
 *   time per detent (ms)   >= 80   45..79   30..44   20..29   < 20
 *   step on 0..127 knobs      1       2        4        6       8
 *
 * - The speed is the time since the previous detent of the same knob, divided over the detents read at once.
 * - Acceleration starts only from the third detent of a run in one direction, with each detent < 80 ms after the last.
 *   A single click, a slow turn or a change of direction is always one step, so fine resolution stays.
 * - Other ranges are scaled to their size: step = round(m * range / 127), at least 1 (TEMPO 40..300: up to 16;
 *   0..100 %: up to 6). Ranges of 24 or less (switches, STEPS, PATTERN, MIDI CH ...) never accelerate.
 * - Only the knob's value moves faster; how a value maps to the sound (the log / linear tapers in tb303_dsp.c) is
 *   unchanged. The SMK faders are absolute and do not pass here.
 * Hooks: none; the caller passes the time in ms. */
#pragma once
#include <stdint.h>

#define TBA_RUN_MS 80u      /* a detent later than this ends the run: back to 1 step */
#define TBA_RUN_MIN 3u      /* detents in a run before the steps grow */
#define TBA_MIN_RANGE 25    /* ranges below this: always 1 step a detent */

typedef struct { uint32_t t; int8_t dir; uint8_t run; } tba_t;

static uint32_t tba_mult(uint32_t dt)            /* 0..127 knobs: the step for dt ms a detent */
{
    return dt >= 80u ? 1u : dt >= 45u ? 2u : dt >= 30u ? 4u : dt >= 20u ? 6u : 8u;
}
/* e detents (signed) on a knob of range hi - lo, read at now ms; returns the value change */
static int32_t tba_accel(tba_t *a, int32_t e, int32_t range, uint32_t now)
{
    uint32_t n = (uint32_t)(e < 0 ? -e : e), dt, m;
    int8_t dir = e < 0 ? -1 : 1;
    if (!n) return 0;
    dt = (now - a->t) / n;
    a->t = now;
    if (dir != a->dir || dt >= TBA_RUN_MS) a->run = 0;
    a->dir = dir;
    a->run = (uint8_t)(a->run + n > 255u ? 255u : a->run + n);
    if (range < TBA_MIN_RANGE || a->run < TBA_RUN_MIN) return e;
    m = tba_mult(dt);
    m = (m * (uint32_t)range + 63u) / 127u;
    if (m < 1u) m = 1u;
    if (a->run - n < TBA_RUN_MIN - 1u) {          /* (the run reached its third detent in this read: those before it are 1) */
        uint32_t slow = TBA_RUN_MIN - 1u - (a->run - n);
        return dir * (int32_t)(slow + (n - slow) * m);
    }
    return e * (int32_t)m;
}
