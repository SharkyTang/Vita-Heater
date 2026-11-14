#!/usr/bin/env python3
"""Host-check actual firmware request/motor functions, with simulated GPIO/clock.
This does not test FreeRTOS scheduling, Wi-Fi transport, or physical motion.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'main.cpp').read_text()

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
#include <atomic>
#include <mutex>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
uint32_t clockMs=0; uint32_t millis(){return clockMs;}
constexpr int portMAX_DELAY=0,OUTPUT=1,LOW=0,SERVO_PIN=25,V1=1,V8=8;
std::mutex mutex; auto gate=&mutex;
void xSemaphoreTake(std::mutex* m,int){m->lock();} void xSemaphoreGive(std::mutex* m){m->unlock();}
size_t strlcpy(char* to,const char* from,size_t size){size_t n=std::strlen(from);if(size){std::memcpy(to,from,n<size-1?n:size-1);to[n<size-1?n:size-1]=0;}return n;}
button::Controller controller;request_policy::Gate requests;
std::atomic<bool> pwm{false},motorReady{true},cloudLive{true};std::atomic<uint32_t> cloudEpoch{1};
char bootSession[17]="LOCAL",cloudSession[30]="CLOUD-1";
char activeId[65]{},activeSession[30]{},receiptId[65]{},receiptSession[30]{},receiptResult[24]="idle";
bool activeCloud=false,calibrationSaving=false,calibrationEditing=false;
uint32_t receiptRevision=0,pwmDutyReadback=0,pwmHzReadback=0;
uint8_t receiptCompleted=0,receiptTotal=0,activeCompleted=0;
bool failAttach=false,failWrite=false,failDetach=false;
unsigned attachments=0,detachments=0; uint32_t duty=0;
bool ledcAttach(int,uint32_t hz,int bits){CHECK(hz==50&&bits==16);++attachments;return !failAttach;}
bool ledcWrite(int,uint32_t d){duty=d;return !failWrite;}
bool ledcDetach(int){++detachments;return !failDetach;}
uint32_t ledcRead(int){return duty;}uint32_t ledcReadFreq(int){return 50;}
void pinMode(int,int){}void digitalWrite(int,int){}
uint32_t esp_random(){static uint32_t r=0;return ++r;}
struct Cloud{std::vector<int> resets;void virtualWrite(int pin,int value){CHECK(value==0);resets.push_back(pin);}}Blynk;
struct Param{const char* value;const char* asStr()const{return value;}};
#define BLYNK_WRITE(pin) void handler_##pin(const Param& param)
'''
functions = '\n\n'.join(function(m) for m in (
    'void receipt(', 'const char* press(', 'bool disablePwm(', 'void motorStep(',
    'void manualCloudPress(', 'BLYNK_WRITE(V1)', 'BLYNK_WRITE(V8)'))
tests = r'''
void advance(uint32_t until){for(;clockMs<=until;clockMs+=20)motorStep();}
void reset(){
 failAttach=failWrite=failDetach=false;disablePwm();controller=button::Controller();requests=request_policy::Gate();
 activeId[0]=receiptId[0]=0;receiptCompleted=receiptTotal=activeCompleted=0;clockMs=0;
 motorReady=true;cloudLive=true;cloudEpoch=1;calibrationEditing=calibrationSaving=false;
 CHECK(controller.saveCalibration(1000,1200));motorStep();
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
 CHECK(!strcmp(press(bootSession,"bad-count",10000,false,0,3),"invalid")&&!controller.busy());
 std::printf("main flow: %u checks passed; actual firmware manual/request/motor functions with simulated GPIO and clock\n",checks);
}
'''
with tempfile.TemporaryDirectory(prefix='esp32-main-flow-') as td:
    cpp = Path(td) / 'main_flow.cpp'
    binary = Path(td) / 'main_flow'
    cpp.write_text(prelude + '\n' + functions + '\n' + tests)
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-pthread','-I',str(root),str(cpp),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
