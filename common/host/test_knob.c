/* SPDX-License-Identifier: GPL-3.0-only */
/* v1.3-3030 knob acceleration (common/tb303_knob.h), host test:
 *   gcc -O2 -Wall -std=c11 -o /tmp/test_knob common/host/test_knob.c && /tmp/test_knob
 * Detents are fed one at a time, as the main loop reads them (it runs far faster than a detent comes). */
#include <stdio.h>
#include "../tb303_knob.h"

static int fails, passes;
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* turn from lo toward hi at dt ms a detent, starting after a rest; returns the detents to reach hi (or -1) */
static int detents_to_max(int lo, int hi, uint32_t dt, int *first_steps)
{
    tba_t a = {0, 0, 0};
    uint32_t now = 100000;
    int v = lo, n = 0;
    while (v < hi && n < 10000) {
        int32_t d = tba_accel(&a, 1, hi - lo, now);
        if (first_steps && n < 4) first_steps[n] = d;
        v += d; if (v > hi) v = hi;
        n++; now += dt;
    }
    return v >= hi ? n : -1;
}

int main(void)
{
    static const uint32_t DT[] = {200, 100, 80, 60, 45, 35, 30, 25, 20, 15, 10};
    int i, fs[4];
    tba_t a = {0, 0, 0};
    uint32_t now;

    printf("turn speed (ms a detent; detents a second) -> step on 0..127 after the run starts; detents 0->127; turns at 20 detents a turn\n");
    for (i = 0; i < (int)(sizeof DT / sizeof DT[0]); i++) {
        int n = detents_to_max(0, 127, DT[i], fs), nt = detents_to_max(40, 300, DT[i], 0), np = detents_to_max(0, 100, DT[i], 0);
        printf("  %4u ms (%5.1f /s): step %u, first steps %d %d %d %d; 0..127 in %3d detents (%.2f turns, %.2f s); TEMPO 40..300 in %3d; 0..100%% in %3d\n",
               DT[i], 1000.0 / DT[i], tba_mult(DT[i]), fs[0], fs[1], fs[2], fs[3], n, n / 20.0, n * DT[i] / 1000.0, nt, np);
    }
    /* slow: fine resolution, every value reachable */
    CHECK(detents_to_max(0, 127, 100, fs) == 127 && fs[2] == 1, "slow (100 ms): 127 detents, one step each");
    CHECK(detents_to_max(0, 127, 80, 0) == 127, "80 ms a detent is still slow");
    /* fast: about one turn (20 detents) or less */
    CHECK(detents_to_max(0, 127, 15, 0) <= 20, "fast spin (15 ms): 0..127 within 20 detents: %d", detents_to_max(0, 127, 15, 0));
    CHECK(detents_to_max(0, 127, 25, 0) <= 25, "brisk (25 ms): 0..127 within 25 detents: %d", detents_to_max(0, 127, 25, 0));
    CHECK(detents_to_max(40, 300, 15, 0) <= 20, "TEMPO fast: within 20 detents");
    CHECK(detents_to_max(0, 100, 15, 0) <= 20, "0..100 fast: within 20 detents");
    /* the first two detents of a run are single steps even when fast */
    detents_to_max(0, 127, 10, fs);
    CHECK(fs[0] == 1 && fs[1] == 1 && fs[2] == 8 && fs[3] == 8, "run start: 1 1 then 8 (%d %d %d %d)", fs[0], fs[1], fs[2], fs[3]);
    /* the table edges */
    for (i = 0; i < 6; i++) {
        static const uint32_t t[] = {80, 79, 45, 44, 30, 29}; static const int want[] = {1, 2, 2, 4, 4, 6};
        CHECK((int)tba_mult(t[i]) == want[i], "tba_mult(%u) = %d", t[i], want[i]);
    }
    CHECK(tba_mult(20) == 6 && tba_mult(19) == 8, "20 / 19 ms");
    /* a change of direction: back to single steps */
    a = (tba_t){0, 0, 0}; now = 5000;
    tba_accel(&a, 1, 127, now); tba_accel(&a, 1, 127, now += 10); tba_accel(&a, 1, 127, now += 10);
    CHECK(tba_accel(&a, 1, 127, now += 10) == 8, "fast run: 8");
    CHECK(tba_accel(&a, -1, 127, now += 10) == -1, "reverse: -1");
    CHECK(tba_accel(&a, -1, 127, now += 10) == -1, "reverse 2nd: -1");
    CHECK(tba_accel(&a, -1, 127, now += 10) == -8, "reverse 3rd fast: -8");
    /* a pause ends the run */
    CHECK(tba_accel(&a, -1, 127, now += 500) == -1, "after a pause: -1");
    /* small ranges never accelerate */
    a = (tba_t){0, 0, 0}; now = 9000;
    for (i = 0; i < 10; i++) CHECK(tba_accel(&a, 1, 15, now += 5) == 1, "range 15: 1");
    for (i = 0; i < 10; i++) CHECK(tba_accel(&a, 1, 2, now += 5) == 1, "range 2: 1");
    /* several detents read at once: speed = time / detents */
    a = (tba_t){0, 0, 0}; now = 20000;
    CHECK(tba_accel(&a, 8, 127, now) == 8, "8 at once after a long rest: 8 x 1");
    CHECK(tba_accel(&a, 4, 127, now += 40) == 4 * 8, "4 more 40 ms later (10 ms each): 4 x 8");
    a = (tba_t){0, 0, 0}; now = 30000;
    CHECK(tba_accel(&a, 4, 127, now) == 4, "4 at once after rest: 4");
    a = (tba_t){0, 0, 0}; now = 30000; tba_accel(&a, 1, 127, now);
    CHECK(tba_accel(&a, 3, 127, now += 30) == 1 + 2 * 8, "run reaches its 3rd detent inside one read: 1 + 2 x 8");
    CHECK(tba_accel(&a, 0, 127, now) == 0, "no detents: 0");
    printf("%d PASS, %d FAIL\n", passes, fails);
    return fails != 0;
}
