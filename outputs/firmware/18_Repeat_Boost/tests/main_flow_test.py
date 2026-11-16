#!/usr/bin/env python3
"""Host-check actual firmware request/motor functions, with simulated GPIO/clock.
This does not test FreeRTOS scheduling, Wi-Fi transport, or physical motion.
"""
from pathlib import Path
import subprocess
import tempfile
import re

root = Path(__file__).resolve().parents[1]
source = (root / 'main.cpp').read_text()
automatic_lock=re.search(r"constexpr\s+bool\s+ALLOW_AUTOMATIC_PRESS\s*=\s*true\s*;",source)
assert automatic_lock, "This test requires the real main.cpp automatic-actuation capability to be enabled."

def function(marker):
    start = source.index(marker)
    brace = source.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]

prelude = r'''
#include "button_control.h"
#include "request_policy.h"
#include "voice_command.h"
#include "temperature_rules.h"
#include "auto_resume.h"
#include <ctime>
#include <atomic>
#include <mutex>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
uint32_t clockMs=0; uint32_t millis(){return clockMs;}
uint32_t clockUTC=1800000000;
std::time_t timeStub(std::time_t* out){const std::time_t value=clockUTC+clockMs/1000;if(out)*out=value;return value;}
#define time timeStub
constexpr int portMAX_DELAY=0,OUTPUT=1,LOW=0,SERVO_PIN=25,V1=1,V8=8;
std::mutex mutex; auto gate=&mutex;
unsigned gateDepth=0;
void(*beforeLock)()=nullptr;void(*afterUnlock)()=nullptr;
void xSemaphoreTake(std::mutex* m,int){auto f=beforeLock;beforeLock=nullptr;if(f)f();m->lock();++gateDepth;}
void xSemaphoreGive(std::mutex* m){--gateDepth;m->unlock();auto f=afterUnlock;afterUnlock=nullptr;if(f)f();}
size_t strlcpy(char* to,const char* from,size_t size){size_t n=std::strlen(from);if(size){std::memcpy(to,from,n<size-1?n:size-1);to[n<size-1?n:size-1]=0;}return n;}
button::Controller controller;request_policy::Gate requests;
std::atomic<bool> pwm{false},motorReady{true},cloudLive{true};std::atomic<uint32_t> cloudEpoch{1};
char bootSession[17]="LOCAL",cloudSession[30]="CLOUD-1";
char activeId[65]{},activeSession[30]{},receiptId[65]{},receiptSession[30]{},receiptResult[24]="idle";
char cancelId[65]{},cancelSession[30]{};
bool activeCloud=false,calibrationSaving=false,calibrationEditing=false;
constexpr bool ALLOW_AUTOMATIC_PRESS=true;
temperature_rules::Settings temperatureSettings;temperature_rules::Rule temperatureRule;
bool temperatureSettingsSaving=false;
uint32_t temperatureSettingsRevision=1,temperatureRuntimeRevision=0,temperaturePreviewCount=0,temperatureSourceCounter=0;
uint8_t temperatureLastDecision=0;
temperature::Reading measured=temperature::invalid("starting");
auto_resume::CooldownGate automaticCooldown;
temperature_rules::Mode savedTemperatureMode=temperature_rules::Off;
enum ResumeState : uint8_t {Restored,LegacyOff,InvalidConfig,StorageError,Unsaved};
ResumeState resumeState=LegacyOff;
bool automaticPending=false,automaticJournalWriting=false;uint32_t automaticGeneration=1;
struct Flash {
 std::map<std::string,std::vector<unsigned char>> blobs;
 bool failBegin=false,failWrite=false,failRead=false,corrupt=false;
 unsigned writes=0,reads=0;void(*onWrite)()=nullptr;
}flash;
struct Preferences{
 bool begin(const char* ns,bool){CHECK(!strcmp(ns,"temperature13"));CHECK(gateDepth==0);return !flash.failBegin;}
 size_t getBytesLength(const char* key){CHECK(gateDepth==0);auto it=flash.blobs.find(key);return it==flash.blobs.end()?0:it->second.size();}
 size_t getBytes(const char* key,void* out,size_t n){CHECK(gateDepth==0);++flash.reads;auto it=flash.blobs.find(key);
  if(flash.failRead||it==flash.blobs.end()||it->second.size()>n)return 0;
  std::memcpy(out,it->second.data(),it->second.size());if(flash.corrupt&&it->second.size())static_cast<unsigned char*>(out)[0]^=1;return it->second.size();}
 size_t putBytes(const char* key,const void* value,size_t n){CHECK(gateDepth==0);++flash.writes;
  if(flash.failWrite)return 0;const auto* bytes=static_cast<const unsigned char*>(value);flash.blobs[key]=std::vector<unsigned char>(bytes,bytes+n);
  auto f=flash.onWrite;flash.onWrite=nullptr;if(f)f();return n;}
 void end(){}
};
uint32_t receiptRevision=0,pwmDutyReadback=0,pwmHzReadback=0;
uint8_t receiptCompleted=0,receiptTotal=0,activeCompleted=0;
bool failAttach=false,failWrite=false,failDetach=false;
unsigned attachments=0,detachments=0,writes=0; uint32_t duty=0;
bool ledcAttach(int,uint32_t hz,int bits){CHECK(hz==50&&bits==16);++attachments;return !failAttach;}
bool ledcWrite(int,uint32_t d){++writes;duty=d;return !failWrite;}
bool ledcDetach(int){++detachments;return !failDetach;}
uint32_t ledcRead(int){return duty;}uint32_t ledcReadFreq(int){return 50;}
void pinMode(int,int){}void digitalWrite(int,int){}
uint32_t esp_random(){static uint32_t r=0;return ++r;}
struct Cloud{std::vector<int> resets;void virtualWrite(int pin,int value){CHECK(value==0);resets.push_back(pin);}}Blynk;
struct Logger{
 std::vector<std::string> lines;
 template<class... Args>int printf(const char* format,Args... args){char line[256];int n=std::snprintf(line,sizeof line,format,args...);lines.push_back(line);return n;}
}Serial;
struct Param{const char* value;const char* asStr()const{return value;}};
#define BLYNK_WRITE(pin) void handler_##pin(const Param& param)
'''
functions = '\n\n'.join(function(m) for m in (
    'uint32_t automaticUTC(', 'const char* temperatureModeName(', 'const char* resumeStateName(', 'void invalidateAutomaticLocked(',
    'void receipt(', 'const char* actuatorRejectLocked(', 'const char* pressLocked(', 'const char* press(',
    'bool writeAutomaticJournal(', 'void temperatureTick(', 'void loadTemperatureSettings(', 'const char* cancelRequest(', 'bool disablePwm(', 'void motorStep(',
    'void manualCloudPress(', 'BLYNK_WRITE(V1)', 'BLYNK_WRITE(V8)', 'BLYNK_WRITE(V5)'))
tests = r'''
void advance(uint32_t until){for(;clockMs<=until;clockMs+=20)motorStep();}
void reset(){
 beforeLock=afterUnlock=nullptr;Serial.lines.clear();flash=Flash();clockUTC=1800000000;
 failAttach=failWrite=failDetach=false;disablePwm();controller=button::Controller();requests=request_policy::Gate();
 activeId[0]=receiptId[0]=cancelId[0]=0;receiptCompleted=receiptTotal=activeCompleted=0;clockMs=0;
 std::strcpy(receiptResult,"idle");
 motorReady=true;cloudLive=true;cloudEpoch=1;calibrationEditing=calibrationSaving=temperatureSettingsSaving=false;
 temperatureSettings=temperature_rules::Settings();temperatureRule=temperature_rules::Rule();
 temperatureSettingsRevision=1;temperatureRuntimeRevision=temperaturePreviewCount=temperatureSourceCounter=temperatureLastDecision=0;
 automaticPending=automaticJournalWriting=false;automaticGeneration=1;savedTemperatureMode=temperature_rules::Off;resumeState=Restored;
 measured=temperature::invalid("starting");
 auto_resume::Journal baseline{};CHECK(auto_resume::encodeJournal(clockUTC-1800,1800,baseline));
 const auto* raw=reinterpret_cast<const unsigned char*>(&baseline);flash.blobs["journal"]=std::vector<unsigned char>(raw,raw+sizeof baseline);
 automaticCooldown.begin(0,clockUTC,1800,&baseline);
 CHECK(controller.saveCalibration(1000,1200));motorStep();
}
void reach(button::Phase wanted){
 for(unsigned i=0;i<50000&&controller.phase()!=wanted;++i){++clockMs;motorStep();}
 CHECK(controller.phase()==wanted);
}
void feedTemp(const temperature::Reading& reading,uint32_t now){measured=reading;temperatureTick(reading,now);}
void armAutomatic(uint8_t count){
 temperatureSettings=temperature_rules::Settings(180,10,220,1,count,30);
 CHECK(temperatureRule.configure(temperatureSettings));CHECK(temperatureRule.setMode(temperature_rules::On,clockMs));
}
void observeUntil(uint32_t until){
 for(;clockMs<=until;clockMs+=5000)feedTemp({true,20.0f,clockMs,"ok"},clockMs);
}
void closeAfterAtomicAdmission(){
 CHECK(automaticPending&&automaticJournalWriting&&!controller.busy()&&!pwm.load());
 {std::lock_guard<std::mutex> lock(mutex);invalidateAutomaticLocked();CHECK(temperatureRule.setMode(temperature_rules::Off,clockMs));}
 CHECK(!strcmp(cancelRequest(cloudSession,"close-cancel",clockMs+10000,1),"idle"));
 CHECK(controller.phase()==button::Idle&&!pwm.load());
}
void ageSampleWhileWaiting(){clockMs+=31001;}
unsigned flashScenario=0;
void duringJournal(){
 CHECK(gateDepth==0&&automaticPending&&automaticJournalWriting&&!controller.busy()&&!pwm.load());
 if(flashScenario==0){
  CHECK(!strcmp(cancelRequest(cloudSession,"journal-cancel",clockMs+10000,1),"accepted"));
  CHECK(!strcmp(receiptResult,"accepted")&&!strcmp(cancelId,"journal-cancel"));
  motorStep();CHECK(cancelId[0]&&!strcmp(receiptResult,"accepted"));
 }else if(flashScenario==1){std::lock_guard<std::mutex> lock(mutex);invalidateAutomaticLocked();CHECK(temperatureRule.setMode(temperature_rules::Off,clockMs));}
 else if(flashScenario==2)measured={true,24.0f,clockMs,"ok"};
 else if(flashScenario==3)measured=temperature::invalid("missing");
 else if(flashScenario==4){std::lock_guard<std::mutex> lock(mutex);++temperatureSettingsRevision;invalidateAutomaticLocked();}
 else if(flashScenario==5){std::lock_guard<std::mutex> lock(mutex);calibrationEditing=true;invalidateAutomaticLocked();}
 else if(flashScenario==6)clockUTC-=10;
 else if(flashScenario==7)clockUTC+=60;
 else if(flashScenario==8)clockMs+=10001;
 else if(flashScenario==9){CHECK(!strcmp(press(bootSession,"during-journal",clockMs+10000,false,0,1),"busy"));CHECK(!controller.busy());}
 else if(flashScenario==10)measured={true,20.0f,clockMs-1000,"ok"};
}
void storeResumeConfig(temperature_rules::Mode mode){
 auto_resume::Config c{};CHECK(auto_resume::encodeConfig(temperatureSettings,mode,c));
 const auto* bytes=reinterpret_cast<const unsigned char*>(&c);flash.blobs["config2"]=std::vector<unsigned char>(bytes,bytes+sizeof c);
}

int main(){
 reset();
 CHECK(!strcmp(press(bootSession,"local-4",10000,false,0,4),"accepted"));
 CHECK(receiptTotal==4&&receiptCompleted==0);
 CHECK(!strcmp(press(bootSession,"local-4",10000,false,0,4),"duplicate"));
 CHECK(!strcmp(receiptResult,"accepted")&&receiptTotal==4);
 bool intervalSeen=false;uint8_t prior=0;unsigned held=0;button::Phase prev=button::Idle;
 for(clockMs=0;clockMs<21000;clockMs+=20){
  motorStep();
  if(controller.phase()==button::Holding&&prev!=button::Holding)++held;
  prev=controller.phase();
  if(controller.completedCycles()!=prior){
   prior=controller.completedCycles();CHECK(receiptCompleted==prior&&receiptTotal==4);
   CHECK(!strcmp(receiptId,"local-4"));
   CHECK(!strcmp(receiptResult,prior==4?"completed":"accepted"));
  }
  if(controller.phase()==button::Intermission&&!intervalSeen){
   intervalSeen=true;CHECK(!pwm.load()&&controller.busy());
   CHECK(!strcmp(press(cloudSession,"competing",clockMs+10000,true,1,1),"busy"));
   CHECK(!strcmp(receiptId,"competing")&&receiptCompleted==0&&receiptTotal==1);
   CHECK(!strcmp(press(bootSession,"local-4",10000,false,0,4),"duplicate"));
   CHECK(!strcmp(receiptId,"local-4")&&receiptCompleted==1&&receiptTotal==4);
  }
 }
 CHECK(intervalSeen&&held==4&&controller.phase()==button::Completed);
 CHECK(controller.completedCycles()==4&&!pwm.load()&&!activeId[0]);
 CHECK(!strcmp(receiptId,"local-4")&&receiptCompleted==4&&receiptTotal==4);
 // Accepted batch outlives its admission envelope; no expiry-driven abort.
 CHECK(clockMs>10000);
 // V1 remains one cycle; V8 is exactly four. Invalid values never reset or act.
 reset();unsigned before=Blynk.resets.size();handler_V8({"0"});handler_V8({"4"});
 CHECK(Blynk.resets.size()==before&&!controller.busy());
 handler_V8({"1"});CHECK(controller.totalCycles()==4&&controller.busy());
 CHECK(Blynk.resets.back()==V8&&!strncmp(activeId,"v8-",3));
 advance(4000);CHECK(controller.phase()==button::Intermission&&receiptCompleted==1);
 CHECK(controller.cancel(clockMs));motorStep();
 CHECK(!strcmp(receiptResult,"cancelled")&&receiptCompleted==1&&receiptTotal==4);
 advance(20000);CHECK(!controller.busy()&&!pwm.load()&&controller.completedCycles()==1);
 reset();handler_V1({"1"});CHECK(controller.totalCycles()==1&&Blynk.resets.back()==V1);
 advance(5000);CHECK(!strcmp(receiptResult,"completed")&&receiptCompleted==1&&receiptTotal==1);
 // Failed GPIO attach cannot yield completed or start a later cycle.
 reset();failAttach=true;handler_V8({"1"});motorStep();
 CHECK(controller.phase()==button::Fault&&!pwm.load());
 CHECK(!strcmp(receiptResult,"fault")&&receiptCompleted==0&&receiptTotal==4);
 failAttach=false;advance(20000);CHECK(controller.phase()==button::Fault&&controller.completedCycles()==0);
 // Reject uncalibrated/editing/fault/old-session sources without movement.
 reset();calibrationEditing=true;handler_V8({"1"});CHECK(!strcmp(receiptResult,"uncalibrated")&&!controller.busy());
 reset();CHECK(!strcmp(press("old","stale-4",10000,true,0,4),"stale")&&!controller.busy());
 CHECK(!strcmp(press(bootSession,"bad-count",10000,false,0,5),"invalid")&&!controller.busy());
 // v9: actual V5 parser/admission handler, fixed UTC and real controller/motorStep.
 const char* legacy="CLOUD-1|legacy-1800000010|1800000010";
 const char* four="CLOUD-1|batch-1800000010|1800000010|warmest";
 const char* stop="CLOUD-1|cancel-1800000010|1800000010|cancel";
 reset();handler_V5({legacy});CHECK(controller.busy()&&controller.totalCycles()==1);
 CHECK(!strcmp(activeId,"legacy-1800000010")&&!strcmp(activeSession,"CLOUD-1"));
 CHECK(!strcmp(receiptResult,"accepted")&&receiptTotal==1);
 handler_V5({legacy});CHECK(!strcmp(receiptResult,"accepted")&&controller.completedCycles()==0);
 advance(3000);CHECK(!strcmp(receiptResult,"completed")&&receiptCompleted==1&&receiptTotal==1);
 const unsigned afterLegacy=attachments;handler_V5({legacy});
 CHECK(!strcmp(receiptResult,"completed")&&!controller.busy()&&attachments==afterLegacy);
 // New press syntax is one cycle too; old session and malformed identity do nothing.
 reset();handler_V5({"CLOUD-1|press-1800000010|1800000010|press"});CHECK(controller.totalCycles()==1);
 reset();handler_V5({"OLD-1|old-1800000010|1800000010|warmest"});CHECK(!strcmp(receiptResult,"stale")&&!controller.busy());
 reset();handler_V5({"CLOUD-1|stale-1800000000|1800000000|warmest"});CHECK(!strcmp(receiptResult,"stale")&&!controller.busy());
 handler_V5({"CLOUD-1|future-1800000016|1800000016|warmest"});CHECK(!strcmp(receiptResult,"stale")&&!controller.busy());
 const uint32_t rejectedRevision=receiptRevision;
 handler_V5({"CLOUD-1|unknown-1800000010|1800000010|enable"});
 handler_V5({"CLOUD-1|bound-1800000010|1800000011|warmest"});
 handler_V5({"CLOUD-1|extra-1800000010|1800000010|warmest|cancel"});
 CHECK(receiptRevision==rejectedRevision&&!controller.busy());
 // Full Siri batch, duplicate ID, later busy source and cloud loss do not queue/restart.
 reset();handler_V5({four});CHECK(controller.totalCycles()==4&&!strcmp(receiptResult,"accepted"));
 handler_V5({four});CHECK(!strcmp(receiptResult,"accepted"));
 reach(button::Intermission);CHECK(controller.completedCycles()==1&&!pwm.load());
 handler_V5({legacy});CHECK(!strcmp(receiptResult,"busy")&&controller.totalCycles()==4);
 handler_V5({four});CHECK(!strcmp(receiptId,"batch-1800000010")&&receiptCompleted==1&&receiptTotal==4);
 cloudLive=false;advance(20000);
 CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 CHECK(!strcmp(receiptResult,"completed")&&!strcmp(receiptId,"batch-1800000010"));
 CHECK(receiptCompleted==4&&receiptTotal==4&&!activeId[0]);
 // Intermission cancel has a separate ID. Acceptance is not the terminal acknowledgement.
 reset();handler_V5({four});reach(button::Intermission);CHECK(controller.completedCycles()==1);
 handler_V5({stop});CHECK(!strcmp(receiptId,"cancel-1800000010")&&!strcmp(receiptSession,"CLOUD-1"));
 CHECK(!strcmp(receiptResult,"accepted")&&cancelId[0]&&!pwm.load());
 motorStep();CHECK(!strcmp(receiptResult,"cancelled")&&!strcmp(receiptId,"cancel-1800000010"));
 CHECK(receiptCompleted==1&&receiptTotal==4&&!cancelId[0]&&!activeId[0]);
 advance(20000);CHECK(controller.phase()==button::Cancelled&&controller.completedCycles()==1&&!pwm.load());
 // Holding cancel remains accepted until RETURN + SETTLE, despite another cancellation.
 reset();handler_V5({four});reach(button::Holding);CHECK(pwm.load());
 handler_V5({stop});CHECK(controller.phase()==button::Returning&&pwm.load());
 CHECK(!strcmp(receiptResult,"accepted")&&!strcmp(receiptId,"cancel-1800000010")&&cancelId[0]);
 handler_V5({stop});CHECK(!strcmp(receiptResult,"accepted")&&!strcmp(receiptId,"cancel-1800000010"));
 handler_V5({"CLOUD-1|cancel2-1800000010|1800000010|cancel"});
 CHECK(!strcmp(receiptResult,"busy")&&!strcmp(cancelId,"cancel-1800000010"));
 handler_V5({stop});CHECK(!strcmp(receiptResult,"duplicate")&&!strcmp(receiptId,"cancel-1800000010"));
 CHECK(receiptCompleted==0&&receiptTotal==4);
 ++clockMs;motorStep();CHECK(controller.phase()==button::Returning&&pwm.load());
 CHECK(strcmp(receiptResult,"cancelled")!=0&&cancelId[0]);
 reach(button::Settling);CHECK(pwm.load()&&cancelId[0]&&strcmp(receiptResult,"cancelled")!=0);
 reach(button::Cancelled);CHECK(!pwm.load()&&!cancelId[0]&&!activeId[0]);
 CHECK(!strcmp(receiptResult,"cancelled")&&!strcmp(receiptId,"cancel-1800000010"));
 CHECK(receiptCompleted==0&&receiptTotal==4);
 const unsigned cancelDoneAttachments=attachments;handler_V5({stop});
 CHECK(!strcmp(receiptResult,"cancelled")&&attachments==cancelDoneAttachments);
 advance(20000);CHECK(controller.phase()==button::Cancelled&&controller.completedCycles()==0);
 // Cancelling when idle is immediately idle and never schedules PWM.
 reset();const unsigned idleAttachments=attachments;handler_V5({stop});
 CHECK(!strcmp(receiptResult,"idle")&&!cancelId[0]&&!controller.busy());
 motorStep();CHECK(!pwm.load()&&attachments==idleAttachments);
 // Fault at cancellation admission is reported immediately with that request ID.
 reset();controller.fault();handler_V5({stop});
 CHECK(!strcmp(receiptResult,"fault")&&!strcmp(receiptId,"cancel-1800000010")&&!cancelId[0]);
 CHECK(!pwm.load()&&controller.phase()==button::Fault);
 // A PWM write fault DURING the return turns the pending cancellation into fault,
 // never cancelled/completed, and no future tick resumes remaining cycles.
 reset();handler_V5({four});reach(button::Holding);handler_V5({stop});
 CHECK(cancelId[0]&&!strcmp(receiptResult,"accepted"));failWrite=true;
 clockMs+=20;motorStep();CHECK(controller.phase()==button::Fault&&!pwm.load());
 CHECK(!strcmp(receiptResult,"fault")&&!strcmp(receiptId,"cancel-1800000010"));
 CHECK(!cancelId[0]&&!activeId[0]&&receiptCompleted==0&&receiptTotal==4);
 failWrite=false;advance(20000);CHECK(controller.phase()==button::Fault&&!pwm.load());
 // Old/disconnected sessions cannot cancel an active, current-boot batch.
 reset();handler_V5({four});reach(button::Holding);
 handler_V5({"OLD-1|cancel-1800000010|1800000010|cancel"});
 CHECK(!strcmp(receiptResult,"stale")&&controller.phase()==button::Holding&&!cancelId[0]);
 cloudLive=false;handler_V5({stop});CHECK(!strcmp(receiptResult,"stale")&&!cancelId[0]);
 advance(20000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 // Off never acts; Preview can record repeated plans under sustained low
 // temperature, with the same ten-minute-plus-full-low-time spacing.
 for(auto mode:{temperature_rules::Off,temperature_rules::Preview}){
  reset();temperatureSettings=temperature_rules::Settings(180,10,220,1,3,10);
  CHECK(temperatureRule.configure(temperatureSettings));CHECK(temperatureRule.setMode(mode,0));
  const unsigned noAttach=attachments,noWrites=writes;const uint32_t noReceipts=receiptRevision;
  for(clockMs=0;clockMs<=1380000;clockMs+=5000){feedTemp({true,20.0f,clockMs,"ok"},clockMs);motorStep();}
  CHECK(attachments==noAttach&&writes==noWrites&&!pwm.load()&&!controller.busy());
  CHECK(controller.totalCycles()==0&&!activeId[0]&&receiptRevision==noReceipts&&temperatureSourceCounter==0);
  CHECK(temperaturePreviewCount==(mode==temperature_rules::Preview?3U:0U));
  feedTemp({true,23.0f,clockMs,"ok"},clockMs);CHECK(!temperatureRule.watchingLow()&&!controller.busy());
 }
 // On uses exactly the configured 1..4 cycles and one request ID per batch.
 for(uint8_t count=1;count<=4;++count){
  reset();armAutomatic(count);observeUntil(55000);CHECK(!controller.busy()&&temperatureSourceCounter==0);
  clockMs=60000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(controller.phase()==button::Preparing&&controller.totalCycles()==count&&controller.completedCycles()==0);
  CHECK(temperatureLastDecision==2&&temperatureRule.firedEpisode()&&temperatureSourceCounter==1);
  CHECK(Serial.lines.size()==1&&Serial.lines.back().find("AUTO_TRIGGER result=accepted")!=std::string::npos);
  CHECK(Serial.lines.back().find("cycles="+std::to_string(count))!=std::string::npos);
  CHECK(!strncmp(activeId,"auto-LOCAL-1-",13));motorStep();advance(80000);
  CHECK(controller.phase()==button::Completed&&controller.completedCycles()==count&&!pwm.load());
  CHECK(!strcmp(receiptResult,"completed")&&receiptCompleted==count&&receiptTotal==count);
  const unsigned completedAttachments=attachments;clockMs=85000;observeUntil(1855000);
  CHECK(temperatureSourceCounter==1&&attachments==completedAttachments&&!controller.busy());
 }
 // A rejected attempt is never queued or retried immediately. After its full
 // interval, fresh sustained low temperature may qualify a different request.
 for(unsigned conflict=0;conflict<8;++conflict){
  reset();armAutomatic(4);observeUntil(55000);clockMs=59000;
  if(conflict==0)CHECK(!strcmp(press(bootSession,"manual-conflict",clockMs+10000,false,0,1),"accepted"));
  if(conflict==1)controller.fault();
  if(conflict==2)CHECK(controller.beginCalibration());
  if(conflict==3)calibrationEditing=true;
  if(conflict==4)calibrationSaving=true;
  if(conflict==5)temperatureSettingsSaving=true;
  if(conflict==6)strcpy(cancelId,"pending-cancel");
  if(conflict==7)motorReady=false;
  const uint8_t beforeTotal=controller.totalCycles();
  clockMs=60000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(temperatureLastDecision==3&&temperatureRule.firedEpisode()&&temperatureSourceCounter==1);
  CHECK(controller.totalCycles()==beforeTotal);
  if(conflict==0){CHECK(!strcmp(activeId,"manual-conflict"));motorStep();advance(80000);}
  else CHECK(!controller.busy()&&!pwm.load());
  // Remove every temporary rejection without resetting the rule or warming up.
  calibrationEditing=calibrationSaving=temperatureSettingsSaving=false;cancelId[0]=0;motorReady=true;
  if(conflict==1||conflict==2){controller=button::Controller();CHECK(controller.saveCalibration(1000,1200));}
  const unsigned afterConflict=attachments;clockMs=85000;observeUntil(1855000);
  CHECK(temperatureSourceCounter==1&&attachments==afterConflict&&!controller.busy());
  clockMs=1860000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
  observeUntil(1915000);CHECK(temperatureSourceCounter==1&&attachments==afterConflict);
  clockMs=1919999;feedTemp({true,20.0f,clockMs,"ok"},clockMs);CHECK(temperatureSourceCounter==1);
  clockMs=1920000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(temperatureSourceCounter==2&&controller.busy()&&controller.totalCycles()==4);
  CHECK(!strncmp(activeId,"auto-LOCAL-2-",13));motorStep();advance(1940000);
  CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 }
 // Invalid/stale samples break qualification, and do not shorten the attempt
 // interval. Fresh low samples after that interval must qualify from zero.
 reset();armAutomatic(4);observeUntil(55000);clockMs=60000;
 feedTemp(temperature::invalid("crc"),clockMs);CHECK(!temperatureRule.watchingLow()&&temperatureSourceCounter==0);
 feedTemp({true,20.0f,0,"ok"},clockMs);CHECK(temperatureSourceCounter==0&&!controller.busy());
 for(clockMs=65000;clockMs<=120000;clockMs+=5000)feedTemp({true,20.0f,clockMs,"ok"},clockMs);
 CHECK(!controller.busy());clockMs=125000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
 CHECK(controller.busy()&&temperatureSourceCounter==1);motorStep();advance(145000);
 feedTemp(temperature::invalid("missing"),clockMs);CHECK(temperatureRule.firedEpisode());
 clockMs=150000;observeUntil(1920000);CHECK(temperatureSourceCounter==1&&!temperatureRule.watchingLow());
 clockMs=1925000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
 observeUntil(1980000);CHECK(temperatureSourceCounter==1);
 clockMs=1985000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);CHECK(temperatureSourceCounter==2&&controller.busy());
 motorStep();advance(2005000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 // Three actual software-admitted batches at the saved 19C/1min/4-cycle rule.
 // Every reading stays 18.875C: neither 19C nor the former 20C rearm threshold
 // is reached. Each 10-minute interval is followed by a FULL new low minute.
 reset();temperatureSettings=temperature_rules::Settings(185,1,190,1,4,10);
 CHECK(temperatureRule.configure(temperatureSettings));CHECK(temperatureRule.setMode(temperature_rules::On,0));
 std::vector<std::string> batchIds;
 for(unsigned batch=1;batch<=3;++batch){
  const uint32_t lowStart=(batch-1)*660000UL,fireAt=lowStart+60000UL;
  if(batch>1){
   clockMs=fireAt-660000UL+25000UL;
   for(;clockMs<lowStart;clockMs+=5000){feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(!temperatureRule.watchingLow());}
   CHECK(temperatureSourceCounter==batch-1&&!controller.busy()&&!pwm.load());
  }
  clockMs=lowStart;feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
  for(clockMs=lowStart+5000;clockMs<fireAt;clockMs+=5000)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
  CHECK(temperatureSourceCounter==batch-1&&!controller.busy());
  clockMs=fireAt-1;feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(temperatureSourceCounter==batch-1);
  clockMs=fireAt;feedTemp({true,18.875f,clockMs,"ok"},clockMs);
  CHECK(temperatureSourceCounter==batch&&controller.busy()&&controller.totalCycles()==4&&flash.writes==batch);
  CHECK(!automaticPending&&!automaticJournalWriting);const std::string id=activeId;
  for(const auto& earlier:batchIds)CHECK(earlier!=id);batchIds.push_back(id);
  for(unsigned duplicate=0;duplicate<4;++duplicate)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
  CHECK(temperatureSourceCounter==batch&&flash.writes==batch&&id==activeId);
  motorStep();advance(fireAt+20000);
  CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load()&&!activeId[0]);
  CHECK(id==receiptId&&!strcmp(receiptResult,"completed")&&receiptCompleted==4&&receiptTotal==4);
 }
 CHECK(batchIds.size()==3&&Serial.lines.size()==3);
 const unsigned afterRepeated=attachments;const uint32_t offAt=clockMs;
 CHECK(temperatureRule.setMode(temperature_rules::Off,offAt));
 for(;clockMs<offAt+1500000UL;clockMs+=5000)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(temperatureSourceCounter==3&&attachments==afterRepeated&&!controller.busy()&&!pwm.load());
 // Closing before qualification leaves no latent intent to be executed after the close.
 reset();armAutomatic(4);observeUntil(55000);clockMs=60000;
 {std::lock_guard<std::mutex> lock(mutex);CHECK(temperatureRule.setMode(temperature_rules::Off,clockMs));}
 feedTemp({true,20.0f,clockMs,"ok"},clockMs);observeUntil(180000);
 CHECK(temperatureSourceCounter==0&&!controller.busy()&&!activeId[0]);
 // Deterministic former race: on the first gate release, a mode-close/cancel
 // MUST see an already-admitted action, not a deferred Fire to start afterwards.
 reset();armAutomatic(4);observeUntil(55000);clockMs=60000;afterUnlock=closeAfterAtomicAdmission;
 feedTemp({true,20.0f,clockMs,"ok"},clockMs);
 CHECK(temperatureRule.mode()==temperature_rules::Off&&controller.phase()==button::Idle);
 CHECK(!controller.busy()&&!pwm.load()&&!activeId[0]&&!cancelId[0]);
 CHECK(temperatureSourceCounter==1&&controller.completedCycles()==0);
 observeUntil(200000);CHECK(!controller.busy()&&temperatureSourceCounter==1);
 // A gate wait making the reading stale must not use the caller's earlier now.
 reset();armAutomatic(4);observeUntil(55000);clockMs=60000;beforeLock=ageSampleWhileWaiting;
 feedTemp({true,20.0f,60000,"ok"},60000);
 CHECK(clockMs==91001&&!temperatureRule.watchingLow()&&temperatureSourceCounter==0&&!controller.busy());
 // User's requested live profile is configuration, never a changed boot default:
 // strictly below 19C for five uninterrupted minutes, then exactly four cycles.
 reset();temperatureSettings=temperature_rules::Settings(180,10,190,5,4,30);
 CHECK(temperatureRule.configure(temperatureSettings));CHECK(temperatureRule.setMode(temperature_rules::On,0));
 const unsigned beforeFiveMinutes=attachments;
 for(clockMs=0;clockMs<=295000;clockMs+=5000)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(!controller.busy()&&temperatureSourceCounter==0&&attachments==beforeFiveMinutes);
 clockMs=299999;feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(!controller.busy());
 clockMs=300000;feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(controller.totalCycles()==4&&controller.busy()&&temperatureSourceCounter==1);
 motorStep();advance(320000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 CHECK(Serial.lines.size()==1&&Serial.lines[0].find("cycles=4")!=std::string::npos);
 // v12: no journal/storage success means no software actuator admission.
 for(unsigned failure=0;failure<4;++failure){
  reset();armAutomatic(4);observeUntil(55000);flash.failBegin=failure==0;flash.failWrite=failure==1;flash.failRead=failure==2;flash.corrupt=failure==3;
  const unsigned oldAttach=attachments,oldWrites=writes;clockMs=60000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(temperatureLastDecision==3&&resumeState==StorageError&&!controller.busy()&&!automaticJournalWriting);
  CHECK(!strcmp(receiptResult,"storage_error")&&attachments==oldAttach&&writes==oldWrites);
  flash.failBegin=flash.failWrite=flash.failRead=flash.corrupt=false;clockMs=65000;observeUntil(1855000);
  CHECK(temperatureSourceCounter==1&&!controller.busy());
  clockMs=1860000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
  observeUntil(1915000);CHECK(temperatureSourceCounter==1&&!controller.busy());
  clockMs=1920000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(temperatureSourceCounter==2&&controller.busy()&&!strncmp(activeId,"auto-LOCAL-2-",13));
  motorStep();advance(1940000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 }
 // The real journal writer runs without gate; the real post-commit admission
 // must recheck every mutable authorization, not just the original Fire flag.
 for(flashScenario=0;flashScenario<=10;++flashScenario){
  reset();armAutomatic(4);observeUntil(55000);flash.onWrite=duringJournal;
  const unsigned oldAttach=attachments,oldWrites=writes;clockMs=60000;feedTemp({true,20.0f,clockMs,"ok"},clockMs);
  CHECK(!controller.busy()&&!pwm.load()&&!activeId[0]&&!automaticPending&&!automaticJournalWriting);
  CHECK(temperatureLastDecision==3&&attachments==oldAttach&&writes==oldWrites&&flash.writes==1);
  CHECK(automaticCooldown.remainingSeconds(clockMs,automaticUTC())>=1799);
  if(flashScenario==0){CHECK(!strcmp(receiptId,"journal-cancel")&&!strcmp(receiptResult,"cancelled")&&!cancelId[0]);CHECK(receiptCompleted==0&&receiptTotal==4);}
  else CHECK(!strcmp(receiptResult,"cancelled"));
 }
 // Boot restores the saved mode, never a prior batch or partial low timer.
 for(auto mode:{temperature_rules::Off,temperature_rules::Preview,temperature_rules::On}){
  reset();temperatureSettings=temperature_rules::Settings(180,10,190,5,4,30);storeResumeConfig(mode);
  temperatureRule=temperature_rules::Rule();loadTemperatureSettings();
  CHECK(temperatureRule.mode()==mode&&savedTemperatureMode==mode&&resumeState==Restored);
  CHECK(!temperatureRule.watchingLow()&&!controller.busy()&&!pwm.load()&&controller.totalCycles()==0);
 }
 // Migration/config absence may never create an On authorization or bypass the
 // initial ten-minute boot protection. Explicit config2 On is needed for restoration.
 reset();temperatureSettings=temperature_rules::Settings(180,10,190,5,4,30);storeResumeConfig(temperature_rules::On);
 flash.blobs.erase("journal");loadTemperatureSettings();CHECK(temperatureRule.mode()==temperature_rules::On);
 CHECK(automaticCooldown.remainingSeconds(0,automaticUTC())==600);
 for(clockMs=0;clockMs<600000;clockMs+=5000)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(!controller.busy()&&!temperatureRule.watchingLow()&&temperatureSourceCounter==0);
 clockMs=600000;feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
 for(clockMs=605000;clockMs<900000;clockMs+=5000)feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(!controller.busy()&&temperatureSourceCounter==0);clockMs=899999;feedTemp({true,18.875f,clockMs,"ok"},clockMs);CHECK(!controller.busy());
 clockMs=900000;feedTemp({true,18.875f,clockMs,"ok"},clockMs);
 CHECK(controller.phase()==button::Preparing&&controller.totalCycles()==4&&flash.writes==1);
 // Capture storage immediately after admission, simulating power loss before
 // any PWM/cycle. Reboot may restore On, but must retain remaining cooldown.
 const auto persisted=flash.blobs;const uint32_t restartUTC=clockUTC+clockMs/1000+20;
 reset();flash.blobs=persisted;clockUTC=restartUTC;loadTemperatureSettings();
 CHECK(temperatureRule.mode()==temperature_rules::On&&!controller.busy()&&!pwm.load());
 CHECK(controller.totalCycles()==0&&controller.completedCycles()==0&&!activeId[0]);
 CHECK(automaticCooldown.remainingSeconds(0,automaticUTC())==1780);
 observeUntil(60000);CHECK(!controller.busy()&&!temperatureRule.watchingLow()&&temperatureSourceCounter==0);
 // v14: an explicitly saved ten-minute rule uses an older thirty-minute
 // journal's timestamp, not its old duration, then starts a FULL new low period.
 reset();temperatureSettings=temperature_rules::Settings(185,10,190,1,4,10);storeResumeConfig(temperature_rules::On);
 auto_resume::Journal oldThirty{};CHECK(auto_resume::encodeJournal(clockUTC-300,1800,oldThirty));
 const auto* oldBytes=reinterpret_cast<const unsigned char*>(&oldThirty);
 flash.blobs["journal"]=std::vector<unsigned char>(oldBytes,oldBytes+sizeof oldThirty);
 loadTemperatureSettings();CHECK(temperatureSettings.cooldownMinutes==10);
 CHECK(automaticCooldown.remainingSeconds(0,automaticUTC())==300);
 for(clockMs=0;clockMs<300000;clockMs+=5000)feedTemp({true,18.75f,clockMs,"ok"},clockMs);
 CHECK(!temperatureRule.watchingLow()&&!controller.busy()&&temperatureSourceCounter==0);
 clockMs=300000;feedTemp({true,18.75f,clockMs,"ok"},clockMs);CHECK(temperatureRule.watchingLow());
 for(clockMs=305000;clockMs<360000;clockMs+=5000)feedTemp({true,18.75f,clockMs,"ok"},clockMs);
 CHECK(!controller.busy());clockMs=360000;feedTemp({true,18.75f,clockMs,"ok"},clockMs);
 CHECK(controller.busy()&&controller.totalCycles()==4);
 auto_resume::Journal savedTen{};std::memcpy(&savedTen,flash.blobs["journal"].data(),sizeof savedTen);
 CHECK(savedTen.cooldownSeconds==600&&savedTen.lastAttemptUTC==clockUTC+360);
 motorStep();advance(380000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==4&&!pwm.load());
 const auto newPersisted=flash.blobs;const uint32_t newRestartUTC=clockUTC+480;
 reset();flash.blobs=newPersisted;clockUTC=newRestartUTC;loadTemperatureSettings();
 CHECK(temperatureRule.mode()==temperature_rules::On&&temperatureSettings.cooldownMinutes==10);
 CHECK(automaticCooldown.remainingSeconds(0,automaticUTC())==480&&!controller.busy());
 // Settings write-in-progress blocks manual actions without consuming an actuator.
 reset();temperatureSettingsSaving=true;CHECK(!strcmp(press(bootSession,"during-settings",10000,false,0,2),"busy"));
 CHECK(!controller.busy()&&controller.totalCycles()==0);temperatureSettingsSaving=false;
 // Manual 1/2/3/4 still run to exactly their requested software completion count.
 for(uint8_t count=1;count<=4;++count){reset();CHECK(!strcmp(press(bootSession,"manual-count",10000,false,0,count),"accepted"));
  advance(20000);CHECK(controller.phase()==button::Completed&&controller.completedCycles()==count&&controller.totalCycles()==count);
  CHECK(!strcmp(receiptResult,"completed")&&receiptCompleted==count&&receiptTotal==count&&!pwm.load());}
 std::printf("main flow: %u checks passed; actual firmware manual/request/motor functions with simulated GPIO and clock\n",checks);
}
'''
with tempfile.TemporaryDirectory(prefix='esp32-main-flow-') as td:
    cpp = Path(td) / 'main_flow.cpp'
    binary = Path(td) / 'main_flow'
    cpp.write_text(prelude + '\n' + functions + '\n' + tests)
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-pthread','-I',str(root),str(cpp),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
