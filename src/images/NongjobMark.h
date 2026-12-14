#pragma once
#include <GfxRenderer.h>
namespace nongjobMark {
inline void disk(GfxRenderer& r,int cx,int cy,int radius){
  for(int dy=-radius;dy<=radius;++dy){
    int dx=radius;
    while(dx*dx+dy*dy>radius*radius)--dx;
    r.drawLine(cx-dx,cy+dy,cx+dx,cy+dy,true);
  }
}
inline void draw(GfxRenderer& r,int x,int y){
  disk(r,x+60,y+73,40);disk(r,x+24,y+30,24);disk(r,x+96,y+30,24);
}
}
