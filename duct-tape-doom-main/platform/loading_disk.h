#pragma once
#include <stdint.h>

// Both the SDL picker and 640x400 loading panel use ARGB pixels.
static void drawLoadDisk(uint32_t *dst,int width,int height,int scale,
                         const unsigned char *data,unsigned size,const unsigned char *pal){
    if(!data||!pal||size<8)return;
    int w=data[0]+256*data[1],h=data[2]+256*data[3];
    if(!w||!h||w>64||h>64||size<8u+4u*w)return;
    // Bound the footprint even when a replacement patch uses more pixels.
    int longest=w>h?w:h;
    int dw=longest<=16?w:(w*16+longest/2)/longest;
    int dh=longest<=16?h:(h*16+longest/2)/longest;
    for(int col=0;col<dw;col++){
        int x=(2*col+1)*w/(2*dw);
        const unsigned char *p=data+8+4*x;
        unsigned at=p[0]|(p[1]<<8)|(p[2]<<16)|((unsigned)p[3]<<24);
        while(at<size&&data[at]!=255){
            if(size-at<4||size-at<4u+data[at+1])return;
            for(int row=0;row<dh;row++){
                int j=(2*row+1)*h/(2*dh)-data[at];
                if(j<0||j>=data[at+1])continue;
                const unsigned char *rgb=pal+3*data[at+3+j];
                int dx=width-(dw-col)*scale,dy=height-(dh-row)*scale;
                for(int v=0;v<scale;v++)for(int u=0;u<scale;u++)
                    dst[(dy+v)*width+dx+u]=0xff000000u|(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
            }
            at+=4+data[at+1];
        }
    }
}
