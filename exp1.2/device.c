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
/* SGPU 3.49 GET_GEM_CREATE_INFO returns the actual TTM flags. */
static int verify_wc(int fd, uint32_t handle)
{
 struct drm_amdgpu_gem_create_in actual={0};
 struct drm_amdgpu_gem_op op={.handle=handle,.op=AMDGPU_GEM_OP_GET_GEM_CREATE_INFO,
                               .value=(uintptr_t)&actual};
 CHECK(drmIoctl(fd,DRM_IOCTL_AMDGPU_GEM_OP,&op));
 printf("BO domains=%#llx flags=%#llx size=%llu\n",actual.domains,actual.domain_flags,actual.bo_size);
 NEED(actual.domains==AMDGPU_GEM_DOMAIN_GTT);
 NEED(actual.domain_flags & AMDGPU_GEM_CREATE_CPU_GTT_USWC);
 NEED(actual.bo_size==4096);
 return 0;
}

/* Mesa 26.1 sid.h and ac_emit_cp_copy_data. One GFX ME packet, no
 * register writes, followed by a type-3 NOP filling a 256 byte IB. */
static int visibility(amdgpu_device_handle dev, amdgpu_context_handle ctx,
                      amdgpu_bo_handle bo, uint64_t addr, volatile uint32_t *p)
{
 NEED(addr && !(addr & 4095) && addr < (1ULL<<48));
 const uint64_t src=addr+512, dst=addr+1024;
 const uint32_t pattern=0xa53719ce;
 p[0]=0xc0044000;
 p[1]=1u | (5u<<8) | (1u<<20); /* memory to memory, WR_CONFIRM */
 p[2]=src; p[3]=src>>32; p[4]=dst; p[5]=dst>>32;
 p[6]=0xc0381000;
 for(unsigned i=7;i<64;i++) p[i]=0;
 p[128]=pattern;
 p[256]=~pattern;
 amdgpu_bo_list_handle list;
 CHECK(amdgpu_bo_list_create(dev,1,&bo,NULL,&list));
 struct amdgpu_cs_ib_info ib={.ib_mc_address=addr,.size=64};
 struct amdgpu_cs_request req={.ip_type=AMDGPU_HW_IP_GFX,.resources=list,
                               .number_of_ibs=1,.ibs=&ib};
 puts("GFX ring 0 single-thread COPY_DATA 4 bytes, 2s fence timeout");
 __asm__ volatile("dsb sy" ::: "memory");
 CHECK(amdgpu_cs_submit(ctx,0,&req,1));
 struct amdgpu_cs_fence f={.context=ctx,.ip_type=AMDGPU_HW_IP_GFX,.fence=req.seq_no};
 uint32_t expired=0;
 CHECK(amdgpu_cs_query_fence_status(&f,2000000000ULL,0,&expired));
 NEED(expired==1);
 __asm__ volatile("dmb osh" ::: "memory");
 printf("fence complete dst=%#x expected=%#x\n",p[256],pattern);
 for(unsigned i=64;i<1024;i++){
  uint32_t expected=(i==128 || i==256)?pattern:0x33333333;
  if(p[i]!=expected){fprintf(stderr,"FAIL word %u read=%#x expected=%#x\n",i,p[i],expected);return 1;}
 }
 CHECK(amdgpu_bo_list_destroy(list));
 puts("PASS GFX COPY_DATA fence and guarded readback");
 return 0;
}

int main(int argc,char **argv)
{
 setbuf(stdout,NULL);
 if(argc!=3 || (strcmp(argv[1],"info") && strcmp(argv[1],"buffers") && strcmp(argv[1],"eligible"))) return 2;
 int info=strcmp(argv[1],"buffers")!=0;
 int fd=open(argv[2],(info?O_RDONLY:O_RDWR)|O_CLOEXEC);
 unsigned failures=0;
 #define GATE(x) do { if(!(x)){printf("INELIGIBLE %s\n",#x);failures++;} } while(0)
 #define READ(x) do { errno=0; int result=(x); if(result){printf("QUERY %s rc=%d errno=%d %s\n",#x,result,errno,strerror(errno));failures++;} } while(0)
 NEED(fd>=0);
 drmVersionPtr v=drmGetVersion(fd);
 NEED(v && v->name);
 printf("node=%s name=%s drm=%d.%d.%d\n",argv[2],v->name,v->version_major,v->version_minor,v->version_patchlevel);
 NEED(!strcmp(v->name,"amdgpu") || !strcmp(v->name,"sgpu"));
 struct drm_amdgpu_info_device d={0};
 READ(query(fd,AMDGPU_INFO_DEV_INFO,0,&d,sizeof d));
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

 struct drm_amdgpu_info_hw_ip ip[3]={0};
 for(unsigned i=0;i<3;i++){
  int r=query(fd,AMDGPU_INFO_HW_IP_INFO,i,&ip[i],sizeof ip[i]);
  if(i<2) GATE(r==0);
  printf("HW_IP %u result=%d %s version=%u.%u rings=%#x align=%u/%u\n",i,r,r?strerror(errno):"",ip[i].hw_ip_version_major,ip[i].hw_ip_version_minor,ip[i].available_rings,ip[i].ib_start_alignment,ip[i].ib_size_alignment);
 }
 struct drm_amdgpu_info_vram_gtt legacy={0};
 int r=query(fd,AMDGPU_INFO_VRAM_GTT,0,&legacy,sizeof legacy);
 printf("VRAM_GTT diagnostic result=%d vram=%llu gtt=%llu\n",r,legacy.vram_size,legacy.gtt_size);
 struct drm_amdgpu_memory_info mem={0};
 READ(query(fd,AMDGPU_INFO_MEMORY,0,&mem,sizeof mem));
 printf("MEMORY vram=%llu gtt=%llu usable=%llu max=%llu\n",mem.vram.total_heap_size,mem.gtt.total_heap_size,mem.gtt.usable_heap_size,mem.gtt.max_allocation);
 uint32_t accel=0;
 READ(query(fd,AMDGPU_INFO_ACCEL_WORKING,0,&accel,sizeof accel));
 printf("ACCEL_WORKING=%u\n",accel);
 GATE(accel!=0);
 struct drm_amdgpu_info mm={.query=AMDGPU_INFO_READ_MMR_REG,.return_size=4};
 uint32_t gb=0;
 mm.return_pointer=(uintptr_t)&gb;
 mm.read_mmr_reg.dword_offset=0x263e;
 mm.read_mmr_reg.instance=~0u;
 mm.read_mmr_reg.count=1;
 READ(drmIoctl(fd,DRM_IOCTL_AMDGPU_INFO,&mm));
 printf("GB_ADDR_CONFIG=%#x\n",gb);
 uint64_t cap=0;
 READ(drmGetCap(fd,DRM_CAP_SYNCOBJ,&cap));
 printf("syncobj=%"PRIu64"\n",cap);
 GATE(cap==1);
 cap=0;
 READ(drmGetCap(fd,DRM_CAP_SYNCOBJ_TIMELINE,&cap));
 printf("timeline=%"PRIu64"\n",cap);
 GATE(cap==1);
 const unsigned types[]={AMDGPU_INFO_FW_GFX_ME,AMDGPU_INFO_FW_GFX_MEC,AMDGPU_INFO_FW_GFX_PFP};
 for(unsigned i=0;i<3;i++){
  struct drm_amdgpu_info_firmware fw={0};
  struct drm_amdgpu_info req={.query=AMDGPU_INFO_FW_VERSION,.return_pointer=(uintptr_t)&fw,
                              .return_size=sizeof fw,.query_fw.fw_type=types[i]};
  READ(drmIoctl(fd,DRM_IOCTL_AMDGPU_INFO,&req));
  printf("FW type=%u version=%#x feature=%#x\n",types[i],fw.ver,fw.feature);
 }
 puts("INFO queries complete");
 GATE(!strcmp(argv[2],"/dev/dri/renderD128"));
 GATE(v->version_major==3);
 GATE(v->version_minor==49);
 GATE(v->version_patchlevel==0);
 GATE(d.family==147);
 GATE(d.device_id==0x73a0);
 GATE(d.chip_rev==0x02300100);
 GATE(d.external_rev==d.chip_rev);
 GATE(gb==0x142);
 GATE(d.num_shader_engines==1);
 GATE(d.num_shader_arrays_per_engine==1);
 GATE(d.cu_active_number==4);
 GATE(active==15);
 GATE(d.num_rb_pipes==1);
 GATE(d.enabled_rb_pipes_mask==1);
 GATE(d.num_tcc_blocks==1);
 GATE(ip[0].hw_ip_version_major==10);
 GATE(ip[0].hw_ip_version_minor==0);
 GATE(ip[0].available_rings==15);
 GATE(ip[1].hw_ip_version_major==10);
 GATE(ip[1].hw_ip_version_minor==0);
 GATE(ip[1].available_rings==7);
 GATE(!ip[2].available_rings);
 GATE(ip[0].ib_start_alignment && 4096%ip[0].ib_start_alignment==0);
 GATE(ip[0].ib_size_alignment && 256%ip[0].ib_size_alignment==0);
 GATE(sysconf(_SC_PAGESIZE)==4096);
 GATE(mem.vram.total_heap_size==0);
 GATE(mem.gtt.total_heap_size>0);
 GATE(mem.gtt.usable_heap_size<=mem.gtt.total_heap_size);
 GATE(mem.gtt.max_allocation<=mem.gtt.usable_heap_size);
 GATE(mem.gtt.max_allocation>=4096);
 printf("num_rb_pipes=%u\n",d.num_rb_pipes);
 printf("SGPU NON_IOCOHERENT=%u policy=GTT USWC required, no cached fallback\n",
        !!(d.ids_flags & 8));
 GATE(d.ids_flags==0xc);
 drmFreeVersion(v);
 printf("ELIGIBILITY failures=%u\n",failures);
 if(info){close(fd);return failures && !strcmp(argv[1],"eligible");}
 if(failures)return 1;
 amdgpu_device_handle dev;
 uint32_t major,minor;
 CHECK(amdgpu_device_initialize(fd,&major,&minor,&dev));
 {
  uint32_t sync;
  CHECK(drmSyncobjCreate(fd,0,&sync));
  CHECK(drmSyncobjSignal(fd,&sync,1));
  CHECK(drmSyncobjWait(fd,&sync,1,0,0,NULL));
  CHECK(drmSyncobjDestroy(fd,sync));
  amdgpu_context_handle ctx;
  CHECK(amdgpu_cs_ctx_create(dev,&ctx));
  uint64_t size=sysconf(_SC_PAGESIZE),addr;
  struct amdgpu_bo_alloc_request a={.alloc_size=size,.phys_alignment=size,.preferred_heap=AMDGPU_GEM_DOMAIN_GTT,.flags=AMDGPU_GEM_CREATE_CPU_GTT_USWC};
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
  CHECK(verify_wc(fd,kms));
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
  CHECK(verify_wc(other,handle));
  union drm_amdgpu_gem_mmap m={.in.handle=handle};
  CHECK(drmIoctl(other,DRM_IOCTL_AMDGPU_GEM_MMAP,&m));
  void *q=mmap(NULL,size,PROT_READ|PROT_WRITE,MAP_SHARED,other,m.out.addr_ptr);
  NEED(q!=MAP_FAILED);
  __asm__ volatile("dsb sy" ::: "memory");
  for(unsigned i=0;i<size;i++) NEED(((volatile unsigned char*)q)[i]==0xa5);
  memset(q,0x33,size);
  __asm__ volatile("dsb sy" ::: "memory");
  for(unsigned i=0;i<size;i++) NEED(((volatile unsigned char*)p)[i]==0x33);
  munmap(q,size);close(other);close(prime);
  CHECK(visibility(dev,ctx,bo,addr,p));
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
