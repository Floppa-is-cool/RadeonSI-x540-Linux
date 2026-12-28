// SPDX-License-Identifier: MIT
#include <amdgpu.h>
#include <amdgpu_drm.h>
#include <xf86drm.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define CHECK(expr) do { printf("BEGIN %s\n",#expr); errno=0; int rc=(expr); if(rc){ \
 fprintf(stderr,"FAIL %s returned %d (%s)\n",#expr,rc,strerror(errno?errno:abs(rc)));return 1;} \
 printf("OK %s\n",#expr); } while(0)
#define NEED(expr) do { if(!(expr)){fprintf(stderr,"FAIL %s (last errno=%d %s)\n",#expr,errno,strerror(errno));return 1;} } while(0)
static int query(int fd, unsigned q, unsigned ip, void *out, unsigned size)
{
 struct drm_amdgpu_info req = {.return_pointer=(uintptr_t)out,.return_size=size,.query=q};
 req.query_hw_ip.type=ip;
 return drmIoctl(fd,DRM_IOCTL_AMDGPU_INFO,&req);
}
int main(int argc,char **argv)
{
 setbuf(stdout,NULL);
 if(argc!=3 || (strcmp(argv[1],"info") && strcmp(argv[1],"buffers"))) return 2;
 int fd=open(argv[2],O_RDWR|O_CLOEXEC);
 NEED(fd>=0);
 drmVersionPtr v=drmGetVersion(fd);
 NEED(v && v->name);
 printf("node=%s name=%s drm=%d.%d.%d\n",argv[2],v->name,v->version_major,v->version_minor,v->version_patchlevel);
 NEED(!strcmp(v->name,"amdgpu") || !strcmp(v->name,"sgpu"));
 struct drm_amdgpu_info_device d={0};
 CHECK(query(fd,AMDGPU_INFO_DEV_INFO,0,&d,sizeof d));
 printf("family=%u id=%#x chip=%#x ext=%#x flags=%#llx SE=%u SA=%u CU=%u RB=%x TCC=%u VA=%#llx..%#llx high=%#llx..%#llx\n",
 d.family,d.device_id,d.chip_rev,d.external_rev,d.ids_flags,d.num_shader_engines,d.num_shader_arrays_per_engine,d.cu_active_number,d.enabled_rb_pipes_mask,d.num_tcc_blocks,d.virtual_address_offset,d.virtual_address_max,d.high_va_offset,d.high_va_max);
 unsigned active=0;
 for(unsigned i=0;i<4;i++){
  printf("CU[%u]",i);
  for(unsigned j=0;j<4;j++){
   printf(" %x",d.cu_bitmap[i][j]);
   if(i<d.num_shader_engines && j<d.num_shader_arrays_per_engine)active|=d.cu_bitmap[i][j];
  }
  puts("");
 }
 NEED(d.family==147 && d.device_id==0x73a0);
 struct drm_amdgpu_info_hw_ip ip[3]={0};
 for(unsigned i=0;i<3;i++){
  int r=query(fd,AMDGPU_INFO_HW_IP_INFO,i,&ip[i],sizeof ip[i]);
  printf("HW_IP %u result=%d %s version=%u.%u rings=%#x align=%u/%u\n",i,r,r?strerror(errno):"",ip[i].hw_ip_version_major,ip[i].hw_ip_version_minor,ip[i].available_rings,ip[i].ib_start_alignment,ip[i].ib_size_alignment);
 }
 struct drm_amdgpu_info_vram_gtt legacy={0};
 int r=query(fd,AMDGPU_INFO_VRAM_GTT,0,&legacy,sizeof legacy);
 printf("VRAM_GTT diagnostic result=%d vram=%llu gtt=%llu\n",r,legacy.vram_size,legacy.gtt_size);
 struct drm_amdgpu_memory_info mem={0};
 CHECK(query(fd,AMDGPU_INFO_MEMORY,0,&mem,sizeof mem));
 printf("MEMORY vram=%llu gtt=%llu usable=%llu max=%llu\n",mem.vram.total_heap_size,mem.gtt.total_heap_size,mem.gtt.usable_heap_size,mem.gtt.max_allocation);
 uint32_t accel=0;
 CHECK(query(fd,AMDGPU_INFO_ACCEL_WORKING,0,&accel,sizeof accel));
 NEED(accel);
 struct drm_amdgpu_info mm={.query=AMDGPU_INFO_READ_MMR_REG,.return_size=4};
 uint32_t gb=0;
 mm.return_pointer=(uintptr_t)&gb;
 mm.read_mmr_reg.dword_offset=0x263e;
 mm.read_mmr_reg.instance=~0u;
 mm.read_mmr_reg.count=1;
 CHECK(drmIoctl(fd,DRM_IOCTL_AMDGPU_INFO,&mm));
 printf("GB_ADDR_CONFIG=%#x\n",gb);
 uint64_t cap=0;
 CHECK(drmGetCap(fd,DRM_CAP_SYNCOBJ,&cap));
 NEED(cap);
 cap=0;
 printf("timeline query=%d ",drmGetCap(fd,DRM_CAP_SYNCOBJ_TIMELINE,&cap));
 printf("value=%"PRIu64"\n",cap);
 NEED(v->version_major==3 && v->version_minor==49);
 NEED((d.chip_rev>>16)==0x0230 && d.external_rev==d.chip_rev);
 NEED(gb==0x142);
 NEED(ip[0].hw_ip_version_major==10 && !ip[0].hw_ip_version_minor && ip[0].available_rings);
 NEED(!(d.ids_flags & 8) && active && d.num_shader_engines<=4 && d.num_shader_arrays_per_engine<=2 && d.enabled_rb_pipes_mask && mem.gtt.total_heap_size);
 drmFreeVersion(v);
 amdgpu_device_handle dev;
 uint32_t major,minor,fw,feature;
 CHECK(amdgpu_device_initialize(fd,&major,&minor,&dev));
 #define FW(t) do { CHECK(amdgpu_query_firmware_version(dev,t,0,0,&fw,&feature)); printf(#t " version=%#x feature=%#x\n",fw,feature); } while(0)
 FW(AMDGPU_INFO_FW_GFX_ME);
 FW(AMDGPU_INFO_FW_GFX_MEC);
 FW(AMDGPU_INFO_FW_GFX_PFP);
 if(!strcmp(argv[1],"buffers")){
  uint32_t sync;
  CHECK(drmSyncobjCreate(fd,0,&sync));
  CHECK(drmSyncobjSignal(fd,&sync,1));
  CHECK(drmSyncobjWait(fd,&sync,1,0,0,NULL));
  CHECK(drmSyncobjDestroy(fd,sync));
  amdgpu_context_handle ctx;
  CHECK(amdgpu_cs_ctx_create(dev,&ctx));
  uint64_t size=sysconf(_SC_PAGESIZE),addr;
  struct amdgpu_bo_alloc_request a={.alloc_size=size,.phys_alignment=size,.preferred_heap=AMDGPU_GEM_DOMAIN_GTT};
  amdgpu_bo_handle bo;
  amdgpu_va_handle va;
  CHECK(amdgpu_bo_alloc(dev,&a,&bo));
  CHECK(amdgpu_va_range_alloc(dev,amdgpu_gpu_va_range_general,size,size,0,&addr,&va,0));
  CHECK(amdgpu_bo_va_op(bo,0,size,addr,AMDGPU_VM_PAGE_READABLE|AMDGPU_VM_PAGE_WRITEABLE,AMDGPU_VA_OP_MAP));
  CHECK(amdgpu_bo_va_op(bo,0,size,addr,0,AMDGPU_VA_OP_UNMAP));
  /* Reproduce Mesa 26.1 ac_drm_bo_va_op_raw, including its IOWR
   * direction and zeroed timeline tail, on the same live BO. */
  uint32_t kms;
  CHECK(amdgpu_bo_export(bo,amdgpu_bo_handle_type_kms,&kms));
  struct { struct drm_amdgpu_gem_va base; uint64_t tail[3]; } mesa_va={
   .base={.handle=kms,.operation=AMDGPU_VA_OP_MAP,.va_address=addr,.map_size=size,
    .flags=AMDGPU_VM_PAGE_READABLE|AMDGPU_VM_PAGE_WRITEABLE|AMDGPU_VM_PAGE_EXECUTABLE}};
  _Static_assert(sizeof mesa_va==64,"build probe against libdrm 2.4.124");
  CHECK(drmCommandWriteRead(fd,DRM_AMDGPU_GEM_VA,&mesa_va,sizeof mesa_va));
  void *p=NULL;
  CHECK(amdgpu_bo_cpu_map(bo,&p));
  memset(p,0xa5,size);
  uint32_t prime,handle;
  CHECK(amdgpu_bo_export(bo,amdgpu_bo_handle_type_dma_buf_fd,&prime));
  int other=open(argv[2],O_RDWR|O_CLOEXEC);
  NEED(other>=0);
  CHECK(drmPrimeFDToHandle(other,prime,&handle));
  union drm_amdgpu_gem_mmap m={.in.handle=handle};
  CHECK(drmIoctl(other,DRM_IOCTL_AMDGPU_GEM_MMAP,&m));
  void *q=mmap(NULL,size,PROT_READ|PROT_WRITE,MAP_SHARED,other,m.out.addr_ptr);
  NEED(q!=MAP_FAILED);
  NEED(!memcmp(p,q,size));
  memset(q,0x33,size);
  NEED(*(volatile unsigned char*)p==0x33 && !memcmp(p,q,size));
  munmap(q,size);close(other);close(prime);
  CHECK(amdgpu_bo_cpu_unmap(bo));
  CHECK(amdgpu_bo_va_op(bo,0,size,addr,0,AMDGPU_VA_OP_UNMAP));
  CHECK(amdgpu_va_range_free(va));
  CHECK(amdgpu_bo_free(bo));
  CHECK(amdgpu_cs_ctx_free(ctx));
 }
 CHECK(amdgpu_device_deinitialize(dev));
 close(fd);
 return 0;
}
