#include "../src/activities/settings/PersonalMenuModel.h"
#include "../src/activities/settings/PublicReadyModel.h"
#include "../src/activities/home/PocketCarouselModel.h"
#include <cassert>
#include "../src/activities/home/PersonalModel.h"
int main(){
  using namespace pocketCarousel;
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
  s.openChooser();assert(s.chooser&&!s.quick&&s.row(Count)==Books);
  s.stepRow(-1,Count);assert(s.row(Count)==Tools);s.choosePage();assert(s.page==Tools&&!s.chooser);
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
  State p;p.personal=true;assert(p.pageCount()==5&&p.pageAt(1)==Calendar&&p.pageAt(2)==Bible);
  p.daily=false;p.games=false;assert(p.pageCount()==3&&p.pageAt(2)==Tools);
  p.today=false;assert(p.pageCount()==2&&p.pageAt(1)==Tools);p.stepPage(1);assert(p.page==Tools);p.stepPage(1);assert(p.page==Books);p.today=true;
  p.stepPage(-1);assert(p.page==Tools);p.openChooser();assert(p.row(p.pageCount())==2);p.stepRow(1,p.pageCount());p.choosePage();assert(p.page==Books);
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
