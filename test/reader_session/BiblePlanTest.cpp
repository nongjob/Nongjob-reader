#include <gtest/gtest.h>
#include "BiblePlanModel.h"

TEST(BiblePlan, IndependentLengthsAndBounds){
  biblePlan::Progress a(30),b(90),c(365);
  EXPECT_TRUE(a.mark(29));EXPECT_FALSE(a.mark(30));EXPECT_FALSE(a.mark(-1));
  EXPECT_FALSE(a.mark(29));EXPECT_EQ(a.count(),1);EXPECT_EQ(b.count(),0);
  EXPECT_TRUE(c.mark(364));EXPECT_EQ(c.serialize().size(),365u);
}
TEST(BiblePlan, RoundTripAndRejectDamagedRecord){
  biblePlan::Progress a(90);a.mark(0);a.mark(2);
  biblePlan::Progress b(90);ASSERT_TRUE(b.load(a.serialize()));
  EXPECT_EQ(b.next(),1);EXPECT_EQ(b.count(),2);
  EXPECT_FALSE(b.load("101"));EXPECT_FALSE(b.load(std::string(90,'X')));
  EXPECT_EQ(b.count(),2);
}
TEST(BiblePlan, CompletedPlanKeepsValidCursor){
  biblePlan::Progress a(30);for(int i=0;i<30;++i)EXPECT_TRUE(a.mark(i));
  EXPECT_EQ(a.count(),30);EXPECT_EQ(a.next(),29);
}

TEST(BiblePlan, UndoCompletionPreservesOtherDaysAndRoundTrips){
  biblePlan::Progress a(30);a.mark(0);a.mark(1);
  EXPECT_FALSE(a.unmark(-1));EXPECT_FALSE(a.unmark(30));
  EXPECT_TRUE(a.unmark(0));EXPECT_FALSE(a.unmark(0));
  EXPECT_TRUE(a.done(1));EXPECT_EQ(a.next(),0);
  biblePlan::Progress b(30);ASSERT_TRUE(b.load(a.serialize()));
  EXPECT_EQ(b.count(),1);EXPECT_FALSE(b.done(0));
}
