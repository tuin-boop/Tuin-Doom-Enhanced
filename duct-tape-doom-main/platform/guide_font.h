#pragma once
#include <array>
#include <vector>
struct GuideGlyph {int w=0,h=0,advance=0;std::vector<unsigned char> pixels;};
bool guideSystemFont(std::array<std::array<GuideGlyph,95>,2> &fonts);
