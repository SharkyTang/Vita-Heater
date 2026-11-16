#pragma once
#include <stdint.h>
#include "temperature_rules.h"

// Pure persistence/boot cooldown policy. This header neither writes storage nor
// starts movement. The owner must verify journal readback before recordAttempt.
namespace auto_resume {
static const uint32_t kConfigMagic=0x41523132UL,kJournalMagic=0x414A3132UL;
static const uint32_t kMinCooldownSeconds=600,kMaxCooldownSeconds=10800;
// Missing/untrusted boot history waits ten local minutes. This is independent
// of the normal 10..180 minute interval stored in configuration and journals.
static const uint32_t kBootFallbackSeconds=600;
static const uint32_t kMinUTC=1704067200UL,kMaxUTC=4102444800UL;
static const uint32_t kMaxTrustedGapSeconds=7UL*86400UL,kClockToleranceSeconds=300;
struct Config {
 uint32_t magic;temperature_rules::Settings settings;uint16_t mode,reserved;uint32_t checksum;
};
struct Journal {uint32_t magic,lastAttemptUTC,cooldownSeconds,checksum;};
static_assert(sizeof(Config)==24,"Config storage layout changed");
static_assert(sizeof(Journal)==16,"Journal storage layout changed");
inline bool validUTC(uint32_t utc){return utc>=kMinUTC&&utc<=kMaxUTC;}
inline bool validCooldown(uint32_t seconds){return seconds>=kMinCooldownSeconds&&seconds<=kMaxCooldownSeconds;}
inline bool validMode(uint16_t mode){return mode<=uint16_t(temperature_rules::On);}
namespace detail {
inline uint32_t word32(uint32_t h,uint32_t v){for(unsigned n=0;n<32;n+=8)h=temperature_rules::detail::byte(h,uint8_t(v>>n));return h;}
}
inline uint32_t checksum(const Config& v){
 uint32_t h=detail::word32(2166136261UL,v.magic);
 h=temperature_rules::detail::word(h,v.settings.alertC10);h=temperature_rules::detail::word(h,v.settings.alertMinutes);
 h=temperature_rules::detail::word(h,v.settings.boostC10);h=temperature_rules::detail::word(h,v.settings.boostMinutes);
 h=temperature_rules::detail::word(h,v.settings.pressCount);h=temperature_rules::detail::word(h,v.settings.cooldownMinutes);
 h=temperature_rules::detail::word(h,v.mode);return temperature_rules::detail::word(h,v.reserved);
}
inline uint32_t checksum(const Journal& v){
 uint32_t h=detail::word32(2166136261UL,v.magic);h=detail::word32(h,v.lastAttemptUTC);return detail::word32(h,v.cooldownSeconds);
}
inline bool encodeConfig(const temperature_rules::Settings& s,uint32_t mode,Config& out){
 if(!temperature_rules::validate(s)||mode>uint32_t(temperature_rules::On))return false;
 Config v={kConfigMagic,s,uint16_t(mode),0,0};v.checksum=checksum(v);out=v;return true;
}
inline bool decodeConfig(const Config& v,temperature_rules::Settings& settings,temperature_rules::Mode& mode){
 if(v.magic!=kConfigMagic||v.reserved||!validMode(v.mode)||!temperature_rules::validate(v.settings)||v.checksum!=checksum(v))return false;
 settings=v.settings;mode=temperature_rules::Mode(v.mode);return true;
}
inline bool decodeLegacy(const temperature_rules::Stored& v,temperature_rules::Settings& settings,temperature_rules::Mode& mode){
 temperature_rules::Settings candidate;if(!temperature_rules::decode(v,candidate))return false;
 settings=candidate;mode=temperature_rules::Off;return true;
}
inline bool encodeJournal(uint32_t utc,uint32_t seconds,Journal& out){
 if((utc&&!validUTC(utc))||!validCooldown(seconds))return false;
 Journal v={kJournalMagic,utc,seconds,0};v.checksum=checksum(v);out=v;return true;
}
inline bool decodeJournal(const Journal& v,Journal& out){
 if(v.magic!=kJournalMagic||!validCooldown(v.cooldownSeconds)||(v.lastAttemptUTC&&!validUTC(v.lastAttemptUTC))||v.checksum!=checksum(v))return false;
 out=v;return true;
}
class CooldownGate {
 public:
  CooldownGate():initialized_(false),protection_(kMinCooldownSeconds),lastNow_(0),elapsedMs_(0),trustedAge_(0),anchorElapsedMs_(0),startUTC_(0),lastUTC_(0),savedUTC_(0),fallback_(true),pendingUTC_(false),bootFallback_(true){}
  void begin(uint32_t now,uint32_t utc,uint32_t configuredSeconds,const Journal* saved=nullptr){
   initialized_=true;protection_=validCooldown(configuredSeconds)?configuredSeconds:kMaxCooldownSeconds;
   lastNow_=now;elapsedMs_=0;trustedAge_=0;anchorElapsedMs_=0;startUTC_=utc;lastUTC_=utc;savedUTC_=0;fallback_=true;pendingUTC_=false;bootFallback_=true;
   Journal checked{};
   if(saved&&decodeJournal(*saved,checked)){
    // The journal preserves the last attempt time. Its legacy interval stays
    // validated on disk, while the latest saved configuration sets the wait.
    savedUTC_=checked.lastAttemptUTC;
    if(savedUTC_&&!validUTC(utc))pendingUTC_=true;
    else if(savedUTC_&&utc>=savedUTC_&&utc-savedUTC_<=kMaxTrustedGapSeconds){trustedAge_=utc-savedUTC_;fallback_=false;}
   }
  }
  // A successfully saved setting takes effect against the existing attempt
  // time. It neither restarts the timer nor changes the fixed boot fallback.
  bool configure(uint32_t seconds){if(!validCooldown(seconds))return false;protection_=seconds;return true;}
  uint32_t remainingSeconds(uint32_t now,uint32_t utc)const{
   if(!initialized_)return kMaxCooldownSeconds;
   const uint32_t delta=uint32_t(now-lastNow_);
   const uint32_t cap=kMaxCooldownSeconds*1000UL;
   // Reject a stale/out-of-order caller timestamp; an ordinary uint32 wrap
   // produces a small positive delta and is retained.
   if(delta<0x80000000UL){lastNow_=now;elapsedMs_=delta>=cap-elapsedMs_?cap:elapsedMs_+delta;}
   // Initial NTP may arrive after boot. Only an intact dated journal can
   // establish trust later; a rollback/jump after trust permanently revokes it.
   if(pendingUTC_&&validUTC(utc)){
    pendingUTC_=false;
    if(utc>=savedUTC_&&utc-savedUTC_<=kMaxTrustedGapSeconds){trustedAge_=utc-savedUTC_;anchorElapsedMs_=elapsedMs_;startUTC_=utc;lastUTC_=utc;fallback_=false;}
   }
   if(!fallback_){
    const int64_t drift=int64_t(utc)-int64_t(startUTC_)-int64_t((elapsedMs_-anchorElapsedMs_)/1000UL);
    if(!validUTC(utc)||utc<lastUTC_||drift>int64_t(kClockToleranceSeconds)||drift<-int64_t(kClockToleranceSeconds))fallback_=true;
    lastUTC_=utc;
   }
   const uint64_t elapsed=fallback_?uint64_t(elapsedMs_):uint64_t(trustedAge_)*1000ULL+uint64_t(elapsedMs_-anchorElapsedMs_);
   const uint32_t seconds=fallback_&&bootFallback_?kBootFallbackSeconds:protection_;
   const uint64_t duration=uint64_t(seconds)*1000ULL;
   return elapsed>=duration?0:uint32_t((duration-elapsed+999ULL)/1000ULL);
  }
  bool ready(uint32_t now,uint32_t utc)const{return remainingSeconds(now,utc)==0;}
  void recordAttempt(uint32_t now,uint32_t utc,uint32_t seconds){
   if(!initialized_)begin(now,utc,seconds);
   // The owner calls this only after ready + a verified new journal. The
   // preceding promise has expired; this attempt adopts the current duration.
   protection_=validCooldown(seconds)?seconds:kMaxCooldownSeconds;
   // A committed attempt always waits its complete normal local interval,
   // even if admission is cancelled or UTC is lost. It is no longer a boot
   // fallback; an unknown dated history on a later reboot uses the boot policy.
   lastNow_=now;elapsedMs_=0;trustedAge_=0;anchorElapsedMs_=0;startUTC_=utc;lastUTC_=utc;savedUTC_=0;fallback_=true;pendingUTC_=false;bootFallback_=false;
  }
  uint32_t protectionSeconds()const{return protection_;}
  bool conservative()const{return fallback_;}
 private:
  bool initialized_;uint32_t protection_;
  mutable uint32_t lastNow_,elapsedMs_,trustedAge_,anchorElapsedMs_,startUTC_,lastUTC_;uint32_t savedUTC_;mutable bool fallback_,pendingUTC_;bool bootFallback_;
};
} // namespace auto_resume
