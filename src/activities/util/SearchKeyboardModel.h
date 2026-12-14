#pragma once
#include <string_view>
#include <algorithm>
namespace searchKeys {
// The action row is independent of the character layout.
inline constexpr std::u32string_view english[]={U"1234567890",U"qwertyuiop",U"asdfghjkl",U"zxcvbnm",U":'-.,?!"};
inline constexpr std::u32string_view thai[]={U"ๅ/-ภถุึคตจขช",U"ๆไำพะัีรนยบล",U"ฟหกดเ้่าสวง",U"ผปแอิืทมใฝ",U"1234567890"};
inline constexpr std::u32string_view thaiShift[]={U"+๑๒๓๔ู฿๕๖๗๘๙",U"๐ฎฑธํ๊ณฯญฐ",U"ฤฆฏโฌ็๋ษศซ",U"ฉฮฺ์?ฬฦ",U":'-.,?!"};
inline constexpr int rows=6;
constexpr std::u32string_view keys(bool th,bool shift,int row){
  if(row<=0||row>=rows)return {};
  return th?(shift?thaiShift[row-1]:thai[row-1]):english[row-1];
}
constexpr int size(bool th,bool shift,int row){return row==0?5:static_cast<int>(keys(th,shift,row).size());}
constexpr int vertical(int col,int oldSize,int newSize){
  return std::clamp(((2*col+1)*newSize)/(2*oldSize),0,newSize-1);
}
}
