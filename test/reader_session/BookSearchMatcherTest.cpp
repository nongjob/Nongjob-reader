#include <gtest/gtest.h>
#include "BookSearchMatcher.h"
TEST(BookSearch, StreamingAcrossCallbacks){
  bookSearch::Matcher m;ASSERT_TRUE(m.reset("  HELLO   world "));
  EXPECT_FALSE(m.feed("Hello\n"));EXPECT_FALSE(m.feed("  wor"));EXPECT_TRUE(m.feed("ld!"));
}
TEST(BookSearch, ThaiMarksAndUtf8Chunks){
  bookSearch::Matcher m;ASSERT_TRUE(m.reset("ข้าว"));
  EXPECT_FALSE(m.feed("ข่าว"));m.boundary();
  std::string s="กินข้าว";EXPECT_FALSE(m.feed(std::string_view(s).substr(0,8)));EXPECT_TRUE(m.feed(std::string_view(s).substr(8)));
}
TEST(BookSearch, BoundedAndBlockBoundary){
  bookSearch::Matcher m;EXPECT_FALSE(m.reset(" "));EXPECT_FALSE(m.reset(std::string(145,'a')));
  ASSERT_TRUE(m.reset("abc"));EXPECT_FALSE(m.feed("ab"));m.boundary();EXPECT_FALSE(m.feed("c"));
  EXPECT_TRUE(m.feed("abc"));
}
