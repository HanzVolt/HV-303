/* SPDX-License-Identifier: GPL-3.0-only */
/* the app side of the update (step 1: stage the loader, write the record), the board's ota.c unchanged */
#include "sim.h"
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_ID "sim-app"
int sim_committed;
static int ota_wire_send(const uint8_t *p, uint32_t n) { return sim_wire(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return sim_frame(p, n); }
static void ota_frame_done(void) { sim_frame_done(); }
static uint32_t ota_now_ms(void) { return sim_clock; }
static void ota_idle(void) { sim_clock++; }
static int ota_erase(uint32_t off) { return sim_erase(off); }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { return sim_prog(off, p, n); }
static int ota_fread(uint32_t off, void *p, uint32_t n) { return sim_fread(off, p, n); }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; sim_committed = 1; }   /* RAM record + reset */
#include OTA_C
int sim_app_session(void) { sim_committed = 0; return ota_session(); }
int sim_app_cleanup(void) { return ota_boot_cleanup(); }
int sim_ota_area(void) { return (int)OTA_AREA; }
int sim_ota_res(void) { return (int)OTA_RES; }
