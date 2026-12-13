#include <gtest/gtest.h>
#include "ModernHomeLayout.h"

TEST(ModernHomeLayout, SevenAndEightTilesStayInsideBounds) {
  for (int count : {7,8}) {
    const modern_home::Layout l{20,314,440,420,count};
    ASSERT_TRUE(l.fits(20));
    for (int i=0;i<count;++i) {
      const auto t=l.tile(i);
      EXPECT_GE(t.x,l.x); EXPECT_GE(t.y,l.y);
      EXPECT_LE(t.x+t.width,l.x+l.width); EXPECT_LE(t.y+t.height,l.y+l.height);
      for(int j=0;j<i;++j) {
        const auto u=l.tile(j);
        EXPECT_TRUE(t.x>=u.x+u.width || u.x>=t.x+t.width ||
                    t.y>=u.y+u.height || u.y>=t.y+t.height);
      }
    }
  }
}
TEST(ModernHomeLayout, FallsBackOnSmallOrInvalidArea) {
  EXPECT_FALSE((modern_home::Layout{0,0,180,400,7}.fits(20)));
  EXPECT_FALSE((modern_home::Layout{0,0,440,120,8}.fits(20)));
  EXPECT_FALSE((modern_home::Layout{}.fits(20)));
  EXPECT_FALSE((modern_home::Layout{0,0,440,400,9}.fits(20)));
}

TEST(MinimalHome, EverySelectionVisibleOnItsPage){
  for(int total:{9,10,11,12})for(int selected=0;selected<total;++selected){
    const auto p=modern_home::ListPage::make(total,selected,340,65);
    ASSERT_GT(p.count,0);EXPECT_GE(selected,p.first);EXPECT_LT(selected,p.first+p.count);
    EXPECT_LE(p.rowHeight*p.count,340);EXPECT_GE(p.rowHeight,65);
    EXPECT_LE(p.first+p.count,total);EXPECT_LE(p.page,p.pages);
  }
  EXPECT_EQ(modern_home::ListPage::make(10,0,40,65).count,0);
}
