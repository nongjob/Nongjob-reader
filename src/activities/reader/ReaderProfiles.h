#pragma once
#include "ReaderProfileModel.h"
#include "CrossPointSettings.h"
#include <HalStorage.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
namespace readerProfile {
inline Profile capture(){
  return {SETTINGS.sdFontFamilyName,{SETTINGS.fontPointSize,SETTINGS.lineSpacing,SETTINGS.wordSpacing,
    SETTINGS.characterSpacing,SETTINGS.paragraphAlignment,SETTINGS.screenMargin,SETTINGS.paragraphIndentSpaces,
    SETTINGS.extraParagraphSpacing,SETTINGS.focusReadingEnabled,SETTINGS.manualPageStep,SETTINGS.hyphenationEnabled}};
}
inline void apply(const Profile& p){
  const auto& v=p.values;
  snprintf(SETTINGS.sdFontFamilyName,sizeof(SETTINGS.sdFontFamilyName),"%s",p.family.c_str());
  SETTINGS.fontFamily=CrossPointSettings::NOTOSANS;
  SETTINGS.fontPointSize=v[0];SETTINGS.lineSpacing=v[1];SETTINGS.wordSpacing=v[2];SETTINGS.characterSpacing=v[3];
  SETTINGS.paragraphAlignment=v[4];SETTINGS.screenMargin=v[5];SETTINGS.paragraphIndentSpaces=v[6];
  SETTINGS.extraParagraphSpacing=v[7];SETTINGS.focusReadingEnabled=v[8];SETTINGS.manualPageStep=v[9];SETTINGS.hyphenationEnabled=v[10];
}
inline std::string pathFor(const std::string& id){
  char name[72];snprintf(name,sizeof(name),"/.crosspoint/reader-profiles/%016llx.json",static_cast<unsigned long long>(key(id)));
  return name;
}
inline std::string bookId(const std::string& path){return "book:"+path;}
inline std::string slotId(int slot){return "slot:"+std::to_string(slot);}
inline bool read(const std::string& id,Profile& out){
  if(id.empty()||id.size()>1024)return false;
  std::string raw;const auto path=pathFor(id);JsonDocument d;
  if(!Storage.readFileToString("RPF",path.c_str(),4096,raw)||deserializeJson(d,raw)||
    d["version"]!=1||!d["enabled"].is<bool>()||!d["enabled"].as<bool>())return false;
  const char* stored=d["id"].as<const char*>(),*family=d["family"].as<const char*>();
  if(!stored||id!=stored||!family)return false;
  auto a=d["values"].as<JsonArrayConst>();Profile p;p.family=family;
  if(a.size()!=p.values.size())return false;
  for(size_t i=0;i<a.size();++i){if(!a[i].is<uint8_t>())return false;p.values[i]=a[i].as<uint8_t>();}
  if(!p.valid())return false;
  out=p;return true;
}
inline bool write(const std::string& id,const Profile& p,bool enabled=true){
  if(id.empty()||id.size()>1024||!p.valid())return false;
  if(!Storage.ensureDirectoryExists("/.crosspoint")||!Storage.ensureDirectoryExists("/.crosspoint/reader-profiles"))return false;
  const auto path=pathFor(id),tmp=path+".tmp";
  // A hash collision or unreadable existing file must not overwrite another book's settings.
  if(Storage.exists(path.c_str())){
    std::string old;JsonDocument d;
    if(!Storage.readFileToString("RPF",path.c_str(),4096,old)||deserializeJson(d,old))return false;
    const char* stored=d["id"].as<const char*>();if(!stored||id!=stored)return false;
  }
  JsonDocument d;d["version"]=1;d["id"]=id;d["enabled"]=enabled;d["family"]=p.family;
  auto a=d["values"].to<JsonArray>();for(auto v:p.values)a.add(v);
  String raw;serializeJson(d,raw);
  if(d.overflowed()||raw.length()!=measureJson(d)||raw.length()>4096||!Storage.writeFile(tmp.c_str(),raw))return false;
  if(Storage.replaceFile(tmp.c_str(),path.c_str()))return true;
  Storage.remove(tmp.c_str());return false;
}
}
