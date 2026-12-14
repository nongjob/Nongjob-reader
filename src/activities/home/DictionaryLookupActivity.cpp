#include "DictionaryLookupActivity.h"
#include <Arduino.h>
#include <I18n.h>
#include <Memory.h>
#include <algorithm>
#include <cctype>
#include "CrossPointSettings.h"
#include "activities/reader/DictionaryDefinitionActivity.h"
#include "activities/util/SearchKeyboardActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"

void DictionaryLookupActivity::onEnter(){
  Activity::onEnter();
  DictionaryRegistry::discover(entries_);
  for(size_t i=0;i<entries_.size();++i)
    if(entries_[i].name==SETTINGS.dictionaryName){selected_=static_cast<int>(i);break;}
  if(entries_.empty())message_=StrId::STR_DICT_NO_DICT_SET;
  requestUpdate();
}
void DictionaryLookupActivity::keyboard(){
  auto k=makeUniqueNoThrow<SearchKeyboardActivity>(renderer,mappedInput,tr(STR_DICT_TRANSLATE),query_,I18N.getLanguage()==Language::TH);
  if(!k){message_=StrId::STR_DICT_LOW_MEMORY;requestUpdate();return;}
  startActivityForResult(std::move(k),[this](const ActivityResult& r){
    if(r.isCancelled)return;
    const auto* value=std::get_if<KeyboardResult>(&r.data);
    if(value&&!value->text.empty()){query_=value->text;pending_=true;}
    requestUpdate();
  });
}
void DictionaryLookupActivity::lookup(){
  if(entries_.empty())return;
  busy_=true;message_=StrId::STR_DICT_LOOKING_UP;requestUpdateAndWait();
  dictionary_=makeUniqueNoThrow<Dictionary>();
  if(!dictionary_){message_=StrId::STR_DICT_LOW_MEMORY;}
  else if(!dictionary_->open(entries_[selected_].name.c_str()))message_=StrId::STR_DICT_ERROR;
  else{
    Dictionary::IndexResult index=Dictionary::IndexResult::Ok;
    bool ok=true;
    if(dictionary_->needsIndex()){
      message_=StrId::STR_DICT_INDEXING;requestUpdateAndWait();
      ok=dictionary_->buildIndex([](void*){vTaskDelay(1);},nullptr,&index);
    }
    std::string definition,headword;
    Dictionary::LookupResult result=Dictionary::LookupResult::NotFound;
    if(ok&&dictionary_->lookup(query_.c_str(),definition,headword,&result)){
      auto a=makeUniqueNoThrow<DictionaryDefinitionActivity>(renderer,mappedInput,std::move(headword),std::move(definition),dictionary_->definitionsAreHtml());
      if(a){
        std::string replay=query_;
        a->enableLookup(*dictionary_,std::move(replay));
        busy_=false;message_=StrId::STR_SEARCH;
        startActivityForResult(std::move(a),[this](const ActivityResult&){dictionary_.reset();requestUpdate();});
        return;
      }
      message_=StrId::STR_DICT_LOW_MEMORY;
    }else if(ok && result==Dictionary::LookupResult::NotFound && !dictionary_->definitionsAreHtml() &&
             query_.find(' ')!=std::string::npos && ESP.getFreeHeap()>32*1024){
      // Exact phrase first. This is a glossary, not semantic translation.
      constexpr size_t MAX_WORDS=12, MAX_OUTPUT=6144, MAX_PER_WORD=400;
      std::string glossary=I18N.getLanguage()==Language::TH ?
          "คำศัพท์แยกคำ ไม่ใช่การแปลประโยค\n\n" :
          "Word-by-word glossary; not a sentence translation.\n\n";
      size_t i=0,count=0;
      bool failed=false;
      while(i<query_.size() && count<MAX_WORDS && glossary.size()<MAX_OUTPUT-512){
        while(i<query_.size() && std::isspace(static_cast<unsigned char>(query_[i]))) ++i;
        if(i==query_.size()) break;
        const size_t start=i;
        while(i<query_.size() && !std::isspace(static_cast<unsigned char>(query_[i]))) ++i;
        std::string word=Dictionary::cleanWord(query_.substr(start,i-start).c_str());
        if(word.empty()) continue;
        std::string meaning,matched;
        Dictionary::LookupResult why=Dictionary::LookupResult::NotFound;
        const bool found=dictionary_->lookup(word.c_str(),meaning,matched,&why);
        if(!found && why!=Dictionary::LookupResult::NotFound){result=why;failed=true;break;}
        glossary+=DICTIONARY_PLAIN_HEADWORD_MARKER;
        glossary+=word+"\n";
        if(found){
          if(meaning.size()>MAX_PER_WORD){
            size_t n=MAX_PER_WORD;
            while(n>0 && (static_cast<unsigned char>(meaning[n])&0xc0)==0x80) --n;
            meaning.resize(n);meaning+="…";
          }
          glossary+=meaning;
        }else glossary+=tr(STR_DICT_NOT_FOUND);
        glossary+="\n\n";++count;vTaskDelay(1);
      }
      if(i<query_.size() && !failed)glossary+="…";
      if(count && !failed){
        auto a=makeUniqueNoThrow<DictionaryDefinitionActivity>(renderer,mappedInput,
            I18N.getLanguage()==Language::TH ? "คำศัพท์" : "Glossary",std::move(glossary),false);
        if(a){
          dictionary_.reset();busy_=false;message_=StrId::STR_SEARCH;
          startActivityForResult(std::move(a),[this](const ActivityResult&){requestUpdate();});return;
        }
        result=Dictionary::LookupResult::LowMemory;
      }
      message_=result==Dictionary::LookupResult::LowMemory ? StrId::STR_DICT_LOW_MEMORY :
          result==Dictionary::LookupResult::ReadError ? StrId::STR_DICT_READ_FAILED :
          result==Dictionary::LookupResult::Decompress ? StrId::STR_DICT_DECOMPRESS_ERROR : StrId::STR_DICT_NOT_FOUND;
    }else if(index==Dictionary::IndexResult::LowMemory||result==Dictionary::LookupResult::LowMemory)message_=StrId::STR_DICT_LOW_MEMORY;
    else if(!ok||result==Dictionary::LookupResult::ReadError)message_=StrId::STR_DICT_READ_FAILED;
    else if(result==Dictionary::LookupResult::Decompress)message_=StrId::STR_DICT_DECOMPRESS_ERROR;
    else message_=StrId::STR_DICT_NOT_FOUND;
  }
  dictionary_.reset();busy_=false;requestUpdate();
}
void DictionaryLookupActivity::loop(){
  using B=MappedInputManager::Button;
  if(pending_){pending_=false;lookup();return;}
  if(mappedInput.wasReleased(B::Back)){finish();return;}
  if(entries_.empty())return;
  if(mappedInput.wasReleased(B::Confirm)){keyboard();return;}
  const int n=static_cast<int>(entries_.size());
  if(mappedInput.wasReleased(B::NavPrevious))selected_=(selected_+n-1)%n;
  else if(mappedInput.wasReleased(B::NavNext))selected_=(selected_+1)%n;
  else return;
  message_=StrId::STR_SEARCH;requestUpdate();
}
void DictionaryLookupActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();const auto area=UITheme::getInstance().getContentArea(renderer);
  const int lh=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  const int x=area.x+12,width=area.width-24,top=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=area.y+area.height-m.buttonHintsHeight-m.verticalSpacing;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},tr(STR_DICT_TRANSLATE),nullptr,false);
  int y=top;
  auto line=[&](const char* label){if(y+lh<=bottom)UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,lh},UI_10_FONT_ID,label,1);y+=lh+5;};
  line(I18N.get(message_));
  if(!query_.empty())line(query_.c_str());
  if(entries_.empty()){line(tr(STR_DICT_INSTALL_SD));line("/dictionaries/");}
  else if(!busy_){
    const int rh=body+20,n=static_cast<int>(entries_.size());
    const int rows=std::max(1,(bottom-y)/rh),first=std::max(0,std::min(selected_-rows/2,n-rows));
    for(int i=first;i<n&&i<first+rows&&y+rh<=bottom;++i){
      renderer.drawRoundedRect(x,y,width,rh-4,i==selected_?2:1,5,true);
      UITheme::drawCenteredWrappedText(renderer,Rect{x+6,y,width-12,rh-4},UI_12_FONT_ID,entries_[i].name.c_str(),1);
      y+=rh;
    }
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),entries_.empty()?"":tr(STR_SEARCH),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
