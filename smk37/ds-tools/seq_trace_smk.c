/* Seq64 (22 Nov 2026), SMK-37 Elite variant (keys through xtra_keys_smk): the synth sequencer's output (the voice's note / gate state, the sounding seq / arp note,
 * the play position, the REC cursor, the transpose) over a long scripted session, printed at every change. Public
 * API plus fields both trees share, so the same file builds against the parent (16 steps) and this tree. Every
 * STEPS value it uses is 1..16, so the two traces must be byte-identical. Covers STEPS 1..16 at every RATE, GATE
 * short / 50 % / legato, REC by keybed and MIDI with rests and wrap, STEPS turned while playing and while in REC,
 * the knob through poli_nav_knob, key transpose (keybed and MIDI), STOP / PLAY, FROM SEQ arp, swing, panic. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "note_inc.c"
#include "poli_fcore.c"
#include "polivoks_limited.c"
#include "poli_nav.c"
static uint32_t now;
static unsigned long nl;
static char last[200];
static void snap(void)
{
    char s[200];
    snprintf(s, sizeof s, "n%u n2%u m%u k%u g%u sn%u an%u p%d r%d t%d", poli_note, poli_note2, poli_midi_on, poli_key_on,
             poli_gate, xt.seq_note, xt.arp_note, xtra_seq_pos(), xtra_rec_cur(), xtra_transpose());
    if (strcmp(s, last)) { printf("%u %s\n", now, s); strcpy(last, s); nl++; }
}
static void run(uint32_t ms) { uint32_t e = now + ms; while (now < e) { xtra_tick(++now); snap(); } }
static void set(int w, int i, int v) { xtra_knob(w, i, v - xtra_get(w, i)); snap(); }
static void key(int k, uint32_t hold) { (void)xtra_keys_smk((uint64_t)1u << (k + 5), 0, polivoks_kb_oct(), now); snap(); run(hold);
                                       (void)xtra_keys_smk(0, 0, polivoks_kb_oct(), now); snap(); }   /* (Elite keys 5..31 = the FM-1's 27) */
int main(void)
{
    int st, r, g, i;
    poli_nav_init();
    xtra_init();
    xtra_set_c2(3, 0);
    xtra_toggle(1);                               /* SEQ on */
    xtra_transport(1);
    for (st = 1; st <= 16; st++)
        for (r = 0; r <= 6; r++) {
            static const int G[3] = { 3, 10, 20 };
            set(1, 1, st); set(1, 2, r); set(1, 3, G[(st + r) % 3]);
            run(1200);
        }
    set(1, 2, 4); set(1, 3, 10);
    /* REC: keybed and MIDI notes, rests, wrap, STEPS turned in REC */
    for (g = 0; g < 4; g++) {
        static const int S[4] = { 3, 7, 16, 12 };
        set(1, 1, S[g]);
        xtra_rec_toggle(); snap();
        for (i = 0; i < 20; i++) {
            if (i % 5 == 4) { xtra_rest(); snap(); }
            else if (i % 2) { xtra_midi(0x90u, (uint8_t)(40 + 3 * i), 100, now); snap(); xtra_midi(0x80u, (uint8_t)(40 + 3 * i), 0, now); snap(); }
            else key((i * 7 + g) % 27, 40);
            if (i == 11) set(1, 1, S[g] > 4 ? S[g] - 3 : S[g] + 2);
            run(30);
        }
        xtra_rec_toggle(); snap();
        run(3000);
    }
    /* STEPS turned through the panel path while playing (poli_nav_knob, SEQ window) */
    poli_nav_xtra_open(1);
    for (i = 0; i < 40; i++) { nav_now_ms = now; poli_nav_knob(1, i % 8 < 4 ? -1 : 1); snap(); run(97); }
    for (i = 0; i < 20; i++) { nav_now_ms = now; if (xtra_get(1, 1) <= 13) poli_nav_knob(1, 3); snap(); run(5); }   /* (stays <= 16: the parent's top) */
    for (i = 0; i < 20; i++) { nav_now_ms = now; poli_nav_knob(1, -2); snap(); run(5); }
    set(1, 1, 16);
    /* key transpose: keybed and MIDI */
    for (i = 0; i < 10; i++) { key((i * 5) % 27, 200); run(400); }
    for (i = 0; i < 6; i++) { xtra_midi(0x90u, (uint8_t)(36 + 7 * i), 90, now); snap(); run(300);
                              xtra_midi(0x80u, (uint8_t)(36 + 7 * i), 0, now); snap(); run(300); }
    xtra_transport(0); snap(); run(500);
    xtra_transport(1); snap(); run(4000);
    /* swing (GROOVE K1) */
    set(7, 0, 66); run(4000); set(7, 0, 50);
    /* FROM SEQ arp (ARP MODE 6), with and without a held key; STEPS 5 and 16 */
    xtra_toggle(0); snap();
    set(0, 0, 6);
    for (g = 0; g < 2; g++) {
        set(1, 1, g ? 16 : 5);
        run(4000);
        key(12, 3000);
        set(0, 2, 2); run(3000); set(0, 2, 1);
    }
    xtra_toggle(0); snap();
    xtra_toggle(1); snap(); xtra_toggle(1); snap(); run(2000);
    xtra_panic(); snap(); run(2000);
    xtra_transport(0); snap(); run(500);
    printf("end lines %lu notes", nl);
    for (i = 0; i < 16; i++) printf(" %d", xtra_seq_note(i));
    printf("\n");
    fprintf(stderr, "lines %lu\n", nl);
    return 0;
}
