#pragma once
namespace doom3d {
constexpr int quakeMarkTextureBase=100000032;
constexpr int quakeMarkScorches=3,quakeMarkChips=5,quakeMarkSize=256;
inline bool quakeMarkMaterial(int key){return key>=quakeMarkTextureBase&&key<quakeMarkTextureBase+quakeMarkScorches+quakeMarkChips;}
}
