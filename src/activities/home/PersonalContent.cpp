#include "PersonalContent.h"
#include "PocketModels.h"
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
// Validate and scan a bounded sorted index without allocating the full file.
static int scan(Pack p,int first,int wanted,std::vector<Entry>* entries){
  if(entries)entries->clear();
  if(p==Pack::None||p==Pack::Bible||!validPack(static_cast<unsigned>(p)))return -1;
  HalFile file;
  if(!Storage.openFileForRead("PACK",(root(p)+"index.txt").c_str(),file))return -1;
  if(file.size()>maxIndex){file.close();return -1;}
  std::string line,last;line.reserve(192);bool header=false,ok=true;int count=0;
  auto consume=[&](){
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    if(!header){header=line=="NJCONTENT1";return header;}
    if(line.empty())return true;
    std::string_view id,label;
    if(count>=maxEntries||!parseIndex(line,id,label)||(!last.empty()&&id<=last))return false;
    last=std::string(id);
    if(entries&&count>=first&&count-first<wanted)entries->push_back({std::string(id),std::string(label)});
    ++count;return true;
  };
  char buf[512];size_t bytes=0;
  while(ok){
    const int n=file.read(buf,sizeof(buf));if(n<0){ok=false;break;}if(!n)break;
    bytes+=static_cast<size_t>(n);if(bytes>maxIndex){ok=false;break;}
    for(int i=0;i<n;++i){
      const char ch=buf[i];if(ch=='\n'){ok=consume();line.clear();if(!ok)break;}
      else if(line.size()>=194||ch=='\0'){ok=false;break;}
      else line+=ch;
    }
  }
  if(ok&&!line.empty())ok=consume();
  file.close();
  if(!ok||!header||count==0){if(entries)entries->clear();return -1;}
  return count;
}
int countIndex(Pack p){return scan(p,0,0,nullptr);}
int packStatus(Pack p){
  if(p==Pack::None)return 0;
  if(p==Pack::Bible)return Storage.exists("/bible/kjv-v1/nav/books.txt")?1:-1;
  return countIndex(p);
}
bool loadWindow(Pack p,int first,int count,std::vector<Entry>& entries){
  entries.clear();
  if(first<0||count<1||count>24)return false;
  const int total=scan(p,first,count,&entries);return total>first&&!entries.empty();
}
bool loadText(Pack p,const std::string& id,std::string& text){
  text.clear();if(p==Pack::None||p==Pack::Bible||!validPack(static_cast<unsigned>(p))||!safeId(id))return false;
  if(!Storage.readFileToString("PACK",(root(p)+"text/"+id+".txt").c_str(),maxText,text)||text.empty()||text.size()>maxText||!validUtf8(text,true)){text.clear();return false;}
  return true;
}
bool daily(Pack p,std::string& label,std::string& text,std::string* id){
  if(id)id->clear();
  label.clear();text.clear();
  const int count=countIndex(p);if(count<=0)return false;
  time_t now=time(nullptr),rtc;if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
  tm t{};unsigned seed=0;if(now>=1704067200&&localtime_r(&now,&t))seed=unsigned(t.tm_year+1900)*366u+unsigned(t.tm_yday);
  std::vector<Entry> entries;if(!loadWindow(p,seed%static_cast<unsigned>(count),1,entries))return false;
  const auto& e=entries.front();label=e.label;if(id)*id=e.id;return loadText(p,e.id,text);
}
bool loadLunarMonth(int year,int month,std::array<Lunar,31>& out){
  out={};
  if(year<2000||year>2099||month<1||month>12)return false;
  char path[80];snprintf(path,sizeof(path),"/calendar/th/%04d-%02d.txt",year,month);
  std::string raw;if(!Storage.readFileToString("LUNAR",path,1024,raw))return false;
  const int total=pocket::daysInMonth(year,month);
  size_t pos=0;int day=1;
  while(pos<raw.size()){
    const auto end=raw.find('\n',pos);auto row=std::string_view(raw).substr(pos,end==std::string::npos?end:end-pos);
    pos=end==std::string::npos?raw.size():end+1;
    if(!row.empty()&&row.back()=='\r')row.remove_suffix(1);
    if(day>total||!lunar(row,day,out[day-1])){out={};return false;}
    ++day;
  }
  if(day!=total+1){out={};return false;}
  return true;
}
bool loadLunar(int year,int month,int day,Lunar& out){
  if(day<1||day>pocket::daysInMonth(year,month))return false;
  std::array<Lunar,31> data;
  if(!loadLunarMonth(year,month,data))return false;
  out=data[day-1];return true;
}
}
