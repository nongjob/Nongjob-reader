#pragma once
#include <array>
namespace personalMenu {
// Existing action identifiers stay stable. Put common actions first, then
// advanced home and sleep-widget options. Every original action appears once.
inline constexpr std::array<int,23> order={0,19,17,22,18,21,16,14,20,9,10,12,15,11,1,2,3,4,5,6,7,8,13};
inline constexpr std::array<int,6> general={0,19,17,21,12,15};
inline constexpr std::array<int,6> home={22,18,16,14,10,11};
inline constexpr std::array<int,11> sleep={20,9,1,2,3,4,5,6,7,8,13};
inline constexpr int groupCount(int g){return g==0?6:g==1?6:g==2?11:0;}
inline constexpr int groupAction(int g,int i){return i<0||i>=groupCount(g)?-1:g==0?general[i]:g==1?home[i]:sleep[i];}
inline constexpr int action(int index){return index>=0&&index<static_cast<int>(order.size())?order[index]:-1;}
}
