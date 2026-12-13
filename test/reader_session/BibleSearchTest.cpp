#include <gtest/gtest.h>
#include "BibleSearchModel.h"
TEST(BibleSearch, MatchesBothLanguagesAndReference) {
  const std::string s="\xEF\xBB\xBF ยอห์น 3:16 | พระเจ้าทรงรักโลก | For God loved the world";
  EXPECT_TRUE(bibleSearch::matches(s,"ยอห์น"));
  EXPECT_TRUE(bibleSearch::matches(s,"รักโลก"));
  EXPECT_TRUE(bibleSearch::matches(s,"GOD LOVED"));
  EXPECT_TRUE(bibleSearch::matches(s,"3:16"));
  EXPECT_FALSE(bibleSearch::matches("# God","God"));
  EXPECT_FALSE(bibleSearch::matches(s,""));
}
TEST(BibleSearch, BoundedStreamingAndEndWithoutNewline) {
  bibleSearch::Scanner s;
  for(char c:std::string(bibleSearch::MAX_LINE+1,'a'))EXPECT_FALSE(s.feed(c,"a"));
  EXPECT_TRUE(s.oversized);EXPECT_FALSE(s.feed('\n',"a"));
  for(char c:std::string("ref | ความรัก | Love"))EXPECT_FALSE(s.feed(c,"รัก"));
  EXPECT_TRUE(s.finish("รัก"));EXPECT_EQ(bibleSearch::split(s.line).english,"Love");
  EXPECT_TRUE(s.feed('\n',"love"));
}
