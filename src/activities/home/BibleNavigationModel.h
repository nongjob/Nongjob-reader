#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace bibleNav {
struct Book{bool old=false;std::string code,title;};
struct Chapter{uint16_t number=0,spine=0;std::vector<uint16_t> verses;};
inline bool number(std::string_view s,unsigned limit,uint16_t& n){
  if(s.empty()||s.size()>5)return false;
  unsigned v=0;for(char c:s){if(c<'0'||c>'9')return false;v=v*10+unsigned(c-'0');if(v>limit)return false;}
  n=static_cast<uint16_t>(v);return true;
}
inline bool codeValid(std::string_view s){
  if(s.size()!=3)return false;
  for(size_t i=0;i<s.size();++i)if(!(s[i]>='A'&&s[i]<='Z')&&!(i==0&&s[i]>='1'&&s[i]<='3'))return false;
  return true;
}
inline bool split3(std::string_view s,std::string_view& a,std::string_view& b,std::string_view& c){
  const auto i=s.find('|');if(i==s.npos)return false;
  const auto j=s.find('|',i+1);if(j==s.npos||s.find('|',j+1)!=s.npos)return false;
  a=s.substr(0,i);b=s.substr(i+1,j-i-1);c=s.substr(j+1);return true;
}
inline bool book(std::string_view s,Book& out){
  std::string_view a,b,c;if(!split3(s,a,b,c)||(a!="OT"&&a!="NT")||!codeValid(b)||c.empty()||c.size()>128)return false;
  out={a=="OT",std::string(b),std::string(c)};return true;
}
inline bool chapter(std::string_view s,Chapter& out){
  std::string_view a,b,c;if(!split3(s,a,b,c))return false;
  Chapter value;
  if(!number(a,150,value.number)||!value.number||!number(b,2000,value.spine)||c.empty())return false;
  while(!c.empty()){
    const auto end=c.find(',');uint16_t v=0;
    if(!number(c.substr(0,end),300,v)||!v||value.verses.size()>=300||(!value.verses.empty()&&v<=value.verses.back()))return false;
    value.verses.push_back(v);
    if(end==c.npos)break;
    c.remove_prefix(end+1);if(c.empty())return false;
  }
  out=std::move(value);return true;
}
template<class F>bool lines(std::string_view raw,F fn){
  while(!raw.empty()){
    const auto end=raw.find('\n');auto line=raw.substr(0,end);
    if(!line.empty()&&line.back()=='\r')line.remove_suffix(1);
    if(!line.empty()&&!fn(line))return false;
    if(end==raw.npos)break;
    raw.remove_prefix(end+1);
  }
  return true;
}
}
