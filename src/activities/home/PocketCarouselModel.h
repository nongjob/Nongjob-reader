#pragma once
#include <array>
#include <algorithm>
namespace pocketCarousel {
enum Page { Books, Bible, Calendar, Weather, Games, Tools, LibraryPage, Count };
// Only optional pages are reordered; Home, Library and Tools stay reachable.
inline constexpr std::array<std::array<int,3>,6> optionalOrders={{{Calendar,Bible,Games},{Calendar,Games,Bible},{Bible,Calendar,Games},{Bible,Games,Calendar},{Games,Calendar,Bible},{Games,Bible,Calendar}}};
constexpr int validOrder(int n){return n>=0&&n<6?n:0;}
constexpr int moveOptionalUp(int order,int row){
  if(row<1||row>2)return validOrder(order);
  auto a=optionalOrders[validOrder(order)];
  const int tmp=a[row];a[row]=a[row-1];a[row-1]=tmp;
  for(int i=0;i<6;++i)if(a[0]==optionalOrders[i][0]&&a[1]==optionalOrders[i][1]&&a[2]==optionalOrders[i][2])return i;
  return 0;
}
struct State {
  int page=Books;
  std::array<int,Count> selected{};
  bool quick=false,chooser=false;
  int quickSelected=0,chooseSelected=0;
  bool personal=false,daily=true,games=true,today=true;
  int order=0;
  bool enabled(int p)const{return p==Calendar?today:p==Bible?daily:p==Games?games:true;}
  int pageCount()const{return personal?3+int(today)+int(daily)+int(games):Count-1;}
  int pageAt(int i)const{
    if(!personal)return wrap(i,Count-1);
    if(i<=0)return Books;
    if(i==1)return LibraryPage;
    int n=2;
    for(int p:optionalOrders[validOrder(order)])if(enabled(p)){if(i==n)return p;++n;}
    return Tools;
  }
  void normalize(){if(!enabled(page))page=Tools;if(chooser)chooseSelected=std::clamp(chooseSelected,0,pageCount()-1);}
  int pageIndex()const{for(int i=0;i<pageCount();++i)if(pageAt(i)==page)return i;return 0;}
  static constexpr int wrap(int n,int count){return count>0?(n%count+count)%count:0;}
  void stepPage(int direction){page=pageAt(wrap(pageIndex()+direction,pageCount()));}
  // Side rocker moves pages; front arrows move the selection. In a modal,
  // either pair navigates rows, never the underlying page.
  void direction(bool side,int delta,int count){if(side&&!quick&&!chooser)stepPage(delta);else stepRow(delta,count);}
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
// Cover-first layout with bounded geometry. Metadata and the two actions are
// reserved before allocating cover space, so no title or button is pushed off.
struct CoverLayout {
  int coverHeight=0,coverWidth=0,gap=0;
  static constexpr CoverLayout make(int width,int available,int body,int small,int actionHeight){
    if(width<=24||available<=0||body<=0||small<=0)return {};
    const int gap=8;
    const int reserve=2*small+2*body+2*actionHeight+4*gap;
    const int h=std::min({480,std::max(0,available-reserve),(width-24)*3/2});
    return {h,h*2/3,gap};
  }
};
constexpr int recentCount(int n){return std::clamp(n,0,4);}
constexpr int homeActions(bool current){return current?2:1;}
constexpr int libraryActions(int n){return recentCount(n)+3;}
struct ShelfLayout {
  int columns=0,rows=0,coverHeight=0,cellWidth=0,cellHeight=0;
  static constexpr ShelfLayout make(int width,int available,int n,int line,int actionHeight){
    n=recentCount(n);
    if(n==0||width<150||line<=0||actionHeight<=0)return {};
    const int cols=2,rows=(n+cols-1)/cols,cw=(width-12)/cols;
    const int h=std::min({176,(cw-12)*3/2,(available-3*actionHeight-10)/rows-line-12});
    if(h<64)return {};
    return {cols,rows,h,cw,h+line+12};
  }
};
constexpr int bilingualLines(int available,int line,int rowHeight){
  return line>0?std::max(0,(available-3*rowHeight-14)/(2*line)):0;
}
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
struct Tiles {
  int first=0,count=0,columns=0,height=0;
  static constexpr Tiles make(int available,int width,int total,int selected,int preferred,int minimum){
    if(available<=0||width<=0||total<=0||minimum<=0)return {};
    const int columns=width>=240?2:1;
    const int lines=(total+columns-1)/columns;
    const auto rows=Rows::make(available,lines,std::clamp(selected,0,total-1)/columns,preferred,minimum);
    const int first=rows.first*columns;
    return {first,std::min(total-first,rows.count*columns),columns,rows.height};
  }
};
constexpr int dailyAction(int row,int count,bool bible){
  if(row<0||row>=count||count<3)return -1;
  if(bible){constexpr int map[]={0,3,7,1,2,4,5,6};return count==8?map[row]:-1;}
  return row==1?count-1:row>=2?row-1:0;
}
// Fast list jumps never wrap across the beginning/end.
constexpr int jumpRow(int selected,int direction,int count,int step=10){
  return count<=0?0:std::clamp(std::clamp(selected,0,count-1)+(direction<0?-step:step),0,count-1);
}
inline constexpr int shiftMonth(int serial,int direction){return std::clamp(serial+direction,2000*12,2100*12-1);}
}
