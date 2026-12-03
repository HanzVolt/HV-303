/* v2.0: worst-case stress of tb303_fx.c under UBSan (no signed overflow anywhere at full scale, every knob at its extreme):
 *   gcc -O1 -fsanitize=undefined -fno-sanitize-recover=all -w -I. -o /tmp/fx_stress common/host/test_fx_stress.c && /tmp/fx_stress */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t tbc_step_q8(void) { return 1411200u; }
#include "../tb303_fx.c"
static int stress_fx(void){ uint32_t n,i; int32_t o, mx=0;
 tbfx_defaults(); tbfx_set.mix=127; tbfx_set.fb=127; tbfx_set.tone=0; tbfx_set.s303=127; tbfx_set.spad=127; tbfx_set.size=127; tbfx_set.decay=127; tbfx_set.time=0;
 for(i=0;i<10;i++) tbfx_set.eq[i]=24;
 tbfx_dirty=1;
 for(n=0;n<44100*20;n+=256){ tbfx_block(256); for(i=0;i<256;i++){ int32_t x=((n+i)/37)&1?251391:-251391; o=x; tbfx_apply(&o, ((n+i)/53)&1?200000:-200000); if(abs(o)>mx) mx=abs(o);} }
 printf("stress ok, max out %d\n", mx); return 0; }

static int stress_eq(void){ int32_t out[512]; uint32_t n,i,seed=1,pat; int32_t mx=0;
 for(pat=0;pat<4;pat++){ tbfx_defaults(); for(i=0;i<10;i++) tbfx_set.eq[i]= pat==0?24: pat==1?0: pat==2?(i&1?24:0):(i&1?0:24); tbfx_dirty=1; tbfx_prep();
  for(n=0;n<2000;n++){ for(i=0;i<256;i++){ seed=seed*1664525u+1013904223u; out[2*i]= (n&8)? ((seed>>31)?1048575:-1048575) : (int32_t)(seed>>11)-1048576; } tbeq_run(out,256); for(i=0;i<256;i++) if(abs(out[2*i])>mx) mx=abs(out[2*i]); } }
 printf("eq stress ok, max %d (limit %d)\n", mx, TBEQ_LIM>>TBEQ_SH);  return 0; }
int main(void) { return stress_fx() | stress_eq(); }
