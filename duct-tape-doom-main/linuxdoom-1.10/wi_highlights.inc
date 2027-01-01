#include "hu_stuff.h"
#include "run_highlights.h"
#include <math.h>
extern patch_t *hu_font[HU_FONTSIZE];
static int cardIndex,cardAge;
int WI_HighlightIndex(void){return state==StatCount?cardIndex:-1;}
// Doom has no cyan ramp. Restrict the true-colour accent to drawn UI pixels.
static byte cardAccent[320*200];
static int cardCyan;
void HL_Color(unsigned *pixels){
    if(!cardCyan||gamestate!=GS_INTERMISSION||state!=StatCount||cardIndex<0||cardIndex>=hl_count)return;
    for(int i=0;i<320*200;i++)if(cardAccent[i]&&screens[0][i]==cardAccent[i])
        pixels[i]=cardAccent[i]==193?0xff67f5ffu:0xff23b3c9u;
}
static void cardDot(int x,int y,int c){
    if((unsigned)x<320&&(unsigned)y<200){
        int i=320*y+x;
        screens[0][i]=(byte)c;
        if(cardCyan)cardAccent[i]=(c==193||c==194)?(byte)c:0;
    }
}
static void cardLine(int x,int y,int width,int c){
    for(int i=0;i<width;i++)cardDot(x+i,y,c);
}
static int cardWidth(const char *s){
    int w=0;
    for(;*s;s++){int n=*s-HU_FONTSTART;w+=(unsigned)n<HU_FONTSIZE?SHORT(hu_font[n]->width):4;}
    return w;
}
// Draw a scaled Doom patch without changing the source column offsets.
static void cardPatch(patch_t *p,int x,int y,float scale,int flip,int ink){
    int width=SHORT(p->width);
    for(int i=0;i<(int)ceilf(width*scale);i++){
        int col=(int)(i/scale);if(col>=width)break;
        const byte *post=(const byte*)p+LONG(p->columnofs[flip?width-1-col:col]);
        int top=-1;
        while(post[0]!=255){
            top=post[0]<=top?top+post[0]:post[0];
            int start=(int)(top*scale),end=(int)((top+post[1])*scale);
            for(int j=start;j<end;j++){
                int k=(int)((j-start)/scale);if(k>=post[1])k=post[1]-1;
                if(k<0)continue;
                int color=post[3+k];
                if(ink>=0){
                    if(!color||color==191||!ink)color=0;
                    else if(color>=184&&color<=190)color=ink==4?89:ink+1;
                    else color=ink;
                }
                cardDot(x+i,y+j,color);
            }
            post+=post[1]+4;
        }
    }
}
static void cardText(int y,const char *s,int ink,float scale){
    int width=cardWidth(s);if(width*scale>300)scale=300.f/width;
    for(int pass=1;pass>=0;--pass){
        float x=160-width*scale*.5f+pass;
        for(const char *p=s;*p;p++){
            int n=*p-HU_FONTSTART;
            if((unsigned)n>=HU_FONTSIZE){x+=4*scale;continue;}
            cardPatch(hu_font[n],(int)x,y+pass,scale,0,pass?0:ink);
            x+=SHORT(hu_font[n]->width)*scale;
        }
    }
}
static void cardActor(int type,int x,int span,int age,int death,int attack){
    if(age<0||(unsigned)type>=NUMMOBJTYPES)return;
    mobjinfo_t *info=&mobjinfo[type];
    int st=info->spawnstate,elapsed=age;
    if(death&&age>29&&info->deathstate){st=info->deathstate;elapsed-=30;}
    else if(attack&&age>=16&&age<52&&info->missilestate){st=info->missilestate;elapsed-=16;}
    for(int i=0;i<48&&st>0&&st<NUMSTATES;i++){
        int duration=states[st].tics,next=states[st].nextstate;
        if(duration<0||elapsed<duration||!next||next>=NUMSTATES)break;
        elapsed-=duration;st=next;
    }
    if(st<=0||st>=NUMSTATES)return;
    int sp=states[st].sprite,f=states[st].frame&FF_FRAMEMASK;
    if((unsigned)sp>=NUMSPRITES||f>=sprites[sp].numframes)return;
    float angle=.55f*sinf(age*.055f-.8f);
    if(HL_Model&&HL_Model(sp,f,angle,x,124,span))return;
    spriteframe_t *sf=&sprites[sp].spriteframes[f];
    int rot=sf->rotate?(angle>.39f?1:angle<-.39f?7:0):0;
    if(sf->lump[rot]<0)return;
    patch_t *p=W_CacheLumpNum(firstspritelump+sf->lump[rot],PU_CACHE);
    int w=SHORT(p->width),h=SHORT(p->height);if(w<=0||h<=0)return;
    float scale=fminf(2.f,fminf(span/(float)w,78.f/h));
    cardPatch(p,x-(int)(scale*w*.5f),124-(int)(scale*h),scale,sf->flip[rot],-1);
}
static void cardDraw(void){
    const hl_card_t *c=&hl_cards[cardIndex];
    int accent=c->tone==1?176:c->tone==2?193:160;
    const byte *dark=W_CacheLumpName("COLORMAP",PU_CACHE);
    cardCyan=c->tone==2;
    if(cardCyan)memset(cardAccent,0,sizeof cardAccent);
    WI_slamBackground();
    for(int y=0;y<200;y++)for(int x=0;x<320;x++){
        int i=y*320+x;
        int beam=y>=36&&y<=125&&abs(x-160)<(y+48)*c->count/3;
        screens[0][i]=dark[(beam?23:28)*256+screens[0][i]];
    }
    for(int n=0;n<36;n++){
        int x=28+(n*97)%266,y=126-(n*53+cardAge*(1+n%2)/2)%84;
        cardDot(x,y,n%5?105:accent);
    }
    cardLine(12,13,70,accent);cardLine(238,13,70,accent);
    cardText(9,HL_Loaded()?"SINCE LAST LOAD":"RUN HIGHLIGHTS",4,1);
    cardText(23+(cardAge<6?6-cardAge:0),c->title,accent,1.45f);
    for(int i=0;i<c->count;i++){
        int dx=c->count==3?88:100,x=160+(2*i-c->count+1)*dx/2;
        for(int j=-5;j<=5;j++){
            int w=38-j*j;cardLine(x-w,124+j,2*w,j==5?accent:0);
        }
        cardActor(c->types[i],x,c->count==1?130:82,cardAge-i*6,c->death,c->tone==1);
    }
    cardLine(24,138,272,accent);
    if(cardAge>=5)cardText(148,c->line,4,1.f);
    for(int i=0;i<hl_count;i++)for(int j=0;j<3;j++)
        cardLine(160+(2*i-hl_count+1)*9-6,166+j,12,i==cardIndex?accent:104);
    cardText(182,"FIRE OR USE TO SKIP",92,1);
    V_MarkRect(0,0,320,200);
}
