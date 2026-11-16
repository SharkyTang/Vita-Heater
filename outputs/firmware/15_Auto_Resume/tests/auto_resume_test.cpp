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
 // Missing/corrupt/unknown-time journals cannot credit historical time.
 gate.begin(100,utc,1800);CHECK(gate.remainingSeconds(100,utc)==1800);CHECK(!gate.ready(1800099,utc+1800));CHECK(gate.ready(1800100,utc+1800));
 CHECK(encodeJournal(utc,10800,j));j.checksum^=1;gate.begin(0,utc+10000,1800,&j);CHECK(gate.remainingSeconds(0,utc+10000)==1800);
 CHECK(encodeJournal(0,10800,j));gate.begin(0,utc,1800,&j);CHECK(gate.remainingSeconds(0,utc)==10800);CHECK(gate.conservative());
 CHECK(encodeJournal(utc,3600,j));gate.begin(0,utc+600,1800,&j);CHECK(gate.remainingSeconds(0,utc+600)==3000);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(1000,utc+601)==2999);
 // Late NTP credits the real age, including seconds elapsed during startup.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,0)==3590);CHECK(gate.remainingSeconds(10000,utc+610)==2990);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(20000,utc+620)==2980);
 gate.begin(0,0,1800,&j);CHECK(gate.ready(10000,utc+4000)); // ordinary already-expired cooldown
 // Bad/absent journal never becomes trusted merely because NTP later arrives.
 gate.begin(0,0,1800);CHECK(gate.remainingSeconds(10000,utc+4000)==1790);
 CHECK(encodeJournal(0,3600,j));gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,utc+4000)==3590);
 CHECK(encodeJournal(utc,3600,j));
 for(uint32_t invalidNow:{uint32_t(0),utc-1,utc+kMaxTrustedGapSeconds+1}){
  gate.begin(0,invalidNow,1800,&j);CHECK(gate.remainingSeconds(1000,invalidNow)==3599);CHECK(gate.conservative());
 }
 // UTC revocation after trust discards historical credit, with no NTP bypass.
 for(uint32_t badNow:{uint32_t(0),utc-1,utc+10000}){
  gate.begin(0,utc+3000,1800,&j);CHECK(gate.remainingSeconds(0,utc+3000)==600);
  CHECK(gate.remainingSeconds(10000,badNow)==3590);CHECK(gate.conservative());
  CHECK(gate.remainingSeconds(20000,utc+3020)==3580);
 }
 gate.begin(0,utc+3000,1800,&j);CHECK(gate.remainingSeconds(100000,utc+3100)==500);CHECK(gate.remainingSeconds(101000,utc+3099)==3499);CHECK(gate.conservative());
 // Late first synchronization which contradicts the journal also stays local.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,utc-1)==3590);CHECK(gate.remainingSeconds(20000,utc+4000)==3580);
 // Changes to Off/Preview/settings cannot shorten the persisted protection.
 gate.begin(0,utc+600,1800,&j);CHECK(gate.configure(1800));CHECK(gate.remainingSeconds(0,utc+600)==3000);CHECK(gate.configure(10800));CHECK(gate.remainingSeconds(0,utc+600)==10200);CHECK(gate.configure(1800));CHECK(gate.protectionSeconds()==10800);
 CHECK(!gate.configure(0));CHECK(!gate.configure(10801));CHECK(gate.protectionSeconds()==10800);
 // A readback-committed attempt consumes protection even when final admission
 // is cancelled; no action is performed by either policy API.
 gate.recordAttempt(2000,utc+602,10800);CHECK(gate.remainingSeconds(2000,utc+602)==10800);CHECK(gate.remainingSeconds(3000,0)==10799);
 CHECK(encodeJournal(utc+602,10800,j));CooldownGate reboot;reboot.begin(0,utc+603,1800,&j);CHECK(reboot.remainingSeconds(0,utc+603)==10799);
 gate.begin(0,0,10800);CHECK(gate.configure(1800));CHECK(!gate.ready(1800000,0));CHECK(gate.ready(10800000,0));gate.recordAttempt(10800000,utc,1800);CHECK(gate.remainingSeconds(10800000,utc)==1800);CHECK(gate.protectionSeconds()==1800);
 // Unknown-UTC attempts survive reboot as a complete conservative interval.
 CHECK(encodeJournal(0,3600,j));reboot.begin(0,utc+100000,1800,&j);CHECK(reboot.remainingSeconds(0,utc+100000)==3600);
 // Repeated power interruption does not accumulate untrusted local elapsed.
 for(unsigned n=0;n<10;++n){reboot.begin(0,0,1800,&j);CHECK(reboot.remainingSeconds(1799000,0)==1801);}
 // Wrap-safe monotonic boot wait and non-integral seconds round upward.
 gate.begin(0xfffffff0UL,0,1800);CHECK(gate.remainingSeconds(0x10UL,0)==1800);CHECK(gate.remainingSeconds(uint32_t(0xfffffff0UL+1800000UL),0)==0);
 gate.begin(0,0,1800);CHECK(gate.remainingSeconds(1,0)==1800);CHECK(gate.remainingSeconds(1001,0)==1799);CHECK(gate.ready(1800000,0));CHECK(gate.ready(1801000,0));
 gate.begin(10000,0,1800);CHECK(gate.remainingSeconds(9000,0)==1800);CHECK(gate.remainingSeconds(11000,0)==1799);
 // Exhaust all legal cooldowns, preserving the greatest configured/saved one.
 for(uint32_t seconds=1800;seconds<=10800;seconds+=60){CHECK(encodeJournal(utc,seconds,j));gate.begin(0,utc+1,1800,&j);CHECK(gate.remainingSeconds(0,utc+1)==seconds-1);gate.recordAttempt(0,utc,seconds);CHECK(gate.remainingSeconds(0,utc)==seconds);}
 std::printf("auto resume: %u checks passed\n",checks);
}
