// SPDX-License-Identifier: MIT
#include <stdio.h>
#include <stddef.h>
#include <amdgpu_drm.h>
#define VAL(x) printf("%s %lx\n",#x,(unsigned long)(x))
#define FIELD(x) VAL(offsetof(struct drm_amdgpu_info_device,x))
int main(void){
 VAL(DRM_IOCTL_AMDGPU_INFO);
 VAL(DRM_IOCTL_AMDGPU_CTX);
 VAL(DRM_IOCTL_AMDGPU_GEM_CREATE);
 VAL(DRM_IOCTL_AMDGPU_GEM_MMAP);
 VAL(DRM_IOCTL_AMDGPU_GEM_VA);
 VAL(DRM_IOCTL_AMDGPU_CS);
 VAL(DRM_IOCTL_AMDGPU_BO_LIST);
 VAL(DRM_IOCTL_AMDGPU_GEM_METADATA);
 VAL(DRM_IOCTL_AMDGPU_GEM_WAIT_IDLE);
 VAL(DRM_IOCTL_AMDGPU_WAIT_CS);
 VAL(AMDGPU_INFO_HW_IP_INFO);
 VAL(AMDGPU_INFO_FW_VERSION);
 VAL(AMDGPU_INFO_DEV_INFO);
 VAL(AMDGPU_INFO_MEMORY);
 VAL(AMDGPU_INFO_ACCEL_WORKING);
 VAL(AMDGPU_INFO_READ_MMR_REG);
 VAL(AMDGPU_INFO_VRAM_GTT);
 VAL(AMDGPU_CHUNK_ID_IB);
 VAL(AMDGPU_CHUNK_ID_FENCE);
 VAL(AMDGPU_CHUNK_ID_BO_HANDLES);
 VAL(AMDGPU_CHUNK_ID_SYNCOBJ_IN);
 VAL(AMDGPU_CHUNK_ID_SYNCOBJ_OUT);
 VAL(AMDGPU_CHUNK_ID_SYNCOBJ_TIMELINE_WAIT);
 VAL(AMDGPU_CHUNK_ID_SYNCOBJ_TIMELINE_SIGNAL);
 VAL(sizeof(struct drm_amdgpu_info_hw_ip));
 VAL(sizeof(struct drm_amdgpu_memory_info));
 VAL(sizeof(struct drm_amdgpu_cs_chunk_ib));
 FIELD(family);FIELD(cu_bitmap);FIELD(ids_flags);FIELD(virtual_address_offset);
 FIELD(high_va_max);FIELD(num_tcc_blocks);FIELD(tcc_disabled_mask);
 VAL(sizeof(struct drm_amdgpu_info_device));
}
