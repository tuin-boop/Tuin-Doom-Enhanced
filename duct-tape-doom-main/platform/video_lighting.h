#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace videoPlayer {
constexpr int screenColumns=3,screenRows=2,screenRegions=screenColumns*screenRows;
using ScreenColors=std::array<std::array<float,3>,screenRegions>;
// Vote for hue by visible picture area, independently of pixel brightness.
// Brightness controls light energy, not which color wins. Six regions let
// a blue lower picture illuminate the floor beneath warm overlays above it.
inline ScreenColors sampleScreenColors(const unsigned *rgba,int width,int height){
    ScreenColors colors{};if(!rgba||width<=0||height<=0)return colors;
    constexpr int columns=8,rows=8,hues=12,neutral=hues;
    for(int band=0;band<screenRegions;++band){
      std::array<int,hues+1> votes{};
      std::array<std::array<float,3>,hues+1> tint{};
      float energy=0;
      for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
        int sx=std::min(width-1,(((band%screenColumns)*columns+x)*2+1)*width/(2*screenColumns*columns));
        int sy=std::min(height-1,(((band/screenColumns)*rows+y)*2+1)*height/(2*screenRows*rows));
        unsigned pixel=rgba[sy*width+sx];
        std::array<float,3> rgb;
        for(int channel=0;channel<3;++channel)rgb[channel]=((pixel>>(channel*8))&255)/255.f;
        float peak=std::max({rgb[0],rgb[1],rgb[2]});
        energy+=peak*peak;
        if(peak<.04f)continue; // black does not emit a competing hue
        float delta=peak-std::min({rgb[0],rgb[1],rgb[2]});
        int hue=neutral;
        if(delta/peak>.18f){
            float turn=peak==rgb[0]?(rgb[1]-rgb[2])/delta:peak==rgb[1]?2+(rgb[2]-rgb[0])/delta:4+(rgb[0]-rgb[1])/delta;
            if(turn<0)turn+=6;
            hue=std::min(hues-1,(int)(turn*hues/6));
        }
        ++votes[hue];
        for(int channel=0;channel<3;++channel)tint[hue][channel]+=rgb[channel]*rgb[channel]/(peak*peak);
      }
      int dominant=(int)(std::max_element(votes.begin(),votes.end())-votes.begin());
      if(!votes[dominant])continue;
      colors[band]=tint[dominant];
      if(dominant!=neutral)for(int neighbor:{(dominant+hues-1)%hues,(dominant+1)%hues})
          for(int channel=0;channel<3;++channel)colors[band][channel]+=tint[neighbor][channel];
      float peak=std::max({colors[band][0],colors[band][1],colors[band][2]});
      float strength=std::sqrt(energy/(columns*rows));
      for(float &channel:colors[band])channel=channel/peak*strength;
    }
    return colors;
}
}
