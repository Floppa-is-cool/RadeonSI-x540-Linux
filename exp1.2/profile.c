// SPDX-License-Identifier: MIT
/* Link against the actual ARM64 Mesa objects, wrapping just device queries. */
#include "ac_gpu_info.h"
#include "ac_linux_drm.h"
#include "ac_surface.h"
#include "ac_cmdbuf.h"
#include "sid.h"
#include "ac_xclipse_ctxinit.h"
#include "util/u_sync_provider.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int scenario;
static struct util_sync_provider provider;
struct util_sync_provider *__wrap_ac_drm_device_get_sync_provider(ac_drm_device *dev)
{
 provider.wait=(void*)1; /* presence only, never called */
 return &provider;
}
int __wrap_ac_drm_query_pci_bus_info(ac_drm_device *dev,struct radeon_info *info){return -1;}
int __wrap_ac_drm_query_gpu_info(ac_drm_device *dev,struct amdgpu_gpu_info *g)
{
 memset(g,0,sizeof *g);g->gb_addr_cfg=scenario==1?0:0x142;return 0;
}
int __wrap_ac_drm_query_info(ac_drm_device *dev,unsigned q,unsigned n,void *out)
{
 if(q==AMDGPU_INFO_DEV_INFO){
  struct drm_amdgpu_info_device d={
   .chip_rev=scenario==12?0x02300101:scenario==13?0x02600200:scenario==14?0:0x02300100,.device_id=scenario==2?1:0x73a0,.family=scenario==3?144:147,
   .external_rev=scenario==12?0x02300101:scenario==14?0:scenario==15?0x02600200:scenario==16?0:0x02300100,
   .num_shader_engines=1,.num_shader_arrays_per_engine=1,.ids_flags=scenario==4?8:12,
   .cu_bitmap={{scenario==5?0:15}},.cu_active_number=4,.num_cu_per_sh=4,
   .num_rb_pipes=scenario==17?2:1,.enabled_rb_pipes_mask=1,.num_tcc_blocks=1,
   .gart_page_size=4096,.pte_fragment_size=65536,.gpu_counter_freq=24000,
   .virtual_address_alignment=4096,.num_hw_gfx_contexts=8};
  memcpy(out,&d,sizeof d);return 0;
 }
 if(q==AMDGPU_INFO_MEMORY){
  struct drm_amdgpu_memory_info *m=out;
  m->gtt.usable_heap_size=1ULL<<32;m->gtt.max_allocation=1ULL<<30;m->gtt.total_heap_size=scenario==6?0:1ULL<<32;return 0;
 }
 return -22;
}
int __wrap_ac_drm_query_hw_ip_count(ac_drm_device *dev,unsigned type,uint32_t *n){*n=1;return 0;}
int __wrap_ac_drm_query_hw_ip_info(ac_drm_device *dev,unsigned type,unsigned inst,struct drm_amdgpu_info_hw_ip *ip)
{
 if(type>1)return -22;
 ip->available_rings=type?7:15;ip->hw_ip_version_major=scenario==7?11:10;
 ip->ib_start_alignment=ip->ib_size_alignment=32;return 0;
}
int __wrap_ac_drm_query_firmware_version(ac_drm_device *dev,unsigned type,unsigned ip,unsigned idx,uint32_t *ver,uint32_t *feat)
{*ver=*feat=0;return scenario==8?-22:0;}
int __wrap_ac_drm_query_sw_info(ac_drm_device *dev,enum amdgpu_sw_info key,void *out){*(uint32_t*)out=0;return 0;}
int __wrap_ac_drm_query_video_caps_info(ac_drm_device *dev,unsigned type,unsigned size,void *out){return -22;}
int main(void)
{
 setbuf(stdout,NULL);
 for(scenario=0;scenario<18;scenario++){
  struct radeon_info info={.drm_major=3,.drm_minor=scenario==9?50:49,.is_virtio=scenario==10};
  setenv("X540_EXPERIMENTAL",scenario==11?"0":"1",1);
  int r=ac_query_gpu_info(-1,NULL,&info,false);
  if(scenario){
   if(r==AC_QUERY_GPU_INFO_SUCCESS)return 1;
   printf("rejected synthetic case %d\n",scenario);continue;
  }
  if(r!=AC_QUERY_GPU_INFO_SUCCESS || info.family!=CHIP_REMBRANDT || info.gfx_level!=GFX10_3 ||
     info.has_dedicated_vram || info.max_heap_size_kb!=4194304 || info.has_vm_always_valid ||
     info.num_cu!=4 || info.num_tile_pipes!=4)return 2;
  uint64_t align=0;
  struct ac_addrlib *lib=ac_addrlib_create(&info,&align);
  if(!lib || !align)return 3;
  printf("synthetic MGFX, Rembrandt GFX10.3, CU=%u, AddrLib max alignment=%llu\n",info.num_cu,(unsigned long long)align);
  ac_addrlib_destroy(lib);
  if(info.has_userptr || info.has_tmz_support || info.vram_size_kb || info.has_clear_state || info.has_kernelq_reg_shadowing)return 4;
  if(!ac_titan_run_split(SI_CONTEXT_REG_OFFSET,0,3) ||
     ac_titan_remap_dw(SI_SH_REG_OFFSET,0xc8)!=0x86 ||
     ac_titan_remap_dw(CIK_UCONFIG_REG_OFFSET,0x261)!=0x262)return 5;
  struct ac_pm4_state *pm=ac_pm4_create_sized(&info,false,4096,false);
  if(!pm)return 6;
  ac_pm4_set_reg(pm,SI_CONTEXT_REG_OFFSET+4*0x2d5,123);
  ac_pm4_set_reg(pm,SI_CONTEXT_REG_OFFSET+4*0x29b,456);
  ac_pm4_finalize(pm);
  if(pm->ndw!=6 || pm->pm4[1]!=0x2a6 || pm->pm4[2]!=123 ||
     pm->pm4[4]!=0x241 || pm->pm4[5]!=456)return 7;
  for(unsigned i=0;i<ARRAY_SIZE(ac_xclipse_ctx_init);i++)
   ac_pm4_set_reg(pm,ac_xclipse_ctx_init[i].reg,ac_xclipse_ctx_init[i].val);
  ac_pm4_finalize(pm);
  printf("PM4 remap verified, context defaults + test writes %u dwords, no submission\n",pm->ndw);
  ac_pm4_free_state(pm);
 }
 return 0;
}
