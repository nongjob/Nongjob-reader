#include "PublicReadyActivity.h"
#include "LanguageSelectActivity.h"
#include "TimezonePickerActivity.h"
#include "CrossPointSettings.h"
#include "activities/boot_sleep/SmartSleepDashboard.h"
#include "activities/home/PersonalContent.h"
#include "activities/home/PocketCarouselModel.h"
#include "activities/home/CompanionMenuUi.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include <Arduino.h>
#include <HalStorage.h>
#include <HalClock.h>
#include <I18n.h>
#include <Memory.h>
#include <ctime>
#include <cstdio>
namespace publicReady {
static bool freshPending=false;
void markFreshInstall(bool fresh){freshPending=fresh;}
bool takeFreshInstall(){const bool value=freshPending;freshPending=false;return value;}
}
namespace {
const char* loc(const char* th,const char* en){return I18N.getLanguage()==Language::TH?th:en;}
constexpr const char* reportPath="/.crosspoint/nongjob-health.txt";
const char* profileName(int i){
  const char* names[]={loc("อ่านหนังสือเท่านั้น","Pure Reader"),loc("ใช้งานประจำวัน","Everyday"),loc("หนังสือและไบเบิล","Bible Reader"),loc("เครื่องมือและเกม","Full (secular)")};
  return names[i];
}
}
void PublicReadyActivity::onEnter(){
  Activity::onEnter();prefs_=first_?publicReady::neutral():smartSleep::loadPreferences();requestUpdate();
}
void PublicReadyActivity::snapshot(){
  heap_=ESP.getFreeHeap();minHeap_=ESP.getMinFreeHeap();largest_=ESP.getMaxAllocHeap();
  sdBytes_=Storage.sdTotalBytes();settings_=Storage.exists("/.crosspoint/settings.json");
  time_t now=time(nullptr),rtc;if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
  tm t{};clock_=now>=1704067200&&localtime_r(&now,&t);
  personal::Lunar l;lunar_=clock_&&personal::loadLunar(t.tm_year+1900,t.tm_mon+1,t.tm_mday,l);
  photo_=Storage.exists("/sleep/personal.bmp");
  for(int i=1;i<static_cast<int>(personal::Pack::Count);++i)packStatus_[i]=personal::packStatus(static_cast<personal::Pack>(i));
}
bool PublicReadyActivity::exportReport(){
  // Deliberately no SSID/IP/MAC, serial, device ID, paths to books or private content.
  char buf[768];
  const int n=snprintf(buf,sizeof(buf),"Nongjob health schema=1\nfirmware=%s\nfreeHeap=%u\nminFreeHeap=%u\nlargestFreeBlock=%u\nsdCapacityBytes=%llu\nsettingsFile=%d\nclockValid=%d\nlunarToday=%d\nphotoFile=%d\nBibleIndex=%d\nTipitakaIndex=%d\nQuranIndex=%d\nTarotIndex=%d\nMindfulnessIndex=%d\nCustomIndex=%d\n",
    CROSSPOINT_VERSION,heap_,minHeap_,largest_,static_cast<unsigned long long>(sdBytes_),int(settings_),int(clock_),int(lunar_),int(photo_),
    packStatus_[1],packStatus_[2],packStatus_[3],packStatus_[4],packStatus_[5],packStatus_[6]);
  if(n<0||n>=int(sizeof(buf)))return false;
  const std::string tmp=std::string(reportPath)+".tmp";
  if(!Storage.ensureDirectoryExists("/.crosspoint")||!Storage.writeFile(tmp.c_str(),String(buf)))return false;
  if(!Storage.replaceFile(tmp.c_str(),reportPath)){Storage.remove(tmp.c_str());return false;}
  std::string verify;return Storage.readFileToString("HEALTH",reportPath,sizeof(buf),verify)&&verify==buf;
}
void PublicReadyActivity::complete(){
  RenderLock lock;
  // First-run Back is an explicit skip; save neutral preferences only for a
  // genuinely fresh SD. Existing users can leave without changing anything.
  if(first_&&!smartSleep::savePreferences(prefs_)){failed_=true;requestUpdate();return;}
  lock.unlock();finish();
}
void PublicReadyActivity::choose(){
  RenderLock lock;
  if(view_==View::Profile){
    auto next=prefs_;publicReady::applyProfile(next,static_cast<publicReady::Profile>(selected_));
    if(first_||smartSleep::savePreferences(next)){
      prefs_=next;failed_=false;
      if(!first_&&next.contentPack!=personal::Pack::Bible&&SETTINGS.sleepScreen==CrossPointSettings::DAILY_SCRIPTURE){
        SETTINGS.sleepScreen=CrossPointSettings::SMART_DASHBOARD;failed_=!SETTINGS.saveToFile();
      }
      view_=View::Menu;selected_=2;
    }
    else failed_=true;
    requestUpdate();return;
  }
  if(view_==View::Health){snapshot();exported_=exportReport();failed_=!exported_;requestUpdate();return;}
  if(view_==View::Help){view_=View::Menu;selected_=4;requestUpdate();return;}
  if(view_==View::Recovery){
    if(!armed_){armed_=true;requestUpdate();return;}
    auto next=publicReady::neutral();
    failed_=!smartSleep::savePreferences(next);
    if(!failed_){prefs_=next;if(SETTINGS.sleepScreen==CrossPointSettings::DAILY_SCRIPTURE){SETTINGS.sleepScreen=CrossPointSettings::SMART_DASHBOARD;failed_=!SETTINGS.saveToFile();}view_=View::Menu;selected_=5;first_=false;}
    armed_=false;requestUpdate();return;
  }
  switch(selected_){
    case 0:lock.unlock();if(auto a=makeUniqueNoThrow<LanguageSelectActivity>(renderer,mappedInput))startActivityForResult(std::move(a),nullptr);return;
    case 1:lock.unlock();if(auto a=makeUniqueNoThrow<TimezonePickerActivity>(renderer,mappedInput))startActivityForResult(std::move(a),nullptr);return;
    case 2:view_=View::Profile;selected_=1;break;
    case 3:view_=View::Health;exported_=false;failed_=false;snapshot();break;
    case 4:view_=View::Help;break;
    case 5:view_=View::Recovery;armed_=false;break;
    case 6:lock.unlock();complete();return;
  }
  requestUpdate();
}
void PublicReadyActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(view_==View::Menu){if(failed_&&first_){finish();return;}complete();return;}
    {RenderLock lock;selected_=view_==View::Profile?2:view_==View::Health?3:view_==View::Help?4:5;view_=View::Menu;armed_=false;failed_=false;}requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Confirm)){choose();return;}
  const int n=view_==View::Menu?7:view_==View::Profile?4:0;
  if(!n)return;
  int delta=0;if(mappedInput.wasReleased(B::NavPrevious))delta=-1;else if(mappedInput.wasReleased(B::NavNext))delta=1;
  if(delta){RenderLock lock;selected_=pocketCarousel::State::wrap(selected_+delta,n);requestUpdate();}
}
void PublicReadyActivity::renderHealth(){
  const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const auto& m=UITheme::getInstance().getMetrics();
  const int lh=renderer.getLineHeight(UI_10_FONT_ID),x=a.x+12,w=a.width-24;
  int y=a.y+m.topPadding+m.headerHeight+6;const int end=a.y+a.height-2*lh-9;
  auto line=[&](const char* s){if(y+lh<=end){renderer.drawText(UI_10_FONT_ID,x,y,renderer.truncatedText(UI_10_FONT_ID,s,w).c_str());y+=lh+4;}};
  char b[100];snprintf(b,sizeof(b),"Firmware: %s",CROSSPOINT_VERSION);line(b);
  snprintf(b,sizeof(b),"RAM free / min: %u / %u KB",heap_/1024,minHeap_/1024);line(b);
  snprintf(b,sizeof(b),"Largest block: %u KB",largest_/1024);line(b);
  snprintf(b,sizeof(b),"SD: %llu MB",static_cast<unsigned long long>(sdBytes_/1048576));line(b);
  line(settings_?loc("พบไฟล์การตั้งค่า","Settings file found"):loc("ไม่พบไฟล์การตั้งค่า","Settings file absent"));
  line(clock_?loc("เวลาพร้อมใช้งาน","Clock valid"):loc("โปรดตั้งเวลา","Set clock"));
  line(lunar_?loc("พบข้อมูลจันทรคติวันนี้","Lunar date found"):loc("ไม่มีข้อมูลจันทรคติวันนี้","Lunar data unavailable"));
  for(int i=1;i<static_cast<int>(personal::Pack::Count);++i){
    const auto p=static_cast<personal::Pack>(i);
    snprintf(b,sizeof(b),"%s: %s",personal::packName(p),packStatus_[i]>0?loc("พบสารบัญ","Index found"):loc("ไม่มี/เสีย","Absent/invalid"));line(b);
  }
  UITheme::drawCenteredWrappedText(renderer,Rect{x,end,w,2*lh+3},UI_10_FONT_ID,failed_?loc("บันทึกไม่สำเร็จ","Export failed"):exported_?"nongjob-health.txt":loc("OK บันทึกรายงานบน SD","OK export report to SD"),2);
}
void PublicReadyActivity::render(RenderLock&&){
  renderer.clearScreen();const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);const auto& m=UITheme::getInstance().getMetrics();
  const int x=a.x+12,w=a.width-24,lh=renderer.getLineHeight(UI_12_FONT_ID),sm=renderer.getLineHeight(UI_10_FONT_ID);
  int y=a.y+m.topPadding+m.headerHeight+8;const int end=a.y+a.height-2*sm-10;
  const char* title=view_==View::Health?loc("ตรวจสุขภาพเครื่อง","Device health"):view_==View::Profile?loc("รูปแบบการใช้งาน","Usage profile"):view_==View::Recovery?loc("กู้คืนการตั้งค่า","Recovery"):first_?"Welcome to Nongjob":loc("เริ่มต้นและช่วยเหลือ","Getting started & support");
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),title,nullptr,false);
  if(view_==View::Health)renderHealth();
  else if(view_==View::Help||view_==View::Recovery){
    const char* text=view_==View::Help?loc("ปุ่มข้าง: เปลี่ยนหน้า\nปุ่มหน้าซ้ายขวา: เลือกรายการ\nOK เปิดรายการ\nปุ่มข้างล่างค้าง: เลือกหน้า\nกด Back ค้าง ตั้งค่าด่วน\nกด OK ค้าง อ่านต่อ\nเพิ่มหนังสือลง SD Card\nสำรอง SD ก่อนอัปเดต","Side buttons: switch pages\nFront arrows: select\nOK: open\nHold lower side: page chooser\nHold Back: quick settings\nHold OK: resume reading\nCopy books to SD\nBack up SD before updating"):armed_?loc("กด OK อีกครั้งเพื่อคืนค่าเฉพาะ Personal Edition\nหนังสือและตำแหน่งอ่านจะไม่ถูกลบ\nBack ยกเลิก","Press OK again to reset Personal Edition preferences only. Books and reading positions are kept. Back cancels."):loc("คืนค่าหน้าหลักและหน้าพักจอเป็นแบบพื้นฐาน\nไม่ลบหนังสือหรือข้อมูลศาสนา\nOK ดำเนินการ","Reset personal home and sleep preferences only. No books or content are deleted. OK to continue.");
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,std::max(lh,end-y)},UI_12_FONT_ID,text,std::max(1,(end-y)/std::max(1,lh)));
  }else{
    const char* menu[]={loc("ภาษา","Language"),loc("เขตเวลา","Timezone"),loc("รูปแบบการใช้งาน","Usage profile"),loc("ตรวจสุขภาพเครื่อง","Device health"),loc("วิธีใช้งาน","Quick guide"),loc("กู้คืนการตั้งค่าส่วนตัว","Reset personal settings"),loc("เริ่มอ่าน / ออกจากเมนู","Start reading / Done")};
    const int n=view_==View::Profile?4:7;const auto rows=pocketCarousel::Rows::make(end-y,n,selected_,62,lh+10);
    for(int i=rows.first;i<rows.first+rows.count;++i,y+=rows.height){
      companionMenu::textRow(renderer,x,y,w,rows.height,i==selected_,view_==View::Profile?profileName(i):menu[i]);
    }
    UITheme::drawCenteredWrappedText(renderer,Rect{x,end+2,w,2*sm},UI_10_FONT_ID,failed_?loc("บันทึกไม่ได้ | OK ลองใหม่ / Back ออก","Save failed | OK retry / Back exit"):first_?loc("ตั้งค่าหรือกด Back เพื่อข้าม","Set up or press Back to skip"):loc("ไม่ลบไฟล์หนังสือ","Book files are preserved"),2);
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
