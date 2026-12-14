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
  Hand player{},dealer{},second{};
  std::array<uint8_t,52> firstCards{},secondCards{},dealerCards{};
  uint8_t next=0,outcome=0,hidden=0,active=0;
  bool splitRound=false,splitAces=false;
  uint8_t results[2]{};
  enum Action:uint8_t { Hit=1, Stand=2, Split=3 };
  std::array<uint8_t,56> actions{};
  uint8_t actionCount=0;
  static constexpr uint8_t value(uint8_t rank){return rank==1?11:rank>10?10:rank;}
  Hand& hand(unsigned i){return i==0?player:second;}
  const Hand& hand(unsigned i)const{return i==0?player:second;}
  auto& indices(unsigned i){return i==0?firstCards:secondCards;}
  const auto& indices(unsigned i)const{return i==0?firstCards:secondCards;}
  void drawTo(Hand& target,std::array<uint8_t,52>& cards){
    if(next>=deck.size()||target.count>=cards.size())return;
    cards[target.count]=next;target.add(deck[next++]);
  }
  void begin(){
    player={};dealer={};second={};firstCards={};secondCards={};dealerCards={};
    next=outcome=hidden=active=actionCount=0;splitRound=splitAces=false;results[0]=results[1]=0;actions={};
    drawTo(player,firstCards);drawTo(dealer,dealerCards);drawTo(player,firstCards);
    hidden=deck[next];drawTo(dealer,dealerCards);
    // Initial blackjack is settled before any player action.
    if(player.total==21||dealer.total==21)settle();
  }
  template<class Random> void reset(Random random) {
    std::array<uint8_t,52> cards{};
    for(int i=0;i<52;++i)cards[i]=i;
    for(int i=51;i>0;--i)std::swap(cards[i],cards[random(i+1)%(i+1)]);
    for(int i=0;i<52;++i){deck[i]=cards[i]%13+1;suits[i]=cards[i]/13;}
    begin();
  }
  bool restore(const std::array<uint8_t,52>& cards,uint8_t hits,bool stood,const std::array<uint8_t,52>* savedSuits=nullptr){
    if(hits>48)return false;
    Blackjack b;b.deck=cards;
    uint8_t seen[14]{};
    for(int i=0;i<52;++i){
      const auto rank=cards[i];if(rank<1||rank>13)return false;
      const uint8_t suit=savedSuits?(*savedSuits)[i]:static_cast<uint8_t>(__builtin_popcount(seen[rank]));
      if(suit>=4||(seen[rank]&(1u<<suit)))return false;
      seen[rank]|=1u<<suit;b.suits[i]=suit;
    }
    for(int i=1;i<=13;++i)if(seen[i]!=15)return false;
    b.begin();
    for(int i=0;i<hits;++i)if(!b.hit())return false;
    if(stood&&!b.outcome&&!b.stand())return false;
    *this=b;return true;
  }
  bool restoreActions(const std::array<uint8_t,52>& cards,const std::array<uint8_t,52>& savedSuits,
                      const uint8_t* log,size_t n){
    if(n>actions.size()||(!log&&n))return false;
    Blackjack b;if(!b.restore(cards,0,false,&savedSuits))return false;
    for(size_t i=0;i<n;++i){
      const bool ok=log[i]==Hit?b.hit():log[i]==Stand?b.stand():log[i]==Split?b.split():false;
      if(!ok)return false;
    }
    *this=b;return true;
  }
  int cardIndex(bool house,int position,unsigned which=0) const {
    if(which>1||(!house&&which==1&&!splitRound))return -1;
    const auto& h=house?dealer:hand(which);
    if(position<0||position>=h.count)return -1;
    const auto& cards=house?dealerCards:indices(which);
    return cards[position]<next?cards[position]:-1;
  }
  uint8_t score(const Hand& h)const {
    if(h.total>21)return 2;
    if(dealer.total>21||h.total>dealer.total)return 1;
    if(h.total<dealer.total)return 2;
    return 3;
  }
  void settle(){
    results[0]=score(player);
    if(!splitRound){outcome=results[0];return;}
    results[1]=score(second);
    const int net=(results[0]==1)-(results[0]==2)+(results[1]==1)-(results[1]==2);
    outcome=net>0?1:net<0?2:3;
  }
  void finishHand(){
    if(splitRound&&active==0){
      active=1;
      if(!splitAces&&second.total<21&&next<deck.size())return;
    }
    if(player.total<=21||(splitRound&&second.total<=21)){
      while(dealer.total<17&&next<deck.size())drawTo(dealer,dealerCards);
    }
    settle();
  }
  bool canSplit()const {
    return !outcome&&!splitRound&&player.count==2&&next+2<=deck.size()&&
      value(deck[firstCards[0]])==value(deck[firstCards[1]]);
  }
  bool split(){
    if(!canSplit()||actionCount>=actions.size())return false;
    actions[actionCount++]=Split;
    const uint8_t a=firstCards[0],b=firstCards[1];
    splitRound=true;splitAces=deck[a]==1;active=0;
    player={};second={};firstCards[0]=a;secondCards[0]=b;
    player.add(deck[a]);second.add(deck[b]);
    drawTo(player,firstCards);drawTo(second,secondCards);
    // One extra card per split ace, no resplit. Split 21 is ordinary 21.
    if(splitAces||player.total>=21)finishHand();
    return true;
  }
  bool hit(){
    if(outcome||next>=deck.size()||actionCount>=actions.size())return false;
    actions[actionCount++]=Hit;
    drawTo(hand(active),indices(active));
    if(hand(active).total>=21||next>=deck.size())finishHand();
    return true;
  }
  bool stand(){
    if(outcome||actionCount>=actions.size())return false;
    actions[actionCount++]=Stand;finishHand();return true;
  }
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
