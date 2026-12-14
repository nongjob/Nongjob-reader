#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace readerProfile {
struct Profile {
  std::string family;
  // point size, line spacing, word spacing, character spacing, alignment,
  // margin, paragraph indent, extra paragraph spacing, focus, manual step, hyphenation
  std::array<uint8_t,11> values{};
  bool valid()const {
    const auto& v=values;
    return family.size()<32 && family.find('\0')==std::string::npos &&
      v[0]>=8&&v[0]<=72&&v[1]<=6&&v[2]>=50&&v[2]<=200&&(v[2]-50)%25==0&&
      v[3]<=4&&v[4]<=4&&v[5]>=5&&v[5]<=40&&v[5]%5==0&&v[6]<=5&&
      v[7]<=1&&v[8]<=1&&v[9]<=3&&v[10]<=1;
  }
};
inline uint64_t key(const std::string& path){
  uint64_t hash=14695981039346656037ULL;
  for(unsigned char c:path){hash^=c;hash*=1099511628211ULL;}
  return hash;
}
}
