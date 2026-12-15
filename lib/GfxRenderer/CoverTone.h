#pragma once
#include <cstdint>
namespace coverTone {
// Modest midtone lift, with black and white endpoints unchanged.
constexpr int lift(int v){return v+(v*(255-v)+256)/512;}
constexpr bool black(int gray,int x,int y){
  constexpr int matrix[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
  return lift(gray)<matrix[(y&3)*4+(x&3)]*16+8;
}
constexpr int start(int dest,int srcSize,int dstSize){return dest*srcSize/dstSize;}
constexpr int end(int dest,int srcSize,int dstSize){
  const int a=start(dest,srcSize,dstSize),b=start(dest+1,srcSize,dstSize);
  return b>a?b:a+1;
}
inline constexpr int detailedThumbHeight=560;
}
