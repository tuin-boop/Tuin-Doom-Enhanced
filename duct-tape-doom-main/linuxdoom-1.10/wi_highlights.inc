#include <string.h>
#include "run_highlights.h"
#include <math.h>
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
// Draw a scaled Doom patch without changing the source column offsets.
static void cardPatch(patch_t *p,int x,int y,float scale,int flip){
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
                cardDot(x+i,y+j,post[3+k]);
            }
            post+=post[1]+4;
        }
    }
}
// Seven rows per glyph. Integer scaling keeps the counters in A, B and R open
// even when the intermission is displayed in a small window.
static const byte cardGlyphs[][7]={
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},{0,0,0,14,0,0,0},{14,17,1,2,4,0,4},
    {10,10,31,10,31,10,10},{17,1,2,4,8,16,17},{0,0,0,0,0,0,4},{0,4,4,0,4,4,0}
};
static int cardWidth(const char *s,int len){
    int w=0;
    for(int i=0;i<len;i++)w+=s[i]==' '?4:6;
    return w?w-1:0;
}
static void cardText(int y,const char *s,int len,int ink,int size,int bold){
    static const char keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-?#%.:";
    int width=cardWidth(s,len)*size+bold;
    int spacing=bold && width+len-1<=304;
    int left=160-(width+spacing*(len-1))/2;
    for(int shadow=1;shadow>=0;shadow--){
        int x=left;
        for(int i=0;i<len;i++){
            const char *key=strchr(keys,s[i]);
            if(key)for(int row=0;row<7;row++){
                int bits=cardGlyphs[key-keys][row];
                for(int col=0;col<5;col++)if(bits&(16>>col))
                    for(int j=0;j<size;j++)
                        cardLine(x+col*size+shadow,y+row*size+j+shadow,size+bold,shadow?0:ink);
            }
            x+=size*(s[i]==' '?4:6)+spacing;
        }
    }
}
static void cardCaption(const char *s){
    int len=(int)strlen(s);
    if(cardWidth(s,len)<=150){cardText(148,s,len,4,2,0);return;}
    // Balance two lines at word boundaries, keeping the same type size.
    int split=-1,best=151;
    for(int i=1;i<len-1;i++)if(s[i]==' '){
        int a=cardWidth(s,i),b=cardWidth(s+i+1,len-i-1);
        int width=a>b?a:b;
        if(width<best){best=width;split=i;}
    }
    if(split<0){cardText(151,s,len,4,1,0);return;}
    cardText(139,s,split,4,2,0);
    cardText(157,s+split+1,len-split-1,4,2,0);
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
    cardPatch(p,x-(int)(scale*w*.5f),124-(int)(scale*h),scale,sf->flip[rot]);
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
    const char *header=HL_Loaded()?"SINCE LAST LOAD":"RUN HIGHLIGHTS";
    cardText(10,header,(int)strlen(header),4,1,0);
    cardText(24,c->title,(int)strlen(c->title),c->tone==1?22:accent,2,1);
    for(int i=0;i<c->count;i++){
        int dx=c->count==3?88:100,x=160+(2*i-c->count+1)*dx/2;
        for(int j=-5;j<=5;j++){
            int w=38-j*j;cardLine(x-w,124+j,2*w,j==5?accent:0);
        }
        cardActor(c->types[i],x,c->count==1?130:82,cardAge-i*6,c->death,c->tone==1);
    }
    cardLine(24,133,272,accent);
    cardCaption(c->line);
    for(int i=0;i<hl_count;i++)for(int j=0;j<3;j++)
        cardLine(160+(2*i-hl_count+1)*9-6,176+j,12,i==cardIndex?accent:104);
    cardText(186,"FIRE OR USE TO SKIP",19,86,1,0);
    V_MarkRect(0,0,320,200);
}
