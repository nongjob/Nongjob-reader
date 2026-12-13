#include <gtest/gtest.h>
#include "BibleJournalModel.h"

TEST(BibleJournal, BilingualAndNoteRoundTrip) {
  auto record=bibleJournal::encode("John 3:16|พระเจ้า|God","ความรัก");
  bibleJournal::Entry e;
  ASSERT_TRUE(bibleJournal::decode(record,e));
  EXPECT_EQ(e.verse,"John 3:16|พระเจ้า|God");
  EXPECT_EQ(e.note,"ความรัก");
  record[4]='X';EXPECT_FALSE(bibleJournal::decode(record,e));
}
TEST(BibleJournal, FavoriteAndInterruptedAppend) {
  const auto record=bibleJournal::encode("John 1:1|พระวจนะ|Word","");
  bibleJournal::Scanner s;
  int count=0;
  for(char c:record.substr(0,record.size()-3)+"\n"+record+"\n"){
    if(s.feed(c)){++count;s.reset();}
  }
  EXPECT_EQ(count,1);
}
TEST(BibleJournal, RejectsOversizedAndControlFields) {
  EXPECT_TRUE(bibleJournal::encode("ref|text",std::string(145,'a')).empty());
  EXPECT_TRUE(bibleJournal::encode("ref|text\nother","").empty());
  EXPECT_TRUE(bibleJournal::encode("ref|text","bad\tnote").empty());
  bibleJournal::Scanner s;
  for(size_t i=0;i<bibleJournal::MAX_RECORD+1;++i)EXPECT_FALSE(s.feed('x'));
  EXPECT_FALSE(s.feed('\n'));EXPECT_FALSE(s.oversized);
}
