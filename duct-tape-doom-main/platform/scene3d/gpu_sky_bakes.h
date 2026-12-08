#pragma once
#include <array>
#include <vector>
#include <cstdint>
namespace doom3d {
struct GpuAmbientSample {float x,y,z;int sector;float normal[3];uint32_t seed;};
bool gpuAmbientBake(const std::vector<GpuAmbientSample>&,float,std::vector<std::array<float,2>>&);
}
