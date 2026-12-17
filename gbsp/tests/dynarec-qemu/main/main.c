
#include <rg_system.h>
#include <stdio.h>
#include <sys/stat.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <esp_vfs.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "common.h"
#include "cpu.h"
#include "memmap.h"
#include "sound.h"
#include "savestate.h"
#include "xjit_exec.h"
#include "esp_cpu.h"
extern const uint8_t s_0[] asm("_binary_r0_gba_start"), e_0[] asm("_binary_r0_gba_end");
extern const uint8_t s_1[] asm("_binary_r1_gba_start"), e_1[] asm("_binary_r1_gba_end");
extern const uint8_t s_2[] asm("_binary_r2_gba_start"), e_2[] asm("_binary_r2_gba_end");
extern const uint8_t s_3[] asm("_binary_r3_gba_start"), e_3[] asm("_binary_r3_gba_end");
extern const uint8_t s_4[] asm("_binary_r4_gba_start"), e_4[] asm("_binary_r4_gba_end");
extern const uint8_t s_5[] asm("_binary_r5_gba_start"), e_5[] asm("_binary_r5_gba_end");
extern const uint8_t s_6[] asm("_binary_r6_gba_start"), e_6[] asm("_binary_r6_gba_end");
extern const uint8_t s_7[] asm("_binary_r7_gba_start"), e_7[] asm("_binary_r7_gba_end");
extern const uint8_t s_8[] asm("_binary_r8_gba_start"), e_8[] asm("_binary_r8_gba_end");
extern const uint8_t s_9[] asm("_binary_r9_gba_start"), e_9[] asm("_binary_r9_gba_end");
extern const uint8_t s_10[] asm("_binary_r10_gba_start"), e_10[] asm("_binary_r10_gba_end");
extern const uint8_t s_11[] asm("_binary_r11_gba_start"), e_11[] asm("_binary_r11_gba_end");
extern const uint8_t s_12[] asm("_binary_r12_gba_start"), e_12[] asm("_binary_r12_gba_end");
extern const uint8_t s_13[] asm("_binary_r13_gba_start"), e_13[] asm("_binary_r13_gba_end");
extern const uint8_t s_14[] asm("_binary_r14_gba_start"), e_14[] asm("_binary_r14_gba_end");
extern const uint8_t s_15[] asm("_binary_r15_gba_start"), e_15[] asm("_binary_r15_gba_end");

static const struct {const uint8_t *s,*e;} roms[]={{s_0,e_0},{s_1,e_1},{s_2,e_2},{s_3,e_3},{s_4,e_4},{s_5,e_5},{s_6,e_6},{s_7,e_7},{s_8,e_8},{s_9,e_9},{s_10,e_10},{s_11,e_11},{s_12,e_12},{s_13,e_13},{s_14,e_14},{s_15,e_15}};
static const uint8_t *rd; static size_t rn, rp;
static int v_open(const char*p,int f,int m){rp=0;return 0;}
static size_t rreal;static ssize_t v_read(int fd,void*d,size_t n){if(rreal){if(rp>=rn)return 0;if(n>rn-rp)n=rn-rp;for(size_t i=0;i<n;i++){size_t o=rp+i;((uint8_t*)d)[i]=o<rreal?rd[o]:(uint8_t)((o*2654435761u)>>24);}rp+=n;return n;}if(rp>=rn)return 0;if(n>rn-rp)n=rn-rp;memcpy(d,rd+rp,n);rp+=n;return n;}
static off_t v_lseek(int fd,off_t o,int w){rp=w==SEEK_SET?o:w==SEEK_CUR?rp+o:rn+o;return rp;}
static int v_close(int fd){return 0;}
static int v_fstat(int fd,struct stat*s){memset(s,0,sizeof*s);s->st_size=rn;s->st_mode=S_IFREG;return 0;}
u32 idle_loop_target_pc=0xFFFFFFFF, translation_gate_target_pc[MAX_TRANSLATION_GATES], translation_gate_targets;
boot_mode selected_boot_mode=boot_game; u32 skip_next_frame; int sprite_limit=1; gbsp_memory_t *gbsp_memory;
int dynarec_enable=1; void gbsp_display_poll(void){} void netpacket_poll_receive(void){} void netpacket_send(uint16_t c,const void*b,size_t l){}
extern u32 xt_exec_delta; extern int xt_give_up, gbsp_render_core1; void gbsp_render_start(void); void gbsp_rvram_alloc(void);
static int16_t no_input(unsigned a,unsigned b,unsigned c,unsigned d){return 0;}
static uint32_t fnv(uint32_t h,const void*p,size_t n){const uint8_t*b=p;while(n--){h^=*b++;h*=16777619u;}return h;}
static xj_exec_t jit; static s16 au[4096];
void app_main(void){
  struct {uint32_t magic,rom,mode,frames,dump,saveload,npatch,patch[200][2];} sel; static uint8_t*rc;
  const esp_partition_t*p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,0x40,"sel"); esp_partition_read(p,0,&sel,sizeof sel);
  rd=roms[sel.rom].s; rn=roms[sel.rom].e-rd;
  if(sel.npatch){rc=heap_caps_malloc(rn,MALLOC_CAP_SPIRAM);memcpy(rc,rd,rn);for(int i=0;i<sel.npatch;i++)memcpy(rc+sel.patch[i][0],&sel.patch[i][1],2);rd=rc;}
  if(sel.magic&4){rreal=rn;rn=8<<20;}
  esp_vfs_t v={.flags=ESP_VFS_FLAG_DEFAULT,.open=v_open,.read=v_read,.lseek=v_lseek,.close=v_close,.fstat=v_fstat}; esp_vfs_register("/rom",&v,NULL);
  u16*fb=heap_caps_calloc(1,240*161*2,MALLOC_CAP_SPIRAM); gba_screen_pixels=fb;
  gbsp_memory=heap_caps_calloc(1,sizeof*gbsp_memory,MALLOC_CAP_SPIRAM);
  uint8_t*st=heap_caps_malloc(GBA_STATE_MEM_SIZE,MALLOC_CAP_SPIRAM);
  if(!xj_exec_alloc_psram(&jit,ROM_TRANSLATION_CACHE_SIZE+RAM_TRANSLATION_CACHE_SIZE)){printf("NOJIT\n");return;}
  rom_translation_cache=rom_translation_ptr=jit.data; ram_translation_cache=ram_translation_ptr=jit.data+ROM_TRANSLATION_CACHE_SIZE; xt_exec_delta=jit.exec-(u32)jit.data;
  gbsp_rvram_alloc(); gbsp_render_start(); libretro_supports_bitmasks=true; retro_set_input_state(no_input);
  init_gamepak_buffer(); init_sound(); memset(gamepak_backup,0xff,sizeof gamepak_backup);
  if(load_gamepak(NULL,"/rom/x.gba",FEAT_DISABLE,FEAT_DISABLE,SERIAL_MODE_DISABLED)){printf("LOADFAIL\n");return;}
  reset_gba();
  printf("BEGIN rom %d mode %d buffers %d psram_free %d int_free %d\n",(int)sel.rom,(int)sel.mode,(int)gamepak_buffer_count,(int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),(int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  u32 tot=0,fr0=0; uint32_t ha=2166136261u,hv=2166136261u;
  for(int f=1;f<=sel.frames;f++){
    clear_gamepak_stickybits();
    u32 c0=esp_cpu_get_cycle_count(); if(sel.magic&2)skip_next_frame=1; if(sel.mode==0||xt_give_up) execute_arm(execute_cycles); else execute_arm_translate(execute_cycles);
    c0=esp_cpu_get_cycle_count()-c0; if(f>20)tot+=c0/64; int n=sound_read_samples(au,2048); ha=fnv(ha,au,n*4);
    uint32_t h=fnv(2166136261u,fb,240*160*2); hv=fnv(hv,&h,4);
    if(sel.saveload==f){gba_save_state(st);printf("SAVE/LOAD %d\n",gba_load_state(st));}
    if(f<=3||f%20==0||f==sel.frames)
      printf("F%d fb %08x fbcum %08x au %08x iw %08x ew %08x vr %08x r12 %08x r7 %08x r0 %08x pc %08x giveup %d\n",f,(unsigned)h,(unsigned)hv,(unsigned)ha,
       (unsigned)fnv(1,iwram+0x8000,0x8000),(unsigned)fnv(1,ewram,0x40000),(unsigned)fnv(1,vram,0x18000),(unsigned)reg[12],(unsigned)reg[7],(unsigned)reg[0],(unsigned)reg[15],xt_give_up);
    vTaskDelay(1);
  }
  {u32*q=(u32*)(ewram+0x3fff0);printf("FAULTS %u us %u\n",(unsigned)gamepak_page_faults,(unsigned)gamepak_page_time);printf("GUEST t %u h %08x H30 %08x | CCOUNT/quadro %u\n",(unsigned)q[0],(unsigned)q[1],(unsigned)((u32*)(ewram+0x3fe00))[30],(unsigned)(sel.frames>20?tot/(sel.frames-20)*64:0));}
  if(sel.dump){printf("DUMP ");for(int i=0;i<240*160;i++)printf("%04x",fb[i]);printf("\n");}
  printf("END\n"); fflush(stdout); for(;;)vTaskDelay(1000);
}
