#include "PersonalContent.h"
#include <HalStorage.h>
#include <HalClock.h>
#include <I18n.h>
#include <ctime>
#include <cstdio>
namespace personal {
const char* packName(Pack p){
  const bool th=I18N.getLanguage()==Language::TH;
  const char* en[]={"Off","Bible","Tipitaka","Quran","Tarot","Mindfulness","Custom"};
  const char* thai[]={"ไม่แสดง","พระคัมภีร์","พระไตรปิฎก","อัลกุรอาน","ไพ่ทาโรต์","ข้อคิด","เนื้อหาส่วนตัว"};
  const unsigned n=static_cast<unsigned>(p);return validPack(n)?(th?thai[n]:en[n]):en[0];
}
const char* packFolder(Pack p){
  const char* names[]={"","","tipitaka","quran","tarot","mindfulness","custom"};
  const unsigned n=static_cast<unsigned>(p);return validPack(n)?names[n]:"";
}
static std::string root(Pack p){return std::string("/content/")+packFolder(p)+"/";}
bool loadIndex(Pack p,std::vector<Entry>& entries){
  entries.clear();if(p==Pack::None||p==Pack::Bible||!validPack(static_cast<unsigned>(p)))return false;
  std::string raw;
  if(!Storage.readFileToString("PACK",(root(p)+"index.txt").c_str(),maxIndex,raw))return false;
  size_t pos=0;bool header=false;
  while(pos<raw.size()){
    const size_t end=raw.find('\n',pos);auto row=std::string_view(raw).substr(pos,end==std::string::npos?end:end-pos);
    pos=end==std::string::npos?raw.size():end+1;if(!row.empty()&&row.back()=='\r')row.remove_suffix(1);
    if(!header){if(row!="NJCONTENT1"){entries.clear();return false;}header=true;continue;}
    if(row.empty())continue;
    std::string_view id,label;
    if(entries.size()>=maxEntries||!parseIndex(row,id,label)){entries.clear();return false;}
    for(const auto& e:entries)if(e.id==id){entries.clear();return false;}
    entries.push_back({std::string(id),std::string(label)});
  }
  return header&&!entries.empty();
}
bool loadText(Pack p,const std::string& id,std::string& text){
  text.clear();if(p==Pack::None||p==Pack::Bible||!safeId(id))return false;
  return Storage.readFileToString("PACK",(root(p)+"text/"+id+".txt").c_str(),maxText,text)&&!text.empty();
}
bool daily(Pack p,std::string& label,std::string& text){
  std::vector<Entry> entries;if(!loadIndex(p,entries))return false;
  time_t now=time(nullptr),rtc;if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
  tm t{};unsigned seed=0;if(now>=1704067200&&localtime_r(&now,&t))seed=unsigned(t.tm_year+1900)*366u+unsigned(t.tm_yday);
  const auto& e=entries[seed%entries.size()];label=e.label;return loadText(p,e.id,text);
}
bool loadLunar(int year,int month,int day,Lunar& out){
  if(year<2000||year>2099||month<1||month>12||day<1||day>31)return false;
  char path[80];snprintf(path,sizeof(path),"/calendar/th/%04d-%02d.txt",year,month);
  std::string raw;if(!Storage.readFileToString("LUNAR",path,1024,raw))return false;
  size_t pos=0;bool found=false;Lunar result{};
  while(pos<raw.size()){
    const auto end=raw.find('\n',pos);auto row=std::string_view(raw).substr(pos,end==std::string::npos?end:end-pos);
    pos=end==std::string::npos?raw.size():end+1;if(!row.empty()&&row.back()=='\r')row.remove_suffix(1);
    Lunar value;if(lunar(row,day,value)){if(found)return false;found=true;result=value;}
  }
  if(found)out=result;return found;
}
}
