// SPDX-License-Identifier: MIT
// Synthetic read-only ARM64 exercise of the packaged info probe.
#include <amdgpu_drm.h>
#include <xf86drm.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int open(const char *path,int flags,...)
{
 if(strcmp(path,"/dev/dri/renderD128") || (flags&O_ACCMODE)!=O_RDONLY)abort();
 return dup(0);
}
drmVersionPtr drmGetVersion(int fd)
{
 static drmVersion version={.version_major=3,.version_minor=49,.name="amdgpu"};
 return &version;
}
void drmFreeVersion(drmVersionPtr v){}
int drmGetCap(int fd,uint64_t q,uint64_t *v){*v=1;return 0;}
int drmIoctl(int fd,unsigned long cmd,void *arg)
{
 if(cmd!=DRM_IOCTL_AMDGPU_INFO)abort();
 struct drm_amdgpu_info *req=arg;
 void *out=(void*)(uintptr_t)req->return_pointer;
 int bad=getenv("BAD")!=NULL;
 switch(req->query){
 case AMDGPU_INFO_DEV_INFO:
  *(struct drm_amdgpu_info_device*)out=(struct drm_amdgpu_info_device){
   .device_id=0x73a0,.chip_rev=0x02300100,.external_rev=0x02300100,.family=147,
   .num_shader_engines=1,.num_shader_arrays_per_engine=1,.ids_flags=bad?4:12,
   .cu_bitmap={{15}},.cu_active_number=4,.num_rb_pipes=1,.enabled_rb_pipes_mask=1,.num_tcc_blocks=bad?2:1};
  break;
 case AMDGPU_INFO_HW_IP_INFO:
  *(struct drm_amdgpu_info_hw_ip*)out=(struct drm_amdgpu_info_hw_ip){
   .available_rings=(unsigned[]){15,7,0}[req->query_hw_ip.type],
   .hw_ip_version_major=10,.ib_start_alignment=32,.ib_size_alignment=32};
  break;
 case AMDGPU_INFO_MEMORY:{
  struct drm_amdgpu_memory_info *m=out;
  m->gtt.total_heap_size=7533277184ULL;
  m->gtt.usable_heap_size=7531012096ULL;
  m->gtt.max_allocation=5648259072ULL;
  break;
 }
 case AMDGPU_INFO_ACCEL_WORKING: *(unsigned*)out=!bad;break;
 case AMDGPU_INFO_READ_MMR_REG: *(unsigned*)out=0x142;break;
 case AMDGPU_INFO_FW_VERSION: case AMDGPU_INFO_VRAM_GTT:break;
 default:abort();
 }
 return 0;
}
