#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>
#include <atomic>
#include <esp_system.h>
#include "network_secrets.h"
#include "blynk_secrets.h"
#define BLYNK_NO_BUILTIN
#define BLYNK_NO_DEFAULT_BANNER
#define BLYNK_RUN_YIELD() do { vTaskDelay(1); } while (0)
#if defined(BLYNK_DEBUG) || defined(BLYNK_DEBUG_ALL)
#error "Packet debugging can expose credentials."
#endif
#include "cloud_limits.h"
#include <BlynkSimpleEsp32_SSL.h>
#include "button_control.h"
#include "request_policy.h"
#include "voice_command.h"
#include "temperature_rules.h"
#include "auto_resume.h"
#include "temperature_sensor.h"
#include "temperature_history.h"
#include "web_page_packed.h"
#include "web_assets.h"
#include "boot_diagnostics.h"
#include "confirmed_profile.h"
bootdiag::Info bootInfo{};

constexpr uint8_t SERVO_PIN=25, LED_PIN=23;
constexpr char VERSION[]="19_UI_Controller-20261116-v16";
constexpr char AP_NAME[]="ESP32-Servo";
// Retain the existing protected local hotspot; never expose HTTP on the apartment network.
#include "ap_secrets.h"
WebServer server(80);
SemaphoreHandle_t gate=nullptr;
button::Controller controller;
request_policy::Gate requests;
temperature::Sensor sensor(26);
temperature::Reminder reminder;
temperature::Reading measured=temperature::invalid("starting");
temperature_history::History temperatureHistory;
std::atomic<bool> pwm{false}, motorReady{false}, cloudLive{false}, ledOn{false};
std::atomic<uint32_t> cloudEpoch{0};
char bootSession[17]{},pageToken[17]{},cloudSession[30]{};
uint16_t draftRelease=0,draftPress=0;
bool draftReleaseMarked=false,draftPressMarked=false;
char activeId[65]{},activeSession[30]{},receiptId[65]{},receiptSession[30]{};
char receiptResult[24]="idle";
char cancelId[65]{},cancelSession[30]{};
bool activeCloud=false,webReady=false,calibrationSaving=false;
uint32_t receiptRevision=0;
uint8_t receiptCompleted=0,receiptTotal=0,activeCompleted=0;
uint32_t pwmDutyReadback=0,pwmHzReadback=0;
uint64_t lastAlertUtc=0;
bool calibrationEditing=false;
// Restore only the last explicitly saved mode. Boot never starts PWM or resumes
// an old batch: recovery cooldown and a complete new low period are required.
constexpr bool ALLOW_AUTOMATIC_PRESS=true;
temperature_rules::Settings temperatureSettings;
temperature_rules::Rule temperatureRule;
bool temperatureSettingsSaving=false;
uint32_t temperatureSettingsRevision=1,temperatureRuntimeRevision=0;
uint32_t temperaturePreviewCount=0,temperatureSourceCounter=0;
uint8_t temperatureLastDecision=0; // 0 none, 1 previewed, 2 accepted, 3 rejected, 4 unavailable
auto_resume::CooldownGate automaticCooldown;
temperature_rules::Mode savedTemperatureMode=temperature_rules::Off;
enum ResumeState : uint8_t { Restored, LegacyOff, InvalidConfig, StorageError, Unsaved };
ResumeState resumeState=LegacyOff;
bool automaticPending=false,automaticJournalWriting=false;
uint32_t automaticGeneration=1;
uint32_t automaticUTC(){
 const time_t utc=time(nullptr);
 return utc>=time_t(auto_resume::kMinUTC)&&uint64_t(utc)<=auto_resume::kMaxUTC?uint32_t(utc):0;
}
const char* resumeStateName(ResumeState state){
 switch(state){case Restored:return "restored";case LegacyOff:return "legacy_off";
 case InvalidConfig:return "invalid_config";case StorageError:return "storage_error";case Unsaved:return "unsaved";}
 return "invalid_config";
}
// Caller owns gate. An in-flight flash operation may finish, but can no longer
// authorize an action after any later manual/configuration/cancellation intent.
void invalidateAutomaticLocked(){++automaticGeneration;automaticPending=false;}

const char* temperatureModeName(temperature_rules::Mode mode){
 return mode==temperature_rules::Preview?"preview":mode==temperature_rules::On?"on":"off";
}


struct Snapshot {
 button::Phase phase;bool pwm,busy,controllerBusy,calibrated,cooling,fault,recordable;
 uint16_t pulse,release,press;uint32_t duty,hz;bool releaseMarked,canSave;
 uint8_t completedCycles,totalCycles,receiptCompleted,receiptTotal;
 temperature_rules::Settings temperatureSettings;
 temperature_rules::Mode temperatureMode;
 uint32_t temperatureSettingsRevision,temperatureRuntimeRevision,previewCount,lowElapsedSeconds;
 bool watchingLow,firedEpisode,temperatureCooling,autoPending;uint8_t temperatureLastDecision;
 temperature_rules::Mode savedMode;ResumeState resumeState;uint32_t resumeWaitSeconds;
 temperature::Reading temp;
 char id[65],session[30],result[24];uint32_t revision;
};
Snapshot snapshot(){
 Snapshot s{};xSemaphoreTake(gate,portMAX_DELAY);
 s.phase=controller.phase();s.pwm=pwm.load();s.duty=pwmDutyReadback;s.hz=pwmHzReadback;s.controllerBusy=controller.busy();s.busy=s.controllerBusy||calibrationSaving||temperatureSettingsSaving||automaticJournalWriting;
 s.calibrated=controller.calibrated()&&!calibrationEditing;s.cooling=controller.cooling(millis());
 s.fault=s.phase==button::Fault;s.recordable=controller.recordable();s.pulse=controller.pulseUs();
 s.release=draftReleaseMarked?draftRelease:controller.releaseUs();
 s.press=draftPressMarked?draftPress:draftReleaseMarked?0:controller.pressUs();
 s.completedCycles=controller.completedCycles();s.totalCycles=controller.totalCycles();
 s.receiptCompleted=receiptCompleted;s.receiptTotal=receiptTotal;
 s.releaseMarked=draftReleaseMarked;s.canSave=draftReleaseMarked&&draftPressMarked&&!s.busy&&!s.pwm&&draftRelease!=draftPress;s.temp=measured;
 s.temperatureSettings=temperatureSettings;s.temperatureMode=temperatureRule.mode();
 s.temperatureSettingsRevision=temperatureSettingsRevision;s.temperatureRuntimeRevision=temperatureRuntimeRevision;
 s.previewCount=temperaturePreviewCount;s.lowElapsedSeconds=temperatureRule.lowElapsedMs(millis())/1000;
 s.watchingLow=temperatureRule.watchingLow();s.firedEpisode=temperatureRule.firedEpisode();
 s.temperatureCooling=temperatureRule.cooling(millis());s.temperatureLastDecision=temperatureLastDecision;
 s.autoPending=automaticJournalWriting;s.savedMode=savedTemperatureMode;s.resumeState=resumeState;
 s.resumeWaitSeconds=automaticCooldown.remainingSeconds(millis(),automaticUTC());
 strcpy(s.id,receiptId);strcpy(s.session,receiptSession);strcpy(s.result,receiptResult);s.revision=receiptRevision;
 xSemaphoreGive(gate);s.temp=temperature::fresh(s.temp,millis());return s;
}
void receipt(const char* session,const char* id,const char* result,uint8_t completed=0,uint8_t total=0){
 // Caller owns gate. Fixed buffers keep all JSON/network work outside it.
 strlcpy(receiptSession,session,sizeof receiptSession);strlcpy(receiptId,id,sizeof receiptId);
 strlcpy(receiptResult,result,sizeof receiptResult);receiptCompleted=completed;receiptTotal=total;++receiptRevision;
}
bool number(const String& s,uint32_t &n){
 if(!s.length()||s.length()>10)return false;n=0;
 for(char c:s){if(c<'0'||c>'9'||n>(UINT32_MAX-uint32_t(c-'0'))/10)return false;n=n*10+c-'0';}return true;
}
bool validId(const String& id){
 if(!id.length()||id.length()>64)return false;
 for(char c:id)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;
 return true;
}
bool expiryMatches(const String& id,uint32_t expiry){
 const int split=id.lastIndexOf('-');uint32_t embedded;
 return split>0&&number(id.substring(split+1),embedded)&&embedded==expiry;
}
bool apOnly(){
 if(server.client().localIP()==WiFi.softAPIP())return true;
 server.send(403,"text/plain; charset=utf-8","请连接 ESP32-Servo 后访问 192.168.4.1");return false;
}
const char* temperatureStatus(const Snapshot& s){
 if(s.temperatureMode==temperature_rules::Off)return "低温补按已关闭";
 if(s.autoPending)return "正在验证本轮补按存储；可取消或关闭";
 if(s.temperatureMode==temperature_rules::On&&s.resumeWaitSeconds)return "补按间隔保护：等待结束后重新检测低温";
 if(s.temperatureCooling)return s.temperatureMode==temperature_rules::Preview?"试运行：间隔等待，之后重新检测低温":"补按间隔等待，之后重新检测低温";
 if(!s.temp.valid)return "等待有效的新室温";
 if(s.watchingLow)return s.temperatureMode==temperature_rules::Preview?"试运行：正在观察连续低温":"正在观察连续低温";
 if(s.temperatureLastDecision==4)return "当前调试版未开放实际自动补按";
 if(s.temperatureLastDecision==3)return "上次请求未执行；新一轮重新检测，不补发旧请求";
 return s.temperatureMode==temperature_rules::Preview?"试运行：等待低于补按阈值":"等待低于补按阈值";
}
String stateJson(const char* request=nullptr,const char* result=nullptr){
 const Snapshot s=snapshot();String j; j.reserve(1300);
 j="{\"session\":\"";j+=bootSession;j+="\",\"now\":";j+=millis();
 j+=",\"uptime_ms\":";j+=millis();j+=",\"boot_reset_code\":";j+=bootInfo.reason;j+=",\"boot_reset\":\"";j+=bootdiag::label(bootInfo.reason);j+='"';
 j+=",\"phase\":\"";j+=button::phaseName(s.phase);j+="\",\"pwm\":";j+=s.pwm?"true":"false";
 j+=",\"completed_cycles\":";j+=s.completedCycles;j+=",\"total_cycles\":";j+=s.totalCycles;
 j+=",\"busy\":";j+=s.busy?"true":"false";j+=",\"controller_busy\":";j+=s.controllerBusy?"true":"false";j+=",\"calibrated\":";j+=s.calibrated?"true":"false";
 j+=",\"cooling\":";j+=s.cooling?"true":"false";j+=",\"fault\":";j+=s.fault?"true":"false";
 j+=",\"pwm_pin\":25,\"pwm_hz\":";j+=s.hz;j+=",\"pwm_duty\":";j+=s.duty;
 j+=",\"releaseMarked\":";j+=s.releaseMarked?"true":"false";j+=",\"canSave\":";j+=s.canSave?"true":"false";
 j+=",\"recordable\":";j+=s.recordable?"true":"false";j+=",\"pulse\":";j+=s.pulse;
 j+=",\"release\":";j+=s.release;j+=",\"press\":";j+=s.press;
 j+=",\"temperature\":{\"valid\":";j+=s.temp.valid?"true":"false";j+=",\"celsius\":";
 j+=s.temp.valid?String(s.temp.celsius,2):String("null");
 j+=",\"age\":";j+=uint32_t(millis()-s.temp.measuredAt)/1000;
 j+=",\"error\":\"";j+=s.temp.error;j+="\"},\"cloud\":\"";j+=cloudLive.load()?"已连接":"离线";j+="\"";
 const auto& tc=s.temperatureSettings;
 j+=",\"temperature_control\":{\"alert_c10\":";j+=tc.alertC10;j+=",\"alert_minutes\":";j+=tc.alertMinutes;
 j+=",\"boost_c10\":";j+=tc.boostC10;j+=",\"boost_minutes\":";j+=tc.boostMinutes;
 j+=",\"press_count\":";j+=tc.pressCount;j+=",\"cooldown_minutes\":";j+=tc.cooldownMinutes;
 j+=",\"saved_mode\":\"";j+=temperatureModeName(s.savedMode);j+="\",\"resume_state\":\"";j+=resumeStateName(s.resumeState);j+='"';
 j+=",\"resume_wait_seconds\":";j+=s.resumeWaitSeconds;j+=",\"auto_pending\":";j+=s.autoPending?"true":"false";
 j+=",\"mode\":\"";j+=temperatureModeName(s.temperatureMode);j+="\",\"actuation_available\":";j+=ALLOW_AUTOMATIC_PRESS?"true":"false";
 j+=",\"preview_count\":";j+=s.previewCount;j+=",\"watching_low\":";j+=s.watchingLow?"true":"false";
 j+=",\"fired_episode\":";j+=s.firedEpisode?"true":"false";j+=",\"low_elapsed_seconds\":";j+=s.lowElapsedSeconds;
 j+=",\"status\":\"";j+=temperatureStatus(s);j+="\"}";
 if(request){j+=",\"request\":\"";j+=request;j+="\",\"result\":\"";j+=result;j+='"';}
 j+='}';return j;
}
void sendState(int status=200,const char* id=nullptr,const char* result=nullptr){
 server.sendHeader("Cache-Control","no-store");server.send(status,"application/json; charset=utf-8",stateJson(id,result));
}
// Arduino loop owns the ring and this HTTP handler; no motor gate or second
// 24-hour snapshot allocation is needed. Send bounded chunks to keep the
// transfer independent of the history length and allow the motor task to run.
void sendHistory(){
 const uint32_t now=millis();temperatureHistory.advance(now);
 server.sendHeader("Cache-Control","no-store");
 server.setContentLength(CONTENT_LENGTH_UNKNOWN);
 server.send(200,"application/json; charset=utf-8","");
 String chunk;chunk.reserve(768);
 chunk="{\"session\":\"";chunk+=bootSession;chunk+="\",\"now_ms\":";chunk+=now;
 chunk+=",\"interval_seconds\":60,\"recorded_seconds\":";chunk+=temperatureHistory.recordedSeconds();
 chunk+=",\"points\":[";
 const uint16_t count=temperatureHistory.size();
 for(uint16_t i=0;i<count;++i){
  temperature_history::Point point{};temperatureHistory.point(i,point);
  if(i)chunk+=',';
  chunk+='[';chunk+=point.ageSeconds;chunk+=',';
  chunk+=point.valid?String(point.celsius,2):String("null");chunk+=']';
  if(chunk.length()>=640){server.sendContent(chunk);chunk="";yield();if(!server.client().connected())return;}
 }
 chunk+="]}";server.sendContent(chunk);server.sendContent("");
}

// Caller owns gate. Preflight is shared with the post-journal admission.
const char* actuatorRejectLocked(uint8_t cycles,uint32_t now){
 if(cycles<1||cycles>4)return "invalid";
 if(!motorReady.load()||controller.phase()==button::Fault)return "fault";
 if(calibrationSaving||temperatureSettingsSaving||automaticJournalWriting||cancelId[0])return "busy";
 if(!controller.calibrated()||calibrationEditing)return "uncalibrated";
 if(controller.busy()||controller.enabled()||controller.cooling(now))return "busy";
 return nullptr;
}
// Caller owns gate. Every source uses this one actuator; automatic=true is only
// used after a verified journal and current reservation checks. No action queue.
const char* pressLocked(const char* session,const char* id,uint32_t expires,bool cloud,uint32_t epoch,uint8_t cycles,uint32_t now,bool automatic=false){
 const bool sessionOK=cloud?(cloudLive.load()&&epoch==cloudEpoch.load()&&strcmp(session,cloudSession)==0):strcmp(session,bootSession)==0;
 const char* result="stale";
 if(sessionOK){
  const auto v=requests.claim(id,expires,now);
  if(v==request_policy::Duplicate)result="duplicate";
  else if(v==request_policy::Invalid)result="invalid";
  else if(v==request_policy::Stale)result="stale";
  else if(v==request_policy::Full)result="busy";
  else{
   if(!automatic)invalidateAutomaticLocked();
   const char* rejected=actuatorRejectLocked(cycles,now);
   if(rejected)result=rejected;
   else if(!controller.start(now,cycles))result="busy";
   else{
    result="accepted";strlcpy(activeId,id,sizeof activeId);strlcpy(activeSession,session,sizeof activeSession);activeCloud=cloud;activeCompleted=0;
   }
  }
 }
 // A duplicate query must not overwrite a matching completed receipt.
 if(!(strcmp(id,receiptId)==0&&strcmp(session,receiptSession)==0&&strcmp(result,"duplicate")==0)){
  const bool activeDuplicate=strcmp(result,"duplicate")==0&&strcmp(id,activeId)==0&&strcmp(session,activeSession)==0;
  receipt(session,id,result,activeDuplicate?controller.completedCycles():0,activeDuplicate?controller.totalCycles():cycles);
 }
 return result;
}
// Serialize the freshness check and actuator admission together for manual sources.
const char* press(const char* session,const char* id,uint32_t expires,bool cloud,uint32_t epoch=0,uint8_t cycles=1){
 xSemaphoreTake(gate,portMAX_DELAY);
 const char* result=pressLocked(session,id,expires,cloud,epoch,cycles,millis());
 xSemaphoreGive(gate);return result;
}
// Flash never runs under gate. A failed/invalidated reservation is consumed,
// and even a journaled-but-cancelled attempt keeps its conservative cooldown.
bool writeAutomaticJournal(const auto_resume::Journal& stored){
 Preferences p;auto_resume::Journal raw{},decoded{};
 bool ok=p.begin("temperature13",false);
 if(ok){
  ok=p.putBytes("journal",&stored,sizeof stored)==sizeof stored&&
     p.getBytes("journal",&raw,sizeof raw)==sizeof raw&&auto_resume::decodeJournal(raw,decoded)&&
     raw.checksum==stored.checksum&&raw.lastAttemptUTC==stored.lastAttemptUTC&&raw.cooldownSeconds==stored.cooldownSeconds;
  p.end();
 }
 return ok;
}
void temperatureTick(const temperature::Reading& reading,uint32_t now){
 char requestId[65]{};uint8_t count=0;const char* result=nullptr;
 uint32_t generation=0,settingsRevision=0,utc=0,createdAt=0,qualifiedAt=0,seconds=0;
 bool reserve=false;auto_resume::Journal journal{};
 xSemaphoreTake(gate,portMAX_DELAY);now=millis();utc=automaticUTC();
 const bool wasLow=temperatureRule.watchingLow(),wasFired=temperatureRule.firedEpisode();
 const bool ready=automaticCooldown.ready(now,utc);
 const auto current=temperature::fresh(reading,now);
 // The recovery/attempt interval blocks low-temperature accumulation. Once
 // ready, the rule must observe a full new low window, even if still cold.
 const bool observe=ready||temperatureRule.mode()!=temperature_rules::On||
   (current.valid&&current.celsius>=float(temperatureSettings.boostC10)/10.0f);
 const auto decision=temperatureRule.update(observe?reading:temperature::invalid("resume_cooldown"),now);
 if(wasFired&&!temperatureRule.firedEpisode())temperatureLastDecision=0;
 if(wasLow!=temperatureRule.watchingLow()||wasFired!=temperatureRule.firedEpisode())++temperatureRuntimeRevision;
 if(decision==temperature_rules::Fire){
  if(temperatureRule.mode()==temperature_rules::Preview){
   if(temperaturePreviewCount!=UINT32_MAX)++temperaturePreviewCount;
   temperatureLastDecision=1;
  }else if(temperatureRule.mode()==temperature_rules::On&&ALLOW_AUTOMATIC_PRESS){
   count=uint8_t(temperatureSettings.pressCount);createdAt=now;qualifiedAt=reading.measuredAt;
   snprintf(requestId,sizeof requestId,"auto-%s-%lu-%lu",bootSession,(unsigned long)++temperatureSourceCounter,(unsigned long)(now+10000));
   const char* rejected=actuatorRejectLocked(count,now);
   if(rejected||automaticJournalWriting){
    result=rejected?rejected:"busy";receipt(bootSession,requestId,result,0,count);temperatureLastDecision=3;
   }else{
    automaticPending=automaticJournalWriting=true;generation=++automaticGeneration;
    settingsRevision=temperatureSettingsRevision;seconds=uint32_t(temperatureSettings.cooldownMinutes)*60;
    reserve=auto_resume::encodeJournal(utc,seconds,journal);
    if(!reserve){automaticPending=automaticJournalWriting=false;result="storage_error";resumeState=StorageError;temperatureLastDecision=3;}
   }
  }else if(temperatureRule.mode()==temperature_rules::On)temperatureLastDecision=4;
  ++temperatureRuntimeRevision;
 }
 xSemaphoreGive(gate);
 if(reserve){
  const bool stored=writeAutomaticJournal(journal);
  xSemaphoreTake(gate,portMAX_DELAY);now=millis();const uint32_t currentUTC=automaticUTC();
  if(stored){automaticCooldown.recordAttempt(now,journal.lastAttemptUTC,seconds);automaticCooldown.configure(uint32_t(temperatureSettings.cooldownMinutes)*60);}
  const auto latest=temperature::fresh(measured,now);
  const int64_t drift=int64_t(currentUTC)-int64_t(utc)-int64_t(uint32_t(now-createdAt)/1000);
  const bool sameClock=(utc==0&&currentUTC==0)||(utc&&currentUTC>=utc&&drift>=-2&&drift<=2);
  const bool newerReading=uint32_t(latest.measuredAt-qualifiedAt)<0x80000000UL;
  const bool eligible=stored&&automaticPending&&generation==automaticGeneration&&settingsRevision==temperatureSettingsRevision&&
    temperatureRule.mode()==temperature_rules::On&&ALLOW_AUTOMATIC_PRESS&&sameClock&&uint32_t(now-createdAt)<10000&&
    latest.valid&&newerReading&&latest.celsius<float(temperatureSettings.boostC10)/10.0f;
  automaticPending=automaticJournalWriting=false;
  if(!stored){result="storage_error";resumeState=StorageError;}
  else if(!eligible)result="cancelled";
  else result=pressLocked(bootSession,requestId,createdAt+10000,false,0,count,now,true);
  if(!eligible||!stored)receipt(bootSession,requestId,result,0,count);
  temperatureLastDecision=strcmp(result,"accepted")==0?2:3;++temperatureRuntimeRevision;
  // The cancellation's own ID must remain the terminal receipt, rather than
  // being overwritten by this abandoned automatic reservation's receipt.
  if(cancelId[0]&&!controller.busy()){
   receipt(cancelSession,cancelId,controller.phase()==button::Fault?"fault":"cancelled",0,count);
   cancelId[0]=0;
  }
  xSemaphoreGive(gate);
 }
 if(result)Serial.printf("AUTO_TRIGGER result=%s cycles=%u request=%s admitted_at_ms=%lu; journal verified before software admission, no resend; fresh low window after interval\n",result,unsigned(count),requestId,(unsigned long)now);
}
void loadTemperatureSettings(){
 Preferences p;auto_resume::Config config{};auto_resume::Journal raw{},journal{};
 temperature_rules::Settings restored;temperature_rules::Mode mode=temperature_rules::Off;
 bool journalValid=false;resumeState=LegacyOff;
 if(p.begin("temperature13",true)){
  const size_t length=p.getBytesLength("config2");
  const size_t got=length==sizeof config?p.getBytes("config2",&config,sizeof config):0;
  if(got==sizeof config&&auto_resume::decodeConfig(config,restored,mode)){temperatureSettings=restored;resumeState=Restored;}
  else if(length){mode=temperature_rules::Off;resumeState=InvalidConfig;}
  else{
   temperature_rules::Stored legacy{};
   if(p.getBytes("config",&legacy,sizeof legacy)==sizeof legacy&&auto_resume::decodeLegacy(legacy,restored,mode))temperatureSettings=restored;
  }
  journalValid=p.getBytes("journal",&raw,sizeof raw)==sizeof raw&&auto_resume::decodeJournal(raw,journal);p.end();
 }else resumeState=StorageError;
 savedTemperatureMode=mode;temperatureRule=temperature_rules::Rule();temperatureRule.configure(temperatureSettings);temperatureRule.setMode(mode,millis());
 automaticCooldown.begin(millis(),automaticUTC(),uint32_t(temperatureSettings.cooldownMinutes)*60,journalValid?&journal:nullptr);
 automaticPending=automaticJournalWriting=false;++automaticGeneration;
 Serial.printf("TEMPERATURE_CONFIG alert_c10=%u alert_minutes=%u boost_c10=%u boost_minutes=%u press_count=%u cooldown_minutes=%u mode=%s resume=%s actual_auto=%s; no startup movement\n",temperatureSettings.alertC10,temperatureSettings.alertMinutes,temperatureSettings.boostC10,temperatureSettings.boostMinutes,temperatureSettings.pressCount,temperatureSettings.cooldownMinutes,temperatureModeName(mode),resumeStateName(resumeState),ALLOW_AUTOMATIC_PRESS?"available":"locked");
}
void temperatureSettingsAction(const String& id,uint32_t expires){
 const char* names[]={"alert_c10","alert_minutes","boost_c10","boost_minutes","press_count","cooldown_minutes"};
 uint32_t values[6]{};bool valid=true;
 for(unsigned i=0;i<6;++i)if(!number(server.arg(names[i]),values[i])||values[i]>UINT16_MAX)valid=false;
 const temperature_rules::Settings candidate{uint16_t(values[0]),uint16_t(values[1]),uint16_t(values[2]),uint16_t(values[3]),uint16_t(values[4]),uint16_t(values[5])};
 valid=valid&&temperature_rules::validate(candidate);const String mode=server.arg("mode");
 const auto selected=mode=="preview"?temperature_rules::Preview:mode=="on"?temperature_rules::On:temperature_rules::Off;
 valid=valid&&(mode=="off"||mode=="preview"||mode=="on");
 const uint32_t now=millis();const char* result="invalid_settings";bool persist=false;
 xSemaphoreTake(gate,portMAX_DELAY);const auto verdict=requests.claim(id.c_str(),expires,now);
 if(verdict==request_policy::Fresh&&valid){
  invalidateAutomaticLocked();
  if(selected==temperature_rules::Off){temperatureRule.setMode(selected,now);temperatureLastDecision=0;resumeState=Unsaved;++temperatureRuntimeRevision;}
 }
 if(verdict==request_policy::Duplicate)result="duplicate";
 else if(verdict==request_policy::Full)result="full";
 else if(verdict!=request_policy::Fresh)result="stale";
 else if(!valid)result="invalid_settings";
 else if(selected==temperature_rules::On&&!ALLOW_AUTOMATIC_PRESS)result="commissioning_required";
 else if(controller.phase()==button::Fault)result="fault";
 else if(controller.busy()||controller.enabled()||controller.cooling(now)||calibrationSaving||temperatureSettingsSaving||(automaticJournalWriting&&selected!=temperature_rules::Off))result="busy";
 else {persist=true;temperatureSettingsSaving=true;}
 xSemaphoreGive(gate);
 if(persist){
  auto_resume::Config stored{},verified{};temperature_rules::Settings decoded;temperature_rules::Mode decodedMode=temperature_rules::Off;
  bool ok=auto_resume::encodeConfig(candidate,selected,stored);Preferences p;
  if(ok)ok=p.begin("temperature13",false);
  if(ok){
   ok=p.putBytes("config2",&stored,sizeof stored)==sizeof stored&&p.getBytes("config2",&verified,sizeof verified)==sizeof verified&&
      auto_resume::decodeConfig(verified,decoded,decodedMode)&&verified.checksum==stored.checksum&&decodedMode==selected;
   p.end();
  }
  xSemaphoreTake(gate,portMAX_DELAY);
  if(ok){
   temperatureSettings=candidate;savedTemperatureMode=selected;resumeState=Restored;
   temperatureRule.configure(candidate);temperatureRule.setMode(selected,millis());automaticCooldown.configure(uint32_t(candidate.cooldownMinutes)*60);
   temperatureLastDecision=0;++temperatureSettingsRevision;++temperatureRuntimeRevision;
  }else {resumeState=StorageError;++temperatureRuntimeRevision;}
  temperatureSettingsSaving=false;xSemaphoreGive(gate);result=ok?"accepted":"storage_error";
 }
 Serial.printf("TEMP_SETTINGS result=%s mode=%s actual_auto=%s\n",result,mode.c_str(),ALLOW_AUTOMATIC_PRESS?"available":"locked");
 sendState(strcmp(result,"accepted")==0?200:409,id.c_str(),result);
}
// A cancellation has its own receipt identity; do not report it finished
// until the shared motor has actually ended its return/settle software path.
const char* cancelRequest(const char* session,const char* id,uint32_t expires,uint32_t epoch){
 const uint32_t now=millis();xSemaphoreTake(gate,portMAX_DELAY);
 const bool sessionOK=cloudLive.load()&&epoch==cloudEpoch.load()&&strcmp(session,cloudSession)==0;
 const char* result="stale";
 if(sessionOK){
  const auto v=requests.claim(id,expires,now);const bool wasPending=automaticPending;
  if(v==request_policy::Fresh)invalidateAutomaticLocked();
  if(v==request_policy::Duplicate)result="duplicate";
  else if(v==request_policy::Invalid)result="invalid";
  else if(v==request_policy::Stale)result="stale";
  else if(v==request_policy::Full)result="busy";
  else if(!motorReady.load()||controller.phase()==button::Fault)result="fault";
  else if(calibrationSaving||temperatureSettingsSaving||cancelId[0])result="busy";
  else if(controller.cancel(now)||wasPending){
   result="accepted";strlcpy(cancelId,id,sizeof cancelId);strlcpy(cancelSession,session,sizeof cancelSession);
  }else result=wasPending?"cancelled":"idle";
 }
 if(!(strcmp(id,receiptId)==0&&strcmp(session,receiptSession)==0&&strcmp(result,"duplicate")==0)){
  const bool owns=strcmp(result,"accepted")==0||strcmp(result,"cancelled")==0||(strcmp(result,"duplicate")==0&&strcmp(id,cancelId)==0&&strcmp(session,cancelSession)==0);
  receipt(session,id,result,owns?controller.completedCycles():0,owns?controller.totalCycles():0);
 }
 xSemaphoreGive(gate);return result;
}
bool disablePwm(){
 bool ok=true;if(pwm.exchange(false)){ok=ledcWrite(SERVO_PIN,0);ok=ledcDetach(SERVO_PIN)&&ok;}
 pwmDutyReadback=pwmHzReadback=0;
 pinMode(SERVO_PIN,OUTPUT);digitalWrite(SERVO_PIN,LOW);return ok;
}
void motorStep(){
 static uint16_t written=0;
  xSemaphoreTake(gate,portMAX_DELAY);controller.tick(millis());bool ok=true;
  if(!controller.enabled()){ok=disablePwm();written=0;}
  else{
   if(!pwm.load()){ok=ledcAttach(SERVO_PIN,50,16);if(ok)pwm.store(true);}
   if(ok&&controller.pulseUs()!=written){
    const uint16_t pulse=controller.pulseUs();ok=ledcWrite(SERVO_PIN,(uint32_t(pulse)*65536UL+10000)/20000);if(ok){written=pulse;pwmDutyReadback=ledcRead(SERVO_PIN);pwmHzReadback=ledcReadFreq(SERVO_PIN);}
   }
  }
  if(!ok){disablePwm();controller.fault();}
  if(activeId[0]&&!controller.busy()){
   const char* result=controller.phase()==button::Completed?"completed":controller.phase()==button::Fault?"fault":"cancelled";
   receipt(activeSession,activeId,result,controller.completedCycles(),controller.totalCycles());activeId[0]=0;
  }else if(activeId[0]&&controller.completedCycles()!=activeCompleted){
   activeCompleted=controller.completedCycles();
   receipt(activeSession,activeId,"accepted",activeCompleted,controller.totalCycles());
  }
  if(cancelId[0]&&!controller.busy()&&!automaticJournalWriting){
   receipt(cancelSession,cancelId,controller.phase()==button::Fault?"fault":"cancelled",controller.completedCycles(),controller.totalCycles());
   cancelId[0]=0;
  }
  xSemaphoreGive(gate);
}
void motorTask(void*){
 motorReady.store(true);
 for(;;){motorStep();vTaskDelay(1);}
}

using Calibration=confirmed_profile::Calibration;
using confirmed_profile::checksum;
bool installConfirmedPositions(){
 Preferences p;if(!p.begin("button10",false)){Serial.println("PROFILE storage unavailable; press stays disabled.");return false;}
 const auto result=confirmed_profile::apply(p);p.end();
 Serial.printf("PROFILE confirmed_rev=%lu result=%s confirmed_release=1000 confirmed_press=1200; no movement\n",(unsigned long)confirmed_profile::kRevision,result==confirmed_profile::Applied?"installed":result==confirmed_profile::AlreadyApplied?"already_installed":"failed");
 return result!=confirmed_profile::Failed;
}
void loadCalibration(bool allowCalibration=true){
 Preferences p;if(!p.begin("button10",true))return;Calibration c{};
 const size_t got=p.getBytes("cal",&c,sizeof c);calibrationEditing=!allowCalibration||p.getBool("dirty",false);lastAlertUtc=p.getULong64("alertLast",0);p.end();
 if(!calibrationEditing&&got==sizeof c&&c.magic==0x42543130&&c.checksum==checksum(c))controller.saveCalibration(c.release,c.press);
}
void action(){
 if(!apOnly())return;
 if(server.arg("token")!=pageToken||server.arg("session")!=bootSession){sendState(403);return;}
 const String id=server.arg("request"),op=server.arg("op");uint32_t expires;
 // Validate identifier before reflecting it in JSON, including non-press paths.
 if(!validId(id)||!number(server.arg("expires"),expires)||!expiryMatches(id,expires)){sendState(400);return;}
 if(op=="temperature_settings"){temperatureSettingsAction(id,expires);return;}
 if(op=="press"||op=="warmest"){const char* result=press(bootSession,id.c_str(),expires,false,0,op=="warmest"?4:1);sendState(strcmp(result,"accepted")==0?200:409,id.c_str(),result);return;}
 const uint32_t now=millis();uint32_t target=0;
 if(op=="jog"&&(!number(server.arg("pulse"),target)||target<1000||target>2000)){sendState(400,id.c_str(),"invalid");return;}
 const char* result="invalid";bool persist=false,beginEdit=false;Calibration saved{};
 xSemaphoreTake(gate,portMAX_DELAY);
 const auto v=requests.claim(id.c_str(),expires,now);const bool wasAutomaticPending=automaticPending;
 if(v==request_policy::Fresh&&(op=="cancel"||op=="jog"||op=="mark_release"||op=="mark_press"||op=="save"))invalidateAutomaticLocked();
 if(v==request_policy::Duplicate)result="duplicate";
 else if(v==request_policy::Full)result="full";
 else if(v==request_policy::Invalid)result="invalid";
 else if(v!=request_policy::Fresh)result="stale";
 else if(!motorReady.load()||controller.phase()==button::Fault)result="fault";
 else if(op=="cancel")result=controller.cancel(now)?"accepted":wasAutomaticPending?"cancelled":"idle";
 else if(op=="jog"){
  if(calibrationSaving||temperatureSettingsSaving||automaticJournalWriting)result="busy";
  else if(!calibrationEditing&&!controller.busy()&&!controller.enabled()&&!controller.cooling(now)){beginEdit=true;calibrationSaving=true;}
  else if(calibrationEditing)result=controller.jog(uint16_t(target),now)?"accepted":"busy";
  else result="busy";
 }
 else if(op=="mark_release"&&controller.recordable()){
  if(controller.rememberRelease()){draftRelease=controller.pulseUs();draftReleaseMarked=true;draftPressMarked=false;draftPress=0;result="accepted";}
 }else if(op=="mark_press"&&draftReleaseMarked&&controller.recordable()){
  draftPress=controller.pulseUs();draftPressMarked=true;result="accepted";
 }else if(op=="save"&&draftReleaseMarked&&draftPressMarked&&!controller.busy()&&!controller.enabled()&&draftRelease!=draftPress){
  saved={0x42543130,draftRelease,draftPress,0};saved.checksum=checksum(saved);persist=true;calibrationSaving=true;
 }
 xSemaphoreGive(gate);
 // Persist the edit lock BEFORE any first calibration movement. Reboot during
 // bracket editing must never restore an old verified pair as active.
 if(beginEdit){
  Preferences p;bool ok=p.begin("button10",false);
  if(ok){ok=p.putBool("dirty",true)==1;p.end();}
  xSemaphoreTake(gate,portMAX_DELAY);
  if(ok){calibrationEditing=true;ok=controller.beginCalibration()&&controller.jog(uint16_t(target),millis());}
  calibrationSaving=false;xSemaphoreGive(gate);result=ok?"accepted":"fault";
 }
 // Flash and JSON may block: never hold the control mutex while doing either.
 if(persist){
  Preferences p;bool ok=p.begin("button10",false);
  if(ok){ok=p.putBytes("cal",&saved,sizeof saved)==sizeof saved;if(ok)ok=p.putBool("dirty",false)==1;p.end();}
  xSemaphoreTake(gate,portMAX_DELAY);if(ok){ok=controller.saveCalibration(saved.release,saved.press);if(ok){calibrationEditing=false;draftReleaseMarked=draftPressMarked=false;}}calibrationSaving=false;xSemaphoreGive(gate);
  result=ok?"accepted":"fault";
  Serial.printf("CALIBRATION save=%s release=%u press=%u\n",ok?"ok":"failed",saved.release,saved.press);
 }
 const Snapshot observation=snapshot();
 Serial.printf("LOCAL op=%s result=%s pulse_us=%u PWM=%s GPIO25_hz=%lu duty=%lu (register readback, not measured waveform)\n",op.c_str(),result,observation.pulse,observation.pwm?"ON":"OFF",(unsigned long)observation.hz,(unsigned long)observation.duty);
 sendState(strcmp(result,"accepted")==0||strcmp(result,"idle")==0?200:409,id.c_str(),result);
}

void updateCloud(bool live,bool newSession=false){
 xSemaphoreTake(gate,portMAX_DELAY);
 if(cloudLive.load()!=live||newSession){const uint32_t epoch=cloudEpoch.fetch_add(1)+1;snprintf(cloudSession,sizeof cloudSession,"%s-%lu",bootSession,(unsigned long)epoch);}
 cloudLive.store(live);xSemaphoreGive(gate);
}
void publishDescriptor(){
 char session[30];xSemaphoreTake(gate,portMAX_DELAY);strcpy(session,cloudSession);xSemaphoreGive(gate);
 Blynk.virtualWrite(V4,session);
}
BLYNK_WRITE(V0){const char* v=param.asStr();if(strcmp(v,"0")&&strcmp(v,"1"))return;ledOn.store(v[0]=='1');digitalWrite(LED_PIN,ledOn.load()?HIGH:LOW);}
// Integer manual buttons are one intent each; a batch is never four V1 writes.
void manualCloudPress(uint8_t pin,uint8_t cycles){
 char id[65],session[30];const uint32_t epoch=cloudEpoch.load();
 snprintf(id,sizeof id,"v%u-%08lx-%08lx",pin,(unsigned long)millis(),(unsigned long)esp_random());
 xSemaphoreTake(gate,portMAX_DELAY);strcpy(session,cloudSession);xSemaphoreGive(gate);
 press(session,id,millis()+10000,true,epoch,cycles);Blynk.virtualWrite(pin,0);
 // Integer V1/V8 have no sender timestamp/ID; transport replay is not provably detectable.
}
BLYNK_WRITE(V1){if(strcmp(param.asStr(),"1")==0)manualCloudPress(V1,1);}
BLYNK_WRITE(V8){if(strcmp(param.asStr(),"1")==0)manualCloudPress(V8,4);}
BLYNK_WRITE(V5){
 voice_command::Command command{};if(!voice_command::parse(param.asStr(),command))return;
 const int64_t remaining=int64_t(command.expiry)-int64_t(time(nullptr));
 if(remaining<=0||remaining>15){
  xSemaphoreTake(gate,portMAX_DELAY);receipt(command.session,command.id,"stale",0,voice_command::cycles(command.operation));xSemaphoreGive(gate);return;
 }
 const uint32_t expires=millis()+uint32_t(remaining*1000),epoch=cloudEpoch.load();
 if(command.operation==voice_command::Cancel)cancelRequest(command.session,command.id,expires,epoch);
 else press(command.session,command.id,expires,true,epoch,voice_command::cycles(command.operation));
}
BLYNK_CONNECTED(){
 updateCloud(true,true);Blynk.virtualWrite(V0,ledOn.load()?1:0);Blynk.virtualWrite(V1,0);Blynk.virtualWrite(V8,0);Blynk.virtualWrite(V5,"");publishDescriptor();
 Serial.println("BLYNK connected TLS; new session; V1/V5/V8 cleared; no sync; no movement.");
}
const char* friendly(button::Phase p){
 switch(p){case button::Idle:return "待命";case button::Preparing:return "准备按压";case button::Pressing:case button::Holding:return "按压";
 case button::Returning:case button::Settling:return "返回";case button::Completed:return "按压流程完成";case button::Cancelled:return "已取消并结束返回流程";
 case button::Intermission:return "等待下一次按压";case button::Calibrating:return "校准中";default:return "控制故障，需现场检查";}
}
void cloudTask(void*){
 Blynk.config(BLYNK_AUTH_TOKEN,"blynk.cloud",443);Blynk.disconnect();
 uint32_t retryAt=0,lastTemp=0,lastRevision=UINT32_MAX;bool attempted=false,lastValid=false;const char* lastError="";button::Phase lastPhase=button::Fault;uint32_t lastSettings=0,lastRuntime=0,configuredReminder=0;
 for(;;){
  const uint32_t now=millis();
  if(WiFi.status()!=WL_CONNECTED||time(nullptr)<1704067200){updateCloud(false);Blynk.disconnect();reminder.resetContinuous();vTaskDelay(pdMS_TO_TICKS(200));continue;}
  if(!Blynk.connected()){
   updateCloud(false);reminder.resetContinuous();
   if(attempted&&uint32_t(now-retryAt)<30000){vTaskDelay(pdMS_TO_TICKS(50));continue;}
   const bool connected=Blynk.connect(5000);retryAt=millis();attempted=true;
   if(!connected){vTaskDelay(1);continue;}
   lastTemp=millis()-120000;lastRevision=UINT32_MAX;lastPhase=button::Fault;
  }
  Blynk.run();if(!Blynk.connected()){updateCloud(false);reminder.resetContinuous();retryAt=millis();continue;}
  const Snapshot s=snapshot();
  if(configuredReminder!=s.temperatureSettingsRevision){
   const auto& c=s.temperatureSettings;
   reminder.configure({double(c.alertC10)/10.0,double(c.alertC10+10)/10.0,uint32_t(c.alertMinutes)*60000UL,3600000});
   configuredReminder=s.temperatureSettingsRevision;
  }
  const bool validityChange=s.temp.valid!=lastValid;
  if(s.phase!=lastPhase||lastSettings!=s.temperatureSettingsRevision||lastRuntime!=s.temperatureRuntimeRevision||validityChange||strcmp(s.temp.error,lastError)!=0||uint32_t(millis()-lastTemp)>=120000){
   String status=friendly(s.phase);
   if(s.totalCycles==4&&s.phase!=button::Idle&&s.phase!=button::Calibrating){status+=" · 四次连按已完成 ";status+=s.completedCycles;status+="/4";}
   if(!s.calibrated)status+=" · 未保存校准";
   else{status+=" · 保存位置 ";status+=s.release;status+="/";status+=s.press;status+="μs";}
   status+=" · 启动：";status+=bootdiag::label(bootInfo.reason);status+=" · 上报时运行 ";status+=millis()/1000;status+=" 秒";
   if(!s.temp.valid){status+=" · 温度无效/过期：";status+=s.temp.error;}
   status+=" · 测量年龄 ";status+=uint32_t(millis()-s.temp.measuredAt)/1000;status+=" 秒";
   status+=" · ";status+=temperatureStatus(s);
   status+=" · 保存模式 ";status+=temperatureModeName(s.savedMode);status+=" · 恢复等待 ";status+=s.resumeWaitSeconds;status+="秒";
   // V2 is omitted on invalid data. V3 and V7 explicitly revoke its validity.
   if(s.temp.valid)Blynk.virtualWrite(V2,s.temp.celsius);
   Blynk.virtualWrite(V3,status);Blynk.virtualWrite(V7,s.temp.valid?String((unsigned long)(time(nullptr)-uint32_t(millis()-s.temp.measuredAt)/1000)):String("invalid"));
   lastTemp=millis();lastPhase=s.phase;lastValid=s.temp.valid;lastError=s.temp.error;lastSettings=s.temperatureSettingsRevision;lastRuntime=s.temperatureRuntimeRevision;
  }
  if(s.revision!=lastRevision){
   String ack="{\"session\":\"";ack+=s.session;ack+="\",\"request\":\"";ack+=s.id;ack+="\",\"result\":\"";ack+=s.result;ack+="\",\"completed_cycles\":";ack+=s.receiptCompleted;ack+=",\"total_cycles\":";ack+=s.receiptTotal;ack+="}";
   Blynk.virtualWrite(V6,ack);lastRevision=s.revision;
  }
  if(reminder.update(s.temp,millis())){
   const uint64_t utc=uint64_t(time(nullptr));
   if(utc>=lastAlertUtc&&utc-lastAlertUtc>=3600){
    Preferences p;bool saved=p.begin("button10",false);
    if(saved){
     const uint64_t persisted=p.getULong64("alertLast",0);if(persisted>lastAlertUtc)lastAlertUtc=persisted;
     saved=utc>=lastAlertUtc&&utc-lastAlertUtc>=3600&&p.putULong64("alertLast",utc)==sizeof(uint64_t);p.end();
    }
    if(saved){
     lastAlertUtc=utc;String text="有效温度 ";text+=String(s.temp.celsius,1);text+="℃，低于 ";text+=String(double(s.temperatureSettings.alertC10)/10.0,1);
     text+="℃已持续 ";text+=s.temperatureSettings.alertMinutes;text+=" 分钟。请查看暖气；此通知不会自动按键。";
     Blynk.logEvent("low_temperature",text);
    }
   }
  }
  vTaskDelay(pdMS_TO_TICKS(10));
 }
}
void setup(){
 pinMode(SERVO_PIN,OUTPUT);digitalWrite(SERVO_PIN,LOW);pinMode(LED_PIN,OUTPUT);digitalWrite(LED_PIN,LOW);
 Serial.begin(115200);delay(500);bootInfo=bootdiag::read();bootdiag::print(bootInfo,VERSION);gate=xSemaphoreCreateMutex();if(!gate){Serial.println("FATAL mutex; PWM OFF");return;}
 snprintf(bootSession,sizeof bootSession,"%08lX%08lX",(unsigned long)esp_random(),(unsigned long)esp_random());
 snprintf(pageToken,sizeof pageToken,"%08lX%08lX",(unsigned long)esp_random(),(unsigned long)esp_random());
 const bool profileReady=installConfirmedPositions();loadCalibration(profileReady);if(!profileReady)calibrationEditing=true;
 loadTemperatureSettings();sensor.begin();temperatureHistory.begin(millis());
 if(xTaskCreatePinnedToCore(motorTask,"button-motor",4096,nullptr,2,nullptr,1)!=pdPASS){controller.fault();Serial.println("FATAL motor task; PWM OFF");return;}
 Serial.printf("BOOT %s PWM OFF calibrated=%s release=%u press=%u; no startup motion\n",VERSION,controller.calibrated()?"yes":"no",controller.releaseUs(),controller.pressUs());
 WiFi.persistent(false);WiFi.mode(WIFI_AP_STA);WiFi.setHostname("esp32-button");
 const IPAddress ap(192,168,4,1);
 if(WiFi.softAPConfig(ap,ap,IPAddress(255,255,255,0))&&WiFi.softAP(AP_NAME,AP_PASSWORD,1,false,1)){
  server.on("/",HTTP_GET,[](){if(!apOnly())return;String html=FPSTR(PAGE);html.replace("{{TOKEN}}",pageToken);html.replace("{{SESSION}}",bootSession);
   server.sendHeader("Cache-Control","no-store");server.sendHeader("X-Frame-Options","DENY");server.sendHeader("Content-Security-Policy","default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; form-action 'self'");server.send(200,"text/html; charset=utf-8",html);});
  server.on("/state",HTTP_GET,[](){if(apOnly())sendState();});server.on("/action",HTTP_POST,action);
  server.on("/history",HTTP_GET,[](){if(apOnly())sendHistory();});
  server.onNotFound([](){
   if(server.method()==HTTP_GET){if(!apOnly())return;if(serveUiAsset(server,server.uri()))return;}
   server.send(404,"text/plain","Not found");
  });server.begin();webReady=true;
 }
 Serial.println("AP ESP32-Servo http://192.168.4.1/ ; only AP accepts HTTP. Sensor GPIO26.");
 // Reuse the previously verified ASK4 SSID spelling fallback, rather than
 // repeatedly attempting a configured name that is absent from the air.
 const int count=WiFi.scanNetworks();int selected=-1,alternative=-1;
 for(int i=0;i<count;++i){
  if(WiFi.SSID(i)==APARTMENT_SSID&&(selected<0||WiFi.RSSI(i)>WiFi.RSSI(selected)))selected=i;
  if(WiFi.SSID(i)=="ASK4 Resident"&&(alternative<0||WiFi.RSSI(i)>WiFi.RSSI(alternative)))alternative=i;
 }
 if(selected<0)selected=alternative;
 const String ssid=selected>=0?WiFi.SSID(selected):String(APARTMENT_SSID);
 const bool enterprise=selected>=0&&(WiFi.encryptionType(selected)==WIFI_AUTH_WPA2_ENTERPRISE||WiFi.encryptionType(selected)==WIFI_AUTH_WPA_ENTERPRISE||WiFi.encryptionType(selected)==WIFI_AUTH_WPA3_ENTERPRISE||WiFi.encryptionType(selected)==WIFI_AUTH_WPA2_WPA3_ENTERPRISE||WiFi.encryptionType(selected)==WIFI_AUTH_WPA3_ENT_192);
 Serial.printf("WiFi scan count=%d selected_present=%s fallback=%s enterprise=%s\n",count,selected>=0?"yes":"no",selected==alternative?"yes":"no",enterprise?"yes":"no");
 WiFi.scanDelete();WiFi.setAutoReconnect(true);if(!enterprise)WiFi.begin(ssid.c_str(),APARTMENT_PASSWORD);
 if(strlen(BLYNK_AUTH_TOKEN)==32&&strncmp(BLYNK_TEMPLATE_ID,"TMPL",4)==0){
  if(xTaskCreatePinnedToCore(cloudTask,"button-cloud",16384,nullptr,1,nullptr,0)!=pdPASS)Serial.println("Cloud task failed; local remains available.");
 }
}
void loop(){
 if(!gate){delay(100);return;}
 sensor.tick(millis());const auto r=sensor.reading(millis());temperatureHistory.update(r,millis());xSemaphoreTake(gate,portMAX_DELAY);measured=r;xSemaphoreGive(gate);temperatureTick(r,millis());
 if(webReady)server.handleClient();
 static bool wasWiFi=false;const bool wifi=WiFi.status()==WL_CONNECTED;
 if(wifi&&!wasWiFi){configTime(0,0,"time.cloudflare.com","time.google.com","pool.ntp.org");Serial.println("WiFi connected; NTP requested.");}wasWiFi=wifi;
 static uint32_t reported=0;static bool first=true;
 if(first||uint32_t(millis()-reported)>=5000){first=false;reported=millis();const Snapshot s=snapshot();char rom[17];sensor.romHex(rom);
  Serial.printf("STATUS version=%s pwm=%s phase=%s calibrated=%s WiFi=%s Blynk=%s DS18B20 rom=%s valid=%s ",VERSION,s.pwm?"ON":"OFF",button::phaseName(s.phase),s.calibrated?"yes":"no",wifi?"up":"down",cloudLive.load()?"up":"down",rom[0]?rom:"none",s.temp.valid?"yes":"no");
  if(s.temp.valid)Serial.printf("C=%.4f age_ms=%lu\n",s.temp.celsius,(unsigned long)(millis()-s.temp.measuredAt));else Serial.printf("error=%s\n",s.temp.error);
  Serial.printf("HEALTH uptime_ms=%lu free_heap=%lu min_heap=%lu reset_reason=%d\n",(unsigned long)millis(),(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getMinFreeHeap(),bootInfo.reason);
  Serial.printf("HISTORY_STATUS points=%u recorded_seconds=%lu ram_bytes=%u; RAM-only history\n",unsigned(temperatureHistory.size()),(unsigned long)temperatureHistory.recordedSeconds(),unsigned(sizeof temperatureHistory));
  Serial.printf("TEMP_CONTROL mode=%s preview_count=%lu watching_low=%s low_seconds=%lu fired_episode=%s alert_c10=%u alert_minutes=%u boost_c10=%u boost_minutes=%u press_count=%u cooldown_minutes=%u actual_auto=%s\n",temperatureModeName(s.temperatureMode),(unsigned long)s.previewCount,s.watchingLow?"yes":"no",(unsigned long)s.lowElapsedSeconds,s.firedEpisode?"yes":"no",s.temperatureSettings.alertC10,s.temperatureSettings.alertMinutes,s.temperatureSettings.boostC10,s.temperatureSettings.boostMinutes,s.temperatureSettings.pressCount,s.temperatureSettings.cooldownMinutes,ALLOW_AUTOMATIC_PRESS?"available":"locked");
  Serial.printf("AUTO_RESUME saved_mode=%s runtime_mode=%s state=%s wait_seconds=%lu pending=%s\n",temperatureModeName(s.savedMode),temperatureModeName(s.temperatureMode),resumeStateName(s.resumeState),(unsigned long)s.resumeWaitSeconds,s.autoPending?"yes":"no");
  Serial.printf("BATCH_STATUS completed_cycles=%u total_cycles=%u\n",s.completedCycles,s.totalCycles);
  Serial.printf("CALIBRATION_STATUS saved=%s release_us=%u press_us=%u\n",s.calibrated?"yes":"no",s.release,s.press);
  Serial.printf("PWM_READBACK gpio=25 commanded_us=%u hz=%lu duty=%lu (register only)\n",s.pulse,(unsigned long)s.hz,(unsigned long)s.duty);
  char diagnostic[160];sensor.diagnostics(diagnostic);Serial.printf("SENSOR %s wifi_status=%d\n",diagnostic,int(WiFi.status()));
 }
 // Read-only status command; no serial command can start a physical action.
 while(Serial.available())Serial.read();delay(2);
}
