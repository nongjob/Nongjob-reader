#pragma once
#include "../boot_sleep/CalmDashboardModel.h"
namespace publicReady {
enum class Profile { Reader, Everyday, Bible, Full };
inline calmDashboard::Preferences neutral(){
  calmDashboard::Preferences p;
  p.contentPack=personal::Pack::None;p.games=false;
  p.mask=calmDashboard::Clock|calmDashboard::Date|calmDashboard::Battery;
  return p;
}
inline void applyProfile(calmDashboard::Preferences& p,Profile profile){
  p.contentPack=profile==Profile::Bible?personal::Pack::Bible:personal::Pack::None;
  p.games=profile==Profile::Full;
  p.carousel=true;p.dailyVisible=true;p.pageOrder=0;
  p.today=profile!=Profile::Reader;
  p.sleepStyle=personal::SleepStyle::Dashboard;
  p.mask=calmDashboard::Clock|calmDashboard::Date|calmDashboard::Battery;
  if(profile!=Profile::Reader)p.mask|=calmDashboard::Weather;
  if(profile==Profile::Bible)p.mask|=calmDashboard::Verse;
}
}
