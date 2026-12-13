#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace bibleSearch {
inline constexpr size_t MAX_LINE = 2560;
inline constexpr size_t MAX_QUERY = 144;
inline char asciiLower(char c) { return c >= 'A' && c <= 'Z' ? c + ('a'-'A') : c; }
inline std::string_view trim(std::string_view s) {
  while (!s.empty() && (s.front()==' ' || s.front()=='\t' || s.front()=='\r')) s.remove_prefix(1);
  while (!s.empty() && (s.back()==' ' || s.back()=='\t' || s.back()=='\r')) s.remove_suffix(1);
  return s;
}
struct Verse { std::string_view reference, thai, english; };
inline Verse split(std::string_view s) {
  if (s.size()>=3 && s.substr(0,3)=="\xEF\xBB\xBF") s.remove_prefix(3);
  s=trim(s);
  if(s.empty() || s.front()=='#') return {};
  const auto first=s.find('|');
  if(first==s.npos) return {{},s,{}};
  const auto second=s.find('|',first+1);
  if(second==s.npos) return {trim(s.substr(0,first)),trim(s.substr(first+1)),{}};
  return {trim(s.substr(0,first)),trim(s.substr(first+1,second-first-1)),trim(s.substr(second+1))};
}
inline bool contains(std::string_view text,std::string_view query) {
  if(query.empty() || query.size()>text.size())return false;
  return std::search(text.begin(),text.end(),query.begin(),query.end(),
      [](char a,char b){return asciiLower(a)==asciiLower(b);})!=text.end();
}
inline bool matches(std::string_view line,std::string_view query) {
  const auto v=split(line);
  return (!v.thai.empty()||!v.english.empty()) &&
      (contains(v.reference,query)||contains(v.thai,query)||contains(v.english,query));
}
// Streaming bounded record assembler. Oversized records are skipped whole;
// a partial UTF-8 sequence at a block boundary is retained until next block.
struct Scanner {
  std::string line;
  bool oversized=false;
  void reset(){line.clear();oversized=false;}
  bool feed(char c,std::string_view query) {
    if(c=='\n') {
      if(!oversized && matches(line,query)) return true;
      reset();
    } else if(c!='\r' && !oversized) {
      if(line.size()>=MAX_LINE){line.clear();oversized=true;}
      else line.push_back(c);
    }
    return false;
  }
  bool finish(std::string_view query) {
    return !oversized && matches(line,query);
  }
};
} // namespace bibleSearch
