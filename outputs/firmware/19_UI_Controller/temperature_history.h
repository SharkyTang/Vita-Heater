#pragma once
#include <stdint.h>
#include <stddef.h>
#include "temperature_policy.h"

// Loop-owned RAM history. This policy has no storage, network, clock or motor
// dependencies. A restart creates an empty history; missing minutes stay null.
namespace temperature_history {
constexpr uint16_t kCapacity=1440;
constexpr uint32_t kIntervalMs=60000;
struct Point {uint32_t ageSeconds;bool valid;float celsius;};
class History {
 public:
  History():head_(0),size_(0),lastNow_(0),lastMeasuredAt_(0),elapsedMs_(0),
            minute_(0),started_(false),haveMeasurement_(false){}
  void begin(uint32_t now){
   for(auto& slot:slots_)slot=Slot{};
   head_=0;size_=1;lastNow_=now;lastMeasuredAt_=0;elapsedMs_=minute_=0;
   started_=true;haveMeasurement_=false;
  }
  // Incremental unsigned deltas retain ordinary millis() wrap without using
  // NTP. Out-of-order caller timestamps must never advance the ring.
  bool advance(uint32_t now){
   if(!started_){begin(now);return true;}
   const uint32_t delta=uint32_t(now-lastNow_);
   if(delta>=0x80000000UL)return false;
   lastNow_=now;elapsedMs_+=delta;
   const uint64_t target=elapsedMs_/kIntervalMs;
   const uint64_t steps=target-minute_;
   if(steps>=kCapacity){
    for(auto& slot:slots_)slot=Slot{};
    head_=0;size_=kCapacity;
   }else{
    for(uint16_t i=0;i<uint16_t(steps);++i){
     head_=uint16_t((head_+1)%kCapacity);slots_[head_]=Slot{};
     if(size_<kCapacity)++size_;
    }
   }
   minute_=target;return true;
  }
  // A delayed, but still fresh, conversion is attributed to its actual minute,
  // not the minute in which an HTTP response happened to finish. Repeated
  // loop reads of the same measuredAt cannot overweight a minute's average.
  bool update(const temperature::Reading& input,uint32_t now){
   if(!advance(now))return false;
   const auto reading=temperature::fresh(input,now);
   if(!reading.valid)return false;
   if(haveMeasurement_){
    const uint32_t step=uint32_t(reading.measuredAt-lastMeasuredAt_);
    if(step==0||step>=0x80000000UL)return false;
   }
   const uint32_t age=uint32_t(now-reading.measuredAt);
   if(uint64_t(age)>elapsedMs_)return false;
   const uint64_t sampleElapsed=elapsedMs_-age;
   const uint64_t sampleMinute=sampleElapsed/kIntervalMs;
   const uint64_t back=minute_-sampleMinute;
   if(back>=size_)return false;
   auto& slot=slots_[(head_+kCapacity-uint16_t(back))%kCapacity];
   // The actual sensor supplies about twelve samples/minute; this bound also
   // keeps malformed high-rate callers from overflowing the fixed record.
   if(slot.count==UINT16_MAX)return false;
   slot.sum+=reading.celsius;++slot.count;
   slot.lastOffsetMs=uint16_t(sampleElapsed%kIntervalMs);
   lastMeasuredAt_=reading.measuredAt;haveMeasurement_=true;return true;
  }
  uint16_t size()const{return size_;}
  uint32_t recordedSeconds()const{
   const uint64_t seconds=elapsedMs_/1000;
   return seconds>86400?86400:uint32_t(seconds);
  }
  // Chronological order, including the current (partial) minute. Null slots
  // use their real minute boundary; valid points use the latest sample time.
  bool point(uint16_t index,Point& out)const{
   if(index>=size_)return false;
   const uint16_t slotIndex=uint16_t((head_+kCapacity-size_+1+index)%kCapacity);
   const auto& slot=slots_[slotIndex];
   const uint64_t minute=minute_-uint64_t(size_-1-index);
   const uint64_t at=minute*kIntervalMs+(slot.count?slot.lastOffsetMs:0);
   out={uint32_t((elapsedMs_-at)/1000),slot.count!=0,slot.count?slot.sum/slot.count:0.0f};
   return true;
  }
 private:
  struct Slot {float sum;uint16_t count,lastOffsetMs;};
  Slot slots_[kCapacity]{};
  uint16_t head_,size_;uint32_t lastNow_,lastMeasuredAt_;
  uint64_t elapsedMs_,minute_;bool started_,haveMeasurement_;
};
static_assert(sizeof(History)<=12*1024,"History RAM exceeds agreed 12KB budget");
} // namespace temperature_history
