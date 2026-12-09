/* SPDX-License-Identifier: GPL-3.0-only */
/* v2.2.11 flash simulation driver: one full update (app step 1 -> reset -> loader step 2 -> reset), then the same update with
 * the power cut at every flash operation (before it, and torn half way through it), each followed by power-on and the host
 * re-serving the package as the flash page does (the loader answers as "ota-..."; a cut in step 1 leaves the old app, the
 * user presses FLASH again). The SPL (mask ROM / JieLi, not in this tree) is modelled from ota.c's own description:
 * a valid UPDATA_PARM record at OTA_RES (a 4 KiB boundary - 256, CRC, 0x5441) -> it runs the staged loader; else it
 * boots the app. An app area that is neither the whole old app nor the whole new one is a BRICK (USB rescue needed).
 * usage: sim <logical image> <old flash.bin> <new flash.bin> <new app len> <old app len> [quick]   exit 0 = every case safe */
#include "sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint8_t sim_flash[SIM_FLASH];
const uint8_t *sim_img; uint32_t sim_img_n;
long sim_ops, sim_cut_at = -1; int sim_cut_mode;
jmp_buf sim_power; uint32_t sim_clock; int sim_range_bad;
int sim_ota_area(void), sim_ota_res(void), sim_ldr_lo(void), sim_ldr_hi(void);
static void cut_check(void) { if (sim_cut_at >= 0 && sim_ops == sim_cut_at && sim_cut_mode == 0) longjmp(sim_power, 1); }
int sim_erase(uint32_t off)
{
    if (off & 0xFFFu || off >= SIM_FLASH) return -1;
    cut_check();
    if (sim_cut_at >= 0 && sim_ops == sim_cut_at) { memset(sim_flash + off, 0xFF, 0x800); longjmp(sim_power, 1); }   /* torn */
    memset(sim_flash + off, 0xFF, 0x1000); sim_ops++; return 0;
}
int sim_prog(uint32_t off, const void *p, uint32_t n)
{
    const uint8_t *s = p; uint32_t i, m = n;
    if (off + n > SIM_FLASH) return -1;
    cut_check();
    if (sim_cut_at >= 0 && sim_ops == sim_cut_at) m = n / 2u;                               /* torn: half the page */
    for (i = 0; i < m; i++) sim_flash[off + i] &= s[i];                                        /* NOR: 1 -> 0 only */
    if (m != n) longjmp(sim_power, 1);
    sim_ops++; return 0;
}
int sim_fread(uint32_t off, void *p, uint32_t n) { if (off + n > SIM_FLASH) return -1; memcpy(p, sim_flash + off, n); return 0; }
/* ---- the host (the flash page): answers cmd 0x30 reads from the logical image, 0xE0000000 / 0xF0000000 = "success" */
static uint8_t rep[1400]; static uint32_t rep_n; static int rep_have;
static uint32_t unpack7(const uint8_t *in, uint32_t n, uint8_t *out) { uint32_t a = 0, b = 0, o = 0; while (n--) { a |= (uint32_t)(*in++ & 0x7F) << b; b += 7; if (b >= 8) { out[o++] = (uint8_t)a; a >>= 8; b -= 8; } } return o; }
static uint32_t pack7(const uint8_t *in, uint32_t n, uint8_t *out) { uint32_t a = 0, b = 0, o = 0; while (n--) { a |= (uint32_t)*in++ << b; b += 8; while (b >= 7) { out[o++] = a & 0x7F; a >>= 7; b -= 7; } } if (b) out[o++] = a & 0x7F; return o; }
long sim_served, sim_bad_req;
int sim_wire(const uint8_t *p, uint32_t n)
{
    uint8_t d[64], m[700]; uint32_t k, addr, len, i, s = 0;
    if (n < 3 || p[0] != 0xF0 || p[n - 1] != 0xF7) return -1;
    k = unpack7(p + 1, n - 2, d);
    if (k < 15 || d[2] != 0x30) return 0;                                                       /* (only reads in a session) */
    addr = d[7] | d[8] << 8 | d[9] << 16 | (uint32_t)d[10] << 24; len = d[11] | d[12] << 8;
    memset(m, 0, sizeof m);
    m[0] = 0; m[1] = 0x59; m[2] = 0x30; m[3] = (uint8_t)(len + 8); m[4] = (uint8_t)((len + 8) >> 8); m[5] = 0; m[6] = 0;
    m[7] = d[7]; m[8] = d[8]; m[9] = d[9]; m[10] = d[10]; m[11] = d[11]; m[12] = d[12]; m[13] = 0;
    if (addr == 0xE0000000u || addr == 0xF0000000u) memcpy(m + 14, "success", 8);
    else if (addr + len <= sim_img_n && len <= 512) { memcpy(m + 14, sim_img + addr, len); sim_served += len; }
    else { sim_bad_req++; return 0; }
    for (i = 6; i < 14 + len; i++) s += m[i];
    m[14 + len] = (uint8_t)~s;
    rep_n = pack7(m, 15 + len, rep); rep_have = 1;
    return 0;
}
int sim_frame(const uint8_t **p, uint32_t *n) { if (!rep_have) return 0; *p = rep; *n = rep_n; return 1; }
void sim_frame_done(void) { rep_have = 0; }
/* ---- the board */
static uint8_t *oldf, *newf; static long newf_n, oldf_n; static uint32_t n_new, n_old;
static uint8_t *rd(const char *f, long *n) { FILE *h = fopen(f, "rb"); uint8_t *b; if (!h) { perror(f); exit(2); } fseek(h, 0, SEEK_END); *n = ftell(h); rewind(h); b = malloc(*n); if (fread(b, 1, *n, h) != (size_t)*n) exit(2); fclose(h); return b; }
static uint32_t crc16(const uint8_t *p, uint32_t n) { uint32_t c = 0, i; while (n--) { c ^= (uint32_t)*p++ << 8; for (i = 0; i < 8; i++) c = c & 0x8000 ? ((c << 1) ^ 0x1021) & 0xFFFF : (c << 1) & 0xFFFF; } return c; }
static int record(void) { const uint8_t *r = sim_flash + sim_ota_res(); uint32_t c = r[0] | r[1] << 8; return c && c == crc16(r + 2, 78) && (r[6] | r[7] << 8) == 0x5441; }
static int staged_ok(void) { uint8_t h[32]; uint32_t i, k = 0xFFFF; memcpy(h, sim_flash + sim_ota_area(), 32); (void)k; (void)i; return (h[0] | h[1] << 8) == crc16(h + 2, 30) && h[12] == 0x41; }
enum { R_NEW, R_OLD, R_BRICK, R_LOADER_BAD, R_STUCK };
static const char *RN[] = {"NEW", "OLD", "BRICK", "LOADER-RECORD-BAD", "STUCK-IN-LOADER"};
static int app_is(const uint8_t *f, long fn, uint32_t n)   /* the app area [LO, LO + 0x120 + n) equals that flash.bin's (bytes past LDR_APP_HI included) */
{
    uint32_t lo = (uint32_t)sim_ldr_lo(), end = lo + 0x120u + n;
    if ((long)end > fn) return 0;
    return !memcmp(sim_flash + lo, f + lo, end - lo);
}
static int ram_record;
static int boot_until_app(int *loader_runs, int *app_attempts)   /* power on until the app runs (the host always re-serves) */
{
    int boots;
    for (boots = 0; boots < 12; boots++) {
        if (ram_record || record()) {
            int rc, cut;
            if (!staged_ok()) return R_LOADER_BAD;
            ram_record = 0;                                  /* ldr_cstart clears the RAM record first */
            (*loader_runs)++;
            cut = setjmp(sim_power);
            if (!cut) {
                rc = sim_ldr_session();
                if (rc != 0) { if (*loader_runs > 4) return R_STUCK; continue; }   /* the loader stays; the host serves again */
                continue;                                    /* reset: the SPL boots the new app */
            }
            sim_cut_at = -1; continue;                       /* power back */
        }
        if (app_is(newf, newf_n, n_new)) return R_NEW;
        if (!app_is(oldf, oldf_n, n_old)) return R_BRICK;
        /* the old app runs: its boot cleanup, then the user presses FLASH again */
        sim_app_cleanup();
        if (++*app_attempts > 3) return R_OLD;
        {
            int cut = setjmp(sim_power);
            if (!cut) { int rc = sim_app_session(); if (rc == 0 && sim_committed) ram_record = 1; }
            else { sim_cut_at = -1; ram_record = 0; }
        }
    }
    return R_STUCK;
}
static int one(long cut_at, int mode, int *lr, int *aa)
{
    memset(sim_flash, 0xFF, SIM_FLASH); memcpy(sim_flash, oldf, oldf_n > SIM_FLASH ? SIM_FLASH : oldf_n);
    ram_record = 0; sim_ops = 0; sim_cut_at = cut_at; sim_cut_mode = mode; sim_clock = 0; sim_range_bad = 0; *lr = *aa = 0;
    return boot_until_app(lr, aa);
}
int main(int argc, char **argv)
{
    long n, total, c; int r, lr, aa, mode, count[5][2] = {{0}}, quick = argc > 6;
    if (argc < 6) { fprintf(stderr, "usage\n"); return 2; }
    sim_img = rd(argv[1], &n); sim_img_n = (uint32_t)n; oldf = rd(argv[2], &oldf_n); newf = rd(argv[3], &newf_n);
    n_new = (uint32_t)atol(argv[4]); n_old = (uint32_t)atol(argv[5]);
    r = one(-1, 0, &lr, &aa); total = sim_ops;
    printf("window [0x%X, 0x%X) from ldr_core.c; app.bin ends 0x%X (%s); OTA staging 0x%X, record 0x%X\n", sim_ldr_lo(), sim_ldr_hi(),
           sim_ldr_lo() + 0x120u + n_new, sim_ldr_lo() + 0x120u + n_new <= (uint32_t)sim_ldr_hi() ? "inside" : "PAST THE WINDOW", sim_ota_area(), sim_ota_res());
    printf("no power cut: %s after %ld flash operations (loader runs %d, served %ld B, bad requests %ld, writes refused by FL_RANGE_OK %d)\n",
           RN[r], total, lr, sim_served, sim_bad_req, sim_range_bad);
    if (r != R_NEW) { printf("RESULT FAIL: the update itself does not leave the whole new app\n"); return 1; }
    for (mode = 0; mode < 2; mode++)
        for (c = 0; c < total; c += quick ? 97 : 1) {
            r = one(c, mode, &lr, &aa); count[r][mode]++;
            if (r != R_NEW && r != R_OLD) printf("  cut %s op %ld: %s\n", mode ? "torn at" : "before", c, RN[r]);
        }
    printf("power cut before each of the %ld operations: NEW %d OLD %d BRICK %d LOADER-BAD %d STUCK %d\n", total, count[0][0], count[1][0], count[2][0], count[3][0], count[4][0]);
    printf("power cut half way through each:            NEW %d OLD %d BRICK %d LOADER-BAD %d STUCK %d\n", count[0][1], count[1][1], count[2][1], count[3][1], count[4][1]);
    r = count[2][0] + count[3][0] + count[4][0] + count[2][1] + count[3][1] + count[4][1];
    printf("RESULT %s\n", r ? "FAIL" : "PASS: every power cut ends in the whole new app or the old app untouched");
    return r ? 1 : 0;
}
