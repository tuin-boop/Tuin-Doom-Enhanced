// A 320x200 startup page before the engine binds any map, palette or save data.
// Read menu patches only from the player's IWADs. No assets are redistributed.
typedef struct {
    FILE *file;
    Uint8 *directory, palette[768];
    int count,slot;
    char *path;
    Uint32 title[320*200];
} PickGame;

static unsigned pick16(const Uint8 *p){return p[0]|(unsigned)p[1]<<8;}
static unsigned pick32(const Uint8 *p){return pick16(p)|pick16(p+2)<<16;}

static Uint8 *pickLump(PickGame *g,const char *name,unsigned *length){
    for(int i=g->count-1;i>=0;i--){
        Uint8 *entry=g->directory+16*i;
        if(SDL_strncasecmp((char*)entry+8,name,8))continue;
        unsigned n=pick32(entry+4);
        if(n<8||n>4194304||fseek(g->file,pick32(entry),SEEK_SET))return NULL;
        Uint8 *data=SDL_malloc(n);
        if(data&&fread(data,1,n,g->file)==n){*length=n;return data;}
        SDL_free(data);return NULL;
    }
    return NULL;
}

// Decode a whole patch, or a letter cut from a stock bevelled menu label.
static bool pickPatch(PickGame *g,Uint32 *dst,const char *name,int x,int y,int left,int right,int top,int height){
    unsigned len;
    Uint8 *data=pickLump(g,name,&len);
    if(!data)return false;
    int w=pick16(data),h=pick16(data+2);
    bool ok=w>0&&w<=1024&&h>0&&h<=255&&8+4*w<=(int)len;
    if(!right){right=w;height=h; x-=w/2;}
    for(int col=left;ok&&col<right&&col<w;col++){
        unsigned off=pick32(data+8+4*col);
        if(off<8u+4u*w){ok=false;break;}
        while(off<len&&data[off]!=255){
            if(off+4>len||off+4+data[off+1]>len){ok=false;break;}
            int dx=x+col-left;
            for(int j=0;j<data[off+1];j++){
                int sy=data[off]+j;
                if(sy<top||sy>=h)continue;
                // The next letter overlaps the empty lower corner of P and T.
                if(left==0&&right==16&&!strcmp(name,"M_PAUSE")&&col>=12&&sy>=9)continue;
                if(left==64&&col>=79&&sy>=4)continue;
                int first=y+(sy-top)*height/(h-top);
                int end=y+(sy-top+1)*height/(h-top);
                const Uint8 *p=g->palette+3*data[off+3+j];
                for(int dy=first;dy<end;dy++)if((unsigned)dx<320&&(unsigned)dy<200)
                    dst[dy*320+dx]=0xff000000u|(p[0]<<16)|(p[1]<<8)|p[2];
            }
            off+=4+data[off+1];
        }
        if(off>=len)ok=false;
    }
    SDL_free(data);return ok;
}
static void pickClose(PickGame *g){
    if(g->file)fclose(g->file);
    SDL_free(g->directory);
    g->directory=NULL;g->file=NULL;
}
static bool pickOpen(PickGame *g,int slot,char *path){
    Uint8 header[12];
    g->slot=slot;g->path=path;
    g->file=fopen(path,"rb");
    if(!g->file||fread(header,1,12,g->file)!=12||memcmp(header,"IWAD",4))return false;
    g->count=pick32(header+4);
    if(g->count<1||g->count>100000||fseek(g->file,pick32(header+8),SEEK_SET))return false;
    g->directory=SDL_malloc(16*g->count);
    if(!g->directory||fread(g->directory,16,g->count,g->file)!=(size_t)g->count)return false;
    unsigned n;
    Uint8 *pal=pickLump(g,"PLAYPAL",&n);
    if(!pal||n<768){SDL_free(pal);return false;}
    memcpy(g->palette,pal,768);SDL_free(pal);
    memset(g->title,0,sizeof(g->title));
    return pickPatch(g,g->title,"TITLEPIC",160,0,0,0,0,0);
}
static int pickLabel(PickGame *art,Uint32 *page,int y,int slot){
    static const char *names[]={"Doom","Doom II","TNT","Plutonia"};
    static const struct {char letter;const char *patch;int start,end,top;} glyph[]={
        {'D',"M_LOADG",45,60,4},{'o',"M_OPTION",47,63,4},{'m',"M_NGAME",82,97,4},
        {'I',"M_RDTHIS",94,99,4},{'T',"M_RDTHIS",64,80,0},{'N',"M_NGAME",0,16,0},
        {'P',"M_PAUSE",0,16,0},{'l',"M_ULTRA",16,27,3},{'u',"M_ULTRA",0,16,0},
        {'t',"M_OPTION",30,42,4},{'n',"M_OPTION",63,78,4},{'i',"M_RDTHIS",94,99,4},
        {'a',"M_NGAME",68,82,4}
    };
    int width=0;
    for(const char *s=names[slot];*s;s++){
        if(*s==' ')width+=7;
        for(int i=0;i<SDL_arraysize(glyph);i++)if(glyph[i].letter==*s)
            width+=glyph[i].end-glyph[i].start+(*s=='I'&&s[1]);
    }
    int start=160-width/2,x=start;
    for(const char *s=names[slot];*s;s++){
        if(*s==' '){x+=7;continue;}
        for(int i=0;i<SDL_arraysize(glyph);i++)if(glyph[i].letter==*s){
            int small=*s>='a'?4:0;
            pickPatch(art,page,glyph[i].patch,x,y+small,glyph[i].start,glyph[i].end,glyph[i].top,15-small);
            x+=glyph[i].end-glyph[i].start+(*s=='I');break;
        }
    }
    return start;
}
static void pickBackdrop(Uint32 *page,const Uint32 *src){
    // Soft, slightly cool monochrome with darker edges. Only run once.
    for(int y=0;y<200;y++)for(int x=0;x<320;x++){
        int sum=0;
        for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){
            Uint32 c=src[SDL_clamp(y+j,0,199)*320+SDL_clamp(x+i,0,319)];
            sum+=((c>>16)&255)*3+((c>>8)&255)*6+(c&255);
        }
        int light=145-(x-160)*(x-160)/480-(y-100)*(y-100)/250;
        int v=8+sum*light/(490*256);
        page[y*320+x]=0xff000000u|(v<<16)|((v+1)<<8)|(v+4);
    }
}
#include "loading_disk.h"
#include "audio/opl_chip.h"
#include "audio/opl_voices.h"

// Before W_InitMultipleFiles the normal mixer has no lump directory. Use
// the same MUS/MIDI reader and OPL player with the chosen local IWAD's bank.
typedef struct {
    music_player_t player;
    score_t score;
    genmidi_instrument_t bank[GENMIDI_COUNT];
    SDL_AudioStream *stream;
    float gain;
} PickMusic;

static int pickVolume(int argc,char **argv,bool effects){
    const char *config=NULL;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"-nosound")||!strcmp(argv[i],effects?"-nosfx":"-nomusic"))return 0;
        if(!strcmp(argv[i],"-config")&&i+1<argc)config=argv[i+1];
    }
    char *dir=NULL,*path=NULL;
    if(!config){
        dir=SDL_GetPrefPath("Local Games","DERP Solid Maps");
        if(dir&&SDL_asprintf(&path,"%s%s",dir,Game_ConfigFile())>0)config=path;
    }
    FILE *f=config?fopen(config,"r"):NULL;
    SDL_free(dir);SDL_free(path);
    int volume=effects?10:7;
    if(f){
        char line[256];
        while(fgets(line,sizeof(line),f))if(sscanf(line,effects?" sfx_volume %d":" music_volume %d",&volume)==1)break;
        fclose(f);
    }
    return SDL_clamp(volume,0,15);
}

// Menu effects must also work with music disabled. SDL mixes this stream
// with the title music and converts the IWAD's unsigned mono DMX samples.
static SDL_AudioStream *pickEffectsStart(int volume){
    if(!volume||!SDL_InitSubSystem(SDL_INIT_AUDIO))return NULL;
    SDL_AudioSpec spec={SDL_AUDIO_U8,1,11025};
    SDL_AudioStream *fx=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
    if(!fx||!SDL_SetAudioStreamGain(fx,volume/15.f)||!SDL_ResumeAudioStreamDevice(fx)){
        fprintf(stderr,"Picker effects unavailable: %s\n",SDL_GetError());
        if(fx)SDL_DestroyAudioStream(fx);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return NULL;
    }
    return fx;
}

static void pickSound(SDL_AudioStream *fx,PickGame *game,const char *name){
    if(!fx)return;
    unsigned size=0;
    Uint8 *data=pickLump(game,name,&size);
    if(!data)return;
    unsigned length=pick32(data+4);
    SDL_AudioSpec spec={SDL_AUDIO_U8,1,(int)pick16(data+2)};
    if(pick16(data)==3&&spec.freq>=4000&&length&&length<=size-8){
        SDL_ClearAudioStream(fx);
        if(!SDL_SetAudioStreamFormat(fx,&spec,NULL)||!SDL_PutAudioStreamData(fx,data+8,(int)length))
            fprintf(stderr,"Picker effect failed: %s\n",SDL_GetError());
#ifdef DOOM_TEST_REAL_STARTUP
        else fprintf(stderr,"Picker effect queued: %s (%u samples)\n",name,length);
#endif
    }
    SDL_free(data);
}

static void pickMusicStart(PickMusic *m,PickGame *games,int count,int first,int volume){
    if(!volume)return;
    for(int i=0;i<count;i++){
        PickGame *g=&games[(first+i)%count];
        const char *name=g->slot==0?"D_INTRO":"D_DM2TTL";
        unsigned n=0,size=0;
        Uint8 *bank=pickLump(g,"GENMIDI",&n),*data=pickLump(g,name,&size);
        bool ready=bank&&data&&GENMIDI_Parse(bank,n,m->bank)&&Score_Load(&m->score,data,size,44100)
                   &&m->score.count&&m->score.length;
        SDL_free(bank);SDL_free(data);
        if(!ready)continue;
        if(!SDL_InitSubSystem(SDL_INIT_AUDIO))return;
        SDL_AudioSpec spec={SDL_AUDIO_F32,2,44100};
        m->stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,NULL,NULL);
        if(!m->stream){SDL_QuitSubSystem(SDL_INIT_AUDIO);return;}
        OPLChip_Start(44100);
        OPLVoices_Init(m->bank);
        Player_Start(&m->player,&m->score,&OPL_Synth,true);
        m->gain=volume/15.f;
        SDL_ResumeAudioStreamDevice(m->stream);
        fprintf(stderr,"Picker music: %s from %s\n",name,g->path);
        return;
    }
}

static void pickMusicUpdate(PickMusic *m){
    if(!m->stream)return;
    // Keep about 90 ms queued, without a second thread touching the synth.
    int queued=SDL_GetAudioStreamQueued(m->stream);
    for(int n=queued;n>=0&&n<4096*8;n+=512*8){
        float buffer[512*2]={0};
        Player_Mix(&m->player,buffer,512,m->gain);
        if(!SDL_PutAudioStreamData(m->stream,buffer,sizeof(buffer)))break;
    }
}

static void pickMusicStop(PickMusic *m){
    if(m->stream){
        SDL_DestroyAudioStream(m->stream);
        Player_Stop(&m->player);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    free(m->score.events);
}

static void pickDisk(PickGame *game,SDL_Renderer *renderer,SDL_Texture *texture,Uint32 *frame,PickMusic *music){
    unsigned size=0;
    Uint8 *disk=pickLump(game,"STDISK",&size);
    if(!disk)return;
    Uint32 *copy=SDL_malloc(sizeof(game->title));
    if(copy){
        memcpy(copy,frame,sizeof(game->title));
        drawLoadDisk(copy,320,200,1,disk,size,game->palette);
        const int times[]={165,65,215};
        for(int i=0;i<3;i++){
            SDL_UpdateTexture(texture,NULL,i==1?frame:copy,320*4);
            SDL_RenderClear(renderer);SDL_RenderTexture(renderer,texture,NULL,NULL);SDL_RenderPresent(renderer);
            Uint64 end=SDL_GetTicks()+times[i];
            while(SDL_GetTicks()<end){SDL_PumpEvents();pickMusicUpdate(music);SDL_Delay(10);}
        }
        SDL_free(copy);
    }
    SDL_free(disk);
}

// Only map-bearing PWADs with an unambiguous layout constrain the picker.
// A resource pack, a mixed-layout WAD or a failed probe is not evidence
// that the player chose the wrong game.
enum { PICK_EPISODE=1, PICK_NUMBERED=2, PICK_INCOMPATIBLE=-2, PICK_FAILED=-3 };
static int pickLayout(const char *path,bool addon){
    doom_wad_info info;
    if(!DOOM_ProbeWad(path,&info)||info.game!=DOOM_WAD_DOOM||(addon&&info.is_iwad))return 0;
    return (info.episode_maps?PICK_EPISODE:0)|(info.numbered_maps?PICK_NUMBERED:0);
}
static int pickRequired(int argc,char **argv){
    int required=0;
    for(int i=1;i<argc;i++)if(!SDL_strcasecmp(argv[i],"-file")){
        while(i+1<argc&&argv[i+1][0]!='-'){
            int layout=pickLayout(argv[++i],true);
            if(layout==PICK_EPISODE||layout==PICK_NUMBERED)required|=layout;
        }
    }
    return required;
}
static const char *pickAdvice(int required){
    if(required==PICK_NUMBERED)return "CHOOSE DOOM II FOR THIS MAP";
    if(required==PICK_EPISODE)return "CHOOSE DOOM FOR THIS MAP";
    return "LOAD DOOM AND DOOM II MAPS SEPARATELY";
}
static void pickNotice(SDL_Window *w,const char *message){
    fprintf(stderr,"Map selection: %s\n",message);
#ifdef DOOM_TEST_REAL_STARTUP
    if(SDL_getenv("TUIN_TEST_PICK"))return;
#endif
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,"Tuin Engine",message,w);
}
// Draw once into the existing menu page using the IWAD's status font.
static bool pickHint(PickGame *art,Uint32 *page,const char *message){
    int widths[48],total=0;
    if(strlen(message)>=SDL_arraysize(widths))return false;
    for(int i=0;message[i];i++){
        if(message[i]==' ')widths[i]=4;
        else {
            char name[16];unsigned length;
            SDL_snprintf(name,sizeof(name),"STCFN%03d",message[i]);
            Uint8 *data=pickLump(art,name,&length);
            if(!data)return false;
            widths[i]=pick16(data);SDL_free(data);
        }
        total+=widths[i];
    }
    if(total>308)return false;
    for(int i=0,x=160-total/2;message[i];x+=widths[i++]){
        if(message[i]==' ')continue;
        char name[16];
        SDL_snprintf(name,sizeof(name),"STCFN%03d",message[i]);
        if(!pickPatch(art,page,name,x+widths[i]/2,174,0,0,0,0))return false;
    }
    return true;
}
extern void I_AdoptPickerWindow(SDL_Window *w,Uint32 *page);
static int pickerFailure(const char *stage){
    fprintf(stderr,"Startup failure: %s: %s\n",stage,SDL_GetError());
    return PICK_FAILED;
}
static int pickCampaign(char **iwad,int argc,char **argv,int direct){
    PickMusic music={0};
    SDL_AudioStream *fx=NULL;
    PickGame *games=SDL_calloc(4,sizeof(PickGame));
    if(!games)return pickerFailure("picker memory");
    int count=0,current=0,result=-1;
    for(int i=0;i<(direct?1:4);i++){
        char key[]="TUIN_GAME_0";key[10]+=(char)i;
        char *path=direct?*iwad:(char*)SDL_getenv(key);
        if(!path||!*path)continue;
        if(!pickOpen(&games[count],i,path)){
            fprintf(stderr,"Picker rejected IWAD (check file, PLAYPAL and TITLEPIC): %s\n",path);
            pickClose(&games[count]);
            if(direct||!SDL_strcasecmp(path,*iwad)){for(int j=0;j<count;j++)pickClose(&games[j]);SDL_free(games);return PICK_FAILED;}
            continue;
        }
        if(!SDL_strcasecmp(path,*iwad))current=count;
        count++;
    }
    Uint32 *skulls=NULL;
    SDL_Window *w=NULL;
    SDL_Renderer *renderer=NULL;
    SDL_Texture *texture=NULL;
    SDL_Gamepad *pad=NULL;
    Uint32 *page=SDL_malloc(sizeof(games->title)),*frame=SDL_malloc(sizeof(games->title));
    bool controllers=false;
    if(!count){fprintf(stderr,"Startup failure: no readable picker IWAD\n");result=PICK_FAILED;goto done;}
    if(!page||!frame){result=pickerFailure("picker memory");goto done;}
    int required=pickRequired(argc,argv),suggested=-1;
    bool blocked[4]={false},hint=false;
    if(required){
        for(int i=0;i<count;i++){
            int layout=pickLayout(games[i].path,false);
            blocked[i]=layout&&(layout&required)!=required;
            if(layout&&!blocked[i]&&(suggested<0||games[i].slot==1))suggested=i;
        }
        if(suggested<0)for(int i=0;i<count;i++)if(!blocked[i]){suggested=i;break;}
        if(suggested<0){
            pickNotice(NULL,pickAdvice(required));
            result=PICK_INCOMPATIBLE;goto done;
        }
    }
    SDL_srand(SDL_GetPerformanceCounter());
    int background=SDL_rand(count);
    pickBackdrop(page,games[background].title);
    PickGame *art=&games[0];
    pickPatch(art,page,"M_DOOM",160,8,0,0,0,0);
    const int spacing=19;
    int top=115-(count-1)*spacing/2,left[4];
    for(int i=0;i<count;i++)left[i]=pickLabel(art,page,top+i*spacing,games[i].slot);
    skulls=SDL_calloc(2,sizeof(games->title));
    if(!skulls){result=pickerFailure("picker memory");goto done;}
    for(int i=0;i<2;i++)pickPatch(art,skulls+i*320*200,i?"M_SKULL2":"M_SKULL1",20,0,0,0,0,0);
    bool safe=false;
    for(int i=1;i<argc;i++)if(!SDL_strcasecmp(argv[i],"-safemode"))safe=true;
    SDL_WindowFlags flags=safe?SDL_WINDOW_RESIZABLE:SDL_WINDOW_FULLSCREEN|SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY;
#ifdef DOOM_TEST_REAL_STARTUP
    const char *test=SDL_getenv("TUIN_TEST_PICK");
    if(test)flags=SDL_WINDOW_HIDDEN;
    if(test&&!strcmp(test,"cancel"))goto cancel;
#endif
    w=SDL_CreateWindow("Tuin Engine",safe?960:1280,safe?600:800,flags);
    if(!w){result=pickerFailure("picker window");goto done;}
    renderer=SDL_CreateRenderer(w,safe?"software":NULL);
    if(!renderer){result=pickerFailure("picker renderer");goto done;}
    SDL_SetRenderLogicalPresentation(renderer,320,240,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,320,200);
    if(!texture){result=pickerFailure("picker texture");goto done;}
    SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
    if(count==1){
        memset(frame,0,sizeof(games->title));
        pickDisk(&games[0],renderer,texture,frame,&music);
        *iwad=games[0].path;result=games[0].slot;goto done;
    }
#ifdef DOOM_TEST_REAL_STARTUP
    if(!test)
#endif
    controllers=SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if(controllers){
        int n=0;SDL_JoystickID *ids=SDL_GetGamepads(&n);
        for(int i=0;i<n&&!pad;i++)pad=SDL_OpenGamepad(ids[i]);
        SDL_free(ids);
    }
    pickMusicStart(&music,games,count,background,pickVolume(argc,argv,false));
    fx=pickEffectsStart(pickVolume(argc,argv,true));
    memcpy(frame,page,sizeof(games->title));
    pickDisk(&games[background],renderer,texture,frame,&music);
    int axis=0;
    Uint64 start=SDL_GetTicks();
    while(true){
        int previous=current,step=0;
        bool select=false;
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_QUIT||e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)goto done;
            if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!pad)pad=SDL_OpenGamepad(e.gdevice.which);
            if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&pad&&!SDL_GamepadConnected(pad)){SDL_CloseGamepad(pad);pad=NULL;axis=0;}

            if(e.type==SDL_EVENT_KEY_DOWN){
                switch(e.key.key){
                case SDLK_ESCAPE:goto cancel;
                case SDLK_UP:case SDLK_W:step=-1;break;
                case SDLK_DOWN:case SDLK_S:step=1;break;
                case SDLK_RETURN:case SDLK_KP_ENTER:case SDLK_SPACE:select=!e.key.repeat;break;
                }
            }else if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN){
                switch(e.gbutton.button){
                case SDL_GAMEPAD_BUTTON_DPAD_UP:step=-1;break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN:step=1;break;
                case SDL_GAMEPAD_BUTTON_SOUTH:case SDL_GAMEPAD_BUTTON_START:select=true;break;
                case SDL_GAMEPAD_BUTTON_EAST:goto cancel;
                }
            }else if(e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION&&e.gaxis.axis==SDL_GAMEPAD_AXIS_LEFTY){
                if(SDL_abs(e.gaxis.value)<8000)axis=0;
                if(!axis&&SDL_abs(e.gaxis.value)>18000)step=axis=e.gaxis.value>0?1:-1;
            }else if(e.type==SDL_EVENT_MOUSE_WHEEL)step=e.wheel.y>0?-1:1;
            else if(e.type==SDL_EVENT_MOUSE_MOTION||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
                SDL_ConvertEventToRenderCoordinates(renderer,&e);
                bool click=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN;
                float x=click?e.button.x:e.motion.x,y=(click?e.button.y:e.motion.y)/1.2f;
                if(click&&e.button.button==SDL_BUTTON_RIGHT)goto cancel;
                if(x>=70&&x<230&&y>=top&&y<top+spacing*count){
                    current=(int)(y-top)/spacing;
                    if(click&&e.button.button==SDL_BUTTON_LEFT)select=true;
                }
            }
        }
        Uint64 now=SDL_GetTicks();
        current=(current+step+count)%count;
#ifdef DOOM_TEST_REAL_STARTUP
        if(test&&now-start<150)current=(SDL_clamp(atoi(test),0,count-1)+1)%count;
        if(test&&now-start>150){current=hint?suggested:SDL_clamp(atoi(test),0,count-1);select=true;}
#endif
        if(select&&blocked[current]){
            const char *message=pickAdvice(required);
            if(required==PICK_NUMBERED&&games[suggested].slot!=1)
                message="CHOOSE A DOOM II GAME FOR THIS MAP";
            if(!hint&&!pickHint(art,page,message))pickNotice(w,message);
            fprintf(stderr,"Picker advice: %s\n",message);
            hint=true;current=suggested;select=false;
        }
        if(select)pickSound(fx,&games[current],"DSPISTOL");
        else if(current!=previous)pickSound(fx,art,"DSPSTOP");
        pickMusicUpdate(&music);
        memcpy(frame,page,sizeof(games->title));
        const Uint32 *skull=skulls+((now-start)/230%2)*320*200;
        for(int y=0;y<32;y++)for(int x=0;x<40;x++)
            if(skull[y*320+x])frame[(top+spacing*current-5+y)*320+left[current]-37+x]=skull[y*320+x];
        SDL_UpdateTexture(texture,NULL,frame,320*4);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer,texture,NULL,NULL);
#ifdef DOOM_TEST_REAL_STARTUP
        if(test&&(select||hint)){
            SDL_Surface *shot=SDL_RenderReadPixels(renderer,NULL);
            if(shot){SDL_SavePNG(shot,"picker.png");SDL_DestroySurface(shot);}
        }
#endif
        SDL_RenderPresent(renderer);
        if(select){
            pickDisk(&games[current],renderer,texture,frame,&music);
            *iwad=games[current].path;result=games[current].slot;
            fprintf(stderr,"Selected game %d: %s\n",result,*iwad);break;
        }
        SDL_Delay(25);
    }
    goto done;
cancel:
    if(fx){
        pickSound(fx,art,"DSSWTCHX");
        Uint64 end=SDL_GetTicks()+180;
        while(SDL_GetTicks()<end&&SDL_GetAudioStreamQueued(fx)>0){SDL_PumpEvents();SDL_Delay(10);}
    }
done:
    if(fx){SDL_DestroyAudioStream(fx);SDL_QuitSubSystem(SDL_INIT_AUDIO);}
    pickMusicStop(&music);
    if(pad)SDL_CloseGamepad(pad);
    if(controllers)SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    if(texture)SDL_DestroyTexture(texture);
    if(renderer)SDL_DestroyRenderer(renderer);
    if(result>=0&&w){I_AdoptPickerWindow(w,count>1?frame:NULL);if(count>1)frame=NULL;}
    else if(w)SDL_DestroyWindow(w);
    for(int i=0;i<count;i++)pickClose(&games[i]);
    SDL_free(skulls);SDL_free(frame);SDL_free(page);SDL_free(games);
    return result;
}
