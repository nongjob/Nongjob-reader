#pragma once
#include "ShellLayout.h"
#include <BoardConfig.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>
#include <cstdio>
#include "CrossPointSettings.h"
#include "fontIds.h"

namespace nongjob::ui {
inline Layout layout(const GfxRenderer& r) {
  int top=0, right=0, bottom=0, left=0;
  r.getOrientedViewableTRBL(&top,&right,&bottom,&left);
  return makeLayout(r.getScreenWidth(),r.getScreenHeight(),top,right,bottom,left,
                    r.getLineHeight(UI_10_FONT_ID),r.getLineHeight(UI_12_FONT_ID),
                    !gpio.hasTouch() && BoardConfig::hasHorizontalKeys(),
                    r.getOrientation()==GfxRenderer::Orientation::PortraitInverted);
}
inline void centered(const GfxRenderer& r, Box b, int font, const char* value,
                     int maxLines, bool black=true) {
  if(!value||!*value||b.width<=0||b.height<=0||maxLines<=0)return;
  const int lh=r.getLineHeight(font);
  if(lh<=0)return;
  const int limit=std::min(maxLines,b.height/lh);
  if(limit<=0)return;
  const auto lines=r.wrappedText(font,value,b.width,limit);
  int y=b.y+(b.height-static_cast<int>(lines.size())*lh)/2;
  for(const auto& line:lines){
    const int w=r.getTextWidth(font,line.c_str());
    r.drawText(font,b.x+std::max(0,(b.width-w)/2),y,line.c_str(),black);
    y+=lh;
  }
}
inline void header(const GfxRenderer& r,const Layout& frame,const char* title) {
  const auto b=frame.safe;
  const int sm=r.getLineHeight(UI_10_FONT_ID);
  const int lh=r.getLineHeight(UI_12_FONT_ID);
  const int x=b.x+12, right=b.x+b.width-12, y=b.y+4;
  char clock[10]{};
  if(SETTINGS.clockShowInHeader&&halClock.isAvailable()&&
      halClock.formatTime(clock,sizeof(clock),SETTINGS.clockFormat==1))
    r.drawText(UI_10_FONT_ID,x,y,clock);
  const int pct=std::clamp(static_cast<int>(powerManager.getBatteryPercentage()),0,100);
  char status[12]{};
  if(SETTINGS.hideBatteryPercentage!=CrossPointSettings::HIDE_BATTERY_PERCENTAGE::HIDE_ALWAYS){
    snprintf(status,sizeof(status),"%d%%%s",pct,gpio.isUsbConnected()?"+":"");
    r.drawText(UI_10_FONT_ID,right-r.getTextWidth(UI_10_FONT_ID,status),y,status);
  }else{
    const int bx=right-22, by=y+std::max(0,(sm-12)/2);
    r.drawRect(bx,by,20,12);
    r.fillRect(bx+20,by+4,2,4,true);
    if(pct>0)r.fillRect(bx+2,by+2,std::max(1,16*pct/100),8,true);
  }
  centered(r,{x,y+sm+4,right-x,lh},UI_12_FONT_ID,title,1);
  r.drawLine(x,b.y+frame.headerHeight-1,right,b.y+frame.headerHeight-1,true);
}
// Front-key labels are physical, so draw in portrait and restore rotation.
// This deliberately does not consult the selected CrossPoint theme.
inline void hints(GfxRenderer& r,const char* a,const char* b,const char* c,const char* d) {
  if(gpio.hasTouch()||!BoardConfig::hasHorizontalKeys())return;
  const auto orientation=r.getOrientation();
  r.setOrientation(GfxRenderer::Orientation::Portrait);
  const int h=hintHeight(r.getLineHeight(UI_10_FONT_ID),true);
  const int y=r.getScreenHeight()-h;
  const int narrow[]={25,130,245,350},wide[]={38,154,268,384};
  const int* xs=r.getScreenWidth()>=528?wide:narrow;
  const char* labels[]={a,b,c,d};
  for(int i=0;i<4;++i){
    if(!labels[i]||!*labels[i])continue;
    const int w=std::min(106,r.getScreenWidth()-xs[i]);
    if(w<=8)continue;
    r.drawLine(xs[i]+4,y+2,xs[i]+w-4,y+2,true);
    const auto label=r.truncatedText(UI_10_FONT_ID,labels[i],w-8);
    centered(r,{xs[i]+4,y+4,w-8,h-6},UI_10_FONT_ID,label.c_str(),1);
  }
  r.setOrientation(orientation);
}
inline void loading(GfxRenderer& r,const char* message) {
  const auto b=layout(r).safe;
  const int w=std::min(300,b.width-24);
  const int h=r.getLineHeight(UI_12_FONT_ID)+32;
  const int x=b.x+(b.width-w)/2,y=b.y+(b.height-h)/2;
  if(w<=0||h<=0)return;
  r.fillRect(x,y,w,h,false);
  r.drawRect(x,y,w,h,2,true);
  centered(r,{x+8,y+4,w-16,h-8},UI_12_FONT_ID,message,1);
  r.displayBuffer();
}
}  // namespace nongjob::ui
