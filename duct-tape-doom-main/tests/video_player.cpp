#include "../platform/video_player.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cmath>
#include <functional>
#include <cstring>

static bool waitFor(const std::function<bool()> &condition,int ms=10000){
    auto until=SDL_GetTicks()+ms;
    do {videoPlayer::pump();if(condition())return true;SDL_Delay(10);}while(SDL_GetTicks()<until);
    fprintf(stderr,"Video status: %s\n",videoPlayer::status().c_str());return false;
}
#define CHECK(test) do{if(!(test)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#test);videoPlayer::shutdown();SDL_Quit();return 1;}}while(0)
int main(int argc,char **argv){
    if(argc<2){fprintf(stderr,"Usage: doom-video-tests test-quadrants-with-audio.mp4|webm [--real]\n");return 2;}
    std::vector<unsigned> colors(24*16,0xff000000u);
    auto black=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(auto band:black)for(float value:band)CHECK(value==0);
    std::fill(colors.begin(),colors.end(),0xffffffffu);
    auto white=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(auto band:white)for(float value:band)CHECK(std::abs(value-1)<.001f);
    std::fill(colors.begin(),colors.end(),0xff808080u);
    auto grey=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(auto band:grey)for(float value:band)CHECK(value>.49f&&value<.51f);
    for(int y=0;y<16;++y)for(int x=0;x<24;++x)colors[y*24+x]=0xff000000u|(255u<<((x/8)*8));
    auto bands=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(int band=0;band<videoPlayer::screenRegions;++band)for(int channel=0;channel<3;++channel)CHECK(std::abs(bands[band][channel]-(band%3==channel?1.f:0.f))<.001f);
    std::fill(colors.begin(),colors.end(),0xff000000u);
    for(int band=0;band<videoPlayer::screenRegions;++band)for(int y=0;y<4;++y)colors[((band/3)*8+y)*24+(band%3)*8]=0xff0070ffu;
    auto flame=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(auto band:flame){CHECK(band[0]>.24f);CHECK(band[1]>.04f&&band[1]<band[0]*.25f);CHECK(band[2]==0);}
    // A mostly dark-blue picture keeps its hue despite brighter orange alerts.
    for(int y=0;y<16;++y)for(int x=0;x<24;++x)colors[y*24+x]=x%8<2?0xff0070ffu:0xff800000u;
    auto majority=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(auto band:majority){CHECK(band[2]>.6f);CHECK(band[0]<.03f&&band[1]<.03f);}
    for(int y=0;y<16;++y)for(int x=0;x<24;++x)colors[y*24+x]=y<8?0xff0070ffu:0xff800000u;
    auto spatial=videoPlayer::sampleScreenColors(colors.data(),24,16);
    for(int column=0;column<3;++column){CHECK(spatial[column][0]>.9f);CHECK(spatial[3+column][2]>.49f&&spatial[3+column][0]==0);}
    CHECK(SDL_Init(SDL_INIT_AUDIO));
    videoPlayer::volume=0;videoPlayer::pump(); // Exercise audio decoding without sounding test tones on the user's speakers.
    CHECK(!videoPlayer::progress().loaded&&videoPlayer::visible==0);
    CHECK(!videoPlayer::seekShortcut(1));
    videoPlayer::open(argv[1]);
    videoPlayer::Frame frame;
    CHECK(waitFor([&]{return videoPlayer::frame(frame,0)&&!frame.rgba.empty();}));
    if(argc>2&&!strcmp(argv[2],"--resolution")){
        CHECK(frame.width==640&&frame.height==360);
        auto resized=[&](int w,int h){return waitFor([&]{videoPlayer::frame(frame,frame.serial);return frame.width==w&&frame.height==h;});};
        videoPlayer::setOutputSize(1920,1080);CHECK(resized(1920,1080));
        videoPlayer::setOutputSize(3840,2160);CHECK(resized(3840,2160));
        CHECK(frame.rgba.size()==size_t(3840)*2160);
        unsigned top=frame.rgba[540*3840+960],bottom=frame.rgba[1620*3840+960];
        CHECK((top&255)>200&&((bottom>>16)&255)>200);
        videoPlayer::setOutputSize(7680,4320);SDL_Delay(150);videoPlayer::frame(frame,frame.serial);
        CHECK(frame.width==3840&&frame.height==2160); // never upscale beyond the source
        videoPlayer::setOutputSize(640,360);CHECK(resized(640,360));
        videoPlayer::shutdown();SDL_Quit();puts("PASS adaptive video resolution: overlay, 1080p, native 4K, no upscaling and return to overlay");return 0;
    }
    CHECK(frame.width==320&&frame.height==(argc>2?240:180));
    if(argc==2){
    unsigned top=frame.rgba[45*320+80],bottom=frame.rgba[135*320+80];
    CHECK((top&255)>200&&((top>>16)&255)<30); // red top-left: RGBA ordering and orientation
    CHECK(((bottom>>16)&255)>200&&(bottom&255)<30); // blue bottom-left
    }
    CHECK(videoPlayer::progress().audio);
    CHECK(waitFor([]{return videoPlayer::screenLight().valid;}));
    if(argc==2){auto light=videoPlayer::screenLight();CHECK(light.colors[0][0]>.9f&&light.colors[0][1]<.04f&&light.colors[0][2]<.04f);CHECK(light.colors[3][2]>.9f&&light.colors[3][0]<.04f);CHECK(light.colors[2][1]>.35f&&std::abs(light.colors[2][1]-float((frame.rgba[45*320+240]>>8)&255)/255)<.03f);}
    CHECK(waitFor([]{return videoPlayer::progress().seconds>.25;}));
    videoPlayer::pause();CHECK(waitFor([]{return videoPlayer::progress().paused;}));
    auto frozen=videoPlayer::progress().seconds;SDL_Delay(150);
    CHECK(std::abs(videoPlayer::progress().seconds-frozen)<.03);
    videoPlayer::pause();CHECK(waitFor([&]{return videoPlayer::progress().seconds>frozen+.1;}));
    CHECK(videoPlayer::seekShortcut(1));CHECK(waitFor([]{auto seconds=videoPlayer::progress().seconds;return seconds>29&&seconds<32;}));
    CHECK(videoPlayer::seekShortcut(-1));CHECK(waitFor([]{return videoPlayer::progress().seconds<2;}));
    videoPlayer::visible=0;videoPlayer::pump();CHECK(waitFor([]{return videoPlayer::progress().paused;}));
    CHECK(!videoPlayer::seekShortcut(1));
    videoPlayer::visible=1;videoPlayer::pump();CHECK(waitFor([]{return !videoPlayer::progress().paused;}));
    videoPlayer::seekForward();CHECK(waitFor([]{return videoPlayer::progress().seconds>29;}));
    videoPlayer::seekForward();CHECK(waitFor([]{return videoPlayer::status().find("finished")!=std::string::npos;}));
    videoPlayer::loop=1;videoPlayer::pump();videoPlayer::restart();CHECK(waitFor([]{return !videoPlayer::progress().paused&&videoPlayer::progress().seconds<2;}));
    videoPlayer::seekForward();CHECK(waitFor([]{return videoPlayer::progress().seconds>29;}));
    videoPlayer::seekForward();CHECK(waitFor([]{return videoPlayer::progress().seconds<2&&!videoPlayer::progress().paused;}));
    videoPlayer::stop();CHECK(waitFor([]{return !videoPlayer::progress().loaded;}));
    CHECK(!videoPlayer::screenLight().valid);
    videoPlayer::open("this-video-does-not-exist.mp4");
    CHECK(waitFor([]{return videoPlayer::status().find("Cannot play")!=std::string::npos;}));
    videoPlayer::open(argv[1]);CHECK(waitFor([]{return videoPlayer::progress().loaded;}));
    CHECK(!videoPlayer::fullscreen);
    CHECK(!videoPlayer::useTap(1000));CHECK(!videoPlayer::useTap(1200));CHECK(!videoPlayer::useTap(1400));
    CHECK(!videoPlayer::useTap(2200)); // slow fourth press starts a new sequence
    CHECK(!videoPlayer::fullscreen);
    CHECK(!videoPlayer::useTap(2400));CHECK(!videoPlayer::useTap(2600));CHECK(videoPlayer::useTap(2800));
    CHECK(videoPlayer::fullscreen&&videoPlayer::visible);
    CHECK(!videoPlayer::useTap(3000));CHECK(!videoPlayer::useTap(3200));CHECK(!videoPlayer::useTap(3400));
    CHECK(videoPlayer::useTap(3600));
    CHECK(!videoPlayer::fullscreen&&!videoPlayer::visible);
    CHECK(waitFor([]{return !videoPlayer::progress().loaded;}));
    CHECK(!videoPlayer::useTap(3800)); // no video: ordinary Use remains available
    videoPlayer::open(argv[1]);CHECK(waitFor([]{return videoPlayer::progress().loaded;}));
    CHECK(!videoPlayer::fullscreen&&videoPlayer::visible);
    CHECK(!videoPlayer::useTap(4000));CHECK(!videoPlayer::useTap(4200));
    videoPlayer::resetUseTaps(); // focus loss or opening a menu cancels the gesture
    CHECK(!videoPlayer::useTap(4400));CHECK(!videoPlayer::useTap(4600));CHECK(!videoPlayer::fullscreen);
    videoPlayer::setWallHandler(+[](){return true;});
    CHECK(!videoPlayer::useTap(5000));CHECK(!videoPlayer::useTap(5200));CHECK(videoPlayer::useTap(5400));
    CHECK(!videoPlayer::onWall); // wait briefly to distinguish 3 from 4
    videoPlayer::updateUseTaps(5801);CHECK(videoPlayer::onWall&&!videoPlayer::fullscreen);
    videoPlayer::Frame previous;videoPlayer::frame(previous,0);
    videoPlayer::open(argv[1],true);videoPlayer::pump();
    CHECK(videoPlayer::onWall&&videoPlayer::visible&&!videoPlayer::fullscreen);
    CHECK(waitFor([&]{return videoPlayer::frame(frame,previous.serial)&&!frame.rgba.empty();}));
    CHECK(videoPlayer::onWall&&videoPlayer::progress().loaded);
    videoPlayer::open("this-replacement-does-not-exist.webm",true);
    CHECK(waitFor([]{return videoPlayer::status().find("Cannot change video")!=std::string::npos;}));
    CHECK(videoPlayer::onWall&&videoPlayer::progress().loaded&&videoPlayer::screenLight().valid);
    CHECK(!videoPlayer::useTap(6000));CHECK(!videoPlayer::useTap(6200));CHECK(!videoPlayer::useTap(6400));
    CHECK(videoPlayer::useTap(6600));CHECK(!videoPlayer::visible&&!videoPlayer::onWall);
    CHECK(waitFor([]{return !videoPlayer::progress().loaded;}));
    videoPlayer::open(argv[1]);CHECK(waitFor([]{return videoPlayer::progress().loaded;}));
    CHECK(!videoPlayer::useTap(7000));CHECK(!videoPlayer::useTap(7200));CHECK(videoPlayer::useTap(7400));
    CHECK(videoPlayer::useTap(7600));CHECK(videoPlayer::fullscreen&&!videoPlayer::onWall); // fourth overrides the wall
    videoPlayer::setWallHandler(nullptr);
    videoPlayer::shutdown();SDL_Quit();
    puts("PASS video/audio playback, gestures, wall replacement, invalid replacement recovery and screen colors");return 0;
}
