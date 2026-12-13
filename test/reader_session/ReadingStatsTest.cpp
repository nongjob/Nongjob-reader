#include <gtest/gtest.h>
#include "ReadingStatsModel.h"

static readingStats::Recent sample() {
  readingStats::Recent r;
  for(int i=0;i<=readingStats::DAYS;++i)r.midnight[i]=10000000-i*86400;
  return r;
}
TEST(ReadingStats, CrossMidnightAndStreak){
  auto r=sample();const auto t=r.midnight[0];
  r.add(t-60,t+120,"",0,0);
  EXPECT_EQ(r.seconds[0],120u);EXPECT_EQ(r.seconds[1],60u);
  EXPECT_EQ(r.week(),180u);EXPECT_EQ(r.streak(),2u);
}
TEST(ReadingStats, YesterdayStreakAndGap){
  auto r=sample();r.add(r.midnight[1]+10,r.midnight[1]+50,"",0,0);
  r.add(r.midnight[3]+10,r.midnight[3]+50,"",0,0);
  EXPECT_EQ(r.streak(),1u);
}
TEST(ReadingStats, UniqueCompletedBooks){
  auto r=sample();auto t=r.midnight[0];
  r.add(t,t+10,"abcdef0123456789abcdef0123456789",9000,10000);
  r.add(t,t+10,"ABCDEF0123456789ABCDEF0123456789",9000,10000);
  r.add(t,t+10,"12345678901234567890123456789012",10000,10000);
  EXPECT_EQ(r.finishedCount,1u);
}
TEST(ReadingStats, GoalValidationAndCycle){
  EXPECT_EQ(readingStats::validGoal(-1),30);
  EXPECT_EQ(readingStats::nextGoal(120),15);
  EXPECT_EQ(readingStats::nextGoal(30),45);
}
