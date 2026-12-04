/* v2.2 FM-1 kit: every lossless (TBD_FMT_LL) sound of tb303_drum_samples_fm1.h, decoded by the firmware's own
 * tbd_ll_block / tbd_dec (pulled from tb303_drums.c by the build line), equals the shared kit's PCM16 sound sample
 * for sample, including the reads past the end (0). The ADPCM sounds must be byte-identical.
 * build: see tools/fm1_kit_check.sh */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "kit_fm1.h"
#include "kit_shared.h"     /* the shared header, its names given _SH (made by tools/fm1_kit_check.sh) */
#include "dec_extract.c"    /* tbd_voice_t, tbd_ll_block, tbd_dec from tb303_drums.c */
int main(void)
{
    int bad = 0, ll = 0; uint32_t k, i, tot = 0;
    for (k = 0; k < TBD_NSMP; k++) {
        const tbd_smp_t *F = &TBD_SMP[k]; const tbd_smp_t_SH *S = &TBD_SMP_SH[k];
        tbd_voice_t v; memset(&v, 0, sizeof v);
        if (F->n != S->n || strcmp(F->name, S->name)) { printf("FAIL %u: n/name\n", k); bad = 1; continue; }
        v.d = F->d; v.n = F->n; v.idx = F->idx0; v.pcm = F->fmt; v.lp = F->d; v.lb[13] = v.lb[14] = v.lb[15] = 0;
        if (F->fmt == TBD_FMT_LL) {
            const int16_t *ref = (const int16_t *)(const void *)S->d; int ok = 1;
            for (i = 0; i < F->n + 40u; i++) { int32_t x = tbd_dec(&v), r = i < F->n ? ref[i] : 0; if (x != r) { ok = 0; break; } }
            printf("%s %-9s LL    %6u samples = the shared PCM16 exactly%s\n", ok ? "PASS" : "FAIL", F->name, F->n, ok ? "" : " (NOT)");
            bad |= !ok; ll++; tot += F->n;
        } else {
            uint32_t nb = F->fmt == TBD_FMT_ADPCM ? (F->n + 1u) / 2u : F->n * 2u;
            int ok = F->fmt == S->fmt && F->idx0 == S->idx0 && !memcmp(F->d, S->d, nb);
            printf("%s %-9s %s unchanged\n", ok ? "PASS" : "FAIL", F->name, F->fmt == TBD_FMT_ADPCM ? "ADPCM" : "PCM16"); bad |= !ok;
        }
    }
    printf("%s: %d lossless sounds (%u samples) decode exactly, the rest unchanged\n", bad ? "FAIL" : "ALL PASS", ll, tot);
    return bad;
}
