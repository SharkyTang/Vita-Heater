#!/usr/bin/env python3
"""Check actual settings handlers with simulated WebServer/Preferences only.
No ESP32, flash, network, credentials or physical movement is involved.
"""
from pathlib import Path
import subprocess
import tempfile
import re

root=Path(__file__).resolve().parents[1]
source=(root/'main.cpp').read_text()
automatic_mode=re.search(r"constexpr\s+bool\s+ALLOW_AUTOMATIC_PRESS\s*=\s*(true|false)\s*;",source)
assert automatic_mode and automatic_mode.group(1)=="true", "v11 settings test requires the real main.cpp to make automatic actuation available; boot mode must still remain Off."
def function(marker):
    start=source.index(marker);brace=source.index('{',start);depth=1;end=brace+1
    while depth:
        depth+=(source[end]=='{')-(source[end]=='}');end+=1
    return source[start:end]
prelude=r'''
#include "button_control.h"
#include "request_policy.h"
#include "temperature_rules.h"
#include <string>
#include <map>
#include <array>
#include <mutex>
#include <atomic>
#include <cstring>
#include <cstdio>
#include <cstdlib>
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
using String=std::string;
uint32_t clockMs=0;uint32_t millis(){return clockMs;}
constexpr int portMAX_DELAY=0;std::mutex mutex;auto gate=&mutex;
void xSemaphoreTake(std::mutex* m,int){m->lock();}void xSemaphoreGive(std::mutex* m){m->unlock();}
size_t strlcpy(char* to,const char* from,size_t size){size_t n=std::strlen(from);if(size){std::memcpy(to,from,n<size-1?n:size-1);to[n<size-1?n:size-1]=0;}return n;}
button::Controller controller;request_policy::Gate requests;
std::atomic<bool> motorReady{true},cloudLive{true};std::atomic<uint32_t> cloudEpoch{1};
char bootSession[17]="LOCAL",cloudSession[30]="CLOUD-1";
char activeId[65]{},activeSession[30]{},receiptId[65]{},receiptSession[30]{},receiptResult[24]="idle";
char cancelId[65]{},cancelSession[30]{};
bool activeCloud=false,calibrationSaving=false,calibrationEditing=false,temperatureSettingsSaving=false;
uint8_t receiptCompleted=0,receiptTotal=0,activeCompleted=0;uint32_t receiptRevision=0;
const bool ALLOW_AUTOMATIC_PRESS=@@ALLOW_AUTOMATIC_PRESS@@;
temperature_rules::Settings temperatureSettings;temperature_rules::Rule temperatureRule;
uint32_t temperatureSettingsRevision=1,temperatureRuntimeRevision=0,temperaturePreviewCount=0,temperatureSourceCounter=0;
uint8_t temperatureLastDecision=0;
struct FakeServer{std::map<std::string,std::string> args;String arg(const char* key){return args[key];}}server;
struct FakeSerial{template<class... Args>int printf(const char*,Args...){return 0;}}Serial;
int lastStatus=0;std::string lastId,lastResult;
void sendState(int status=200,const char* id=nullptr,const char* result=nullptr){lastStatus=status;lastId=id?id:"";lastResult=result?result:"";}
struct Flash{
 std::array<unsigned char,20> bytes{};bool present=false,failBegin=false,failWrite=false,failRead=false,corruptRead=false,shortRead=false,dropWrite=false;
 unsigned begins=0,reads=0,writes=0;void(*onWrite)()=nullptr;
}flash;
struct Preferences{
 bool begin(const char* ns,bool){CHECK(!strcmp(ns,"temperature13"));++flash.begins;return !flash.failBegin;}
 size_t getBytes(const char* key,void* out,size_t n){CHECK(!strcmp(key,"config")&&n==20);++flash.reads;
  if(!flash.present||flash.failRead)return 0;std::memcpy(out,flash.bytes.data(),n);
  if(flash.corruptRead)static_cast<unsigned char*>(out)[4]^=1;return flash.shortRead?n-1:n;}
 size_t putBytes(const char* key,const void* in,size_t n){CHECK(!strcmp(key,"config")&&n==20);++flash.writes;
  if(flash.onWrite)flash.onWrite();if(flash.failWrite)return 0;if(flash.dropWrite)return n;std::memcpy(flash.bytes.data(),in,n);flash.present=true;return n;}
 void end(){}
};
'''
functions='\n\n'.join(function(m) for m in ('void receipt(','const char* pressLocked(','const char* press(','bool number(','void loadTemperatureSettings(','void temperatureSettingsAction('))
tests=r'''
void configureArgs(const char* mode="preview"){
 server.args={{"alert_c10","180"},{"alert_minutes","10"},{"boost_c10","220"},{"boost_minutes","1"},{"press_count","3"},{"cooldown_minutes","60"},{"mode",mode}};
}
void reset(){
 controller=button::Controller();requests=request_policy::Gate();clockMs=0;CHECK(controller.saveCalibration(1000,1200));
 temperatureSettings=temperature_rules::Settings();temperatureRule=temperature_rules::Rule();
 temperatureSettingsSaving=calibrationSaving=calibrationEditing=false;motorReady=cloudLive=true;cloudEpoch=1;
 temperatureSettingsRevision=1;temperatureRuntimeRevision=temperaturePreviewCount=temperatureSourceCounter=temperatureLastDecision=0;
 flash=Flash();activeId[0]=activeSession[0]=receiptId[0]=cancelId[0]=cancelSession[0]=0;lastId=lastResult="";lastStatus=0;configureArgs();
}
void noActuator(){CHECK(!controller.busy()&&!controller.enabled()&&controller.totalCycles()==0&&!activeId[0]);}
void rejectDuringFlash(){
 CHECK(temperatureSettingsSaving);CHECK(!strcmp(press(bootSession,"during-flash",10000,false,0,3),"busy"));
 noActuator();
}
void seed(const temperature_rules::Settings& s){temperature_rules::Stored v{};CHECK(temperature_rules::encode(s,v));std::memcpy(flash.bytes.data(),&v,sizeof v);flash.present=true;}
int main(){
 reset();flash.onWrite=rejectDuringFlash;temperatureSettingsAction("save-1",10000);
 CHECK(lastStatus==200&&lastResult=="accepted"&&lastId=="save-1");CHECK(flash.writes==1&&flash.reads==1);
 CHECK(temperatureSettings.boostC10==220&&temperatureSettings.boostMinutes==1&&temperatureSettings.pressCount==3&&temperatureSettings.cooldownMinutes==60);
 CHECK(temperatureRule.mode()==temperature_rules::Preview&&!temperatureSettingsSaving);CHECK(temperatureSettingsRevision==2);noActuator();
 const unsigned savedWrites=flash.writes;temperatureSettingsAction("save-1",10000);
 CHECK(lastResult=="duplicate"&&flash.writes==savedWrites&&temperatureSettingsRevision==2);noActuator();
 // Reboot/load retains settings but always returns the mode to Off.
 temperatureSettings=temperature_rules::Settings();temperatureRule=temperature_rules::Rule();CHECK(temperatureRule.setMode(temperature_rules::On,0));
 loadTemperatureSettings();CHECK(temperatureSettings.boostC10==220&&temperatureSettings.pressCount==3);CHECK(temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();configureArgs("off");temperatureSettingsAction("off-save",10000);CHECK(lastResult=="accepted"&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();configureArgs("on");flash.onWrite=rejectDuringFlash;temperatureSettingsAction("save-on",10000);
 if(ALLOW_AUTOMATIC_PRESS){
  CHECK(lastResult=="accepted"&&lastStatus==200&&flash.writes==1&&flash.reads==1);
  CHECK(temperatureRule.mode()==temperature_rules::On&&temperatureSettingsRevision==2);
  CHECK(temperatureSettings.boostC10==220&&temperatureSettings.boostMinutes==1&&temperatureSettings.pressCount==3);
  CHECK(!temperatureRule.watchingLow()&&!temperatureRule.firedEpisode());noActuator();
  // Merely ticking the actuator, without a subsequent qualifying temperature
  // rule decision, cannot turn a saved On setting into immediate movement.
  for(clockMs=1;clockMs<=120000;clockMs+=1000)controller.tick(clockMs);
  noActuator();
  temperatureSettings=temperature_rules::Settings();temperatureRule=temperature_rules::Rule();
  CHECK(temperatureRule.setMode(temperature_rules::On,clockMs));loadTemperatureSettings();
  CHECK(temperatureSettings.boostC10==220&&temperatureSettings.pressCount==3&&temperatureSettings.cooldownMinutes==60);
  CHECK(temperatureRule.mode()==temperature_rules::Off);noActuator();
 }else{
  // Preserve the commissioning-build guard regression using the same actual
  // extracted handler compiled with the historical availability constant.
  CHECK(lastResult=="commissioning_required"&&lastStatus==409&&flash.writes==0);
  CHECK(temperatureRule.mode()==temperature_rules::Off);noActuator();
 }
 if(ALLOW_AUTOMATIC_PRESS){
  // Changing Preview to On cannot borrow the preceding low observations.
  reset();temperatureSettings=temperature_rules::Settings(180,10,220,1,3,60);
  CHECK(temperatureRule.configure(temperatureSettings));CHECK(temperatureRule.setMode(temperature_rules::Preview,0));
  for(clockMs=0;clockMs<=55000;clockMs+=5000)CHECK(temperatureRule.update({true,20.0f,clockMs,"ok"},clockMs)==temperature_rules::None);
  CHECK(temperatureRule.watchingLow());clockMs=55000;configureArgs("on");temperatureSettingsAction("enable-after-preview",clockMs+10000);
  CHECK(lastResult=="accepted"&&temperatureRule.mode()==temperature_rules::On&&!temperatureRule.watchingLow());noActuator();
  for(clockMs=55000;clockMs<115000;clockMs+=5000)CHECK(temperatureRule.update({true,20.0f,clockMs,"ok"},clockMs)==temperature_rules::None);
  CHECK(temperatureRule.update({true,20.0f,115000,"ok"},115000)==temperature_rules::Fire);noActuator();
  // Settings may be saved before calibration, but the shared real admission
  // gate still refuses automatic/manual starts; saving never creates PWM.
  reset();controller=button::Controller();calibrationEditing=true;configureArgs("on");temperatureSettingsAction("on-uncalibrated",10000);
  CHECK(lastResult=="accepted"&&temperatureRule.mode()==temperature_rules::On);noActuator();
  CHECK(!strcmp(press(bootSession,"uncalibrated-request",10000,false,0,3),"uncalibrated"));noActuator();
  // Off itself only changes future rule decisions. It does not move or cancel
  // an already-owned actuator; busy cancellation is a separate manual path.
  reset();configureArgs("on");temperatureSettingsAction("enable-before-off",10000);CHECK(lastResult=="accepted");
  configureArgs("off");temperatureSettingsAction("disable-saved",10000);
  CHECK(lastResult=="accepted"&&temperatureRule.mode()==temperature_rules::Off&&temperatureSettingsRevision==3);noActuator();
 }
 // Inclusive configuration bounds and every finite batch count are accepted
 // as settings only, including an On mode with the real v11 constant.
 for(unsigned edge=0;edge<2;++edge){
  reset();configureArgs(ALLOW_AUTOMATIC_PRESS?"on":"preview");
  server.args["alert_c10"]=server.args["boost_c10"]=edge?"300":"50";
  server.args["alert_minutes"]=server.args["boost_minutes"]=edge?"60":"1";
  server.args["cooldown_minutes"]=edge?"180":"30";server.args["press_count"]=edge?"4":"1";
  temperatureSettingsAction("valid-edge",10000);CHECK(lastResult=="accepted"&&lastStatus==200);
  CHECK(temperatureSettings.alertC10==(edge?300:50)&&temperatureSettings.boostMinutes==(edge?60:1));noActuator();
 }
 for(unsigned count=1;count<=4;++count){reset();configureArgs(ALLOW_AUTOMATIC_PRESS?"on":"preview");
  server.args["press_count"]=std::to_string(count);temperatureSettingsAction("finite-count",10000);
  CHECK(lastResult=="accepted"&&temperatureSettings.pressCount==count);noActuator();
 }
 // Numeric range, overflow, bad formats, missing values and unknown mode fail closed.
 const char* names[]={"alert_c10","alert_c10","alert_minutes","boost_c10","boost_minutes","press_count","press_count","cooldown_minutes"};
 const char* bad[]={"49","301","0","301","61","0","5","29"};
 for(unsigned i=0;i<8;++i){reset();server.args[names[i]]=bad[i];temperatureSettingsAction("bad-range",10000);CHECK(lastResult=="invalid_settings"&&flash.writes==0);noActuator();}
 const char* formats[]={"","+180","-180","180 "," 180","18.0","1e2","65536","4294967296","99999999999"};
 for(const char* value:formats){reset();server.args["alert_c10"]=value;temperatureSettingsAction("bad-format",10000);CHECK(lastResult=="invalid_settings"&&flash.writes==0);noActuator();}
 reset();server.args["mode"]="ON";temperatureSettingsAction("bad-mode",10000);CHECK(lastResult=="invalid_settings"&&flash.writes==0);noActuator();
 reset();temperatureSettingsAction("expired",0);CHECK(lastResult=="stale"&&flash.writes==0);noActuator();
 // Busy, cooling and both storage locks reject before any flash write.
 reset();CHECK(controller.start(0,2));temperatureSettingsAction("busy",10000);CHECK(lastResult=="busy"&&flash.writes==0);
 reset();CHECK(controller.start(0,1));for(clockMs=1;clockMs<=2500;++clockMs)controller.tick(clockMs);
 CHECK(controller.phase()==button::Completed&&controller.cooling(clockMs));temperatureSettingsAction("cooling",clockMs+10000);CHECK(lastResult=="busy"&&flash.writes==0);
 reset();calibrationSaving=true;temperatureSettingsAction("cal-lock",10000);CHECK(lastResult=="busy"&&flash.writes==0);noActuator();
 reset();temperatureSettingsSaving=true;temperatureSettingsAction("settings-lock",10000);CHECK(lastResult=="busy"&&flash.writes==0);noActuator();
 reset();CHECK(controller.beginCalibration());CHECK(controller.jog(1000,0));
 temperatureSettingsAction("calibrating",10000);CHECK(lastResult=="busy"&&flash.writes==0);
 CHECK(controller.phase()==button::Calibrating&&controller.enabled()&&controller.pulseUs()==1000);
 if(ALLOW_AUTOMATIC_PRESS){
  reset();configureArgs("on");temperatureSettingsAction("on-before-busy-off",10000);CHECK(lastResult=="accepted");
  CHECK(controller.start(0,2));const unsigned beforeOffWrites=flash.writes;configureArgs("off");
  temperatureSettingsAction("busy-off",10000);CHECK(lastResult=="busy"&&flash.writes==beforeOffWrites);
  CHECK(temperatureRule.mode()==temperature_rules::On&&controller.busy()&&controller.totalCycles()==2);
 }
 reset();controller.fault();temperatureSettingsAction("fault",10000);CHECK(lastResult=="fault"&&flash.writes==0);CHECK(!controller.enabled());
 // Every storage failure keeps the previous live configuration and mode.
 for(unsigned failure=0;failure<6;++failure){reset();seed(temperature_rules::Settings());
  flash.failBegin=failure==0;flash.failWrite=failure==1;flash.failRead=failure==2;flash.corruptRead=failure==3;flash.shortRead=failure==4;flash.dropWrite=failure==5;
  temperatureSettingsAction("flash-failure",10000);CHECK(lastResult=="storage_error"&&lastStatus==409);
  CHECK(temperatureSettings.boostC10==180&&temperatureSettings.pressCount==4);CHECK(temperatureRule.mode()==temperature_rules::Off);
  CHECK(!temperatureSettingsSaving&&temperatureSettingsRevision==1);noActuator();
 }
 if(ALLOW_AUTOMATIC_PRESS){
  for(unsigned failure=0;failure<6;++failure){reset();configureArgs("on");temperatureSettingsAction("seed-on",10000);CHECK(lastResult=="accepted");
   const unsigned previousRevision=temperatureSettingsRevision;const auto previous=temperatureSettings;
   configureArgs("off");server.args["boost_c10"]="190";
   flash.failBegin=failure==0;flash.failWrite=failure==1;flash.failRead=failure==2;flash.corruptRead=failure==3;flash.shortRead=failure==4;flash.dropWrite=failure==5;
   temperatureSettingsAction("failed-disable",10000);CHECK(lastResult=="storage_error"&&lastStatus==409);
   CHECK(temperatureRule.mode()==temperature_rules::On&&temperatureSettingsRevision==previousRevision);
   CHECK(temperatureSettings.boostC10==previous.boostC10&&temperatureSettings.pressCount==previous.pressCount);
   CHECK(!temperatureSettingsSaving);noActuator();
  }
 }
 // Missing, short or corrupt persistent records cannot turn on a rule at boot.
 reset();loadTemperatureSettings();CHECK(temperatureSettings.boostC10==180&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();seed(temperature_rules::Settings(190,12,230,2,2,90));flash.corruptRead=true;loadTemperatureSettings();
 CHECK(temperatureSettings.boostC10==180&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();seed(temperature_rules::Settings(190,12,230,2,2,90));flash.failRead=true;loadTemperatureSettings();
 CHECK(temperatureSettings.boostC10==180&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();seed(temperature_rules::Settings(190,12,230,2,2,90));flash.shortRead=true;loadTemperatureSettings();
 CHECK(temperatureSettings.boostC10==180&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 reset();seed(temperature_rules::Settings(190,12,230,2,2,90));loadTemperatureSettings();
 CHECK(temperatureSettings.boostC10==230&&temperatureSettings.pressCount==2&&temperatureRule.mode()==temperature_rules::Off);noActuator();
 std::printf("temperature settings flow: %u checks passed (automatic availability=%s); actual parse/save/readback/load handlers with simulated WebServer and 20-byte Preferences\n",checks,ALLOW_AUTOMATIC_PRESS?"true":"false");
}
'''
with tempfile.TemporaryDirectory(prefix='esp32-temperature-settings-flow-') as td:
    cpp=Path(td)/'settings_flow.cpp';binary=Path(td)/'settings_flow'
    for availability in (automatic_mode.group(1), 'false'):
        cpp.write_text(prelude.replace('@@ALLOW_AUTOMATIC_PRESS@@',availability)+'\n'+functions+'\n'+tests)
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Wno-misleading-indentation','-pthread','-I',str(root),str(cpp),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
