/* SPDX-License-Identifier: GPL-3.0-only */
/* the update loader (step 2), the board's ldr_core.c unchanged, with loader.c's hooks and its FL_RANGE_OK (passed in by the driver) */
#include "sim.h"
#define FELUCCA_LOADER 1
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_ID "ota-FM-1_900"
#define FL_IN(o, n, lo, hi) ((o) >= (lo) && (o) + (n) <= (hi))
static int ota_wire_send(const uint8_t *p, uint32_t n) { return sim_wire(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return sim_frame(p, n); }
static void ota_frame_done(void) { sim_frame_done(); }
static uint32_t ota_now_ms(void) { return sim_clock; }
static void ota_idle(void) { sim_clock++; }
static int ota_erase(uint32_t off) { (void)off; return -1; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -1; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { return sim_fread(off, p, n); }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }
#include OTA_C
static int ldr_fread(uint32_t off, void *p, uint32_t n) { return sim_fread(off, p, n); }
static int ldr_erase(uint32_t off) { if (!FL_RANGE_OK(off, 0x1000u)) { sim_range_bad++; return -1; } return sim_erase(off); }
static int ldr_prog(uint32_t off, const void *p, uint32_t n) { if (!FL_RANGE_OK(off, n)) { sim_range_bad++; return -1; } return sim_prog(off, p, n); }
static void ldr_record_clear(void) { }
static int ldr_flash_known(void) { return 1; }
static void ldr_progress(uint32_t done, uint32_t total) { (void)done; (void)total; }
#include LDR_C
int sim_ldr_session(void) { return ldr_session(); }
int sim_ldr_lo(void) { return (int)LDR_APP_LO; }
int sim_ldr_hi(void) { return (int)LDR_APP_HI; }
