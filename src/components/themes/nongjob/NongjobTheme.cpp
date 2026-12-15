#include "NongjobTheme.h"
#include <GfxRenderer.h>
#include <algorithm>
#include "components/UITheme.h"
#include "fontIds.h"
#include "components/icons/book.h"
#include "components/icons/bookmark.h"
#include "components/icons/folder.h"
#include "components/icons/library.h"
#include "components/icons/settings2.h"
#include "components/icons/transfer.h"
#include "components/icons/blocks.h"
#include "components/icons/recent.h"
#include "components/icons/wifi.h"
#include "components/icons/hotspot.h"
namespace {
const uint8_t* glyph(UIIcon i){
  switch(i){
    case UIIcon::Book:return BookIcon;
    case UIIcon::Bookmark:return BookmarkIcon;
    case UIIcon::Folder:return FolderIcon;
    case UIIcon::Library:return LibraryIcon;
    case UIIcon::Settings:return Settings2Icon;
    case UIIcon::Transfer:return TransferIcon;
    case UIIcon::Plugins:case UIIcon::Blocks:return BlocksIcon;
    case UIIcon::Recent:return RecentIcon;
    case UIIcon::Wifi:return WifiIcon;
    case UIIcon::Hotspot:return HotspotIcon;
    default:return nullptr;
  }
}
}
void NongjobTheme::drawButtonMenu(GfxRenderer& r,Rect rect,int n,int selected,
      const std::function<std::string(int)>& label,const std::function<UIIcon(int)>& icon)const{
  const auto& m=UITheme::getInstance().getMetrics();
  const int x=rect.x+m.contentSidePadding,w=rect.width-2*m.contentSidePadding,h=getMenuRowHeight(r);
  if(w<60||h<20)return;
  for(int i=0;i<n;++i){
    const int y=rect.y+i*(h+m.menuSpacing);
    const bool active=i==selected;
    if(active){r.drawRoundedRect(x,y,w,h,2,5,true);r.fillRect(x+5,y+7,3,h-14,true);}
    else r.drawLine(x+8,y+h-1,x+w-8,y+h-1,true);
    int tx=x+15;
    if(icon){if(const auto* img=glyph(icon(i))){r.drawIcon(img,tx,y+(h-32)/2,32);tx+=43;}}
    const auto text=r.truncatedText(UI_12_FONT_ID,label(i).c_str(),std::max(1,x+w-20-tx));
    r.drawText(UI_12_FONT_ID,tx,y+(h-r.getLineHeight(UI_12_FONT_ID))/2,text.c_str(),true,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
    if(active){const int ax=x+w-12,ay=y+h/2;r.drawLine(ax-4,ay-4,ax,ay,true);r.drawLine(ax,ay,ax-4,ay+4,true);}
  }
}
