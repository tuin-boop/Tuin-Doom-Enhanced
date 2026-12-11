#pragma once
#include "../scene3d.h"
extern "C" {
int I_GraffitiEquipped(void);
void I_GraffitiFire(int source,int down);
void I_GraffitiRelease(void);
void I_GraffitiPutAway(void);
}
namespace doom3d {
struct GraffitiDraw {GpuTextureRef texture;std::vector<Vertex> vertices;};
extern std::vector<GraffitiDraw> graffitiDraws;
extern std::vector<Vertex> graffitiMist;
extern std::vector<Vertex> graffitiCan;
extern int graffitiColor;
extern float graffitiRed,graffitiGreen,graffitiBlue,graffitiSize,graffitiPressure;
void graffitiEquip();
void graffitiClear();
void graffitiShutdown();
void graffitiBuild(const Uniforms &camera);
bool graffitiVisible();
bool graffitiSpraying();
void graffitiCanBuild(const Uniforms &camera);
std::array<float,3> graffitiNozzle(const Uniforms &camera);
std::array<float,3> graffitiPaintColor();
}
