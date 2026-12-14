#include <gtest/gtest.h>
#include "PocketModels.h"
TEST(PocketCalendar, LeapAndWeekday){EXPECT_EQ(pocket::daysInMonth(2000,2),29);EXPECT_EQ(pocket::daysInMonth(2100,2),28);EXPECT_EQ(pocket::weekday(2026,12,13),0);}
TEST(PocketOX, BlocksAndDetectsWin){pocket::OX b;ASSERT_TRUE(b.play(0,1));ASSERT_TRUE(b.play(1,1));b.reply();EXPECT_EQ(b.cells[2],2);EXPECT_FALSE(b.play(2,1));b={};b.play(0,1);b.play(4,1);b.play(8,1);EXPECT_EQ(b.outcome(),1);EXPECT_FALSE(b.play(3,2));}
TEST(PocketBlackjack, SoftAce){pocket::Hand h;h.add(1);h.add(9);EXPECT_EQ(h.total,20);h.add(5);EXPECT_EQ(h.total,15);h.add(1);EXPECT_EQ(h.total,16);}
TEST(PocketBlackjack, DeckAndStand){pocket::Blackjack b;b.reset([](unsigned n){return n-1;});int count[14]{};for(auto c:b.deck)++count[c];for(int c=1;c<=13;++c)EXPECT_EQ(count[c],4);b.stand();EXPECT_NE(b.outcome,0);}
TEST(PocketSudoku, FixedAndSolved){pocket::Sudoku s;s.reset(3);EXPECT_FALSE(s.cycle(0));EXPECT_TRUE(s.cycle(2));EXPECT_FALSE(s.solved());s.cells=s.solution;EXPECT_TRUE(s.solved());for(int row=0;row<9;++row){unsigned mask=0;for(int col=0;col<9;++col)mask|=1u<<s.cells[row*9+col];EXPECT_EQ(mask,0x3feu);}}

TEST(PocketResume, RejectsInvalidAndRestoresBoard) {
  pocket::OX ox; ox.cells[0]=2; EXPECT_FALSE(ox.valid());ox.cells[0]=1;EXPECT_TRUE(ox.valid());
  pocket::Sudoku s;s.reset(4);auto cells=s.cells;cells[0]=0;EXPECT_FALSE(s.restore(4,cells));cells=s.cells;cells[2]=6;EXPECT_TRUE(s.restore(4,cells));EXPECT_EQ(s.cells[2],6);
}
TEST(PocketResume, ReplaysBlackjack) {
  pocket::Blackjack b;b.reset([](unsigned n){return n-1;});b.hit();b.stand();
  pocket::Blackjack restored;ASSERT_TRUE(restored.restore(b.deck,b.player.count-2,b.outcome!=0));
  EXPECT_EQ(restored.outcome,b.outcome);EXPECT_EQ(restored.player.total,b.player.total);EXPECT_EQ(restored.dealer.total,b.dealer.total);
  auto corrupt=b.deck;corrupt[0]=0;EXPECT_FALSE(restored.restore(corrupt,0,false));
}

TEST(PocketBlackjack, PhysicalCardsAndResume){
  pocket::Blackjack b;b.reset([](unsigned n){return n-1;});
  bool seen[52]{};
  for(int i=0;i<52;++i){const int id=b.suits[i]*13+b.deck[i]-1;ASSERT_GE(id,0);ASSERT_LT(id,52);EXPECT_FALSE(seen[id]);seen[id]=true;}
  EXPECT_EQ(b.cardIndex(false,0),0);EXPECT_EQ(b.cardIndex(true,0),1);
  EXPECT_EQ(b.cardIndex(false,1),2);EXPECT_EQ(b.cardIndex(true,1),3);
  EXPECT_EQ(b.cardIndex(true,-1),-1);
  b.hit();b.stand();
  pocket::Blackjack restored;ASSERT_TRUE(restored.restore(b.deck,b.player.count-2,b.outcome!=0,&b.suits));
  EXPECT_EQ(restored.suits,b.suits);EXPECT_EQ(restored.cardIndex(true,1),3);
  auto invalid=b.suits;invalid[13]=invalid[0];EXPECT_FALSE(restored.restore(b.deck,0,false,&invalid));
}

namespace {
pocket::Blackjack dealtPair(int rank,int other=0){
  pocket::Blackjack b;b.reset([](unsigned n){return n-1;});
  auto cards=b.deck;auto suits=b.suits;
  // Reorder real physical cards into a known non-natural starting hand.
  auto at=[&](int pos,int wanted,int suit){
    for(int i=pos;i<52;++i)if(cards[i]==wanted&&suits[i]==suit){
      std::swap(cards[pos],cards[i]);std::swap(suits[pos],suits[i]);return;
    }
  };
  at(0,rank,0);at(1,6,1);at(2,other?other:rank,2);at(3,9,3);
  at(4,3,1);at(5,4,1);at(6,5,1);
  EXPECT_TRUE(b.restore(cards,0,false,&suits));return b;
}
}
TEST(PocketBlackjack, SplitHandsReplayAndIndependentResults){
  auto b=dealtPair(8);ASSERT_TRUE(b.canSplit());ASSERT_TRUE(b.split());
  EXPECT_FALSE(b.canSplit());EXPECT_EQ(b.player.total,11);EXPECT_EQ(b.second.total,12);
  EXPECT_EQ(b.cardIndex(false,0,0),0);EXPECT_EQ(b.cardIndex(false,0,1),2);
  ASSERT_TRUE(b.stand());EXPECT_EQ(b.active,1);EXPECT_EQ(b.outcome,0);
  pocket::Blackjack resumed;ASSERT_TRUE(resumed.restoreActions(b.deck,b.suits,b.actions.data(),b.actionCount));
  EXPECT_EQ(resumed.active,1);EXPECT_EQ(resumed.second.total,12);
  ASSERT_TRUE(resumed.hit());ASSERT_TRUE(resumed.stand());
  EXPECT_NE(resumed.outcome,0);EXPECT_NE(resumed.results[0],0);EXPECT_NE(resumed.results[1],0);
  EXPECT_FALSE(resumed.split());EXPECT_FALSE(resumed.hit());
}
TEST(PocketBlackjack, SplitAcesOneCardAndEqualValueTens){
  auto aces=dealtPair(1);ASSERT_TRUE(aces.split());EXPECT_NE(aces.outcome,0);
  EXPECT_EQ(aces.player.count,2);EXPECT_EQ(aces.second.count,2);
  auto tens=dealtPair(10,13);EXPECT_TRUE(tens.canSplit());
  auto different=dealtPair(8,9);EXPECT_FALSE(different.canSplit());EXPECT_FALSE(different.split());
  const uint8_t invalid[]={99};
  EXPECT_FALSE(different.restoreActions(different.deck,different.suits,invalid,1));
}
