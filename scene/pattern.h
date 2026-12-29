// SPDX-License-Identifier: MIT
#pragma once
#include <stdlib.h>
enum { N=64, POSES=4 };
static const int angles[POSES][2]={{5,0},{4,3},{3,4},{0,5}};
// Projected bounds and seam at the pixel centers in tenths of a pixel.
static unsigned reference(int frame,int x,int y)
{
    int c=angles[frame][0],s=angles[frame][1];
    int u=10*x+5-320;
    if(y>=18 && y<54 && abs(u)<36*(c+s))
        return u<36*(s-c) ? 0x00ffff : 0xff0000;
    return 0x0000ff;
}
