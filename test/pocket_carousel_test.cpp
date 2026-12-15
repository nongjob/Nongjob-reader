#include "../lib/GfxRenderer/CoverTone.h"
#include "../src/activities/settings/PersonalMenuModel.h"
#include "../src/activities/settings/PublicReadyModel.h"
#include "../src/activities/home/PocketCarouselModel.h"
#include <cassert>
#include "../src/nongjob/ui/ShellLayout.h"
#include "../src/nongjob/ui/ReaderPagesLayout.h"
#include "../src/activities/home/DailyVerseModel.h"
#include "../src/activities/home/PersonalModel.h"
int main(){
  using namespace pocketCarousel;
  for(int w:{160,240,480,528})for(int h=40;h<=800;h+=5)for(int small:{14,18,24}){
    const int body=small+6;
    for(bool current:{false,true}){
      auto l=nongjob::ui::ReadingHomeLayout::make(w,h,small,body,current);
      if(l.actionHeight){
        assert(l.actionTop+(current?2:1)*l.actionHeight==h);
        assert(l.coverHeight==0||l.coverHeight+6<=l.metaTop);
        assert(l.coverWidth<=w);
        if(current&&l.coverHeight)assert(l.metaTop+body+small+16<=l.actionTop);
      }
    }
    for(int n=0;n<=4;++n){
      auto l=nongjob::ui::BookshelfLayout::make(w,h,small,body,n);
      if(l.actionHeight){
        assert(l.actionTop+3*l.actionHeight==h);
        if(n){
          assert(l.count==n&&l.rows==(n+1)/2&&l.coverHeight>=64);
          assert(l.gridTop+l.rows*l.cellHeight+6<=l.actionTop);
          assert(l.coverHeight+small+10<=l.cellHeight);
          assert(l.cellWidth*2+10<=w);
        }
      }
    }
  }
  constexpr auto nativeHome=nongjob::ui::ReadingHomeLayout::make(480,650,18,24,true);
  static_assert(nativeHome.coverHeight>=480);
  constexpr auto nativeShelf=nongjob::ui::BookshelfLayout::make(480,650,18,24,4);
  static_assert(nativeShelf.count==4&&nativeShelf.coverHeight>=200);
  // Native shell geometry is independent of the selected legacy UI theme.
  for(int w:{480,528})for(int h:{720,792,800})for(int line:{14,18,24})
    for(bool hints:{false,true})for(bool inverted:{false,true}){
      const auto f=nongjob::ui::makeLayout(w,h,8,10,12,10,line,line+6,hints,inverted);
      assert(f.safe.x==10&&f.safe.width==w-20);
      assert(f.safe.y==8+(inverted?f.hintHeight:0));
      assert(f.safe.height==h-20-f.hintHeight);
      assert(f.top>f.safe.y&&f.top<f.bottom&&f.bottom<f.footer);
      assert(f.footer+line<=f.safe.y+f.safe.height);
      assert(f.hintHeight==(hints?std::max(32,line+12):0));
    }
  using dailyVerse::Mode;
  assert(dailyVerse::next(Mode::Daily)==Mode::Sleep&&dailyVerse::next(Mode::Sleep)==Mode::Fixed&&dailyVerse::next(Mode::Fixed)==Mode::Daily);
  assert(dailyVerse::mode(99)==Mode::Daily);
  assert(dailyVerse::retain(Mode::Daily,123,123)&&!dailyVerse::retain(Mode::Daily,123,124));
  assert(dailyVerse::retain(Mode::Daily,123,0)&&dailyVerse::retain(Mode::Fixed,123,124)&&dailyVerse::retain(Mode::Sleep,123,124));
  assert(dailyVerse::rotateOnSleep(Mode::Sleep,false,false)&&!dailyVerse::rotateOnSleep(Mode::Sleep,true,false)&&!dailyVerse::rotateOnSleep(Mode::Sleep,false,true)&&!dailyVerse::rotateOnSleep(Mode::Daily,false,false));
  assert(dailyVerse::compatible(1,100,99,1,100)&&!dailyVerse::compatible(1,100,100,1,100)&&!dailyVerse::compatible(1,100,1,2,100)&&!dailyVerse::compatible(1,100,1,1,101));
  assert(dailyVerse::compatible(0,0,9,0,0)&&!dailyVerse::compatible(0,0,10,0,0));
  for(int h=0;h<800;++h){const int n=dailyVerse::previewLines(h,24,34,5);assert(n==0||n*48+170+14<=h);}
  assert(jumpRow(0,-1,78)==0&&jumpRow(0,1,78)==10&&jumpRow(75,1,78)==77&&jumpRow(12,-1,78)==2&&jumpRow(0,1,0)==0);
  bool seen[23]{};for(int a:personalMenu::order){assert(a>=0&&a<23&&!seen[a]);seen[a]=true;}
  assert(personalMenu::action(0)==0&&personalMenu::action(1)==19&&personalMenu::action(2)==17&&personalMenu::action(-1)==-1&&personalMenu::action(23)==-1);
  bool grouped[23]{};
  for(int g=0;g<3;++g)for(int i=0;i<personalMenu::groupCount(g);++i){int a=personalMenu::groupAction(g,i);assert(a>=0&&a<23&&!grouped[a]);grouped[a]=true;}
  for(bool v:grouped)assert(v);
  for(int n:{3,4,5,8}){bool used[8]{};for(int i=0;i<n;++i){int a=dailyAction(i,n,n==8);assert(a>=0&&a<n&&!used[a]);used[a]=true;}assert(dailyAction(-1,n,n==8)==-1);}
  for(int h=1;h<=700;h+=7)for(int w:{180,240,400})for(int n=1;n<=12;++n)for(int i=0;i<n;++i){auto t=Tiles::make(h,w,n,i,96,68);assert(t.columns>=1&&t.count>0&&t.first<=i&&i<t.first+t.count&&t.first+t.count<=n);assert(((t.count+t.columns-1)/t.columns)*t.height<=h);}
  State s;assert(s.page==Books&&s.row(4)==0);
  s.stepRow(1,4);s.stepPage(1);assert(s.page==Bible&&s.row(7)==0);
  s.stepPage(-1);assert(s.page==Books&&s.row(4)==1);
  s.stepPage(-1);assert(s.page==Tools);s.stepPage(1);assert(s.page==Books);
  s.quick=true;s.stepRow(-1,6);assert(s.row(6)==5);s.back();assert(!s.quick&&s.row(4)==1);
  s.back();assert(s.row(4)==0);s.stepRow(-1,4);assert(s.row(4)==3);
  s.openChooser();assert(s.chooser&&!s.quick&&s.row(Count-1)==Books);
  s.stepRow(-1,Count-1);assert(s.row(Count-1)==Tools);s.choosePage();assert(s.page==Tools&&!s.chooser);
  s.openChooser();s.back();assert(s.page==Tools&&!s.chooser);
  s.openQuick();assert(s.quick&&!s.chooser&&s.row(6)==0);s.back();
  for(int available=1;available<=800;++available)for(int n=1;n<=10;++n)for(int selected=0;selected<n;++selected){
    const auto rows=Rows::make(available,n,selected,62,40);
    assert(rows.count>0&&rows.height>0&&rows.count*rows.height<=available);
    assert(rows.first>=0&&rows.first+rows.count<=n&&selected>=rows.first&&selected<rows.first+rows.count);
  }
  assert(Rows::make(0,4,0,62,40).count==0);
  auto prefs=publicReady::neutral();assert(prefs.valid()&&prefs.contentPack==personal::Pack::None&&!prefs.games);
  publicReady::applyProfile(prefs,publicReady::Profile::Bible);assert(prefs.valid()&&prefs.contentPack==personal::Pack::Bible&&prefs.has(calmDashboard::Verse));
  publicReady::applyProfile(prefs,publicReady::Profile::Reader);assert(prefs.carousel&&!prefs.today&&!prefs.games&&prefs.contentPack==personal::Pack::None);
  publicReady::applyProfile(prefs,publicReady::Profile::Full);assert(prefs.carousel&&prefs.games&&prefs.contentPack==personal::Pack::None);
  // All eight optional-page combinations have a single stable order.
  for(int mask=0;mask<8;++mask){
    State p;p.personal=true;p.today=mask&1;p.daily=mask&2;p.games=mask&4;
    assert(p.pageCount()==3+int(p.today)+int(p.daily)+int(p.games));
    assert(p.pageAt(0)==Books&&p.pageAt(1)==LibraryPage&&p.pageAt(p.pageCount()-1)==Tools);
    for(int i=0;i<p.pageCount();++i){assert(p.page==p.pageAt(i));p.direction(true,1,4);}
    assert(p.page==Books);p.direction(true,-1,1);assert(p.page==Tools);
    p.direction(false,1,10);assert(p.page==Tools&&p.row(10)==1);
    p.openQuick();p.direction(true,1,8);assert(p.page==Tools&&p.row(8)==1);
    p.back();assert(!p.quick&&p.row(10)==1);
    p.openChooser();p.direction(false,1,p.pageCount());p.choosePage();assert(p.page==Books);
    p.direction(true,1,1);assert(p.page==LibraryPage);p.back();assert(p.page==Books);
  }
  for(int w:{240,480,528})for(int h=100;h<=800;h+=10){
    auto l=CoverLayout::make(w,h,24,18,40);assert(l.coverHeight>=0&&l.coverWidth<=w-12);
    if(l.coverHeight>0)assert(l.coverHeight+2*18+2*24+2*40+3*l.gap<=h);
  }
  for(int order=0;order<6;++order)for(int mask=0;mask<8;++mask){
    State p;p.personal=true;p.order=order;p.today=mask&1;p.daily=mask&2;p.games=mask&4;
    assert(p.pageAt(0)==Books&&p.pageAt(1)==LibraryPage&&p.pageAt(p.pageCount()-1)==Tools);
    int k=2;for(int v:optionalOrders[order])if(p.enabled(v))assert(p.pageAt(k++)==v);
    for(int row=1;row<3;++row){int moved=moveOptionalUp(order,row);assert(moved>=0&&moved<6);assert(optionalOrders[moved][row-1]==optionalOrders[order][row]);}
  }
  State hidden;hidden.personal=true;hidden.page=Bible;hidden.daily=false;hidden.normalize();assert(hidden.page==Tools);
  assert(validOrder(-1)==0&&validOrder(6)==0);
  assert(coverTone::lift(0)==0&&coverTone::lift(255)==255&&coverTone::lift(128)>128);
  for(int v=0;v<255;++v)assert(coverTone::lift(v)<=coverTone::lift(v+1));
  for(int y=0;y<4;++y)for(int x=0;x<4;++x){assert(coverTone::black(0,x,y));assert(!coverTone::black(255,x,y));}
  for(int src=1;src<=600;src+=13)for(int dst=1;dst<=src;dst+=7){
    int last=0;for(int x=0;x<dst;++x){int a=coverTone::start(x,src,dst),b=coverTone::end(x,src,dst);assert(a==last&&b>a&&b<=src);last=b;}assert(last==src);
  }
  assert(homeActions(true)==2&&homeActions(false)==1);
  for(int n=0;n<=6;++n){
    assert(libraryActions(n)==std::min(n,4)+3);
    for(int w:{180,240,480,528})for(int h=100;h<=800;h+=10){
      auto l=ShelfLayout::make(w,h,n,18,40);
      if(l.columns){assert(l.rows==(std::min(n,4)+1)/2&&l.coverHeight>=64);
        assert(l.rows*l.cellHeight+3*40+6<=h&&l.cellWidth*2+12<=w);}
    }
  }
  for(int h=0;h<800;++h){int n=bilingualLines(h,24,40);assert(n==0||2*n*24+120+14<=h);}
  std::string_view id,label;assert(personal::parseIndex("card-01|The Fool",id,label)&&id=="card-01");
  assert(!personal::parseIndex("../bad|Bad",id,label)&&!personal::parseIndex("a|b|c",id,label));
  assert(personal::validUtf8("ภาษาไทย / العربية",false));
  assert(personal::validUtf8("line\nnext\tline",true));
  assert(!personal::validUtf8("line\nnext",false));
  assert(!personal::validUtf8(std::string_view("a\0b",3),true));
  assert(!personal::validUtf8("\xc0\x80",true));
  assert(!personal::validUtf8("\xed\xa0\x80",true));
  assert(!personal::validUtf8("\xf4\x90\x80\x80",true));
  assert(!personal::validUtf8("\xe0\xb8",true));
  assert(!personal::parseIndex("bad|a\tb",id,label));
  personal::Lunar moon;assert(personal::lunar("15|W|8|2|1",15,moon)&&moon.holy&&moon.waxing&&moon.day==8);
  assert(personal::lunar("29|W|15|88|1",29,moon)&&moon.month==88);
  assert(!personal::lunar("15|W|16|2|1",15,moon)&&!personal::lunar("14|R|8|2|0",15,moon));
  assert(shiftMonth(2000*12,-1)==2000*12);
  assert(shiftMonth(2100*12-1,1)==2100*12-1);
  assert(shiftMonth(2026*12+11,1)==2027*12);
}
