#pragma once
#include <stdint.h>
#include "temperature_policy.h"

// Pure temperature policy: Fire is an ephemeral decision, not a motion or a
// queue. The owner decides whether Preview records it or On requests hardware.
namespace temperature_rules {
struct Settings {
  uint16_t alertC10,alertMinutes,boostC10,boostMinutes,pressCount,cooldownMinutes;
  Settings(uint16_t alert=180,uint16_t alertM=10,uint16_t boost=180,
           uint16_t boostM=5,uint16_t count=4,uint16_t cooldownM=10)
      :alertC10(alert),alertMinutes(alertM),boostC10(boost),boostMinutes(boostM),
       pressCount(count),cooldownMinutes(cooldownM){}
};
struct Stored { uint32_t magic; Settings settings; uint32_t checksum; };
static const uint32_t kMagic=0x54523130UL;
static_assert(sizeof(Settings)==12,"Settings storage layout changed");
static_assert(sizeof(Stored)==20,"Stored storage layout changed");
inline bool validate(const Settings& s){
 return s.alertC10>=50&&s.alertC10<=300&&s.boostC10>=50&&s.boostC10<=300&&
        s.alertMinutes>=1&&s.alertMinutes<=60&&s.boostMinutes>=1&&s.boostMinutes<=60&&
        s.pressCount>=1&&s.pressCount<=4&&s.cooldownMinutes>=10&&s.cooldownMinutes<=180;
}
namespace detail {
inline uint32_t byte(uint32_t hash,uint8_t n){return (hash^n)*16777619UL;}
inline uint32_t word(uint32_t hash,uint16_t n){return byte(byte(hash,uint8_t(n)),uint8_t(n>>8));}
}
// Field-wise FNV-1a checksum. Explicit byte ordering excludes compiler padding.
inline uint32_t checksum(const Stored& v){
 uint32_t h=2166136261UL;
 for(unsigned shift=0;shift<32;shift+=8)h=detail::byte(h,uint8_t(v.magic>>shift));
 h=detail::word(h,v.settings.alertC10);h=detail::word(h,v.settings.alertMinutes);
 h=detail::word(h,v.settings.boostC10);h=detail::word(h,v.settings.boostMinutes);
 h=detail::word(h,v.settings.pressCount);return detail::word(h,v.settings.cooldownMinutes);
}
inline bool encode(const Settings& s,Stored& out){
 if(!validate(s)){out=Stored{};return false;}
 Stored v={kMagic,s,0};v.checksum=checksum(v);out=v;return true;
}
// Failure leaves out unchanged. The caller must use only successful decodes.
inline bool decode(const Stored& v,Settings& out){
 if(v.magic!=kMagic||!validate(v.settings)||v.checksum!=checksum(v))return false;
 out=v.settings;return true;
}
enum Mode { Off, Preview, On };
enum Decision { None, Fire };
class Rule {
 public:
  Rule():settings_(),mode_(Off),fired_(false),tracking_(false),hasFire_(false),
         observed_(false),lowAt_(0),lastFireAt_(0),observedAt_(0){}
  bool configure(const Settings& s){
   if(!validate(s))return false;
   settings_=s;tracking_=false;return true;
  }
  bool setMode(Mode mode,uint32_t now){
   if(mode!=Off&&mode!=Preview&&mode!=On)return false;
   if(mode_!=mode){
    mode_=mode;tracking_=false;
    // A real mode transition starts a new observation window. Repeating the
    // same mode cannot hide a missing-sample gap or restart a running timer.
    observed_=true;observedAt_=now;
   }
   return true;
  }
  Mode mode()const{return mode_;}
  // Compatibility status only: the previous observation window qualified.
  // It never locks out a new full window after the normal interval expires.
  bool firedEpisode()const{return fired_;}
  bool watchingLow()const{return tracking_;}
  uint32_t lowElapsedMs(uint32_t now)const{return tracking_?uint32_t(now-lowAt_):0;}
  bool cooling(uint32_t now)const{
   return hasFire_&&uint32_t(now-lastFireAt_)<uint32_t(settings_.cooldownMinutes)*60000UL;
  }
  const Settings& settings()const{return settings_;}
  Decision update(const temperature::Reading& reading,uint32_t now){
   if(observed_&&uint32_t(now-observedAt_)>temperature::kStaleMs)tracking_=false;
   observed_=true;observedAt_=now;
   const auto r=temperature::fresh(reading,now);
   if(!r.valid){tracking_=false;return None;}
   // Neither disabled time nor any part of the cooldown can satisfy a later
   // low-temperature window. Mode/configuration changes preserve lastFireAt_.
   if(mode_==Off||cooling(now)){tracking_=false;return None;}
   const float threshold=float(settings_.boostC10)/10.0f;
   if(r.celsius>=threshold){tracking_=false;fired_=false;return None;}
   if(!tracking_){tracking_=true;fired_=false;lowAt_=now;return None;}
   if(uint32_t(now-lowAt_)<uint32_t(settings_.boostMinutes)*60000UL)return None;
   // A completed window is consumed even if the owner rejects the request.
   // A repeat needs the entire interval followed by a new complete window;
   // temperature recovery above the threshold is not required.
   tracking_=false;fired_=true;
   hasFire_=true;lastFireAt_=now;return Fire;
  }
 private:
  Settings settings_;Mode mode_;bool fired_,tracking_,hasFire_,observed_;
  uint32_t lowAt_,lastFireAt_,observedAt_;
};
} // namespace temperature_rules
