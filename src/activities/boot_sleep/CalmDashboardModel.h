#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include "../home/PersonalModel.h"

namespace calmDashboard {
enum Widget : uint16_t { Clock=1, Date=2, Battery=4, Weather=8, Verse=16, Reading=32, Calendar=64, Plan=128, Cover=256 };
constexpr uint16_t ALL=511;
enum class MenuTheme:uint8_t { System, Minimal, Cards, CoverFocus };
enum class CarouselStyle:uint8_t { Soft, Classic, Pixel, Editorial, Ink, Night };
constexpr uint16_t presets[]={Clock|Date|Battery|Weather,
  Clock|Date|Battery|Cover|Verse|Weather,Clock|Date|Battery|Verse|Plan|Reading,ALL};
// ESP32 int32_t can be long while host int32_t is int. Keep a single
// explicit arithmetic type, and return zero for unusable drawing bounds.
constexpr int clockScale(int width,int height,int32_t advanceFP,int top) {
  if(width<=4||height<=4||advanceFP<=0||top<=0)return 0;
  const int64_t fitWidth=int64_t(width-4)*4096/advanceFP;
  const int64_t fitHeight=int64_t(height-4)*256/top;
  return static_cast<int>(std::min<int64_t>(1024,std::min(fitWidth,fitHeight)));
}
struct Preferences {
  uint16_t mask=presets[0];
  bool dark=false, buddhist=false, home=true;
  MenuTheme menuTheme=MenuTheme::System;
  bool carousel=true;
  personal::Pack contentPack=personal::Pack::Bible;
  personal::SleepStyle sleepStyle=personal::SleepStyle::Dashboard;
  personal::VerseStyle verseStyle=personal::VerseStyle::Devotion;
  bool games=true,dualEra=true,today=true;
  bool shuffleSleep=false,dailyVisible=true;
  uint8_t pageOrder=0;
  CarouselStyle carouselStyle=CarouselStyle::Soft;
  bool has(uint16_t flag)const{return (mask&flag)!=0;}
  bool valid()const{return pageOrder<6&&mask>0&&(mask&~ALL)==0&&static_cast<unsigned>(menuTheme)<=3&&static_cast<unsigned>(carouselStyle)<=5&&personal::validPack(static_cast<unsigned>(contentPack))&&personal::validSleep(static_cast<unsigned>(sleepStyle))&&personal::validVerse(static_cast<unsigned>(verseStyle));}
  void toggle(uint16_t flag){const uint16_t next=mask^flag;if(next>0&&(next&~ALL)==0)mask=next;}
};
enum Group : uint8_t { Header, Forecast, Scripture, ReadingGoal, Month, BiblePlan, BookCover, Count };
struct Slot {int y=0,height=0;};
struct Layout {
  std::array<Slot,Count> slots{};
  // All requested groups receive space before optional detail. Each group
  // clips its own content; no widget can overlap the next group.
  bool make(const Preferences& p,int top,int height,int line){
    slots={};
    if(line<=0||height<=0||!p.valid())return false;
    const bool active[]={p.has(Clock|Date|Battery),p.has(Weather),p.has(Verse),p.has(Reading),p.has(Calendar),p.has(Plan),p.has(Cover)};
    const int weight[]={3,2,4,2,3,2,5};
    int count=0,weights=0;
    for(int i=0;i<Count;++i)if(active[i]){++count;weights+=weight[i];}
    if(!count)return false;
    const int gap=6, usable=height-(count-1)*gap;
    if(usable<count*(line+8))return false;
    const int base=std::min(2*line+10,usable/count);
    int extra=usable-base*count, y=top;
    for(int i=0;i<Count;++i)if(active[i]){
      const int share=extra*weight[i]/weights;
      const int h=base+share;
      slots[i]={y,h};y+=h+gap;extra-=share;weights-=weight[i];
    }
    return true;
  }
};
} // namespace calmDashboard
