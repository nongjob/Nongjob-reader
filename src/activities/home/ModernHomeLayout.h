#pragma once

// Integer-only layout for button-operated portrait Home. No heap allocation.
namespace modern_home {
struct Tile { int x, y, width, height; };
struct Layout {
  int x=0, y=0, width=0, height=0, count=0, gap=8;
  constexpr int rows() const { return (count+1)/2; }
  constexpr int tileWidth() const { return (width-gap)/2; }
  constexpr int tileHeight() const {
    if (rows() <= 0) return 0;
    const int available = (height-(rows()-1)*gap)/rows();
    return available < 64 ? available : 64;
  }
  constexpr bool fits(int lineHeight) const {
    return count>0 && count<=8 && lineHeight>0 && tileWidth()>=100 &&
           tileHeight()>=2*lineHeight+8;
  }
  constexpr Tile tile(int i) const {
    return {x+(i%2)*(tileWidth()+gap), y+(i/2)*(tileHeight()+gap), tileWidth(), tileHeight()};
  }
};
// Single-column pages keep the active row on screen on button boards.
struct ListPage {
  int first=0, count=0, pages=0, page=0, rowHeight=0;
  constexpr static ListPage make(int total,int selected,int height,int minimum){
    if(total<=0||height<=0||minimum<=0)return {};
    const int capacity=height/minimum;
    if(capacity<=0)return {};
    const int n=capacity>total?total:capacity;
    const int safe=selected<0?0:selected>=total?total-1:selected;
    const int first=safe/n*n;
    return {first,(total-first<n?total-first:n),(total+n-1)/n,safe/n+1,height/n};
  }
};
}  // namespace modern_home
