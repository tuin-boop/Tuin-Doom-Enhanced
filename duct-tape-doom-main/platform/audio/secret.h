// Optional original Quake cue, read from user-owned game data at runtime.
// This header contains no Quake samples. Only mono 8-bit PCM WAV is accepted.
static sample_t secret_sample;
static byte *secret_owned;
static int secret_wave(byte *bytes,size_t size) {
    if(size<12||memcmp(bytes,"RIFF",4)||memcmp(bytes+8,"WAVE",4))return 0;
    int rate=0;const byte *pcm=NULL;uint32_t frames=0;
    for(size_t at=12;at+8<=size;){
        uint32_t length=little32(bytes+at+4);size_t start=at+8;
        if(length>size-start)return 0;
        if(!memcmp(bytes+at,"fmt ",4)){
            if(length<16||little16(bytes+start)!=1||little16(bytes+start+2)!=1||little16(bytes+start+14)!=8)return 0;
            uint32_t hz=little32(bytes+start+4);if(hz<4000||hz>96000)return 0;rate=(int)hz;
        }else if(!memcmp(bytes+at,"data",4)){pcm=bytes+start;frames=length;}
        at=start+length+(length&1u);
    }
    if(!rate||!pcm||!frames||frames>1024*1024)return 0;
    secret_owned=bytes;secret_sample=(sample_t){pcm,(int)frames,rate,NULL,0};return 1;
}
static int secret_file(const char *path,int pak) {
    if(!path||!*path)return 0;FILE *f=fopen(path,"rb");if(!f)return 0;
    int ok=0;byte *data=NULL;long size=0;
    if(fseek(f,0,SEEK_END)||((size=ftell(f))<12)||size>0x7fffffffL||fseek(f,0,SEEK_SET))goto done;
    uint32_t offset=0,length=(uint32_t)size;
    if(pak){
        byte head[12];if(fread(head,1,12,f)!=12||memcmp(head,"PACK",4))goto done;
        uint32_t directory=little32(head+4),entries=little32(head+8);
        if(entries%64||entries>16*1024*1024||directory>(uint32_t)size||entries>(uint32_t)size-directory)goto done;
        if(fseek(f,directory,SEEK_SET))goto done;int found=0;
        for(uint32_t n=0;n<entries;n+=64){byte entry[64];if(fread(entry,1,64,f)!=64)goto done;
            if(!memcmp(entry,"sound/misc/secret.wav",21)&&entry[21]==0){
                offset=little32(entry+56);length=little32(entry+60);found=1;break;
            }
        }
        if(!found)goto done;
    }
    if(length<12||length>1024*1024||offset>(uint32_t)size||length>(uint32_t)size-offset||fseek(f,offset,SEEK_SET))goto done;
    data=(byte*)malloc(length);if(!data)goto done;
    if(fread(data,1,length,f)==length&&secret_wave(data,length)){ok=1;data=NULL;}
done:
    free(data);fclose(f);return ok;
}
static void secret_load(void) {
    free(secret_owned);secret_owned=NULL;memset(&secret_sample,0,sizeof(secret_sample));
    const char *override=getenv("TUIN_QUAKE_PAK");
    if(override&&*override){secret_file(override,1);return;}
    if(secret_file("quake-secret.wav",0)||secret_file("id1/pak0.pak",1))return;
    char path[2048];const char *base=getenv("ProgramFiles(x86)");
    if(base){snprintf(path,sizeof(path),"%s/Steam/steamapps/common/Quake/id1/pak0.pak",base);if(secret_file(path,1))return;}
    base=getenv("HOME");
    if(base){snprintf(path,sizeof(path),"%s/.steam/steam/steamapps/common/Quake/id1/pak0.pak",base);secret_file(path,1);}
}
