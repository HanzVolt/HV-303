/* Drum-Step: the drum hits (time, instrument | velocity | pitch) of a long scripted session, public API only, so the
 * same file builds against the parent tree and this one. No chance is set (the parent has none): the output must be
 * byte-identical. Covers every PATTERN, the Drift (CHANGE RANDOM / NEXT / GEN, MUTATE SHIFT / MORPH, SURPRISE), fills,
 * HAT BUSY, swing, GENERATE into USER, RESTORE, a held FILL, and keys on the keybed with the arp. Host only. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "note_inc.c"
#include "poli_fcore.c"
#include "polivoks_limited.c"
#include "poli_nav.c"
static uint32_t now, rd;
static unsigned long nh;
static void drain(void) { while (rd != xf_par.trw) { printf("%u %08x\n", now, (unsigned)xf_par.trq[rd & (XF_TRQ - 1u)]); rd++; nh++; } }
static void run(uint32_t ms) { uint32_t e = now + ms; while (now < e) { xtra_tick(++now); drain(); } }
static void set(int w, int i, int v) { xtra_knob(w, i, v - xtra_get(w, i)); }
int main(void)
{
    int p, sc;
    poli_nav_init();
    xtra_init();
    xtra_set_c2(3, 0);
    rd = xf_par.trw;
    xtra_toggle(2);                               /* DRUMS on */
    xtra_transport(1);
    for (p = 0; p <= 56; p++) { set(2, 0, p); run(4 * 2000); }
    for (sc = 0; sc < 12; sc++) {
        xtra_toggle(6);                           /* DRUM DRIFT on / off */
        set(6, 0, sc % 4); set(6, 1, 1 + sc % 3); set(6, 2, sc % 3); set(6, 3, sc % 10);
        set(7, 0, 50 + 5 * (sc % 4)); set(7, 1, sc % 5); set(7, 2, sc % 3); set(7, 3, sc % 9);
        set(8, 0, sc % 5); set(8, 1, sc % 5); set(8, 2, 40 * (sc % 4));
        if (sc == 3) (void)xtra_generate();
        if (sc == 5) xtra_restore();
        if (sc == 7) { xtra_fill_button(1); run(2000); xtra_fill_button(0); }
        if (sc == 9) { xtra_toggle(0); (void)xtra_keys(0x91u, 0, now); run(3000); (void)xtra_keys(0, 0, now); xtra_toggle(0); }
        run(16 * 2000);
    }
    xtra_transport(0);
    drain();
    fprintf(stderr, "hits %lu drng %08x mutations %u changes %u fills %u surprises %u gens %u\n", nh, (unsigned)xt.drng,
            xtra_mutations(), xtra_changes(), xtra_fills(), xtra_surprises(), xtra_generated());
    printf("end drng %08x mutations %u changes %u fills %u surprises %u gens %u\n", (unsigned)xt.drng, xtra_mutations(),
           xtra_changes(), xtra_fills(), xtra_surprises(), xtra_generated());
    return 0;
}
