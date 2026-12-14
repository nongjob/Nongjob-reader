#pragma once
#include "PersonalModel.h"
#include <string>
#include <vector>
namespace personal {
struct Entry{std::string id,label;};
const char* packName(Pack p);
const char* packFolder(Pack p);
bool loadIndex(Pack p,std::vector<Entry>& entries);
bool loadText(Pack p,const std::string& id,std::string& text);
bool daily(Pack p,std::string& label,std::string& text);
bool loadLunar(int year,int month,int day,Lunar& out);
}
