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
