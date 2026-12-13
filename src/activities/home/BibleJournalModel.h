#pragma once
#include "BibleSearchModel.h"
#include <cstdint>

namespace bibleJournal {
constexpr size_t MAX_RECORD = bibleSearch::MAX_LINE + bibleSearch::MAX_QUERY + 16;
inline uint32_t checksum(std::string_view s) {
  uint32_t v=2166136261u;
  for(unsigned char c:s) { v ^= c; v *= 16777619u; }
  return v;
}
inline bool clean(std::string_view s) {
  return s.find_first_of("\r\n\t") == s.npos && s.find('\0') == s.npos;
}
inline std::string encode(std::string_view verse,std::string_view note) {
  const auto v=bibleSearch::split(verse);
  if(verse.size()>bibleSearch::MAX_LINE || note.size()>bibleSearch::MAX_QUERY ||
     !clean(verse)||!clean(note)||(v.thai.empty()&&v.english.empty())) return {};
  std::string out="B1\t";
  out.append(verse);out+='\t';out.append(note);
  const auto hash=checksum(out);
  out+='\t';
  for(int shift=28;shift>=0;shift-=4)out+="0123456789abcdef"[(hash>>shift)&15u];
  return out;
}
struct Entry { std::string_view verse,note; };
inline bool decode(std::string_view line,Entry& out) {
  out={};
  if(line.size()>MAX_RECORD||line.size()<13||line.substr(0,3)!="B1\t")return false;
  const auto end=line.rfind('\t');
  if(end==line.npos||line.size()-end!=9)return false;
  uint32_t hash=0;
  for(char c:line.substr(end+1)){
    if(c>='0'&&c<='9')hash=(hash<<4)|(c-'0');
    else if(c>='a'&&c<='f')hash=(hash<<4)|(c-'a'+10);
    else return false;
  }
  if(checksum(line.substr(0,end))!=hash)return false;
  const auto sep=line.find('\t',3);
  if(sep==line.npos||sep>=end)return false;
  const auto verse=line.substr(3,sep-3), note=line.substr(sep+1,end-sep-1);
  const auto v=bibleSearch::split(verse);
  if(verse.size()>bibleSearch::MAX_LINE||note.size()>bibleSearch::MAX_QUERY||
     !clean(verse)||!clean(note)||(v.thai.empty()&&v.english.empty()))return false;
  out={verse,note};return true;
}
// Only newline-terminated, checksum-valid records are visible. A failed write
// cannot contaminate the next append, which starts with its own newline.
struct Scanner {
  std::string line;
  bool oversized=false;
  void reset(){line.clear();oversized=false;}
  bool feed(char c){
    if(c=='\n'){
      Entry e;
      if(!oversized&&decode(line,e))return true;
      reset();
    }else if(!oversized){
      if(line.size()>=MAX_RECORD){line.clear();oversized=true;}
      else line.push_back(c);
    }
    return false;
  }
};
} // namespace bibleJournal
