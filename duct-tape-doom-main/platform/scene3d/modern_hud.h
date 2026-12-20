// Accelerated HUD entry point; the two Retro styles own their crisp overlay.
#pragma once
#include "retro_hud.h"
extern "C" int Arcade_MenuOpen(void);
namespace doom3d {
inline void modernHud(std::vector<unsigned>&) {
    if(!worldPending||menuactive||automapactive||pdaActive||Arcade_MenuOpen())return;
    drawRetroHud();
}
}
