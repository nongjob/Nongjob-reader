#pragma once
#include <GfxRenderer.h>
#include "activities/boot_sleep/CalmDashboardModel.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "components/icons/book.h"
#include "components/icons/bookmark.h"
#include <algorithm>

namespace companionMenu {
enum class Icon { Book, Bookmark, Calendar, Weather, Stats, Game, Cards, Grid, Search, Location, Sleep, Theme, Pack, Help, Moon, Refresh, Text };
inline void icon(GfxRenderer& r,Icon type,int x,int y){
  switch(type){
    case Icon::Book:r.drawIcon(BookIcon,x,y,32);break;
    case Icon::Bookmark:r.drawIcon(BookmarkIcon,x,y,32);break;
    case Icon::Calendar:
      r.drawRect(x+2,y+6,28,24);r.drawLine(x+2,y+12,x+29,y+12,true);
      r.drawLine(x+9,y+2,x+9,y+8,2,true);r.drawLine(x+23,y+2,x+23,y+8,2,true);
      for(int i=0;i<2;++i)for(int j=0;j<3;++j)r.fillRect(x+7+j*7,y+16+i*6,3,3,true);
      break;
    case Icon::Weather:
      r.drawRoundedRect(x+1,y+14,30,13,1,6,true);r.drawRoundedRect(x+8,y+5,17,17,1,7,true);
      r.fillRect(x+9,y+14,15,8,false);break;
    case Icon::Stats:
      r.drawLine(x+2,y+29,x+31,y+29,true);
      for(int i=0;i<3;++i)r.fillRect(x+5+i*9,y+22-i*7,5,7+i*7,true);
      break;
    case Icon::Game:
      r.drawRoundedRect(x,y+7,32,19,1,5,true);
      r.drawLine(x+5,y+16,x+13,y+16,true);r.drawLine(x+9,y+12,x+9,y+20,true);
      r.fillRect(x+21,y+12,3,3,true);r.fillRect(x+25,y+18,3,3,true);break;
    case Icon::Cards:
      r.drawRoundedRect(x+2,y+2,19,26,1,3,true);
      r.fillRect(x+11,y+6,19,26,false);r.drawRoundedRect(x+11,y+6,19,26,1,3,true);
      r.drawText(UI_10_FONT_ID,x+14,y+8,"A");break;
    case Icon::Grid:
      r.drawRect(x+2,y+2,28,28);for(int i=1;i<3;++i){r.drawLine(x+2+i*9,y+2,x+2+i*9,y+29,true);r.drawLine(x+2,y+2+i*9,x+29,y+2+i*9,true);}break;
    case Icon::Search:
      r.drawRoundedRect(x+1,y+1,22,22,2,10,true);r.drawLine(x+19,y+19,x+31,y+31,2,true);break;
    case Icon::Sleep:
      r.drawRoundedRect(x+1,y+3,30,25,1,5,true);
      r.drawLine(x+6,y+25,x+14,y+16,true);r.drawLine(x+14,y+16,x+21,y+23,true);
      r.drawLine(x+21,y+23,x+27,y+17,true);r.drawRoundedRect(x+20,y+7,6,6,1,3,true);break;
    case Icon::Theme:
      r.drawRoundedRect(x+2,y+2,28,28,1,8,true);
      for(int i=0;i<3;++i)r.drawRoundedRect(x+6+i*7,y+7,5,17,1,2,true);
      r.fillRect(x+14,y+8,3,15,true);break;
    case Icon::Pack:
      r.drawRoundedRect(x+4,y+4,24,24,1,4,true);
      r.drawLine(x+4,y+12,x+27,y+12,true);r.drawLine(x+16,y+4,x+16,y+12,true);
      r.drawRoundedRect(x+12,y+17,8,5,1,2,true);break;
    case Icon::Help:
      r.drawRoundedRect(x+2,y+2,28,28,1,12,true);
      r.drawLine(x+16,y+14,x+16,y+24,2,true);r.fillRect(x+15,y+8,3,3,true);break;
    case Icon::Moon:
      r.drawRoundedRect(x+3,y+3,25,25,2,11,true);
      r.fillRect(x+15,y,16,16,false);r.drawLine(x+15,y+3,x+15,y+11,true);
      r.drawLine(x+15,y+11,x+23,y+16,true);r.drawLine(x+23,y+16,x+28,y+16,true);break;
    case Icon::Refresh:
      r.drawRoundedRect(x+5,y+5,22,22,2,9,true);
      r.fillRect(x+20,y+2,10,9,false);r.drawLine(x+28,y+3,x+28,y+12,2,true);
      r.drawLine(x+28,y+12,x+19,y+12,2,true);break;
    case Icon::Text:
      r.drawLine(x+4,y+26,x+13,y+5,2,true);r.drawLine(x+13,y+5,x+22,y+26,2,true);
      r.drawLine(x+8,y+17,x+18,y+17,true);r.drawLine(x+24,y+12,x+29,y+12,true);
      r.drawLine(x+26,y+12,x+26,y+26,true);break;
    case Icon::Location:
      r.drawRoundedRect(x+6,y+1,20,20,1,9,true);r.drawLine(x+8,y+18,x+16,y+30,true);r.drawLine(x+24,y+18,x+16,y+30,true);r.drawRect(x+13,y+8,6,6);break;
  }
}
// Static monochrome book companion; no image assets or heap allocation.
inline void bookBuddy(GfxRenderer& r,int x,int y,int size){
  if(size<40)return;
  auto px=[&](int v){return x+v*size/100;};
  auto py=[&](int v){return y+v*size/100;};
  auto line=[&](int a,int b,int c,int d){r.drawLine(px(a),py(b),px(c),py(d),2,true);};
  r.drawRoundedRect(px(14),py(19),size*72/100,size*64/100,2,6,true);
  line(23,25,23,77);line(77,25,77,77);line(50,20,50,35);
  r.fillRect(px(34),py(43),std::max(2,size/18),std::max(2,size/14),true);
  r.fillRect(px(61),py(43),std::max(2,size/18),std::max(2,size/14),true);
  line(43,57,50,62);line(50,62,57,57);
  line(28,83,24,92);line(72,83,76,92);
  line(8,7,8,17);line(3,12,13,12);line(91,6,91,16);line(86,11,96,11);
}
inline Icon toolIcon(int i){
  constexpr Icon icons[]={Icon::Pack,Icon::Sleep,Icon::Theme,Icon::Refresh,Icon::Help,Icon::Grid,Icon::Search,Icon::Stats,Icon::Theme,Icon::Help};
  return i>=0&&i<10?icons[i]:Icon::Pack;
}
inline int rowHeight(GfxRenderer& r,calmDashboard::MenuTheme theme){
  return std::max(theme==calmDashboard::MenuTheme::Cards?82:theme==calmDashboard::MenuTheme::CoverFocus?66:54,r.getLineHeight(UI_12_FONT_ID)+20);
}
inline void row(GfxRenderer& r,int x,int y,int w,int h,calmDashboard::MenuTheme theme,bool active,const char* label,Icon glyph){
  if(w<90||h<36)return;
  if(theme==calmDashboard::MenuTheme::Cards||theme==calmDashboard::MenuTheme::CoverFocus)r.drawRoundedRect(x,y+2,w,h-5,active?2:1,6,true);
  else r.drawLine(x,y,x+w-1,y,true);
  if(active)r.fillRect(x+4,y+8,3,h-16,true);
  icon(r,glyph,x+12,y+(h-32)/2);
  const int lh=r.getLineHeight(UI_12_FONT_ID);
  const auto text=r.truncatedText(UI_12_FONT_ID,label,w-72);
  r.drawText(UI_12_FONT_ID,x+53,y+(h-lh)/2,text.c_str(),true,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
  const int ax=x+w-12,ay=y+h/2;
  r.drawLine(ax-4,ay-5,ax+1,ay,true);r.drawLine(ax+1,ay,ax-4,ay+5,true);
}
// Shared text-only list styling for settings, content and support.
inline void textRow(GfxRenderer& r,int x,int y,int w,int h,bool active,const char* label,int lines=2){
  if(w<44||h<16)return;
  if(active){r.drawRoundedRect(x,y+1,w,h-3,2,5,true);if(h>18)r.fillRect(x+5,y+6,3,h-14,true);}
  else r.drawLine(x+8,y+h-1,x+w-8,y+h-1,true);
  const int body=r.getLineHeight(UI_12_FONT_ID);
  const int n=std::max(1,std::min(lines,(h-6)/std::max(1,body)));
  const auto text=r.wrappedText(UI_12_FONT_ID,label,w-30,n);
  const int top=y+std::max(2,(h-static_cast<int>(text.size())*body)/2);
  for(int i=0;i<static_cast<int>(text.size())&&i<n;++i)
    r.drawText(UI_12_FONT_ID,x+14,top+i*body,text[i].c_str(),true,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
}
} // namespace companionMenu
