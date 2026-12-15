#pragma once
#include <array>
namespace personalMenu {
// Existing action identifiers stay stable. Put common actions first, then
// advanced home and sleep-widget options. Every original action appears once.
inline constexpr std::array<int,23> order={0,19,17,22,18,21,16,14,20,9,10,12,15,11,1,2,3,4,5,6,7,8,13};
inline constexpr int action(int index){return index>=0&&index<static_cast<int>(order.size())?order[index]:-1;}
}
