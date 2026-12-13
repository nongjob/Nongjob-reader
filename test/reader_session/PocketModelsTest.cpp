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
