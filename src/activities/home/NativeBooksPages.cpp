#include "HomeActivity.h"
#include "CompanionMenuUi.h"
#include "nongjob/ui/ReaderPagesLayout.h"
#include "nongjob/ui/ShellChrome.h"
#include "fontIds.h"
#include "components/UITheme.h" // static cover cache path adapter only
#include <CoverTone.h>
#include <HalStorage.h>
#include <I18n.h>
#include <algorithm>

namespace {
using nongjob::ui::Box;
const char* local(const char* th,const char* en){return I18N.getLanguage()==Language::TH?th:en;}
void placeholder(GfxRenderer& r,int x,int y,int w,int h){
  r.drawRect(x,y,w,h);
  if(w>=32&&h>=32)companionMenu::icon(r,companionMenu::Icon::Book,x+(w-32)/2,y+(h-32)/2);
}
// High contrast native actions: independent of the upstream theme and carousel styles.
void action(GfxRenderer& r,Box b,const char* label,bool selected,bool primary){
  if(b.height<16||b.width<32)return;
  const bool solid=selected;
  if(solid)r.fillRect(b.x,b.y+2,b.width,b.height-4,true);
  else if(primary)r.drawRect(b.x,b.y+2,b.width,b.height-4,1,true);
  else r.drawLine(b.x+6,b.y+b.height-2,b.x+b.width-6,b.y+b.height-2,true);
  const auto text=r.truncatedText(UI_12_FONT_ID,label,b.width-36);
  nongjob::ui::centered(r,{b.x+12,b.y+2,b.width-24,b.height-4},UI_12_FONT_ID,text.c_str(),1,!solid);
  if(selected){
    const int x=b.x+b.width-13,y=b.y+b.height/2;
    r.drawLine(x-4,y-5,x+1,y,!solid);r.drawLine(x+1,y,x-4,y+5,!solid);
  }
}
}
HomeActivity::NativePageResult HomeActivity::renderNativeBooksPage(int x,int y,int width,int height,int selected){
  const int small=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  const bool current=hasContinueReading&&!recentBooks.empty();
  const auto l=nongjob::ui::ReadingHomeLayout::make(width,height,small,body,current);
  if(!l.actionHeight)return NativePageResult::Fallback;
  if(current){
    auto& book=recentBooks.front();
    if(l.coverHeight>=64){
      if(!largeCoverReady_){
        bool loading=false;Rect popup{};
        const auto oldPath=book.coverBmpPath;
        loadGridCover(book,coverTone::detailedThumbHeight,loading,popup);
        if(book.coverBmpPath.empty())book.coverBmpPath=oldPath;
        largeCoverReady_=true;
        if(loading){requestUpdate();return NativePageResult::Pending;}
      }
      const int cx=x+(width-l.coverWidth)/2;
      if(!drawCarouselCover(book,cx,y,l.coverWidth,l.coverHeight,true)){
        const int w=std::min(l.coverWidth,l.coverHeight*2/3);
        placeholder(renderer,x+(width-w)/2,y,w,l.coverHeight);
      }
    }
    if(l.actionTop-l.metaTop>=body+small+16){
      const auto& title=book.title.empty()?book.path:book.title;
      const auto clipped=renderer.truncatedText(UI_12_FONT_ID,title.c_str(),width-8);
      nongjob::ui::centered(renderer,{x,y+l.metaTop,width,body},UI_12_FONT_ID,clipped.c_str(),1);
      std::string progress=continueReadingProgress<0?"":std::to_string(std::clamp(continueReadingProgress,0,100))+"%";
      const int pw=progress.empty()?0:renderer.getTextWidth(UI_10_FONT_ID,progress.c_str())+12;
      const auto author=renderer.truncatedText(UI_10_FONT_ID,book.author.c_str(),std::max(1,width-pw-8));
      const int my=y+l.metaTop+body+4;
      if(!author.empty())renderer.drawText(UI_10_FONT_ID,x+4,my,author.c_str());
      if(!progress.empty())renderer.drawText(UI_10_FONT_ID,x+width-pw+4,my,progress.c_str());
    }
  }else if(l.actionTop>=body+90){
    companionMenu::icon(renderer,companionMenu::Icon::Book,x+(width-32)/2,y+(l.actionTop-body-54)/2);
    nongjob::ui::centered(renderer,{x,y+(l.actionTop-body-54)/2+44,width,body},UI_12_FONT_ID,local("ยังไม่มีหนังสือที่กำลังอ่าน","No current book"),1);
  }
  const int n=current?2:1;
  for(int i=0;i<n;++i)action(renderer,{x,y+l.actionTop+i*l.actionHeight,width,l.actionHeight},carouselLabel(i),i==selected,i==0);
  return NativePageResult::Drawn;
}
HomeActivity::NativePageResult HomeActivity::renderNativeLibraryPage(int x,int y,int width,int height,int selected){
  const int small=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  const int n=pocketCarousel::recentCount(static_cast<int>(recentBooks.size()));
  const auto l=nongjob::ui::BookshelfLayout::make(width,height,small,body,n);
  if(!l.actionHeight)return NativePageResult::Fallback;
  if(n&&!shelfCoversReady_){
    bool loading=false;Rect popup{};
    for(int i=0;i<n;++i){
      auto& book=recentBooks[i];const auto oldPath=book.coverBmpPath;
      if(!oldPath.empty()&&(Storage.exists(UITheme::getCoverThumbPath(oldPath,coverTone::detailedThumbHeight).c_str())||
                           Storage.exists(UITheme::getCoverThumbPath(oldPath,480).c_str())))continue;
      loadGridCover(book,226,loading,popup);
      if(book.coverBmpPath.empty())book.coverBmpPath=oldPath;
    }
    shelfCoversReady_=true;
    if(loading){requestUpdate();return NativePageResult::Pending;}
  }
  if(n){
    nongjob::ui::centered(renderer,{x,y,width,small},UI_10_FONT_ID,local("อ่านล่าสุด","RECENTLY READ"),1);
    for(int i=0;i<n;++i){
      const int xx=x+(i%2)*(l.cellWidth+10),yy=y+l.gridTop+(i/2)*l.cellHeight;
      const int cx=xx+(l.cellWidth-l.coverWidth)/2;
      if(i==selected)renderer.drawRect(xx,yy,l.cellWidth,l.cellHeight-2,2,true);
      const auto& book=recentBooks[i];
      if(!drawCarouselCover(book,cx,yy+3,l.coverWidth,l.coverHeight,false))
        placeholder(renderer,cx,yy+3,l.coverWidth,l.coverHeight);
      const auto& title=book.title.empty()?book.path:book.title;
      const auto label=renderer.truncatedText(UI_10_FONT_ID,title.c_str(),l.cellWidth-12);
      nongjob::ui::centered(renderer,{xx+6,yy+l.coverHeight+6,l.cellWidth-12,small},UI_10_FONT_ID,label.c_str(),1);
    }
  }else if(l.actionTop>=body+16){
    nongjob::ui::centered(renderer,{x,y,width,l.actionTop},UI_12_FONT_ID,local("ยังไม่มีหนังสือที่อ่านล่าสุด","No recent books"),1);
  }
  for(int i=0;i<3;++i)action(renderer,{x,y+l.actionTop+i*l.actionHeight,width,l.actionHeight},carouselLabel(n+i),selected==n+i,i==0);
  return NativePageResult::Drawn;
}
