#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
namespace pocket {
inline constexpr bool leap(int y) { return y%4==0 && (y%100!=0 || y%400==0); }
inline constexpr int daysInMonth(int y,int m) {
  constexpr int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  return m>=1 && m<=12 ? days[m-1]+(m==2 && leap(y)) : 0;
}
// Gregorian, Sunday=0, supported UI years 2000..2099.
inline constexpr int weekday(int y,int m,int d) {
  constexpr int offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
  if(m<1||m>12) return 0;
  if(m<3) --y;
  return (y+y/4-y/100+y/400+offsets[m-1]+d)%7;
}
struct OX {
  std::array<uint8_t,9> cells{};
  uint8_t outcome() const {
    constexpr int lines[][3]={{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    for(auto& l:lines) if(cells[l[0]] && cells[l[0]]==cells[l[1]] && cells[l[1]]==cells[l[2]]) return cells[l[0]];
    return std::find(cells.begin(),cells.end(),0)==cells.end()?3:0;
  }
  bool play(int index,uint8_t player) {
    if(index<0||index>=9||cells[index]||outcome()||player<1||player>2) return false;
    cells[index]=player; return true;
  }
  // Win or block immediately, then center/corners/edges.
  bool valid() const {
    int x=0,o=0;
    for(auto c:cells){if(c>2)return false;x+=c==1;o+=c==2;}
    return x>=o && x<=o+1 && (outcome()!=1 || x==o+1) && (outcome()!=2 || x==o);
  }
  void reply() {
    if(outcome()) return;
    for(uint8_t p:{2,1}) for(int i=0;i<9;++i) if(!cells[i]) {
      cells[i]=p; const bool wins=outcome()==p; cells[i]=0;
      if(wins){play(i,2);return;}
    }
    for(int i:{4,0,2,6,8,1,3,5,7}) if(play(i,2)) return;
  }
};
struct Hand {
  uint8_t total=0,aces=0,count=0;
  void add(uint8_t rank) {
    if(rank<1||rank>13) return;
    total+=rank==1?11:std::min<uint8_t>(10,rank);
    if(rank==1) ++aces;
    ++count;
    while(total>21&&aces){total-=10;--aces;}
  }
};
struct Blackjack {
  std::array<uint8_t,52> deck{}, suits{};
  Hand player{},dealer{};
  uint8_t next=0, outcome=0; // 1 player, 2 dealer, 3 tie
  uint8_t hidden=0;
  template<class Random> void reset(Random random) {
    player={};dealer={};next=0;outcome=0;hidden=0;
    std::array<uint8_t,52> cards{};
    for(int i=0;i<52;++i)cards[i]=i;
    for(int i=51;i>0;--i)std::swap(cards[i],cards[random(i+1)%(i+1)]);
    for(int i=0;i<52;++i){deck[i]=cards[i]%13+1;suits[i]=cards[i]/13;}
    player.add(deck[next++]);dealer.add(deck[next++]);player.add(deck[next++]);
    hidden=deck[next++]; dealer.add(hidden);
    if(player.total==21||dealer.total==21) settle();
  }
  bool restore(const std::array<uint8_t,52>& cards, uint8_t hits, bool stood, const std::array<uint8_t,52>* savedSuits=nullptr) {
    if(hits>48)return false;
    int count[14]{};
    for(auto c:cards){if(c<1||c>13)return false;++count[c];}
    for(int c=1;c<=13;++c)if(count[c]!=4)return false;
    Blackjack b;
    b.deck=cards;
    uint8_t seen[14]{};
    for(int i=0;i<52;++i){
      const auto rank=cards[i];
      const uint8_t suit=savedSuits?(*savedSuits)[i]:static_cast<uint8_t>(__builtin_popcount(seen[rank]));
      if(suit>=4||(seen[rank]&(1u<<suit)))return false;
      seen[rank]|=1u<<suit;b.suits[i]=suit;
    }
    b.player.add(b.deck[b.next++]);b.dealer.add(b.deck[b.next++]);
    b.player.add(b.deck[b.next++]);b.hidden=b.deck[b.next++];b.dealer.add(b.hidden);
    if(b.player.total==21||b.dealer.total==21)b.settle();
    for(int i=0;i<hits;++i){if(b.outcome)return false;b.hit();}
    if(stood&&!b.outcome)b.stand();
    *this=b;return true;
  }
  // Deal indices are also the display's source of truth after resume.
  int cardIndex(bool house,int position) const {
    const int count=house?dealer.count:player.count;
    if(position<0||position>=count)return -1;
    if(position<2)return position*2+(house?1:0);
    const int index=house?4+(player.count-2)+(position-2):4+(position-2);
    return index<next&&index<52?index:-1;
  }
  void settle() {
    if(player.total>21) outcome=2;
    else if(dealer.total>21||player.total>dealer.total) outcome=1;
    else if(player.total<dealer.total) outcome=2; else outcome=3;
  }
  void hit() { if(!outcome&&next<deck.size()){player.add(deck[next++]);if(player.total>21)outcome=2;else if(player.total==21)stand();} }
  void stand() { if(outcome)return;while(dealer.total<17&&next<deck.size()) dealer.add(deck[next++]);settle(); }
};
struct Sudoku {
  std::array<uint8_t,81> cells{}, solution{};
  std::array<bool,81> fixed{};
  uint8_t variant=0;
  void reset(unsigned seed) {
    variant=seed%9;
    constexpr char puzzle[]="530070000600195000098000060800060003400803001700020006060000280000419005000080079";
    constexpr char answer[]="534678912672195348198342567859761423426853791713924856961537284287419635345286179";
    // Digit relabeling preserves the puzzle's unique solution.
    for(int i=0;i<81;++i){
      const auto digit=[seed](char c){return static_cast<uint8_t>(c=='0'?0:1+(c-'1'+seed%9)%9);};
      cells[i]=digit(puzzle[i]);solution[i]=digit(answer[i]);fixed[i]=cells[i]!=0;
    }
  }
  bool restore(unsigned seed,const std::array<uint8_t,81>& values) {
    if(seed>=9)return false;
    Sudoku s;s.reset(seed);
    for(int i=0;i<81;++i)if(values[i]>9||(s.fixed[i]&&values[i]!=s.cells[i]))return false;
    s.cells=values;*this=s;return true;
  }
  bool cycle(int i){if(i<0||i>=81||fixed[i])return false;cells[i]=(cells[i]+1)%10;return true;}
  bool solved() const {return cells==solution;}
};
} // namespace pocket
