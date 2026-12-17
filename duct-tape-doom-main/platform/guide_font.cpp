// Rasterize the installed Windows font; no Microsoft font file is bundled.
#include "guide_font.h"
#include <algorithm>
#include <cstring>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
bool guideSystemFont(std::array<std::array<GuideGlyph,95>,2> &fonts){
 bool success=false;
#ifdef _WIN32

 HDC dc=CreateCompatibleDC(nullptr);
 if(dc){
  for(int size=0;size<2;++size){
   HFONT font=CreateFontW(size?-16:-11,0,0,0,size?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,
       OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,FIXED_PITCH|FF_MODERN,L"Lucida Console");
   HGDIOBJ oldFont=SelectObject(dc,font);
   BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=32;
   info.bmiHeader.biHeight=-32;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
   void *bits=nullptr;HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
   HGDIOBJ oldBitmap=SelectObject(dc,bitmap);SetBkColor(dc,RGB(0,0,0));SetTextColor(dc,RGB(255,255,255));
   if(font&&bitmap&&bits)for(int c=32;c<127;++c){
    char letter=(char)c;SIZE extent{};GetTextExtentPoint32A(dc,&letter,1,&extent);
    memset(bits,0,32*32*4);TextOutA(dc,0,0,&letter,1);GdiFlush();
    auto &g=fonts[size][c-32];g.w=std::min(32,(int)extent.cx);g.h=std::min(32,(int)extent.cy);g.advance=g.w;
    for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x)g.pixels.push_back(((unsigned*)bits)[y*32+x]&255);
   }
   SelectObject(dc,oldBitmap);if(bitmap)DeleteObject(bitmap);SelectObject(dc,oldFont);if(font)DeleteObject(font);
  }
  DeleteDC(dc);success=fonts[0]['A'-32].advance>0;
 }

#endif
 return success;
}
