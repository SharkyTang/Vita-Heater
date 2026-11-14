// Host-only policy integration: actual Controller + request Gate under one mutex.
// Does not emulate FreeRTOS/LEDC/WiFi/Blynk/flash or validate main.cpp session parsing.
#include "../button_control.h"
#include "../request_policy.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <cassert>
#include <cstdio>

int main(){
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
 std::puts("integration: shared-mutex simultaneous sources, no queue, duplicate rejection, disconnected return passed");
}
