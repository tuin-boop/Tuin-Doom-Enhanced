#pragma once
#include "../scene3d.h"
namespace doom3d {
extern std::vector<Vertex> handheldFlashlightVertices,handheldFlashlightBeam;
extern GpuTextureRef handheldFlashlightTexture;
void handheldFlashlightPrepare(const Uniforms &camera);
void handheldFlashlightShutdown();
bool handheldFlashlightLight(float position[3],float direction[3]);
}
