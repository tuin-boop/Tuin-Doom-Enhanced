#pragma once
namespace doom3d {
extern bool retroWideHudVisible;
extern GpuTextureRef retroWideHudTexture;
extern std::vector<Vertex> retroWideHudQuad;
void drawRetroHud(std::vector<unsigned> &out);
void buildRetroWideHud(float uiWidth,int screenWidth);
}
