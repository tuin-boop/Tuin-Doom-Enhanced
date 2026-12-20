#ifndef DOOM_BLOOD_TRANSLATION_H
#define DOOM_BLOOD_TRANSLATION_H
#include <string.h>
/* Blood tags are not player-uniform translations: recolour the red ramp too.
   Shared by the software column renderer and native blood textures. */
static const unsigned char *DoomBloodTranslation(const unsigned char *palette,int tint) {
    static unsigned char previous[768],tables[2][256];
    static int ready;
    if(!ready||memcmp(previous,palette,768)) {
        int kind,i,j,c;memcpy(previous,palette,768);ready=1;
        for(kind=0;kind<2;++kind)for(i=0;i<256;++i){
            const float blue[3]={.1f,.1f,1.f},green[3]={.16f,1.f,.29f};
            const float *colour=kind?green:blue;float best=1e30f;
            int match=0,intensity=palette[i*3];
            if(palette[i*3+1]>intensity)intensity=palette[i*3+1];
            if(palette[i*3+2]>intensity)intensity=palette[i*3+2];
            for(j=0;j<256;++j){float distance=0;
                for(c=0;c<3;++c){float delta=palette[j*3+c]-intensity*colour[c];distance+=delta*delta;}
                if(distance<best){best=distance;match=j;}
            }
            tables[kind][i]=(unsigned char)match;
        }
    }
    return tables[tint>=2?1:0];
}
#endif
