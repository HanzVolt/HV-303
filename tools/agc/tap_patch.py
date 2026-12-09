# v2.2.12: TAP101 is after the RADIO MIX 101 LEVEL gain and the duck.
# v2.2.11: + TAP101 (the 101 bus after the kick's duck, written at its sample position: silence where the voice does not run)
# v2.2.1: taps in a scratch copy of the tree (never the repo): TAP303RAW (303 after the EQ), TAP303 (after the COMP), TAPPAD, TAPDRUM, TAPMIX (the sum before the cap), TAPXC (the 303 side after the cap), TAPGR (COMP gain / ride gain / |303|); TB_KN / TB_BASSON / TB_DRUMS / TB_COMP from the environment
import sys
def ed(p, pairs):
    a=open(p).read()
    for o,n in pairs:
        assert a.count(o)==1,(p,o[:60],a.count(o)); a=a.replace(o,n)
    open(p,'w').write(a)
for b in ('fm1','smk37'):
    S='tree/%s/firmware/src/'%b
    ed(S+'tb303_drums.c',[
("        out[2u * i] = (int32_t)(((int64_t)x * tbc_s.g) >> 15);\n",
"""        out[2u * i] = (int32_t)(((int64_t)x * tbc_s.g) >> 15);
#ifdef DINGHY_HOST
        { static FILE *tg; static int og; static uint32_t cn; if (!og) { og = 1; if (getenv("TAPGR")) tg = fopen(getenv("TAPGR"), "wb"); } if (tg && (cn++ & 31u) == 0) { int32_t v[3] = {tbc_s.g, tbc_s.gl, x < 0 ? -x : x}; fwrite(v, 4, 3, tg); } }
#endif
"""),
("    if (cmp) tb_comp(out, n, tb_comp_force);\n",
"""#ifdef DINGHY_HOST
    { static FILE *t3; static int o3; if (!o3) { o3 = 1; if (getenv("TAP303RAW")) t3 = fopen(getenv("TAP303RAW"), "wb"); }
      if (t3) for (i = 0; i < n; i++) fwrite(&out[2u * i], 4, 1, t3); }
#endif
    if (cmp) tb_comp(out, n, tb_comp_force);
#ifdef DINGHY_HOST
    { static FILE *t3; static int o3; if (!o3) { o3 = 1; if (getenv("TAP303")) t3 = fopen(getenv("TAP303"), "wb"); }
      if (t3) for (i = 0; i < n; i++) fwrite(&out[2u * i], 4, 1, t3); }
#endif
"""),
("            if (tbf.dlive | tbf.rlive) tbfx_apply(&o, p);",
"""#ifdef DINGHY_HOST
            { static FILE *tp, *td; static int o4; if (!o4) { o4 = 1; if (getenv("TAPPAD")) tp = fopen(getenv("TAPPAD"), "wb"); if (getenv("TAPDRUM")) td = fopen(getenv("TAPDRUM"), "wb"); }
              if (tp) fwrite(&p, 4, 1, tp); if (td) { int32_t dd = drums ? bus[i] : 0; fwrite(&dd, 4, 1, td); } }
#endif
            if (tbf.dlive | tbf.rlive) tbfx_apply(&o, p);"""),
("        for (i = 0; i < n; i++) { int32_t o = cmp ? tbc_cap(out[2u * i], 0) : tb_limit(out[2u * i]);",
 "        for (i = 0; i < n; i++) { int32_t o; tapmixw(out[2u * i]); o = cmp ? tbc_cap(out[2u * i], 0) : tb_limit(out[2u * i]);"),
("""        if (sh) {
            int32_t q = t101_bus[i];
            if (tb_comp_force) { int32_t g1 = tbr_r101.acc >> 8; tbr_r101.acc += tbr_r101.st; if (g1 != 4096) q = (q * g1) >> 12; }   /* v2.2.12 RADIO MIX 101 LEVEL (0 = mute; 64 = as 2dc66cf, sample for sample) */
            if (tbx.duck) q = (q * (32767 - tbx.duck)) >> 15; o += q;
        }""",
"""        if (sh) {
            int32_t q = t101_bus[i];
            if (tb_comp_force) { int32_t g1 = tbr_r101.acc >> 8; tbr_r101.acc += tbr_r101.st; if (g1 != 4096) q = (q * g1) >> 12; }   /* v2.2.12 RADIO MIX 101 LEVEL (0 = mute; 64 = as 2dc66cf, sample for sample) */
            if (tbx.duck) q = (q * (32767 - tbx.duck)) >> 15; o += q;
#ifdef DINGHY_HOST
          { static FILE *th; static int oh; if (!oh) { oh = 1; if (getenv("TAP101")) th = fopen(getenv("TAP101"), "wb"); } if (th) { long at = tb_host_fr + i; fseek(th, at * 4L, SEEK_SET); fwrite(&q, 4, 1, th); } }
#endif
        }"""),
("__attribute__((noinline)) static void tb_mix(int32_t *out,",
"""#ifdef DINGHY_HOST
static void tapmixw(int32_t o) { static FILE *tm; static int om; if (!om) { om = 1; if (getenv("TAPMIX")) tm = fopen(getenv("TAPMIX"), "wb"); } if (tm) fwrite(&o, 4, 1, tm); }
#endif
__attribute__((noinline)) static void tb_mix(int32_t *out,"""),
("        if (cmp) { int32_t d = drums ? bus[i] : 0; o = tbc_cap(o, d) + d;",
"""#ifdef DINGHY_HOST
        tapmixw(o + (drums ? bus[i] : 0));
        { static FILE *tx; static int ox; if (!ox) { ox = 1; if (getenv("TAPXC")) tx = fopen(getenv("TAPXC"), "wb"); } if (tx) { int32_t xc = cmp ? tbc_cap(o, drums ? bus[i] : 0) : 0x7fffffff; fwrite(&xc, 4, 1, tx); } }
#endif
        if (cmp) { int32_t d = drums ? bus[i] : 0; o = tbc_cap(o, d) + d;"""),
])
    ed(S+'tb303_app.c',[
("    if (getenv(\"TB_DUCK\")) tbd_set.duck = (uint8_t)atoi(getenv(\"TB_DUCK\"));",
"""    if (getenv("TB_DUCK")) tbd_set.duck = (uint8_t)atoi(getenv("TB_DUCK"));
    if (getenv("TB_KN")) { const char *q = getenv("TB_KN"); unsigned ki, kv; int nn; while (sscanf(q, " %u=%u%n", &ki, &kv, &nn) == 2) { if (ki < TBK_N) kn[ki] = (uint8_t)kv; q += nn; if (*q == ',') q++; } }
    if (getenv("TB_BASSON")) tb_bass_on = (uint8_t)atoi(getenv("TB_BASSON"));
    if (getenv("TB_DRUMS")) tbd_set.on = (uint8_t)atoi(getenv("TB_DRUMS"));
    if (getenv("TB_COMP")) tbfx_set.comp = (uint8_t)atoi(getenv("TB_COMP"));"""),
])
