#pragma once
#include <GfxRenderer.h>
#include <algorithm>
namespace hybridArt {
// Original static line art. Coordinates normalized to 100 units; no image RAM.
inline void draw(GfxRenderer& r,int style,int x,int y,int size){
  if(size<40)return;
  auto px=[&](int a){return x+a*size/100;};auto py=[&](int a){return y+a*size/100;};
  auto line=[&](int a,int b,int c,int d,int thick=1){r.drawLine(px(a),py(b),px(c),py(d),thick,true);};
  auto ring=[&](int a,int b,int d,int thick=1){const int n=std::max(2,d*size/100);r.drawRoundedRect(px(a),py(b),n,n,thick,n/2,true);};
  if(style==0){
    ring(58,9,28,2);line(6,67,36,29,2);line(36,29,61,67,2);line(49,48,65,35);line(65,35,94,67,2);
    line(26,42,36,29);line(36,29,45,43);line(26,42,36,38);line(36,38,45,43);
    for(int i=0;i<5;++i)line(5+i*7,73+i*5,95-i*7,73+i*5);
  }else{
    ring(13,13,74,2);ring(27,27,46);ring(39,39,22,2);
    line(12,84,86,12,2);line(5,50,19,50);line(81,50,95,50);line(50,5,50,19);line(50,81,50,95);
    const int n=std::max(3,size/12);r.fillRect(px(72),py(21),n,n,true);r.fillRect(px(20),py(70),n,n,true);
  }
}
}
