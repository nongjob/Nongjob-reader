#pragma once
#include <array>
#include <algorithm>
namespace pocketCarousel {
enum Page { Books, Bible, Calendar, Weather, Games, Tools, Count };
struct State {
  int page=Books;
  std::array<int,Count> selected{};
  bool quick=false;
  int quickSelected=0;
  static constexpr int wrap(int n,int count){return count>0?(n%count+count)%count:0;}
  void stepPage(int direction){page=wrap(page+direction,Count);}
  void stepRow(int direction,int count){
    int& row=quick?quickSelected:selected[page];
    row=wrap(row+direction,count);
  }
  int row(int count)const{return std::clamp(quick?quickSelected:selected[page],0,std::max(0,count-1));}
  void back(){if(quick)quick=false;else{page=Books;selected[Books]=0;}}
};
inline constexpr int shiftMonth(int serial,int direction){return std::clamp(serial+direction,2000*12,2100*12-1);}
}
