#include "EpubSearchActivity.h"
#include "BookSearchMatcher.h"
#include "activities/util/SearchKeyboardActivity.h"
#include <Memory.h>
#include "components/UITheme.h"
#include "fontIds.h"
#include <Epub/VisibleTextUtils.h>
#include <I18n.h>
#include <Utf8.h>
#include <expat.h>
#include <Arduino.h>
#include <algorithm>
#include <cstring>
#include <cstdio>

namespace {
// Expat stream consumer: bounded source size, no full decompression buffer,
// no DOM or text index. First hit per spine; use a nearby paragraph ID when
// available (e.g. generated Bible verse anchors). Ignore invisible elements.
class SearchSink final : public Print {
  XML_Parser parser=nullptr;
  bookSearch::Matcher matcher;
  unsigned depth=0,ignoreDepth=0;
  std::string anchor;
  bool invalid=false;
  size_t bytes=0;
  static constexpr size_t MAX_BYTES=1024*1024;
  static std::string_view localName(const char* n){const char* colon=strrchr(n,':');return colon?colon+1:n;}
  static bool block(std::string_view n){return n=="p"||n=="div"||n=="li"||n=="br"||n=="h1"||n=="h2"||n=="h3"||n=="h4"||n=="h5"||n=="h6"||n=="blockquote"||n=="td"||n=="tr";}
  static void XMLCALL start(void* ctx,const XML_Char* n,const XML_Char** attrs){
    auto& s=*static_cast<SearchSink*>(ctx);++s.depth;
    if(s.ignoreDepth)return;
    auto tag=localName(n);
    if(VisibleTextUtils::isNonVisibleElement(tag)){s.ignoreDepth=s.depth;return;}
    if(block(tag)){s.matcher.boundary();s.anchor.clear();
      for(;attrs&&*attrs;attrs+=2)if((strcmp(attrs[0],"id")==0||strcmp(attrs[0],"xml:id")==0)&&strlen(attrs[1])<=96){s.anchor=attrs[1];break;}
    }
  }
  static void XMLCALL end(void* ctx,const XML_Char* n){
    auto& s=*static_cast<SearchSink*>(ctx);
    if(s.ignoreDepth==s.depth)s.ignoreDepth=0;
    if(!s.ignoreDepth&&block(localName(n))&&!s.matcher.hit()){s.matcher.boundary();s.anchor.clear();}
    if(s.depth)--s.depth;
  }
  static void XMLCALL chars(void* ctx,const XML_Char* text,int len){
    auto& s=*static_cast<SearchSink*>(ctx);
    if(!s.ignoreDepth&&!s.matcher.hit()&&s.matcher.feed(std::string_view(text,len)))
      XML_StopParser(s.parser,XML_FALSE);
  }
 public:
  explicit SearchSink(const std::string& query){
    if(!matcher.reset(query))return;
    parser=XML_ParserCreate(nullptr);
    if(parser){XML_SetUserData(parser,this);XML_SetElementHandler(parser,start,end);XML_SetCharacterDataHandler(parser,chars);}
  }
  ~SearchSink(){if(parser)XML_ParserFree(parser);}
  size_t write(uint8_t c) override{return write(&c,1);}
  size_t write(const uint8_t* data,size_t n) override{
    if(!parser||invalid||matcher.hit())return 0;
    if(n>MAX_BYTES-bytes){invalid=true;return 0;}
    bytes+=n;
    if(XML_Parse(parser,reinterpret_cast<const char*>(data),static_cast<int>(n),XML_FALSE)==XML_STATUS_ERROR&&!matcher.hit())invalid=true;
    return invalid||matcher.hit()?0:n;
  }
  bool found()const{return matcher.hit();}
  std::string matchAnchor()const{return anchor;}
  bool complete(){return parser&&!invalid&&(found()||XML_Parse(parser,"",0,XML_TRUE)==XML_STATUS_OK);}
};
}
void EpubSearchActivity::onEnter(){
  Activity::onEnter();
  requestUpdate();
}
void EpubSearchActivity::openKeyboard(){
  auto keyboard=makeUniqueNoThrow<SearchKeyboardActivity>(renderer,mappedInput,tr(STR_BOOK_SEARCH),"",I18N.getLanguage()==Language::TH);
  if(!keyboard){ActivityResult cancel;cancel.isCancelled=true;setResult(std::move(cancel));finish();return;}
  startActivityForResult(std::move(keyboard),
    [this](const ActivityResult& r){
      if(r.isCancelled){ActivityResult cancel;cancel.isCancelled=true;setResult(std::move(cancel));finish();return;}
      query=std::get<KeyboardResult>(r.data).text;
      bookSearch::Matcher check;
      if(!epub||!check.reset(query)){ActivityResult cancel;cancel.isCancelled=true;setResult(std::move(cancel));finish();return;}
      total=epub->getSpineItemsCount();ready=true;done=total<=0;requestUpdate();
    });
}
void EpubSearchActivity::loop(){
  if(!ready){if(!keyboardOpened){keyboardOpened=true;openKeyboard();}return;}
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    ActivityResult cancel;cancel.isCancelled=true;setResult(std::move(cancel));finish();return;
  }
  if(mappedInput.wasReleased(B::Confirm)&&count){
    setResult(ActivityResult(ChapterResult{hits[selected].spine,hits[selected].anchor}));finish();return;
  }
  if(mappedInput.wasReleased(B::NavPrevious)){
    if(count)selected=(selected+count-1)%count;requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::NavNext)){
    if(count)selected=(selected+1)%count;requestUpdate();return;
  }
  if(done)return;
  // One spine per loop iteration. Cap giant spines before inflating; no
  // indexing writes or persistent heap. Cancel is serviced between items.
  const int spine=scanned;
  const auto entry=epub->getSpineItem(spine);
  size_t bytes=0;
  SearchSink sink(query);
  bool success=false,found=false;
  if(epub->getItemSize(entry.href,&bytes)&&bytes<=1024*1024){
    const bool read=epub->readItemContentsToStream(entry.href,sink,1024,true);
    found=sink.found();success=found||(read&&sink.complete());
  }
  std::string label;
  if(found){
    if(entry.tocIndex>=0&&entry.tocIndex<epub->getTocItemsCount())label=epub->getTocItem(entry.tocIndex).title;
    if(label.empty())label=std::string(tr(STR_BOOK_SEARCH_CHAPTER))+" "+std::to_string(spine+1);
    if(label.size()>144)label.resize(utf8SafeTruncateBuffer(label.data(),144));
  }
  {
    RenderLock lock;
    ++scanned;
    if(!success)++skipped;
    if(found&&count<MAX_RESULTS){hits[count++]={spine,sink.matchAnchor(),std::move(label)};}
    limited=count==MAX_RESULTS&&scanned<total;
    done=limited||scanned>=total;
  }
  if(found||done||scanned%16==0)requestUpdate();
}
void EpubSearchActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto content=UITheme::getInstance().getContentArea(renderer);
  int y=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=renderer.getScreenHeight()-m.buttonHintsHeight-m.verticalSpacing;
  const int lh=renderer.getLineHeight(UI_10_FONT_ID);
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},tr(STR_BOOK_SEARCH),nullptr,false);
  char status[96];
  snprintf(status,sizeof(status),"%s %d/%d | %d",(done ? tr(STR_BOOK_SEARCH_DONE) : tr(STR_BOOK_SEARCH_SCAN)),scanned,total,count);
  renderer.drawCenteredText(UI_10_FONT_ID,y,status);y+=lh+4;
  if(skipped||limited){renderer.drawCenteredText(UI_10_FONT_ID,y,tr(STR_BOOK_SEARCH_PARTIAL));y+=lh+4;}
  if(done&&!count)renderer.drawCenteredText(UI_10_FONT_ID,y,tr(STR_BOOK_SEARCH_EMPTY));
  const int row=lh*2+8,visible=std::max(1,(bottom-y)/row),first=std::max(0,std::min(selected-visible/2,count-visible));
  for(int i=first;i<count&&i<first+visible;++i){
    bool active=i==selected;
    if(active)renderer.fillRect(content.x+4,y,content.width-8,row,true);
    auto lines=renderer.wrappedText(UI_10_FONT_ID,hits[i].label.c_str(),content.width-24,2);
    int yy=y+4;for(const auto& line:lines){renderer.drawText(UI_10_FONT_ID,content.x+12,yy,line.c_str(),!active);yy+=lh;}
    y+=row;
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
