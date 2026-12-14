#include "../src/activities/home/PocketCarouselModel.h"
#include <cassert>
int main(){
  using namespace pocketCarousel;
  State s;assert(s.page==Books&&s.row(4)==0);
  s.stepRow(1,4);s.stepPage(1);assert(s.page==Bible&&s.row(7)==0);
  s.stepPage(-1);assert(s.page==Books&&s.row(4)==1);
  s.stepPage(-1);assert(s.page==Tools);s.stepPage(1);assert(s.page==Books);
  s.quick=true;s.stepRow(-1,6);assert(s.row(6)==5);s.back();assert(!s.quick&&s.row(4)==1);
  s.back();assert(s.row(4)==0);s.stepRow(-1,4);assert(s.row(4)==3);
  assert(shiftMonth(2000*12,-1)==2000*12);
  assert(shiftMonth(2100*12-1,1)==2100*12-1);
  assert(shiftMonth(2026*12+11,1)==2027*12);
}
