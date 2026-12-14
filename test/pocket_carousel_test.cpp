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
  s.openChooser();assert(s.chooser&&!s.quick&&s.row(Count)==Books);
  s.stepRow(-1,Count);assert(s.row(Count)==Tools);s.choosePage();assert(s.page==Tools&&!s.chooser);
  s.openChooser();s.back();assert(s.page==Tools&&!s.chooser);
  s.openQuick();assert(s.quick&&!s.chooser&&s.row(6)==0);s.back();
  for(int available=1;available<=800;++available)for(int n=1;n<=10;++n)for(int selected=0;selected<n;++selected){
    const auto rows=Rows::make(available,n,selected,62,40);
    assert(rows.count>0&&rows.height>0&&rows.count*rows.height<=available);
    assert(rows.first>=0&&rows.first+rows.count<=n&&selected>=rows.first&&selected<rows.first+rows.count);
  }
  assert(Rows::make(0,4,0,62,40).count==0);
  assert(shiftMonth(2000*12,-1)==2000*12);
  assert(shiftMonth(2100*12-1,1)==2100*12-1);
  assert(shiftMonth(2026*12+11,1)==2027*12);
}
