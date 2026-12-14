#pragma once
#include <array>
#include <algorithm>
namespace pocketCarousel {
enum Page { Books, Bible, Calendar, Weather, Games, Tools, Count };
struct State {
  int page=Books;
  std::array<int,Count> selected{};
  bool quick=false,chooser=false;
  int quickSelected=0,chooseSelected=0;
  bool personal=false,daily=true,games=true,today=true;
  int pageCount()const{return personal?2+int(today)+int(daily)+int(games):Count;}
  int pageAt(int i)const{
    if(!personal)return wrap(i,Count);
    if(i<=0)return Books;
    int n=1;
    if(today){if(i==n)return Calendar;++n;}
    if(daily){if(i==n)return Bible;++n;}
    if(games&&i==n)return Games;
    return Tools;
  }
  int pageIndex()const{for(int i=0;i<pageCount();++i)if(pageAt(i)==page)return i;return 0;}
  static constexpr int wrap(int n,int count){return count>0?(n%count+count)%count:0;}
  void stepPage(int direction){page=pageAt(wrap(pageIndex()+direction,pageCount()));}
  void openChooser(){quick=false;chooser=true;chooseSelected=pageIndex();}
  void choosePage(){page=pageAt(wrap(chooseSelected,pageCount()));chooser=false;}
  void openQuick(){chooser=false;quick=true;quickSelected=0;}
  void stepRow(int direction,int count){
    int& row=chooser?chooseSelected:quick?quickSelected:selected[page];
    row=wrap(row+direction,count);
  }
  int row(int count)const{return std::clamp(chooser?chooseSelected:quick?quickSelected:selected[page],0,std::max(0,count-1));}
  void back(){if(chooser)chooser=false;else if(quick)quick=false;else{page=Books;selected[Books]=0;}}
};
// Bounded viewport calculation: preserve at least one selectable row if
// the viewport has room, and keep the selected item visible.
struct Rows {
  int first=0,count=0,height=0;
  static constexpr Rows make(int available,int total,int selected,int preferred,int minimum){
    if(available<=0||total<=0||minimum<=0)return {};
    const int height=std::min(available,std::max(minimum,std::min(preferred,available/total)));
    const int count=std::min(total,available/height);
    return {std::clamp(selected-count/2,0,total-count),count,height};
  }
};
inline constexpr int shiftMonth(int serial,int direction){return std::clamp(serial+direction,2000*12,2100*12-1);}
}
