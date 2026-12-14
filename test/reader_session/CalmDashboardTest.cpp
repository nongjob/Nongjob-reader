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

#include "../../src/activities/util/SearchKeyboardModel.h"
TEST(OwnerUI, KeyboardRowsAndNavigation){
  EXPECT_EQ(searchKeys::keys(false,false,2),U"qwertyuiop");
  for(bool th:{false,true})for(bool shift:{false,true})for(int row=0;row<searchKeys::rows;++row){
    const int n=searchKeys::size(th,shift,row);ASSERT_GT(n,0);
    const int next=searchKeys::size(th,shift,(row+1)%searchKeys::rows);
    for(int c=0;c<n;++c){const int moved=searchKeys::vertical(c,n,next);EXPECT_GE(moved,0);EXPECT_LT(moved,next);}
  }
}
TEST(OwnerUI, CoverAndIndependentTheme){
  calmDashboard::Preferences p;p.mask=calmDashboard::presets[1];
  EXPECT_TRUE(p.has(calmDashboard::Cover));EXPECT_TRUE(p.has(calmDashboard::Verse));
  p.menuTheme=calmDashboard::MenuTheme::Minimal;EXPECT_TRUE(p.valid());
  p.menuTheme=calmDashboard::MenuTheme::CoverFocus;EXPECT_TRUE(p.valid());
  p.menuTheme=static_cast<calmDashboard::MenuTheme>(4);EXPECT_FALSE(p.valid());
}

#include "../../src/activities/reader/QueuedTurns.h"
TEST(OwnerUI, ManualPageStepBounded){
  EXPECT_EQ(manualStepPages(0),1);EXPECT_EQ(manualStepPages(1),5);EXPECT_EQ(manualStepPages(2),10);
  EXPECT_EQ(queueManualStep(0,true,2),10);EXPECT_EQ(queueManualStep(10,true,2),20);
  EXPECT_EQ(queueManualStep(20,true,2),20);EXPECT_EQ(queueManualStep(10,false,1),5);
  EXPECT_EQ(queueManualStep(0,false,2),-10);EXPECT_EQ(queueManualStep(4,true,0),4);
}

#include "../../src/activities/reader/ReaderProfileModel.h"
TEST(ReadingProfiles, BoundedSettingsAndDistinctPaths){
  readerProfile::Profile p{"Sarabun",{28,2,100,2,0,10,2,1,0,2,0}};
  EXPECT_TRUE(p.valid());p.values[9]=4;EXPECT_FALSE(p.valid());p.values[9]=0;p.values[5]=255;EXPECT_FALSE(p.valid());
  EXPECT_NE(readerProfile::key("book:/a.epub"),readerProfile::key("book:/b.epub"));
  EXPECT_NE(readerProfile::key("book:slot:0"),readerProfile::key("slot:0"));
}

#include "../../src/activities/home/BibleNavigationModel.h"
TEST(BibleNavigation, ValidatesBookAndNonContiguousVerseAnchors){
  bibleNav::Book b;EXPECT_TRUE(bibleNav::book("OT|GEN|ปฐมกาล",b));EXPECT_TRUE(b.old);EXPECT_FALSE(bibleNav::book("NT|../|Bad",b));
  bibleNav::Chapter c;ASSERT_TRUE(bibleNav::chapter("3|42|1,3,16",c));EXPECT_EQ(c.spine,42);EXPECT_EQ(c.verses[2],16);
  EXPECT_FALSE(bibleNav::chapter("1|0|1,1",c));EXPECT_FALSE(bibleNav::chapter("1|0|2,",c));EXPECT_FALSE(bibleNav::chapter("1|9999|1",c));
}
