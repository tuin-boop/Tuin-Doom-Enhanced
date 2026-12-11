#pragma once
#include "../scene3d.h"
#include <string>
namespace doom3d {
struct PictureWallDraw {GpuTextureRef texture;std::vector<Vertex> vertices;};
extern std::vector<PictureWallDraw> pictureWallDraws;
void pictureWallChoose();
void pictureWallLoad(const char *path);
void pictureWallPump();
void pictureWallBuild(const Uniforms &camera);
void pictureWallCancelPreview();
void pictureWallRemoveTarget();
void pictureWallClear();
void pictureWallShutdown();
std::string pictureWallStatus();
GpuTextureRef pictureWallPreview(int &width,int &height,bool &fullscreen);
}
