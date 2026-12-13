#include <gtest/gtest.h>
#include "PocketModels.h"
TEST(PocketCalendar, LeapAndWeekday){EXPECT_EQ(pocket::daysInMonth(2000,2),29);EXPECT_EQ(pocket::daysInMonth(2100,2),28);EXPECT_EQ(pocket::weekday(2026,12,13),0);}
TEST(PocketOX, BlocksAndDetectsWin){pocket::OX b;ASSERT_TRUE(b.play(0,1));ASSERT_TRUE(b.play(1,1));b.reply();EXPECT_EQ(b.cells[2],2);EXPECT_FALSE(b.play(2,1));b={};b.play(0,1);b.play(4,1);b.play(8,1);EXPECT_EQ(b.outcome(),1);EXPECT_FALSE(b.play(3,2));}
TEST(PocketBlackjack, SoftAce){pocket::Hand h;h.add(1);h.add(9);EXPECT_EQ(h.total,20);h.add(5);EXPECT_EQ(h.total,15);h.add(1);EXPECT_EQ(h.total,16);}
TEST(PocketBlackjack, DeckAndStand){pocket::Blackjack b;b.reset([](unsigned n){return n-1;});int count[14]{};for(auto c:b.deck)++count[c];for(int c=1;c<=13;++c)EXPECT_EQ(count[c],4);b.stand();EXPECT_NE(b.outcome,0);}
TEST(PocketSudoku, FixedAndSolved){pocket::Sudoku s;s.reset(3);EXPECT_FALSE(s.cycle(0));EXPECT_TRUE(s.cycle(2));EXPECT_FALSE(s.solved());s.cells=s.solution;EXPECT_TRUE(s.solved());for(int row=0;row<9;++row){unsigned mask=0;for(int col=0;col<9;++col)mask|=1u<<s.cells[row*9+col];EXPECT_EQ(mask,0x3feu);}}
