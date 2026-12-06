/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 v2.2 LIVE (included by tb303_app.c before controls(); main loop only).
 * GLO: a short press (on release) = ORIGINAL / DEVILFISH; held 450 ms = LIVE on / off.
 * In LIVE: HOME (SMK PATCH) mutes the 303, EDIT (PARA) the drums, ARP GHOST (each ramps over one audio block, tb_live_gain);
 * FX held throws the delay and the reverb (MIX >= 85, FEEDBACK >= 82, REVERB 303 SEND 100), released they ease back to the
 * values from before (SAVE meanwhile stores those); SEQ: BREAK, then BUILD; held 0.6 s: the DROP (the GROOVE page's REC);
 * LFO (NOTE REPEAT): knob layer A / B; SEL (SCALE): GHOST FREEZE; REC held: a drum FILL; SELECT: the tempo.
 * OCT- then OCT+ within 0.4 s: RADIO (tb303_radio.c). Leaving LIVE: mutes, a throw, LIVE's FREEZE and SWEEP end. */
static const tb_param_t *const TBL_THR_P[3] = {&PG_PARAM[PG_DELAY][2], &PG_PARAM[PG_DELAY][1], &PG_PARAM[PG_REVERB][2]};
static const uint8_t TBL_THR_V[3] = {85, 82, 100};
static void tbl_swap(void)                      /* around a SAVE during a throw: the values from before are the ones stored */
{
    uint32_t i;
    if (!(tbl.thr | tbl.ease)) return;
    for (i = 0; i < 3u; i++) { uint8_t v = (uint8_t)param_get(TBL_THR_P[i]->id); param_set(TBL_THR_P[i], tbl.sv[i]); tbl.sv[i] = v; }
}
__attribute__((minsize)) static void tbl_throw(int on)
{
    uint32_t i;
    if (on) {
        if (!(tbl.thr | tbl.ease)) for (i = 0; i < 3u; i++) tbl.sv[i] = (uint8_t)param_get(TBL_THR_P[i]->id);
        for (i = 0; i < 3u; i++) { int v = param_get(TBL_THR_P[i]->id); if (v < TBL_THR_V[i]) v = TBL_THR_V[i]; param_set(TBL_THR_P[i], v); tbl.set[i] = (uint8_t)v; }
        tbl.thr = 1; tbl.ease = 0;
        ui_message("THROW");
    } else if (tbl.thr) { tbl.thr = 0; tbl.ease = 1; }
}
__attribute__((minsize)) static void tbl_service(void)   /* the ease back: one step each 12 ms (85 -> 50: 0.4 s); a hand on the knob takes it over */
{
    uint32_t i, busy = 0;
    if (!tbl.ease || fm1_ms - tbl.ease_t < 12u) return;
    tbl.ease_t = fm1_ms;
    for (i = 0; i < 3u; i++) {
        int v = param_get(TBL_THR_P[i]->id);
        if (v != tbl.set[i]) continue;          /* (turned since: it stays where the hand put it) */
        if (v != tbl.sv[i]) { v += v > tbl.sv[i] ? -1 : 1; param_set(TBL_THR_P[i], v); tbl.set[i] = (uint8_t)v; busy = 1; }
    }
    tbl.ease = (uint8_t)busy;
}
__attribute__((minsize)) static void tbl_end(void)       /* LIVE closes (or RADIO starts): everything plays, nothing thrown, frozen or swept */
{
    uint32_t i;
    tbl_mute = 0;
    if (tbl.thr | tbl.ease) for (i = 0; i < 3u; i++) if (param_get(TBL_THR_P[i]->id) == tbl.set[i]) param_set(TBL_THR_P[i], tbl.sv[i]);
    tbl.thr = tbl.ease = 0;
    if (tbl.frz) { tbl.frz = 0; tbg_frz = 0; tbp_publish(); }
    if (tbl_sw) { tbl_sw = 0; tb_publish(); }
    ui_fill_rec = 0;
}
__attribute__((minsize)) static void tbl_toggle(void)
{
    if (ui_sec != SEC_LIVE) {
        tbl.sec0 = ui_sec; tbl.pg0 = ui_page; ui_rec = 0;
        ui_sec = SEC_LIVE; ui_page = PG_LIVE_A;
        ui_message("LIVE: HOLD GLO TO LEAVE");
    } else {
        tbl_end();
        ui_sec = tbl.sec0; ui_page = tbl.pg0;
        ui_message("LIVE OFF");
    }
    ui_dirty |= 7;
}
static void tbl_model(void) { kn[TBK_MODEL] ^= 1u; tb_publish(); ui_unsaved = 1; ui_message(kn[TBK_MODEL] ? "MODEL: DEVILFISH" : "MODEL: ORIGINAL"); }
/* GLO: press = the clock starts; release before 450 ms = the model; held 450 ms = LIVE. RADIO: GLO does nothing. */
__attribute__((minsize)) static void tbl_glo(uint32_t b, uint32_t rel)
{
    if (b & (1u << BTN_GLO)) { tbl.glo_t0 = fm1_ms; tbl.glo_dn = 1; }
    if (!tbl.glo_dn) return;
    if (tbrv.on) { tbl.glo_dn = 0; ui_message("RADIO: OCT- OCT+ = STOP"); return; }
    if (rel & (1u << BTN_GLO)) { tbl.glo_dn = 0; tbl_model(); }
    else if (fm1_ms - tbl.glo_t0 >= 450u) { tbl.glo_dn = 0; tbl_toggle(); }
}
static const char *const TBL_MUTE_MSG[6] = {"303 BACK IN", "303 MUTED", "DRUMS BACK IN", "DRUMS MUTED", "GHOST BACK IN", "GHOST MUTED"};
/* the LIVE buttons; returns the press edges it took (the caller drops them) */
__attribute__((minsize)) static uint32_t tbl_buttons(uint32_t b, uint32_t rel)
{
    static const uint8_t MB[3] = {BTN_HOME, BTN_EDIT, BTN_ARP};
    uint32_t held = fm1_in.buttons, take = (1u << BTN_HOME) | (1u << BTN_EDIT) | (1u << BTN_ARP) | (1u << BTN_FX) | (1u << BTN_SEQ) |
                    (1u << BTN_LFO) | (1u << BTN_SEL) | (1u << BTN_REC) | (1u << BTN_ENV), k;
#if BOARD_SMK37
    take |= 1u << BTN_KNOB_BANK;
#endif
    if (tbrv.on) {                                /* RADIO: only SEQ (SKIP) and FX (v2.2.8: RADIO MIX on / off) act; the rest says how to stop */
        if (b & (1u << BTN_SEQ)) tbr_skip();
        else if (b & (1u << BTN_FX)) { tbr_mix ^= 1u; ui_message(tbr_mix ? "RADIO MIX: FX = BACK" : "RADIO"); ui_dirty |= 7; }
        else if (b & take) ui_message("RADIO: OCT- OCT+ = STOP");
        return take;
    }
    for (k = 0; k < 3u; k++) if (b & (1u << MB[k])) { tbl_mute ^= (uint8_t)(1u << k); ui_message(TBL_MUTE_MSG[k * 2u + ((tbl_mute >> k) & 1u)]); }
    if (b & (1u << BTN_FX)) tbl_throw(1);
    if (rel & (1u << BTN_FX)) tbl_throw(0);
    if (tbl.thr && !((held >> BTN_FX) & 1u)) tbl_throw(0);   /* (a release edge missed) */
    if (b & (1u << BTN_SEQ)) { ui_message(tbd_break_press() ? (tbd.brk ? "BUILD, THEN THE DROP" : "BREAK FROM THE NEXT BAR") : "BREAK: PLAY FIRST"); tbl.seq_t0 = fm1_ms; }
    if (((held >> BTN_SEQ) & 1u) && tbl.seq_t0 && (tbd.brk || tbd.brk_req) && fm1_ms - tbl.seq_t0 >= 600u) { tbd.brk_req = 3; tbl.seq_t0 = 0; ui_message("DROP AT THE NEXT BAR"); }
    if (b & (1u << BTN_LFO)) { ui_page = ui_page == PG_LIVE_A ? PG_LIVE_B : PG_LIVE_A; ui_message(ui_page == PG_LIVE_A ? "KNOBS A: THE 303" : "KNOBS B: ACC FX SWEEP"); }
    if (b & (1u << BTN_SEL)) { tbg_frz ^= 1u; tbl.frz = tbg_frz; tbp_publish(); ui_message(tbg_frz ? "GHOST FROZEN" : "GHOST MOVES"); }
    if (b & (1u << BTN_REC)) ui_message("FILL");
    ui_fill_rec = (uint8_t)((held >> BTN_REC) & 1u);
    if (b) ui_dirty |= 7;
    return take;
}
static void tbl_tempo(int32_t e)                 /* SELECT in LIVE: the tempo, 1 BPM a detent (EXT clock: it shows the host's) */
{
    param_set(&PG_PARAM[PG_SEQ][0], param_get(TBX_TEMPO) + (int)e);
    ui_pop(TBX_TEMPO); ui_unsaved = 1;
}
