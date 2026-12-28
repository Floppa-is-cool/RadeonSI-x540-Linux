// SPDX-License-Identifier: MIT
// Synthetic inputs, real ARM64 Mesa code. No device file or kernel submission.
#include "ac_descriptors.h"
#include "ac_gpu_info.h"
#include "ac_surface.h"
#include "sid.h"
#include <stdio.h>
#include <string.h>

static int compare(struct radeon_info info, struct ac_texture_state state, int change)
{
    uint32_t candidate[8]={0}, reference[8]={0};
    ac_build_texture_descriptor(&info,&state,candidate);
    info.family_id=0; /* exercise the unmodified Mesa format selection */
    ac_build_texture_descriptor(&info,&state,reference);
    if(change){
        const unsigned mask=0x1ffu<<20;
        if((reference[1]&mask)!=(56u<<20))return 1;
        reference[1]=(reference[1]&~mask)|(42u<<20);
    }
    if(memcmp(candidate,reference,sizeof reference))return 1;
    printf("PASS ARM64 descriptor %ux%u format=%u samples=%u expected_change=%d words=8\n",
           (unsigned)state.width,(unsigned)state.height,(candidate[1]>>20)&511,
           (unsigned)state.num_samples,change);
    return 0;
}
int main(void)
{
    struct radeon_info gpu={.family_id=147,.pci_id=0x73a0,.family=CHIP_REMBRANDT,.gfx_level=GFX10_3};
    struct radeon_surf surface={0};
    struct ac_texture_state s={
        .surf=&surface,.format=PIPE_FORMAT_R8G8B8A8_UNORM,.img_format=PIPE_FORMAT_R8G8B8A8_UNORM,
        .width=64,.height=64,.type=V_008F1C_SQ_RSRC_IMG_2D,.num_levels=1,
        .swizzle={PIPE_SWIZZLE_X,PIPE_SWIZZLE_Y,PIPE_SWIZZLE_Z,PIPE_SWIZZLE_W}
    };
    if(compare(gpu,s,1))return 1;
    s.num_levels=7;
    s.num_samples=s.num_storage_samples=1;
    if(compare(gpu,s,1))return 2;
    s.width=s.height=256;
    s.num_levels=1;
    s.num_samples=s.num_storage_samples=0;
    if(compare(gpu,s,1))return 3;
    s.num_samples=s.num_storage_samples=1;
    s.num_levels=9;
    if(compare(gpu,s,1))return 7;
    s.num_levels=1;
    s.height=64;
    if(compare(gpu,s,0))return 8;
    s.width=s.height=128;
    if(compare(gpu,s,0))return 9;
    s.width=s.height=256;
    s.num_samples=s.num_storage_samples=4;
    if(compare(gpu,s,0))return 4;
    s.num_samples=s.num_storage_samples=1;
    gpu.pci_id=0;
    if(compare(gpu,s,0))return 5;
    gpu.pci_id=0x73a0;
    s.format=s.img_format=PIPE_FORMAT_R8_UNORM;
    if(compare(gpu,s,0))return 6;
    return 0;
}
