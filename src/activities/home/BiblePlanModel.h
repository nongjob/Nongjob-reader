#pragma once
#include <array>
#include <string>
#include <string_view>

namespace biblePlan {
constexpr int lengths[]={30,90,365};
inline constexpr bool validLength(int days){return days==30||days==90||days==365;}
struct Progress {
  int days=30;
  std::array<char,365> flags{};
  explicit Progress(int length=30):days(validLength(length)?length:30){flags.fill('0');}
  bool load(std::string_view text){
    if(text.size()!=static_cast<size_t>(days))return false;
    for(char c:text)if(c!='0'&&c!='1')return false;
    for(int i=0;i<days;++i)flags[i]=text[i];
    return true;
  }
  std::string serialize()const{return std::string(flags.data(),days);}
  bool done(int day)const{return day>=0&&day<days&&flags[day]=='1';}
  bool mark(int day){
    if(day<0||day>=days||done(day))return false;
    flags[day]='1';return true;
  }
  bool unmark(int day){
    if(!done(day))return false;
    flags[day]='0';return true;
  }
  int count()const{int n=0;for(int i=0;i<days;++i)n+=done(i);return n;}
  int next()const{for(int i=0;i<days;++i)if(!done(i))return i;return days-1;}
};
} // namespace biblePlan
