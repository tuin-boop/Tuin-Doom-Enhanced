#ifndef DOOM_TELEPORTER_PREVIEW_H
#define DOOM_TELEPORTER_PREVIEW_H
#include "../scene3d.h"
namespace doom3d {
struct TeleporterPreview {
    bool active=false,update=false;
    int line=-1,level=-1;
    Uniforms camera{};
    std::vector<Vertex> surface,rim;
    std::map<int,std::vector<Vertex>> sprites;
    std::vector<VoxelInstance> voxels;
};
extern TeleporterPreview teleporterPreview;
void teleporterPreviewPrepare(const Uniforms &camera);
void teleporterPreviewReset();
void teleporterPreviewTestCamera(Uniforms &camera);
}
#endif
