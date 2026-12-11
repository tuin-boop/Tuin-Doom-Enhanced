#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "video_lighting.h"

namespace videoPlayer {
// Only these menu values are touched by the game thread. Decoding and audio
// belong to a lazy worker; no media framework is started at game startup.
extern int visible,loop,size,fullscreen,onWall;
extern float volume;
constexpr int seekStepSeconds=30;
struct Frame { int width=0,height=0;uint64_t serial=0;std::vector<unsigned> rgba;ScreenColors colors{}; };
struct ScreenLight {ScreenColors colors{};bool valid=false;};
ScreenLight screenLight();
struct Progress { double seconds=0,duration=0;bool loaded=false,paused=false,audio=false; };
Progress progress();
void choose();
void open(const char *path,bool keepWall=false);
void pause();
void restart();
void seekBack();
void seekForward();
bool seekShortcut(int direction);
void stop();
// Physical Use presses only: the caller filters keyboard repeat and menus.
bool useTap(uint64_t milliseconds);
void resetUseTaps();
void updateUseTaps(uint64_t milliseconds);
void setWallHandler(bool (*place)());
void pump();
// Physical display pixels, independent of the game's render-resolution scale.
void setOutputSize(int width,int height);
bool frame(Frame &out,uint64_t previous);
std::string status();
void shutdown();
}
