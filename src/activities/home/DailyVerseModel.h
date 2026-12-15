#pragma once
#include <cstdint>
namespace dailyVerse {
enum class Mode:uint8_t { Daily, Sleep, Fixed };
constexpr Mode mode(unsigned n){return n<=2?static_cast<Mode>(n):Mode::Daily;}
constexpr Mode next(Mode m){return mode((static_cast<unsigned>(m)+1)%3);}
constexpr bool retain(Mode m,int savedDay,int today){
  return m!=Mode::Daily||today==0||savedDay==today;
}
constexpr bool rotateOnSleep(Mode m,bool preview,bool pendingManual){
  return m==Mode::Sleep&&!preview&&!pendingManual;
}
constexpr bool compatible(int source,uint32_t size,uint32_t offset,int savedSource,uint32_t savedSize){
  return source==savedSource&&size==savedSize&&(source==0?offset<10:offset<size);
}
constexpr int previewLines(int available,int line,int rowHeight,int actions){
  return line>0&&actions>0?((available-actions*rowHeight-14)>0?(available-actions*rowHeight-14)/(2*line):0):0;
}
}
