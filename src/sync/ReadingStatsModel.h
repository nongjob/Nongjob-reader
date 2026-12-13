#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace readingStats {
constexpr int DAYS=31;
constexpr int MAX_BOOKS=32;
struct Recent {
  // Boundaries in local calendar order: today's midnight, yesterday's, etc.
  std::array<int64_t,DAYS+1> midnight{};
  std::array<uint32_t,DAYS> seconds{};
  char finished[MAX_BOOKS][33]{};
  unsigned finishedCount=0;
  bool partial=false;
  void add(int64_t start,int64_t stop,const char* document,unsigned from,unsigned to){
    if(stop<=start)return;
    for(int i=0;i<DAYS;++i){
      const auto overlap=std::max<int64_t>(0,std::min(stop,midnight[i==0?0:i-1])-std::max(start,midnight[i]));
      // Day zero ends at stop, which the caller already caps to now.
      const auto elapsed=i==0?std::max<int64_t>(0,stop-std::max(start,midnight[0])):overlap;
      const auto cap=i==0?90000:std::min<int64_t>(90000,midnight[i-1]-midnight[i]);
      if(cap>0)seconds[i]=static_cast<uint32_t>(std::min<int64_t>(cap,seconds[i]+elapsed));
    }
    if(stop<=midnight[DAYS-1]||from>=10000||to!=10000||!document||strlen(document)!=32||
       strspn(document,"0123456789abcdefABCDEF")!=32)return;
    char normalized[33]{};
    for(int i=0;i<32;++i)normalized[i]=document[i]>='A'&&document[i]<='F'?document[i]+32:document[i];
    for(unsigned i=0;i<finishedCount;++i)if(strcmp(finished[i],normalized)==0)return;
    if(finishedCount==MAX_BOOKS){partial=true;return;}
    memcpy(finished[finishedCount++],normalized,33);
  }
  uint32_t week() const {uint32_t total=0;for(int i=0;i<7;++i)total+=seconds[i];return total;}
  unsigned streak() const {
    int i=seconds[0]?0:1; unsigned count=0;
    while(i<DAYS&&seconds[i]>0){++i;++count;}
    return count;
  }
};
inline constexpr int goals[]={15,30,45,60,90,120};
inline constexpr int defaultGoal=30;
inline int validGoal(int value){for(int g:goals)if(g==value)return g;return defaultGoal;}
inline int nextGoal(int value){for(unsigned i=0;i<sizeof(goals)/sizeof(goals[0]);++i)
  if(goals[i]==value)return goals[(i+1)%(sizeof(goals)/sizeof(goals[0]))];return defaultGoal;}
} // namespace readingStats
