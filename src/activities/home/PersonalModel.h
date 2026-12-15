#pragma once
#include <cstdint>
#include <string_view>
#include <algorithm>
namespace personal {
enum class Pack:uint8_t { None, Bible, Tipitaka, Quran, Tarot, Mindfulness, Custom, Count };
enum class SleepStyle:uint8_t { Dashboard, Clock, Flip, Analog, Ink, Moon, Weather, Typography, Cover, Calendar, Pixel, Photo, Daily, Horizon, Orbit, Count };
enum class VerseStyle:uint8_t { Devotion, Night, Vintage, Bilingual, Botanical, Modern, Count };
constexpr int maxEntries=512;
constexpr int maxIndex=32768;
constexpr int maxText=4096;
inline constexpr bool validPack(unsigned n){return n<static_cast<unsigned>(Pack::Count);}
inline constexpr bool validSleep(unsigned n){return n<static_cast<unsigned>(SleepStyle::Count);}
inline constexpr bool validVerse(unsigned n){return n<static_cast<unsigned>(VerseStyle::Count);}
inline constexpr bool safeId(std::string_view s){
  if(s.empty()||s.size()>32)return false;
  for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'))return false;
  return true;
}
// Reject invalid UTF-8, NUL and control characters before handing text to the renderer.
// Newlines and tabs are allowed only in content bodies. Preserve legitimate
// Arabic and Thai combining marks and Unicode directional controls.
inline constexpr bool validUtf8(std::string_view s,bool multiline){
  size_t i=0;
  while(i<s.size()){
    const unsigned a=static_cast<unsigned char>(s[i++]);
    if(a<0x80){
      if(a<0x20&&!(multiline&&(a==9||a==10||a==13)))return false;
      if(a==0x7f)return false;
      continue;
    }
    unsigned n=0,cp=0,min=0;
    if(a>=0xc2&&a<=0xdf){n=1;cp=a&31;min=0x80;}
    else if(a>=0xe0&&a<=0xef){n=2;cp=a&15;min=0x800;}
    else if(a>=0xf0&&a<=0xf4){n=3;cp=a&7;min=0x10000;}
    else return false;
    if(n>s.size()-i)return false;
    while(n--){const unsigned b=static_cast<unsigned char>(s[i++]);if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
    if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||(cp>=0x80&&cp<=0x9f))return false;
  }
  return true;
}
inline constexpr bool parseIndex(std::string_view line,std::string_view& id,std::string_view& label){
  const auto p=line.find('|');if(p==std::string_view::npos)return false;
  id=line.substr(0,p);label=line.substr(p+1);
  return safeId(id)&&!label.empty()&&label.size()<=160&&label.find('|')==std::string_view::npos&&validUtf8(label,false);
}
inline constexpr bool digits(std::string_view s){if(s.empty())return false;for(char c:s)if(c<'0'||c>'9')return false;return true;}
inline constexpr unsigned number(std::string_view s){unsigned n=0;for(char c:s)n=n*10+unsigned(c-'0');return n;}
struct Lunar {int day=0,month=0;bool waxing=false,holy=false;};
inline constexpr bool lunar(std::string_view row,int day,Lunar& out){
  // DD|W/R|1..15|1..12|0/1; the data provider determines Thai lunar dates.
  size_t start=0;std::string_view f[5];
  for(int i=0;i<5;++i){const auto p=row.find('|',start);if(i<4&&p==std::string_view::npos)return false;if(i==4&&p!=std::string_view::npos)return false;f[i]=row.substr(start,p==std::string_view::npos?p:p-start);start=p==std::string_view::npos?row.size():p+1;}
  if(f[0].size()!=2||!digits(f[0])||number(f[0])!=unsigned(day)||day<1||day>31)return false;
  if(f[1]!="W"&&f[1]!="R")return false;
  if(f[2].size()>2||f[3].size()>2||!digits(f[2])||!digits(f[3])||f[4].size()!=1||(f[4]!="0"&&f[4]!="1"))return false;
  const auto d=number(f[2]),m=number(f[3]);if(d<1||d>15||m<1||(m>12&&m!=88))return false;
  out={int(d),int(m),f[1]=="W",f[4]=="1"};return true;
}
}
