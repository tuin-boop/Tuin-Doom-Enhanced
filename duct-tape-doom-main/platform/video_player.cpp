#include "video_player.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <memory>
#include <cstdio>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <propvarutil.h>
#include <wrl/client.h>
#endif

namespace videoPlayer {
int visible=0,loop=0,size=25,fullscreen=0,onWall=0;
float volume=70;
namespace {
enum Command { None,Open,Stop,Restart,Back,Forward };
int useTaps=0;
uint64_t firstUseTap=0,lastUseTap=0;
bool pendingWall=false;
bool (*placeWall)()=nullptr;
struct State {
    std::mutex mutex;std::condition_variable wake;std::thread worker;
    std::atomic<bool> quit{false},paused{false},hidden{false},repeat{false};
    std::atomic<float> gain{.7f};
    std::atomic<int> showRequested{0}; // 1: corner; 2: preserve the current wall screen
    std::atomic<int> outputWidth{640},outputHeight{360};
    Command command=None;std::string path,message="Choose a local MP4 or WebM video.";
    Frame latest;
    Progress progress;
    ~State(){quit=true;wake.notify_all();if(worker.joinable())worker.join();}
} state;
void message(const std::string &text){std::lock_guard<std::mutex> guard(state.mutex);state.message=text;}
#ifdef _WIN32
using Microsoft::WRL::ComPtr;
double now(){return SDL_GetTicksNS()*1e-9;}
std::wstring wide(const std::string &path){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,nullptr,0);
    if(!n)return {};std::wstring result(n,L'\0');
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,result.data(),n);return result;
}
struct Player {
    ComPtr<IMFSourceReader> video,audio;
    SDL_AudioStream *sound=nullptr;
    ComPtr<IMFSample> pending;
    UINT32 width=0,height=0;LONG stride=0;
    UINT32 cropX=0,cropY=0,cropWidth=0,cropHeight=0,parX=1,parY=1;
    UINT32 audioRate=48000,audioChannels=2;
    double origin=0,position=0,duration=0,stamp=0;
    bool videoEnd=false,audioEnd=false,wasPaused=false;
    ~Player(){if(sound)SDL_DestroyAudioStream(sound);}
    void aperture(IMFMediaType *type){
        cropX=cropY=0;cropWidth=width;cropHeight=height;
        MFVideoArea area{};
        HRESULT hr=type->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE,(UINT8*)&area,sizeof(area),nullptr);
        if(FAILED(hr))hr=type->GetBlob(MF_MT_GEOMETRIC_APERTURE,(UINT8*)&area,sizeof(area),nullptr);
        if(SUCCEEDED(hr)&&area.OffsetX.value>=0&&area.OffsetY.value>=0&&area.Area.cx>0&&area.Area.cy>0&&
           (UINT32)(area.OffsetX.value+area.Area.cx)<=width&&(UINT32)(area.OffsetY.value+area.Area.cy)<=height){
            cropX=area.OffsetX.value;cropY=area.OffsetY.value;cropWidth=area.Area.cx;cropHeight=area.Area.cy;
        }
        if(FAILED(MFGetAttributeRatio(type,MF_MT_PIXEL_ASPECT_RATIO,&parX,&parY))||!parX||!parY)parX=parY=1;
    }
    HRESULT load(const std::string &path){
        auto file=wide(path);if(file.empty())return E_INVALIDARG;
        ComPtr<IMFAttributes> attrs;HRESULT hr=MFCreateAttributes(&attrs,2);if(FAILED(hr))return hr;
        attrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,TRUE);
        hr=MFCreateSourceReaderFromURL(file.c_str(),attrs.Get(),&video);if(FAILED(hr))return hr;
        video->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE);
        hr=video->SetStreamSelection(MF_SOURCE_READER_FIRST_VIDEO_STREAM,TRUE);if(FAILED(hr))return hr;
        ComPtr<IMFMediaType> type;MFCreateMediaType(&type);
        type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);type->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32);
        hr=video->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,nullptr,type.Get());if(FAILED(hr))return hr;
        type.Reset();hr=video->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,&type);if(FAILED(hr))return hr;
        hr=MFGetAttributeSize(type.Get(),MF_MT_FRAME_SIZE,&width,&height);if(FAILED(hr))return hr;
        // Bound decoding allocations, including malformed media dimensions.
        if(!width||!height||width>4096||height>4096)return E_INVALIDARG;
        aperture(type.Get());
        UINT32 pitch=0;if(SUCCEEDED(type->GetUINT32(MF_MT_DEFAULT_STRIDE,&pitch)))stride=(LONG)pitch;
        else MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1,width,&stride);
        PROPVARIANT length;PropVariantInit(&length);
        if(SUCCEEDED(video->GetPresentationAttribute(MF_SOURCE_READER_MEDIASOURCE,MF_PD_DURATION,&length))&&length.vt==VT_UI8)duration=length.uhVal.QuadPart/1e7;
        PropVariantClear(&length);
        // A separate reader lets audio stay only a fraction of a second ahead,
        // without accumulating decoded video frames or an entire movie in RAM.
        if(SUCCEEDED(MFCreateSourceReaderFromURL(file.c_str(),nullptr,&audio))){
            audio->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE);
            hr=audio->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM,TRUE);
            type.Reset();MFCreateMediaType(&type);type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio);
            type->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_Float);
            if(SUCCEEDED(hr))hr=audio->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,nullptr,type.Get());
            if(SUCCEEDED(hr)){
                type.Reset();hr=audio->GetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,&type);
                if(SUCCEEDED(hr)){
                    type->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&audioRate);type->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&audioChannels);
                    if(audioRate>=8000&&audioRate<=192000&&audioChannels>=1&&audioChannels<=8){
                        SDL_AudioSpec spec{SDL_AUDIO_F32,(int)audioChannels,(int)audioRate};sound=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
                    }
                }
            }
            if(!sound)audio.Reset();
        }
        audioEnd=!audio;origin=now();
        if(sound)SDL_ResumeAudioStreamDevice(sound);
        return S_OK;
    }
    bool seek(double seconds){
        seconds=std::max(0.,seconds);if(duration>0)seconds=std::min(seconds,std::max(0.,duration-.05));
        PROPVARIANT target;PropVariantInit(&target);target.vt=VT_I8;target.hVal.QuadPart=(LONGLONG)(seconds*1e7);
        HRESULT hr=video->SetCurrentPosition(GUID_NULL,target);
        if(SUCCEEDED(hr)&&audio)hr=audio->SetCurrentPosition(GUID_NULL,target);
        PropVariantClear(&target);if(FAILED(hr))return false;
        if(sound)SDL_ClearAudioStream(sound);pending.Reset();position=seconds;origin=now()-seconds;
        videoEnd=false;audioEnd=!audio;return true;
    }
    HRESULT nextVideo(){
        DWORD flags=0;LONGLONG pts=0;
        HRESULT hr=video->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM,0,nullptr,&flags,&pts,&pending);
        if(flags&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED){
            ComPtr<IMFMediaType> type;hr=video->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,&type);if(FAILED(hr))return hr;
            GUID format{};type->GetGUID(MF_MT_SUBTYPE,&format);if(format!=MFVideoFormat_RGB32)return MF_E_INVALIDMEDIATYPE;
            hr=MFGetAttributeSize(type.Get(),MF_MT_FRAME_SIZE,&width,&height);if(FAILED(hr))return hr;
            if(!width||!height||width>4096||height>4096)return E_INVALIDARG;
            aperture(type.Get());
            UINT32 pitch=0;if(SUCCEEDED(type->GetUINT32(MF_MT_DEFAULT_STRIDE,&pitch)))stride=(LONG)pitch;
            else MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1,width,&stride);
        }
        if(flags&MF_SOURCE_READERF_ENDOFSTREAM)videoEnd=true;
        stamp=pts/1e7;return hr;
    }
    HRESULT publish(){
        ComPtr<IMFMediaBuffer> buffer;HRESULT hr=pending->ConvertToContiguousBuffer(&buffer);if(FAILED(hr))return hr;
        BYTE *data=nullptr;DWORD bytes=0;hr=buffer->Lock(&data,nullptr,&bytes);if(FAILED(hr))return hr;
        size_t pitch=(size_t)(stride<0?-(int64_t)stride:stride);
        if(pitch<width*4||bytes<pitch*(height-1)+width*4){buffer->Unlock();return E_INVALIDARG;}
        Frame frame;double displayWidth=(double)cropWidth*parX/parY;
        double scale=std::min({1.,(double)state.outputWidth/displayWidth,(double)state.outputHeight/cropHeight});
        frame.width=std::max(1,(int)(displayWidth*scale));frame.height=std::max(1,(int)(cropHeight*scale));
        frame.rgba.resize((size_t)frame.width*frame.height);
        for(int y=0;y<frame.height;++y){
            int sy=cropY+y*(int)cropHeight/frame.height;
            const BYTE *row=data+(stride<0?height-1-sy:sy)*pitch;
            for(int x=0;x<frame.width;++x){const BYTE *p=row+(cropX+x*cropWidth/frame.width)*4;
                frame.rgba[y*frame.width+x]=0xff000000u|(unsigned(p[0])<<16)|(unsigned(p[1])<<8)|p[2];}
        }
        buffer->Unlock();
        frame.colors=sampleScreenColors(frame.rgba.data(),frame.width,frame.height);
        {std::lock_guard<std::mutex> guard(state.mutex);frame.serial=state.latest.serial+1;state.latest=std::move(frame);}
        pending.Reset();return S_OK;
    }
    HRESULT tick(){
        bool paused=state.paused||state.hidden;
        if(paused!=wasPaused){if(sound){if(paused)SDL_PauseAudioStreamDevice(sound);else SDL_ResumeAudioStreamDevice(sound);}if(!paused)origin=now()-position;wasPaused=paused;}
        if(sound)SDL_SetAudioStreamGain(sound,state.gain);
        if(paused)return S_OK;
        position=now()-origin;
        // Limit work per iteration. A decoder always runs off the render thread.
        for(int count=0;audio&&!audioEnd&&count<16&&SDL_GetAudioStreamQueued(sound)<(int)(audioRate*audioChannels*4/5);++count){
            DWORD flags=0;LONGLONG pts=0;ComPtr<IMFSample> sample;
            HRESULT hr=audio->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM,0,nullptr,&flags,&pts,&sample);
            if(FAILED(hr))return hr;if(flags&MF_SOURCE_READERF_ENDOFSTREAM)audioEnd=true;
            if(sample){ComPtr<IMFMediaBuffer> buffer;hr=sample->ConvertToContiguousBuffer(&buffer);if(FAILED(hr))return hr;
                BYTE *data=nullptr;DWORD bytes=0;hr=buffer->Lock(&data,nullptr,&bytes);if(FAILED(hr))return hr;
                // A corrupt sample cannot grow the queue without a bound.
                bool ok=bytes<=audioRate*audioChannels*4&&SDL_PutAudioStreamData(sound,data,(int)bytes);buffer->Unlock();if(!ok)return E_FAIL;}
        }
        for(int count=0;count<6&&!videoEnd;++count){
            if(!pending){HRESULT hr=nextVideo();if(FAILED(hr))return hr;if(!pending)continue;}
            if(stamp>position+.005)break;
            HRESULT hr=publish();if(FAILED(hr))return hr;
        }
        if(videoEnd&&(!sound||audioEnd&&SDL_GetAudioStreamQueued(sound)==0)){
            if(state.repeat){if(!seek(0))return E_FAIL;}
            else {state.paused=true;message("Video finished. Restart to play again.");}
        }
        return S_OK;
    }
};
void run(){
    HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    HRESULT mf=SUCCEEDED(com)?MFStartup(MF_VERSION,MFSTARTUP_LITE):com;
    std::unique_ptr<Player> player;
    while(!state.quit){
        Command command=None;std::string path;
        {std::unique_lock<std::mutex> guard(state.mutex);
            state.wake.wait_for(guard,std::chrono::milliseconds(player?4:1000),[]{return state.quit||state.command!=None;});
            command=state.command;state.command=None;path=state.path;}
        if(state.quit)break;
        HRESULT hr=mf;
        if(command==Stop){player.reset();std::lock_guard<std::mutex> guard(state.mutex);state.latest.rgba.clear();++state.latest.serial;state.message="Video stopped. Choose an MP4 or WebM to play.";}
        else if(command==Open&&SUCCEEDED(mf)){
            auto next=std::make_unique<Player>();hr=next->load(path);
            if(SUCCEEDED(hr)){player=std::move(next);state.paused=false;message("Playing: "+path.substr(path.find_last_of("/\\")+1));}
            else if(player){
                char error[192];snprintf(error,sizeof(error),"Cannot change video (0x%08lX). The previous video is still playing.",(unsigned long)hr);
                message(error);SDL_Log("%s",error);hr=S_OK;
            }
        }else if(player&&(command==Restart||command==Back||command==Forward)){
            if(!player->seek(command==Restart?0:player->position+(command==Back?-seekStepSeconds:seekStepSeconds)))hr=E_FAIL;
            if(command==Restart)state.paused=false;
        }
        if(SUCCEEDED(hr)&&player)hr=player->tick();
        if(FAILED(hr)){char error[224];snprintf(error,sizeof(error),"Cannot play video (0x%08lX). Use MP4 or WebM, up to 4096 pixels. Its codecs must be installed in Windows.",(unsigned long)hr);
            message(error);SDL_Log("%s",error);player.reset();
            {std::lock_guard<std::mutex> guard(state.mutex);state.latest.rgba.clear();++state.latest.serial;}
            // A missing Windows Media Feature Pack must not spin or spam logs.
            if(FAILED(mf))break;
        }
        {std::lock_guard<std::mutex> guard(state.mutex);state.progress=player?Progress{player->position,player->duration,true,state.paused||state.hidden,player->sound!=nullptr}:Progress{};}
    }
    player.reset();if(SUCCEEDED(mf))MFShutdown();if(SUCCEEDED(com))CoUninitialize();
}
#else
void run(){message("MP4 / WebM playback currently requires Windows.");}
#endif
void request(Command command,const char *path=nullptr){
    std::lock_guard<std::mutex> guard(state.mutex);if(state.quit)return;
    if(!state.worker.joinable()&&command==Open)state.worker=std::thread(run);
    state.command=command;if(path)state.path=path;state.wake.notify_all();
}
struct Selection {bool keepWall;};
void selected(void *context,const char *const *files,int){
    std::unique_ptr<Selection> selection((Selection*)context);
    if(files&&files[0])open(files[0],selection->keepWall);
}
}
void choose(){
    static const SDL_DialogFileFilter filters[]={
        {"Video files (MP4 / WebM)","mp4;m4v;webm"},
        {"MP4 video","mp4;m4v"},
        {"WebM video","webm"}
    };
    SDL_ShowOpenFileDialog(selected,new Selection{onWall!=0},SDL_GetKeyboardFocus(),filters,3,nullptr,false);
}
void open(const char *path,bool keepWall){if(!path||!*path)return;state.showRequested=keepWall?2:1;request(Open,path);}
void pause(){state.paused=!state.paused;}
void restart(){request(Restart);}
void seekBack(){request(Back);}
void seekForward(){request(Forward);}
bool seekShortcut(int direction){if(!direction||!visible||!progress().loaded)return false;if(direction>0)seekForward();else seekBack();return true;}
void resetUseTaps(){useTaps=0;firstUseTap=lastUseTap=0;pendingWall=false;}
void setWallHandler(bool (*place)()){placeWall=place;resetUseTaps();}
void stop(){visible=fullscreen=onWall=0;resetUseTaps();state.paused=true;state.hidden=true;request(Stop);}
void updateUseTaps(uint64_t milliseconds){
    if(useTaps&&milliseconds>=lastUseTap&&milliseconds-lastUseTap>400){
        if(useTaps==3&&pendingWall&&visible&&progress().loaded){onWall=1;fullscreen=0;}
        resetUseTaps();
    }
}
bool useTap(uint64_t milliseconds){
    updateUseTaps(milliseconds);
    auto playback=progress();
    if(!visible||!playback.loaded||playback.paused&&!fullscreen&&!onWall){resetUseTaps();return false;}
    // Reserve the third press for a wall. Wait for the 400 ms tap window
    // before showing it, so a fourth press can still select fullscreen.
    if(!useTaps||milliseconds<lastUseTap||milliseconds-lastUseTap>400||milliseconds-firstUseTap>1200){useTaps=0;firstUseTap=milliseconds;}
    lastUseTap=milliseconds;
    ++useTaps;
    if(useTaps==3&&!fullscreen&&!onWall&&placeWall){pendingWall=placeWall();return pendingWall;}
    if(useTaps<4)return false;
    resetUseTaps();
    if(fullscreen||onWall)stop();else fullscreen=1;
    return true;
}
void pump(){if(int presentation=state.showRequested.exchange(0)){visible=1;fullscreen=0;if(presentation==1)onWall=0;resetUseTaps();}if(!visible)fullscreen=onWall=0;updateUseTaps(SDL_GetTicks());state.hidden=!visible;state.repeat=loop!=0;state.gain=std::clamp(volume*.01f,0.f,1.f);}
void setOutputSize(int width,int height){state.outputWidth=std::clamp(width,1,4096);state.outputHeight=std::clamp(height,1,4096);}
bool frame(Frame &out,uint64_t previous){std::lock_guard<std::mutex> guard(state.mutex);if(previous==state.latest.serial)return false;out=state.latest;return true;}
std::string status(){std::lock_guard<std::mutex> guard(state.mutex);return state.message;}
Progress progress(){std::lock_guard<std::mutex> guard(state.mutex);return state.progress;}
ScreenLight screenLight(){std::lock_guard<std::mutex> guard(state.mutex);return {state.latest.colors,state.progress.loaded&&!state.latest.rgba.empty()};}
void shutdown(){state.quit=true;state.wake.notify_all();if(state.worker.joinable())state.worker.join();}
}
extern "C" void I_VideoShutdown(void){videoPlayer::shutdown();}
extern "C" int I_VideoOnWall(void){return videoPlayer::onWall;}
extern "C" int I_VideoSeekHotkey(int direction){return videoPlayer::seekShortcut(direction);}
