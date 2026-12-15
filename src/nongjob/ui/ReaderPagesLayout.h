#pragma once
#include <algorithm>
namespace nongjob::ui {
// Relative page geometry: actions never overlap cover or metadata.
struct ReadingHomeLayout {
  int coverHeight=0, coverWidth=0, metaTop=0, actionTop=0, actionHeight=0;
  static constexpr ReadingHomeLayout make(int w,int h,int small,int body,bool current) {
    if(w<100||h<=0||small<=0||body<=0)return {};
    const int rows=current?2:1;
    const int row=std::max(38,body+10);
    const int actionH=rows*row;
    if(h<actionH)return {};
    const int actionTop=h-actionH;
    if(!current)return {0,0,0,actionTop,row};
    // One title line and one compact metadata line free space for the cover.
    const int metaH=body+small+16;
    const int metaTop=std::max(0,actionTop-metaH);
    const int coverH=std::max(0,std::min(560,metaTop-6));
    return {coverH>=64?coverH:0,w-4,metaTop,actionTop,row};
  }
};
struct BookshelfLayout {
  int count=0, rows=0, cellWidth=0, cellHeight=0, coverHeight=0,
      coverWidth=0, gridTop=0, actionTop=0, actionHeight=0;
  static constexpr BookshelfLayout make(int w,int h,int small,int body,int recent) {
    recent=std::clamp(recent,0,4);
    if(w<160||h<=0||small<=0||body<=0)return {};
    const int actionH=std::max(38,body+10);
    if(h<3*actionH)return {};
    const int actionTop=h-3*actionH;
    const int gridTop=small+8,rows=(recent+1)/2,cellW=(w-10)/2;
    if(!recent)return {0,0,cellW,0,0,0,gridTop,actionTop,actionH};
    const int cellH=(actionTop-gridTop-6)/rows;
    const int coverH=std::min({226,cellH-small-10,(cellW-14)*3/2});
    if(coverH<64)return {};
    return {recent,rows,cellW,cellH,coverH,std::min(cellW-14,coverH*2/3),gridTop,actionTop,actionH};
  }
};
} // namespace nongjob::ui
