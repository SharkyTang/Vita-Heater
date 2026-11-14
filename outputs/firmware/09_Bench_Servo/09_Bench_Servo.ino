// Manual bench positioning only. User confirmed the servo is away from the heater.
// AP-only: the Wi-Fi password controls access. No cloud, schedules, or auto sweep.
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "bench_control.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Select ESP32 Dev Module for the classic ESP32 board."
#endif

constexpr uint8_t SERVO_PIN = 25;
constexpr uint8_t LED_PIN = 23;
const char *AP_NAME = "ESP32-Servo";
#include "ap_secrets.h"
WebServer server(80);
SemaphoreHandle_t controlGate = nullptr; // Task mutex: never a spinlock around LEDC.
bench::Controller control;
std::atomic<bool> stationPresent{false};
std::atomic<bool> motorReady{false};
std::atomic<bool> motorFault{false};
std::atomic<bool> pwmActive{false};
char pageToken[17] = {};
char bootSession[17] = {};
bool webReady = false;
char serialLine[16] = {};
uint8_t serialLength = 0;
bool discardLine = false;

const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>舵机自由定位</title><style>
*{box-sizing:border-box}body{margin:0;background:#eef2f6;color:#142437;font-family:system-ui,-apple-system,sans-serif;padding:24px 16px}main{max-width:480px;margin:auto;background:white;border-radius:22px;padding:26px 22px;box-shadow:0 10px 32px #1424370d}h1{font-size:27px;margin:0 0 12px}p{line-height:1.6}.status{padding:12px 14px;border-radius:12px;background:#edf3ff;color:#153c83}.position{font-size:45px;text-align:center;font-variant-numeric:tabular-nums;margin:20px 0 4px}.caption{text-align:center;color:#536375;margin:0 0 16px}input[type=range]{width:100%;height:48px;accent-color:#1d55d5;touch-action:pan-y}.ends,.row{display:flex;justify-content:space-between;gap:12px}.ends{font-size:14px;color:#536375;margin-bottom:20px}.row button{flex:1}button{min-height:56px;border:0;border-radius:12px;font:inherit;font-size:19px;background:#e8eef8;color:#173963;cursor:pointer}button:focus-visible,input:focus-visible{outline:3px solid #142437;outline-offset:3px}.center{width:100%;margin:12px 0;background:#1d55d5;color:white}.stop{width:100%;background:#b32631;color:white;font-weight:650}.hint{font-size:14px;color:#536375}.offline{background:#fff0e3;color:#713c00}
</style></head><body><main><h1>舵机自由定位</h1>
<p class="hint">保持舵盘离开暖气按钮，周围留出摆动空间。</p>
<div id="status" class="status" role="status">正在连接，只读取状态…</div>
<div id="value" class="position">50</div><p class="caption">目标位置刻度</p>
<label for="position">左右拖动调节位置</label><input id="position" type="range" min="0" max="100" step="1" value="50" disabled>
<div class="ends"><span>0 · 一侧</span><span>50 · 中间</span><span>100 · 另一侧</span></div>
<div class="row"><button id="minus" type="button" disabled>−5</button><button id="plus" type="button" disabled>＋5</button></div>
<button id="center" class="center" type="button" disabled>回中并保持</button><button id="stop" class="stop" type="button">松力 / 停止控制</button>
<p class="hint">打开或刷新页面不会转动；拖动滑块或按位置按钮后才开始。页面连接正常时保持选定位置。</p>
<p class="hint">刻度不代表实测角度。松力只停发控制信号，不切断电源，也不保证自动回位。关闭页面或失联约 15 秒后会松力；再次手动调节即可恢复。</p>
<noscript><p>请启用浏览器 JavaScript 才能操作。</p></noscript>
</main><script>
'use strict';
const token='{{TOKEN}}',session='{{SESSION}}';
const slider=document.getElementById('position'),value=document.getElementById('value'),status=document.getElementById('status');
let generation=null,sequence=0,pending=null,inFlight=false,stopping=false,moveAbort=null,dragging=false,debounce=null,pageExpired=false;
function notice(text,bad=false){status.textContent=text;status.className='status'+(bad?' offline':'');}
function movementEnabled(enabled){
  slider.disabled=!enabled;
  for(const id of ['minus','plus','center'])document.getElementById(id).disabled=!enabled;
}
function expirePage(){
  pageExpired=true;pending=null;clearTimeout(debounce);if(moveAbort)moveAbort.abort();
  movementEnabled(false);notice('页面已过期，请刷新后再调节。',true);
}
function syncState(s){
  if(typeof s.session==='string'&&s.session!==session){expirePage();return;}
  if(!Number.isInteger(s.generation)||!Number.isInteger(s.sequence)||!Number.isFinite(s.position))return;
  if(pageExpired)return;
  if(generation!==null && s.generation<generation)return;
  if(generation!==s.generation){
    if(generation!==null){pending=null;clearTimeout(debounce);}
    generation=s.generation;sequence=s.sequence;
  }else sequence=Math.max(sequence,s.sequence);
  movementEnabled(!s.fault);
  if(!dragging&&!inFlight&&pending===null){slider.value=s.position;value.textContent=s.position;}
  if(s.fault)notice('控制任务已停，请拔下 USB 检查。',true);
  else notice(s.pwm?'正在保持位置，可继续调节':s.enabled?'指令已接受，正在开始保持位置…':'已松力；手动调节即可开始');
}
async function readState(){
  try{const r=await fetch('/state',{cache:'no-store'});if(!r.ok)throw new Error();syncState(await r.json());}
  catch(e){notice('连接暂时中断，请检查手机是否连接 ESP32-Servo。',true);}
}
async function pump(){
  if(inFlight||stopping||pageExpired||pending===null||generation===null)return;
  const intent=pending;pending=null;
  if(intent.generation!==generation)return;
  const position=intent.position;inFlight=true;
  const abort=new AbortController();moveAbort=abort;
  const body=new URLSearchParams({token,generation:String(generation),sequence:String(++sequence),position:String(position)});
  try{
    const r=await fetch('/target',{method:'POST',body,signal:abort.signal,cache:'no-store'});
    const s=await r.json();
    if(r.status===403){expirePage();return;}
    syncState(s);
    if(!r.ok)notice(r.status===403?'页面已过期，请刷新后再调节。':'这次指令未接受；再手动调节一次即可。',true);
  }catch(e){if(e.name!=='AbortError')notice('指令未确认，请查看舵机和连接状态。',true);}
  finally{if(moveAbort===abort)moveAbort=null;inFlight=false;if(pending!==null&&!stopping&&!pageExpired)pump();}
}
function choose(n,immediate=false){
  if(pageExpired){notice('页面已过期，请刷新后再调节。',true);return;}
  if(generation===null||stopping)return;
  const p=Math.max(0,Math.min(100,Math.round(n)));slider.value=p;value.textContent=p;pending={position:p,generation};
  clearTimeout(debounce);if(immediate)pump();else debounce=setTimeout(pump,100);
}
async function release(){
  stopping=true;pending=null;clearTimeout(debounce);if(moveAbort)moveAbort.abort();
  try{const r=await fetch('/release',{method:'POST',body:new URLSearchParams({token}),cache:'no-store'});if(!r.ok)throw new Error();syncState(await r.json());}
  catch(e){notice('松力指令未确认；需要立即停止时拔下 USB。',true);}
  finally{stopping=false;}
}
slider.addEventListener('pointerdown',()=>{dragging=true;});
slider.addEventListener('input',()=>choose(Number(slider.value)));
slider.addEventListener('change',()=>{dragging=false;choose(Number(slider.value),true);});
slider.addEventListener('pointercancel',()=>{dragging=false;});
document.getElementById('minus').addEventListener('click',()=>choose(Number(slider.value)-5,true));
document.getElementById('plus').addEventListener('click',()=>choose(Number(slider.value)+5,true));
document.getElementById('center').addEventListener('click',()=>choose(50,true));
document.getElementById('stop').addEventListener('click',release);
async function heartbeat(){
  if(generation===null||stopping||pageExpired||document.visibilityState!=='visible')return;
  try{const r=await fetch('/heartbeat',{method:'POST',body:new URLSearchParams({token,generation:String(generation)}),cache:'no-store'});if(r.ok)syncState(await r.json());}
  catch(e){notice('连接暂时中断，设备会在超时后松力。',true);}
}
document.addEventListener('visibilitychange',()=>{
  if(document.visibilityState!=='visible'){
    pending=null;clearTimeout(debounce);if(moveAbort)moveAbort.abort();
    navigator.sendBeacon('/release',new URLSearchParams({token}));
  }else readState();
});
window.addEventListener('pagehide',()=>{navigator.sendBeacon('/release',new URLSearchParams({token}));});
readState();setInterval(readState,2000);setInterval(heartbeat,3000);
</script></body></html>)HTML";

bool readUInt(const String &s,uint32_t &out) {
  if(s.length()==0||s.length()>10)return false;
  uint32_t n=0;
  for(size_t i=0;i<s.length();++i){
    if(s[i]<'0'||s[i]>'9')return false;
    const uint8_t digit=static_cast<uint8_t>(s[i]-'0');
    if(n>(UINT32_MAX-digit)/10UL)return false;
    n=n*10UL+digit;
  }
  out=n;return true;
}

void sendState(int code=200) {
  xSemaphoreTake(controlGate,portMAX_DELAY);
  const bool enabled=control.enabled();
  const uint16_t pulse=control.pulseUs();
  const uint8_t position=control.targetPosition();
  const uint32_t generation=control.generation();
  const uint32_t sequence=control.sequence();
  xSemaphoreGive(controlGate);
  String json="{\"session\":\"";json+=bootSession;json+="\",\"enabled\":";json+=enabled?"true":"false";
  json+=",\"pwm\":";json+=pwmActive.load()?"true":"false";
  json+=",\"fault\":";json+=motorFault.load()?"true":"false";
  json+=",\"position\":";json+=position;
  json+=",\"pulse\":";json+=pulse;
  json+=",\"generation\":";json+=generation;
  json+=",\"sequence\":";json+=sequence;json+="}";
  server.sendHeader("Cache-Control","no-store");
  server.send(code,"application/json; charset=utf-8",json);
}

bool validToken() {
  if(server.arg("token")!=pageToken){
    server.sendHeader("Cache-Control","no-store");
    server.send(403,"application/json","{\"error\":\"Reload the device page\"}");return false;
  }
  return true;
}

void showPage(){
  String html=FPSTR(PAGE);html.replace("{{TOKEN}}",pageToken);html.replace("{{SESSION}}",bootSession);
  server.sendHeader("Cache-Control","no-store");
  server.sendHeader("X-Frame-Options","DENY");
  server.sendHeader("Content-Security-Policy","default-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-inline'; frame-ancestors 'none'; form-action 'self'");
  server.send(200,"text/html; charset=utf-8",html);
}

void moveRequest(){
  if(!validToken())return;
  uint32_t generation,sequence,position;
  if(!readUInt(server.arg("generation"),generation)||!readUInt(server.arg("sequence"),sequence)
      ||!readUInt(server.arg("position"),position)||position>100){sendState(400);return;}
  if(!motorReady.load()||motorFault.load()){sendState(503);return;}
  xSemaphoreTake(controlGate,portMAX_DELAY);
  const bench::Result result=control.setTarget(static_cast<int>(position),generation,sequence,millis());
  xSemaphoreGive(controlGate);
  sendState(result==bench::Result::Accepted?200:409);
}

void heartbeatRequest(){
  if(!validToken())return;
  uint32_t generation;
  if(!readUInt(server.arg("generation"),generation)){sendState(400);return;}
  xSemaphoreTake(controlGate,portMAX_DELAY);
  control.heartbeat(generation,millis()); // A heartbeat never enables PWM.
  xSemaphoreGive(controlGate);
  sendState();
}

void releaseRequest(){
  if(!validToken())return;
  xSemaphoreTake(controlGate,portMAX_DELAY);
  control.release(); // Revoke old-generation targets, including delayed HTTP.
  xSemaphoreGive(controlGate);
  sendState();
}

bool disablePwm(){
  bool ok=true;
  if(pwmActive.exchange(false)){
    ok=ledcWrite(SERVO_PIN,0);
    ok=ledcDetach(SERVO_PIN)&&ok;
  }
  pinMode(SERVO_PIN,OUTPUT);digitalWrite(SERVO_PIN,LOW);
  return ok;
}

void motorTask(void*){
  motorReady.store(true);
  uint16_t writtenPulse=0;
  for(;;){
    // Serialize each output update with release/timeout/session mutations.
    // This is a FreeRTOS mutex; no network or Serial operations occur under it.
    xSemaphoreTake(controlGate,portMAX_DELAY);
    control.tick(millis(),stationPresent.load());
    const bool enabled=control.enabled();
    const uint16_t pulse=control.pulseUs();
    bool ok=true;
    if(motorFault.load()||!enabled){
      ok=disablePwm();writtenPulse=0;
    }else{
      if(!pwmActive.load()){
        ok=ledcAttach(SERVO_PIN,50,16);
        if(ok)pwmActive.store(true);
      }
      if(ok&&pulse!=writtenPulse){
        const uint32_t duty=(static_cast<uint32_t>(pulse)*65536UL+10000UL)/20000UL;
        ok=ledcWrite(SERVO_PIN,duty);
        if(ok)writtenPulse=pulse;
      }
    }
    if(!ok){disablePwm();motorFault.store(true);control.release();}
    xSemaphoreGive(controlGate);
    vTaskDelay(1);
  }
}
void networkEvent(WiFiEvent_t event,WiFiEventInfo_t){
  if(event==ARDUINO_EVENT_WIFI_AP_STACONNECTED)stationPresent.store(true);
  else if(event==ARDUINO_EVENT_WIFI_AP_STADISCONNECTED){
    stationPresent.store(false);
    xSemaphoreTake(controlGate,portMAX_DELAY);control.release();xSemaphoreGive(controlGate);
  }
}

void readSerial(){
  uint8_t budget=32;
  while(budget--&&Serial.available()>0){
    const char ch=static_cast<char>(Serial.read());
    if(ch=='\r'||ch=='\n'){
      if(!discardLine){
        serialLine[serialLength]='\0';
        if(strcmp(serialLine,"STOP")==0){
          xSemaphoreTake(controlGate,portMAX_DELAY);control.release();xSemaphoreGive(controlGate);
          Serial.println("Bench release requested. PWM off is not a power cutoff.");
        }else if(serialLength!=0)Serial.println("Bench positioning ready. No movement requested. Use phone slider; STOP releases PWM.");
      }
      serialLength=0;discardLine=false;
    }else if(!discardLine){
      if(ch>=' '&&ch<='~'&&serialLength<sizeof(serialLine)-1)serialLine[serialLength++]=ch;
      else{serialLength=0;discardLine=true;}
    }
  }
}

void setup(){
  pinMode(SERVO_PIN,OUTPUT);digitalWrite(SERVO_PIN,LOW);
  pinMode(LED_PIN,OUTPUT);digitalWrite(LED_PIN,LOW);
  Serial.begin(115200);delay(500);
  controlGate=xSemaphoreCreateMutex();
  if(controlGate==nullptr){motorFault.store(true);Serial.println("Control mutex failed. PWM remains OFF.");return;}
  snprintf(pageToken,sizeof(pageToken),"%08lX%08lX",static_cast<unsigned long>(esp_random()),static_cast<unsigned long>(esp_random()));
  snprintf(bootSession,sizeof(bootSession),"%08lX%08lX",static_cast<unsigned long>(esp_random()),static_cast<unsigned long>(esp_random()));
  if(xTaskCreatePinnedToCore(motorTask,"bench-servo",4096,nullptr,2,nullptr,1)!=pdPASS){
    motorFault.store(true);Serial.println("Motor task failed. No PWM; unplug USB before inspection.");return;
  }
  WiFi.persistent(false);
  WiFi.onEvent(networkEvent);
  if(!WiFi.mode(WIFI_AP)){Serial.println("Hotspot initialization failed; PWM stays OFF.");return;}
  const IPAddress ap(192,168,4,1);
  if(!WiFi.softAPConfig(ap,ap,IPAddress(255,255,255,0))||!WiFi.softAP(AP_NAME,AP_PASSWORD,1,false,1)){
    Serial.println("Hotspot failed; PWM stays OFF.");return;
  }
  server.on("/",HTTP_GET,showPage);
  server.on("/state",HTTP_GET,[](){sendState();});
  server.on("/target",HTTP_POST,moveRequest);
  server.on("/heartbeat",HTTP_POST,heartbeatRequest);
  server.on("/release",HTTP_POST,releaseRequest);
  server.on("/favicon.ico",HTTP_GET,[](){server.send(204,"text/plain","");});
  server.onNotFound([](){server.send(404,"text/plain","Page not found");});
  server.begin();webReady=true;
  Serial.println("Bench positioning firmware ready. Startup PWM OFF. No ARM/code/reset needed for manual positioning.");
  Serial.println("Phone Wi-Fi: ESP32-Servo; control page: http://192.168.4.1/");
  Serial.println("Range is 1000..2000us, not a measured angle. Keep the horn away from the heater and obstructions.");
}

void loop(){
  if(controlGate==nullptr){delay(100);return;}
  readSerial();
  if(webReady)server.handleClient();
  static uint32_t lastReport=0;
  if(static_cast<uint32_t>(millis()-lastReport)>=10000){
    lastReport=millis();
    xSemaphoreTake(controlGate,portMAX_DELAY);
    const bool enabled=control.enabled();const uint16_t pulse=control.pulseUs();
    xSemaphoreGive(controlGate);
    Serial.printf("Bench status: hotspot=%s; station=%s; control=%s; PWM=%s; command=%uus; fault=%s\n",
      webReady?"ready":"not ready",stationPresent.load()?"connected":"none",enabled?"holding":"released",
      pwmActive.load()?"on":"off",pulse,motorFault.load()?"yes":"no");
  }
  delay(2);
}
