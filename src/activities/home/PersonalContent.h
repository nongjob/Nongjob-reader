#pragma once
#include "PersonalModel.h"
#include <string>
#include <vector>
#include <array>
namespace personal {
struct Entry{std::string id,label;};
const char* packName(Pack p);
const char* packFolder(Pack p);
int countIndex(Pack p);
// -1 absent/invalid, 0 disabled, positive entry count (Bible index presence only).
int packStatus(Pack p);
bool loadWindow(Pack p,int first,int count,std::vector<Entry>& entries);
bool loadText(Pack p,const std::string& id,std::string& text);
bool daily(Pack p,std::string& label,std::string& text,std::string* id=nullptr);
bool loadLunarMonth(int year,int month,std::array<Lunar,31>& out);
bool loadLunar(int year,int month,int day,Lunar& out);
}
