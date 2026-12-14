#include <gtest/gtest.h>
#include "CalmDashboardModel.h"
TEST(CalmDashboard, AllGroupsFitWithoutOverlap){
  calmDashboard::Preferences p;p.mask=calmDashboard::ALL;
  calmDashboard::Layout l;ASSERT_TRUE(l.make(p,12,720,24));
  int end=12;
  for(const auto& slot:l.slots){ASSERT_GE(slot.height,32);EXPECT_GE(slot.y,end);end=slot.y+slot.height;}
  EXPECT_LE(end,732);
}
TEST(CalmDashboard, MasksAndMinimumSize){
  calmDashboard::Preferences p;p.mask=calmDashboard::Clock;
  p.toggle(calmDashboard::Clock);EXPECT_TRUE(p.has(calmDashboard::Clock));
  p.toggle(calmDashboard::Verse);EXPECT_TRUE(p.has(calmDashboard::Verse));
  calmDashboard::Layout l;EXPECT_FALSE(l.make(p,0,20,20));
  EXPECT_TRUE(l.make(p,0,200,20));EXPECT_EQ(l.slots[calmDashboard::Month].height,0);
  p.mask=512;EXPECT_FALSE(p.valid());EXPECT_FALSE(l.make(p,0,500,20));
}

TEST(CalmDashboard, ClockScaleFitsBothAxesAndHandlesInvalidBounds){
  using calmDashboard::clockScale;
  EXPECT_EQ(clockScale(400,150,1600,24),1013);
  EXPECT_EQ(clockScale(400,40,1600,24),384);
  EXPECT_EQ(clockScale(1000,1000,1600,24),1024);
  EXPECT_EQ(clockScale(4,100,1600,24),0);
  EXPECT_EQ(clockScale(400,0,1600,24),0);
  EXPECT_EQ(clockScale(400,150,0,24),0);
  EXPECT_EQ(clockScale(400,150,1600,0),0);
}
