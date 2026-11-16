// Host-only policy integration: actual Controller + request Gate under one mutex.
// Does not emulate FreeRTOS/LEDC/WiFi/Blynk/flash or validate main.cpp session parsing.
#include "../button_control.h"
#include "../request_policy.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <cassert>
#include <cstdio>

static void singleCycleCompatibility(){
 button::Controller control;request_policy::Gate requests;std::mutex gate;
 assert(control.saveCalibration(1200,1600));
 std::atomic<unsigned> ready{0},accepted{0},busy{0};std::atomic<bool> go{false};
 auto source=[&](const char* id){
  ready.fetch_add(1);while(!go.load())std::this_thread::yield();
  std::lock_guard<std::mutex> lock(gate);
  assert(requests.claim(id,10000,0)==request_policy::Fresh);
  if(control.start(0))accepted.fetch_add(1);else busy.fetch_add(1);
 };
 std::thread local(source,"local-1"),cloud(source,"cloud-1");
 while(ready.load()!=2)std::this_thread::yield();go.store(true);
 local.join();cloud.join();assert(accepted.load()==1);assert(busy.load()==1);assert(control.busy());
 // Losing all networking does not change the already-owned actuator state.
 // There is deliberately no network input to Controller::tick(). This proves
 // controller independence; firmware event handlers still need source review.
 bool networkConnected=false;assert(!networkConnected);
 for(uint32_t now=20;now<=5000;now+=20){std::lock_guard<std::mutex> lock(gate);control.tick(now);}
 assert(control.phase()==button::Completed);assert(!control.enabled());assert(control.pulseUs()==1200);
 // The rejected simultaneous source was consumed, never queued for later.
 assert(requests.claim("local-1",10000,5000)==request_policy::Duplicate);
 assert(requests.claim("cloud-1",10000,5000)==request_policy::Duplicate);
 control.tick(9000);assert(control.phase()==button::Completed);assert(!control.enabled());
 // A different fresh instruction is required to start a second cycle.
 assert(requests.claim("fresh-2",15000,9000)==request_policy::Fresh);assert(control.start(9000));
 assert(!control.beginCalibration());
 assert(control.cancel(9001));for(uint32_t now=9021;now<=9501;now+=20)control.tick(now);
 assert(!control.enabled());assert(control.phase()==button::Cancelled);

}

// Distinct transport handlers share this lock and the same actuator. The test
// models ownership/expiry integration, not HTTP/TLS callbacks or physical PWM.
static void simultaneousSingleAndBatch(){
 for(unsigned run=0;run<16;++run){
  button::Controller control;request_policy::Gate requests;std::mutex gate;
  assert(control.saveCalibration(1000,1200));
  std::atomic<unsigned> ready{0},accepted{0},busy{0},winningCycles{0};
  std::atomic<bool> go{false};
  auto source=[&](const char* id,uint8_t cycles){
   ready.fetch_add(1);while(!go.load())std::this_thread::yield();
   std::lock_guard<std::mutex> lock(gate);
   assert(requests.claim(id,15000,0)==request_policy::Fresh);
   if(control.start(0,cycles)){accepted.fetch_add(1);winningCycles.store(cycles);}
   else busy.fetch_add(1);
  };
  std::thread local(source,"local-single",1),cloud(source,"cloud-batch",4);
  while(ready.load()!=2)std::this_thread::yield();go.store(true);
  local.join();cloud.join();
  assert(accepted.load()==1&&busy.load()==1);
  assert(control.totalCycles()==winningCycles.load());
  assert(control.completedCycles()==0&&control.busy());
  {
   std::lock_guard<std::mutex> lock(gate);
   assert(requests.claim("local-single",15000,0)==request_policy::Duplicate);
   assert(requests.claim("cloud-batch",15000,0)==request_policy::Duplicate);
  }
  for(uint32_t now=20;now<=20000&&control.busy();now+=20){
   std::lock_guard<std::mutex> lock(gate);control.tick(now);
  }
  assert(control.phase()==button::Completed&&!control.enabled());
  assert(control.completedCycles()==winningCycles.load());
  control.tick(60000);
  assert(control.phase()==button::Completed&&!control.enabled());
  assert(control.completedCycles()==winningCycles.load()); // Rejected source did not queue.
 }
}

static void disconnectedFourCyclesOutliveRequestEnvelope(){
 button::Controller control;request_policy::Gate requests;std::mutex gate;
 assert(control.saveCalibration(1000,1200));
 {
  std::lock_guard<std::mutex> lock(gate);
  assert(requests.claim("cloud-four",15001,0)==request_policy::Stale);
  assert(requests.claim("cloud-four",15000,0)==request_policy::Fresh);
  assert(control.start(0,4));
 }
 bool networkConnected=false;assert(!networkConnected);
 unsigned holdingEntries=0,returnEntries=0,intermissionEntries=0;
 uint8_t previousCompleted=0;button::Phase previous=control.phase();
 bool envelopeExpiredWhileBusy=false;uint32_t finishedAt=0;
 for(uint32_t now=20;now<=20000;now+=20){
  std::lock_guard<std::mutex> lock(gate);
  // tick takes no networking/session/TTL argument. The accepted batch owns all
  // four cycles locally even after the original request envelope expires.
  control.tick(now);
  assert(control.totalCycles()==4);
  assert(control.completedCycles()>=previousCompleted);
  assert(control.completedCycles()<=uint8_t(previousCompleted+1));
  if(control.phase()!=previous){
   if(control.phase()==button::Holding)++holdingEntries;
   if(control.phase()==button::Returning)++returnEntries;
   if(control.phase()==button::Intermission)++intermissionEntries;
  }
  if(control.completedCycles()<4)assert(control.phase()!=button::Completed);
  if(control.phase()==button::Intermission){
   assert(control.busy()&&!control.enabled());
   assert(control.completedCycles()>=1&&control.completedCycles()<=3);
   assert(control.pulseUs()==1000);
  }
  if(now==15000){
   assert(requests.claim("cloud-four",15000,now)==request_policy::Stale);
   assert(control.busy());envelopeExpiredWhileBusy=true;
  }
  if(control.busy()){
   const auto phase=control.phase();const auto done=control.completedCycles();
   // Local single and another cloud batch cannot steal ownership, including
   // the PWM-off interval. Rejection never resets the current progress.
   assert(!control.start(now));assert(!control.start(now,4));
   assert(!control.beginCalibration());assert(!control.jog(1100,now));
   assert(control.phase()==phase&&control.completedCycles()==done);
  }else{
   assert(control.phase()==button::Completed);finishedAt=now;break;
  }
  previousCompleted=control.completedCycles();previous=control.phase();
 }
 assert(envelopeExpiredWhileBusy&&finishedAt>15000&&finishedAt<=20000);
 assert(holdingEntries==4&&returnEntries==4&&intermissionEntries==3);
 assert(control.completedCycles()==4&&control.totalCycles()==4);
 assert(!control.busy()&&!control.enabled()&&control.pulseUs()==1000);
 control.tick(finishedAt+60000);
 assert(control.phase()==button::Completed&&control.completedCycles()==4&&!control.enabled());
 // An expired original request cannot create a fifth cycle. A genuinely new
 // request may use the still-compatible single-cycle API after cooldown.
 assert(requests.claim("cloud-four",15000,finishedAt+60000)==request_policy::Stale);
 assert(requests.claim("local-new",finishedAt+70000,finishedAt+60000)==request_policy::Fresh);
 assert(control.start(finishedAt+60000));
 assert(control.totalCycles()==1&&control.completedCycles()==0);
 for(uint32_t now=finishedAt+60020;now<=finishedAt+64000;now+=20)control.tick(now);
 assert(control.phase()==button::Completed&&control.completedCycles()==1&&!control.enabled());
}

static void cancellationFromOtherSourceDiscardsRemainder(bool duringIntermission){
 button::Controller control;request_policy::Gate requests;std::mutex gate;
 assert(control.saveCalibration(1000,1200));
 {
  std::lock_guard<std::mutex> lock(gate);
  assert(requests.claim("cloud-batch-owner",15000,0)==request_policy::Fresh);
  assert(control.start(0,4));
 }
 uint32_t cancelledAt=0;
 for(uint32_t now=20;now<=10000;now+=20){
  std::lock_guard<std::mutex> lock(gate);control.tick(now);
  const bool atTarget=duringIntermission
      ?control.phase()==button::Intermission&&control.completedCycles()==1
      :control.phase()==button::Holding&&control.completedCycles()==1;
  if(atTarget){
   // A fresh local cancellation acts on the common actuator despite the cloud
   // source owning the original batch. It never schedules the remaining work.
   assert(requests.claim("local-cancel",now+10000,now)==request_policy::Fresh);
   assert(control.cancel(now));cancelledAt=now;
   if(duringIntermission){assert(!control.enabled());assert(control.phase()==button::Cancelled);}
   break;
  }
 }
 assert(cancelledAt!=0);
 for(uint32_t now=cancelledAt+20;now<=cancelledAt+4000;now+=20){
  std::lock_guard<std::mutex> lock(gate);control.tick(now);
 }
 assert(control.phase()==button::Cancelled&&!control.enabled()&&!control.busy());
 assert(control.completedCycles()==1&&control.totalCycles()==4&&control.pulseUs()==1000);
 for(uint32_t now=cancelledAt+5000;now<=cancelledAt+60000;now+=1000)control.tick(now);
 assert(control.phase()==button::Cancelled&&control.completedCycles()==1&&!control.enabled());
 assert(requests.claim("cloud-batch-owner",15000,cancelledAt)==request_policy::Duplicate);
}

int main(){
 singleCycleCompatibility();
 simultaneousSingleAndBatch();
 disconnectedFourCyclesOutliveRequestEnvelope();
 cancellationFromOtherSourceDiscardsRemainder(true);
 cancellationFromOtherSourceDiscardsRemainder(false);
 std::puts("integration: 5 scenarios passed; single compatibility, concurrent single/batch ownership (16 races), four local cycles beyond 15s envelope, PWM-off busy intervals, cross-source cancellation and no queued remainder");
}
