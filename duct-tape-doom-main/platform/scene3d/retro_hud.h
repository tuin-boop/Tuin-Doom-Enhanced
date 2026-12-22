#pragma once
namespace doom3d {
extern bool retroWideHudVisible,retroHudVisible;
extern GpuTextureRef retroHudTexture;
extern std::vector<Vertex> retroHudQuad;
extern GpuTextureRef retroWideHudTexture;
extern std::vector<Vertex> retroWideHudQuad;
void drawRetroHud();
void beginRetroHudChange(int from,int to);
float retroHudStatusHeight();
float retroHudWorldStatusHeight();
void buildRetroWideHud(float uiWidth,int screenWidth);
}
