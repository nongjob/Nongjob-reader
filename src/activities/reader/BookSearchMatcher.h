#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace bookSearch {
// KMP over UTF-8 bytes. ASCII case-insensitive, repeated ASCII whitespace
// collapsed; other codepoints retained exactly (Thai vowels/tones included).
// No heap allocations; accepts text split across XML callbacks.
class Matcher {
 public:
  static constexpr size_t MAX_QUERY=144;
 private:
  std::array<uint8_t,MAX_QUERY> pattern{}, failure{};
  size_t length=0,matched=0;
  bool space=false,found=false;
  static bool ws(uint8_t c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
  static uint8_t lower(uint8_t c){return c>='A'&&c<='Z'?c+32:c;}
 public:
  bool reset(std::string_view q){
    length=matched=0;space=found=false;
    bool pending=false;
    for(uint8_t c:q){
      if(ws(c)){pending=length!=0;continue;}
      if(pending){if(length==MAX_QUERY){length=0;return false;}pattern[length++]=' ';pending=false;}
      if(length==MAX_QUERY){length=0;return false;}pattern[length++]=lower(c);
    }
    if(!length)return false;
    failure[0]=0;
    for(size_t i=1,j=0;i<length;++i){while(j&&pattern[i]!=pattern[j])j=failure[j-1];if(pattern[i]==pattern[j])++j;failure[i]=j;}
    return true;
  }
  bool feed(std::string_view text){
    if(found||!length)return found;
    for(uint8_t c:text){
      if(ws(c)){if(space)continue;space=true;c=' ';}else{space=false;c=lower(c);}
      while(matched&&c!=pattern[matched])matched=failure[matched-1];
      if(c==pattern[matched])++matched;
      if(matched==length){found=true;return true;}
    }
    return false;
  }
  void boundary(){matched=0;space=false;}
  bool hit() const{return found;}
};
}
