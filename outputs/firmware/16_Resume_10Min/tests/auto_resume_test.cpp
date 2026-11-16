#include "../auto_resume.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <initializer_list>
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
using namespace auto_resume;
static const uint32_t utc=1794820000UL;
int main(){
 CHECK(kMinCooldownSeconds==1800&&kMaxCooldownSeconds==10800&&kBootFallbackSeconds==600);
 CHECK(kConfigMagic==0x41523132UL&&kJournalMagic==0x414A3132UL);
 temperature_rules::Settings s(190,10,190,5,4,30),out;temperature_rules::Mode mode=temperature_rules::Off;
 for(auto selected:{temperature_rules::Off,temperature_rules::Preview,temperature_rules::On}){
  Config c{};CHECK(encodeConfig(s,selected,c));CHECK(decodeConfig(c,out,mode));CHECK(mode==selected&&out.boostC10==190);
  // Every byte belongs to a checked field/checksum; no padding is accepted.
  for(unsigned i=0;i<sizeof c;++i){Config broken=c;reinterpret_cast<unsigned char*>(&broken)[i]^=1;mode=temperature_rules::Preview;out=temperature_rules::Settings();CHECK(!decodeConfig(broken,out,mode));CHECK(mode==temperature_rules::Preview&&out.boostC10==180);}
 }
 Config c{};CHECK(encodeConfig(s,temperature_rules::On,c));
 c.reserved=1;c.checksum=checksum(c);CHECK(!decodeConfig(c,out,mode));
 CHECK(encodeConfig(s,temperature_rules::On,c));c.mode=3;c.checksum=checksum(c);CHECK(!decodeConfig(c,out,mode));
 CHECK(encodeConfig(s,temperature_rules::On,c));c.settings.cooldownMinutes=29;c.checksum=checksum(c);CHECK(!decodeConfig(c,out,mode));
 CHECK(!encodeConfig(s,99,c));CHECK(!encodeConfig(s,65536,c));s.pressCount=0;CHECK(!encodeConfig(s,temperature_rules::On,c));s.pressCount=4;
 temperature_rules::Stored old{};CHECK(temperature_rules::encode(s,old));CHECK(decodeLegacy(old,out,mode));CHECK(mode==temperature_rules::Off&&out.boostC10==190);old.checksum^=1;CHECK(!decodeLegacy(old,out,mode));
 Journal j{},decoded{};CHECK(encodeJournal(utc,1800,j));CHECK(decodeJournal(j,decoded));CHECK(decoded.lastAttemptUTC==utc&&decoded.cooldownSeconds==1800);
 for(unsigned i=0;i<sizeof j;++i){Journal broken=j;reinterpret_cast<unsigned char*>(&broken)[i]^=1;CHECK(!decodeJournal(broken,decoded));}
 CHECK(encodeJournal(0,10800,j));CHECK(decodeJournal(j,decoded));CHECK(!encodeJournal(kMinUTC-1,1800,j));CHECK(!encodeJournal(kMaxUTC+1,1800,j));CHECK(!encodeJournal(utc,1799,j));CHECK(!encodeJournal(utc,10801,j));
 CHECK(encodeJournal(kMinUTC,1800,j));CHECK(encodeJournal(kMaxUTC,10800,j));
 for(uint32_t bad:{0UL,1799UL,10801UL,0xffffffffUL}){Journal b={kJournalMagic,utc,bad,0};b.checksum=checksum(b);CHECK(!decodeJournal(b,decoded));}
 CooldownGate gate;CHECK(!gate.ready(0,utc));CHECK(gate.remainingSeconds(0,utc)==10800);
 // Missing/corrupt/unknown-time boot journals use exactly ten local minutes,
 // regardless of the normal configured or saved interval.
 gate.begin(100,utc,1800);CHECK(gate.remainingSeconds(100,utc)==600);CHECK(!gate.ready(600099,utc+600));CHECK(gate.ready(600100,utc+600));
 CHECK(encodeJournal(utc,10800,j));j.checksum^=1;gate.begin(0,utc+10000,1800,&j);CHECK(gate.remainingSeconds(0,utc+10000)==600);
 CHECK(encodeJournal(0,10800,j));gate.begin(0,utc,1800,&j);CHECK(gate.remainingSeconds(0,utc)==600);CHECK(gate.conservative());
 // Intact journals and reliable UTC retain the true normal cooldown.
 CHECK(encodeJournal(utc,3600,j));gate.begin(0,utc+600,1800,&j);CHECK(gate.remainingSeconds(0,utc+600)==3000);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(1000,utc+601)==2999);
 // Late NTP credits the real age, including seconds elapsed during startup.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,0)==590);CHECK(gate.remainingSeconds(10000,utc+610)==2990);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(20000,utc+620)==2980);
 gate.begin(0,0,1800,&j);CHECK(gate.ready(10000,utc+4000)); // ordinary already-expired cooldown
 // Synchronization after the boot wait can still reveal a real unexpired
 // interval, until a new attempt replaces boot history with its local interval.
 gate.begin(0,0,1800,&j);CHECK(gate.ready(600000,0));CHECK(gate.remainingSeconds(600000,utc+1200)==2400);CHECK(!gate.conservative());
 // Bad/absent journal never becomes trusted merely because NTP later arrives.
 gate.begin(0,0,1800);CHECK(gate.remainingSeconds(10000,utc+4000)==590);
 CHECK(encodeJournal(0,3600,j));gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,utc+4000)==590);
 CHECK(encodeJournal(utc,3600,j));
 for(uint32_t invalidNow:{uint32_t(0),utc-1,utc+kMaxTrustedGapSeconds+1}){
  gate.begin(0,invalidNow,1800,&j);CHECK(gate.remainingSeconds(1000,invalidNow)==599);CHECK(gate.conservative());
 }
 // UTC revocation after boot trust discards historical credit and uses the
 // ten-minute boot wait, with no later NTP bypass or timer restart.
 for(uint32_t badNow:{uint32_t(0),utc-1,utc+10000}){
  gate.begin(0,utc+3000,1800,&j);CHECK(gate.remainingSeconds(0,utc+3000)==600);
  CHECK(gate.remainingSeconds(10000,badNow)==590);CHECK(gate.conservative());
  CHECK(gate.remainingSeconds(20000,utc+3020)==580);
 }
 gate.begin(0,utc+3000,1800,&j);CHECK(gate.remainingSeconds(100000,utc+3100)==500);CHECK(gate.remainingSeconds(101000,utc+3099)==499);CHECK(gate.conservative());
 // Late first synchronization which contradicts the journal also stays local.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,utc-1)==590);CHECK(gate.remainingSeconds(20000,utc+4000)==580);
 // Settings cannot shorten a known persisted interval.
 gate.begin(0,utc+600,1800,&j);CHECK(gate.configure(1800));CHECK(gate.remainingSeconds(0,utc+600)==3000);CHECK(gate.configure(10800));CHECK(gate.remainingSeconds(0,utc+600)==10200);CHECK(gate.configure(1800));CHECK(gate.protectionSeconds()==10800);
 CHECK(!gate.configure(0));CHECK(!gate.configure(10801));CHECK(gate.protectionSeconds()==10800);
 // The separate boot timer is unchanged by shorter, longer, or invalid normal
 // settings. Modes are owned by the caller and cannot reset this timer.
 gate.begin(0,0,10800);CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(gate.configure(1800));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(gate.configure(10800));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(!gate.configure(600));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(!gate.ready(599999,0));CHECK(gate.ready(600000,0));
 // A readback-committed attempt consumes protection even when final admission
 // is cancelled; no action is performed by either policy API.
 gate.recordAttempt(2000,utc+602,10800);CHECK(gate.remainingSeconds(2000,utc+602)==10800);CHECK(gate.remainingSeconds(3000,0)==10799);
 CHECK(encodeJournal(utc+602,10800,j));CooldownGate reboot;reboot.begin(0,utc+603,1800,&j);CHECK(reboot.remainingSeconds(0,utc+603)==10799);
 gate.begin(0,0,10800);CHECK(gate.configure(1800));CHECK(!gate.ready(599999,0));CHECK(gate.ready(600000,0));
 gate.recordAttempt(600000,utc,1800);CHECK(gate.remainingSeconds(600000,utc)==1800);CHECK(gate.protectionSeconds()==1800);
 // UTC invalidation and large UTC jumps cannot downgrade a same-run attempt
 // to the ten-minute boot fallback or credit arbitrary historical time.
 CHECK(gate.remainingSeconds(1200000,0)==1200);CHECK(gate.remainingSeconds(1200000,utc+100000)==1200);
 CHECK(!gate.ready(2399999,0));CHECK(gate.ready(2400000,0));
 CooldownGate direct;direct.recordAttempt(0,0,1800);CHECK(direct.remainingSeconds(0,0)==1800);CHECK(!direct.ready(600000,utc));CHECK(direct.ready(1800000,utc+1800));
 // A same-run unknown-UTC attempt still waits its full normal interval;
 // a later reboot without dated history starts a new ten-minute boot wait.
 gate.recordAttempt(0,0,3600);CHECK(gate.remainingSeconds(600000,utc+100000)==3000);
 CHECK(encodeJournal(0,3600,j));reboot.begin(0,utc+100000,1800,&j);CHECK(reboot.remainingSeconds(0,utc+100000)==600);
 // Repeated power interruption does not accumulate untrusted local elapsed.
 for(unsigned n=0;n<10;++n){reboot.begin(0,0,1800,&j);CHECK(reboot.remainingSeconds(599999,0)==1);}
 CHECK(reboot.ready(600000,0));
 // Wrap-safe monotonic boot wait and non-integral seconds round upward.
 gate.begin(0xfffffff0UL,0,1800);CHECK(gate.remainingSeconds(0x10UL,0)==600);CHECK(gate.remainingSeconds(uint32_t(0xfffffff0UL+600000UL),0)==0);
 gate.begin(0,0,1800);CHECK(gate.remainingSeconds(1,0)==600);CHECK(gate.remainingSeconds(1001,0)==599);CHECK(gate.ready(600000,0));CHECK(gate.ready(601000,0));
 gate.begin(10000,0,1800);CHECK(gate.remainingSeconds(9000,0)==600);CHECK(gate.remainingSeconds(11000,0)==599);
 // Exhaust all legal cooldowns, preserving the greatest configured/saved one.
 for(uint32_t seconds=1800;seconds<=10800;seconds+=60){
  CHECK(encodeJournal(utc,seconds,j));gate.begin(0,utc+1,1800,&j);CHECK(gate.remainingSeconds(0,utc+1)==seconds-1);
  gate.recordAttempt(0,utc,seconds);CHECK(gate.remainingSeconds(0,utc)==seconds);
  gate.begin(0,0,seconds);CHECK(gate.remainingSeconds(0,0)==600);
  CHECK(encodeJournal(0,seconds,j));gate.begin(0,utc,seconds,&j);CHECK(gate.remainingSeconds(0,utc)==600);
 }
 std::printf("auto resume: %u checks passed\n",checks);
}
