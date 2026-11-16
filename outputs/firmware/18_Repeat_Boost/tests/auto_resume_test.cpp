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
 CHECK(kMinCooldownSeconds==600&&kMaxCooldownSeconds==10800&&kBootFallbackSeconds==600);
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
 CHECK(encodeConfig(s,temperature_rules::On,c));c.settings.cooldownMinutes=9;c.checksum=checksum(c);CHECK(!decodeConfig(c,out,mode));
 // Existing 30..180 minute configs retain their format and remain valid;
 // the newly supported 10 minute setting uses that same checked layout.
 for(uint16_t minutes:{uint16_t(10),uint16_t(30),uint16_t(180)}){
  s.cooldownMinutes=minutes;CHECK(encodeConfig(s,temperature_rules::On,c));CHECK(decodeConfig(c,out,mode));CHECK(out.cooldownMinutes==minutes);
 }
 s.cooldownMinutes=30;
 CHECK(!encodeConfig(s,99,c));CHECK(!encodeConfig(s,65536,c));s.pressCount=0;CHECK(!encodeConfig(s,temperature_rules::On,c));s.pressCount=4;
 temperature_rules::Stored old{};CHECK(temperature_rules::encode(s,old));CHECK(decodeLegacy(old,out,mode));CHECK(mode==temperature_rules::Off&&out.boostC10==190);old.checksum^=1;CHECK(!decodeLegacy(old,out,mode));
 Journal j{},decoded{};CHECK(encodeJournal(utc,1800,j));CHECK(decodeJournal(j,decoded));CHECK(decoded.lastAttemptUTC==utc&&decoded.cooldownSeconds==1800);
 for(unsigned i=0;i<sizeof j;++i){Journal broken=j;reinterpret_cast<unsigned char*>(&broken)[i]^=1;CHECK(!decodeJournal(broken,decoded));}
 CHECK(encodeJournal(0,10800,j));CHECK(decodeJournal(j,decoded));CHECK(!encodeJournal(kMinUTC-1,1800,j));CHECK(!encodeJournal(kMaxUTC+1,1800,j));CHECK(!encodeJournal(utc,599,j));CHECK(!encodeJournal(utc,10801,j));
 CHECK(encodeJournal(kMinUTC,600,j));CHECK(encodeJournal(kMaxUTC,10800,j));
 for(uint32_t bad:{0UL,599UL,10801UL,0xffffffffUL}){Journal b={kJournalMagic,utc,bad,0};b.checksum=checksum(b);CHECK(!decodeJournal(b,decoded));}
 CooldownGate gate;CHECK(!gate.ready(0,utc));CHECK(gate.remainingSeconds(0,utc)==10800);
 // Missing/corrupt/unknown-time boot journals use exactly ten local minutes,
 // regardless of the normal configured or saved interval.
 gate.begin(100,utc,1800);CHECK(gate.remainingSeconds(100,utc)==600);CHECK(!gate.ready(600099,utc+600));CHECK(gate.ready(600100,utc+600));
 CHECK(encodeJournal(utc,10800,j));j.checksum^=1;gate.begin(0,utc+10000,1800,&j);CHECK(gate.remainingSeconds(0,utc+10000)==600);
 CHECK(encodeJournal(0,10800,j));gate.begin(0,utc,1800,&j);CHECK(gate.remainingSeconds(0,utc)==600);CHECK(gate.conservative());
 // Intact journals and reliable UTC use the current configured interval,
 // retaining the historical attempt time without enforcing an old duration.
 CHECK(encodeJournal(utc,3600,j));gate.begin(0,utc+600,1800,&j);CHECK(gate.remainingSeconds(0,utc+600)==1200);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(1000,utc+601)==1199);
 // Both old 30 minute and 180 minute journals honor a saved 10 minute setting.
 for(uint32_t oldSeconds:{1800UL,10800UL}){
  CHECK(encodeJournal(utc,oldSeconds,j));
  gate.begin(0,utc+300,600,&j);CHECK(gate.remainingSeconds(0,utc+300)==300);CHECK(!gate.conservative());
  gate.begin(0,utc+900,600,&j);CHECK(gate.ready(0,utc+900));
  gate.begin(0,0,600,&j);CHECK(gate.remainingSeconds(10000,0)==590);CHECK(gate.remainingSeconds(10000,utc+310)==290);CHECK(!gate.conservative());
  gate.begin(0,0,600,&j);CHECK(gate.ready(10000,utc+900));
 }
 CHECK(encodeJournal(utc,3600,j));
 // Late NTP credits the real age, including seconds elapsed during startup.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,0)==590);CHECK(gate.remainingSeconds(10000,utc+610)==1190);CHECK(!gate.conservative());CHECK(gate.remainingSeconds(20000,utc+620)==1180);
 gate.begin(0,0,1800,&j);CHECK(gate.ready(10000,utc+4000)); // ordinary already-expired cooldown
 // Synchronization after the boot wait can still reveal a real unexpired
 // interval, until a new attempt replaces boot history with its local interval.
 gate.begin(0,0,1800,&j);CHECK(gate.ready(600000,0));CHECK(gate.remainingSeconds(600000,utc+1200)==600);CHECK(!gate.conservative());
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
  gate.begin(0,utc+1200,1800,&j);CHECK(gate.remainingSeconds(0,utc+1200)==600);
  CHECK(gate.remainingSeconds(10000,badNow)==590);CHECK(gate.conservative());
  CHECK(gate.remainingSeconds(20000,utc+1220)==580);
 }
 gate.begin(0,utc+1200,1800,&j);CHECK(gate.remainingSeconds(100000,utc+1300)==500);CHECK(gate.remainingSeconds(101000,utc+1299)==499);CHECK(gate.conservative());
 // Late first synchronization which contradicts the journal also stays local.
 gate.begin(0,0,1800,&j);CHECK(gate.remainingSeconds(10000,utc-1)==590);CHECK(gate.remainingSeconds(20000,utc+4000)==580);
 // Successfully saved settings replace longer or shorter old intervals,
 // always measured from the existing attempt time instead of from the save.
 gate.begin(0,utc+300,1800,&j);CHECK(gate.configure(1800));CHECK(gate.remainingSeconds(0,utc+300)==1500);
 CHECK(gate.configure(10800));CHECK(gate.remainingSeconds(0,utc+300)==10500);
 CHECK(gate.configure(600));CHECK(gate.protectionSeconds()==600);CHECK(gate.remainingSeconds(0,utc+300)==300);
 CHECK(!gate.configure(599));CHECK(!gate.configure(10801));CHECK(gate.protectionSeconds()==600);
 CHECK(gate.remainingSeconds(100000,utc+400)==200);CHECK(gate.ready(300000,utc+600));
 // A configuration saved before late NTP also overrides an old journal.
 gate.begin(0,0,1800,&j);CHECK(gate.configure(600));CHECK(gate.remainingSeconds(10000,utc+310)==290);
 // The separate boot timer is unchanged by shorter, longer, or invalid normal
 // settings. Modes are owned by the caller and cannot reset this timer.
 gate.begin(0,0,10800);CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(gate.configure(1800));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(gate.configure(10800));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(gate.configure(600));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(!gate.configure(599));CHECK(gate.remainingSeconds(100000,0)==500);
 CHECK(!gate.ready(599999,0));CHECK(gate.ready(600000,0));
 // A readback-committed attempt consumes protection even when final admission
 // is cancelled; no action is performed by either policy API.
 gate.recordAttempt(2000,utc+602,10800);CHECK(gate.remainingSeconds(2000,utc+602)==10800);CHECK(gate.remainingSeconds(3000,0)==10799);
 CHECK(encodeJournal(utc+602,10800,j));CooldownGate reboot;reboot.begin(0,utc+603,600,&j);CHECK(reboot.remainingSeconds(0,utc+603)==599);
 gate.begin(0,0,10800);CHECK(gate.configure(1800));CHECK(!gate.ready(599999,0));CHECK(gate.ready(600000,0));
 gate.recordAttempt(600000,utc,1800);CHECK(gate.remainingSeconds(600000,utc)==1800);CHECK(gate.protectionSeconds()==1800);
 // UTC invalidation and large UTC jumps cannot downgrade a same-run attempt
 // to the ten-minute boot fallback or credit arbitrary historical time.
 CHECK(gate.remainingSeconds(1200000,0)==1200);CHECK(gate.remainingSeconds(1200000,utc+100000)==1200);
 CHECK(!gate.ready(2399999,0));CHECK(gate.ready(2400000,0));
 CooldownGate direct;direct.recordAttempt(0,0,1800);CHECK(direct.remainingSeconds(0,0)==1800);CHECK(!direct.ready(600000,utc));CHECK(direct.ready(1800000,utc+1800));
 // A runtime save from 30 to 10 minutes also takes effect on a locally known
 // attempt, without any UTC credit or resetting its original start time.
 direct.recordAttempt(0,0,1800);CHECK(direct.remainingSeconds(300000,0)==1500);CHECK(direct.configure(600));CHECK(direct.remainingSeconds(300000,0)==300);CHECK(!direct.ready(599999,utc));CHECK(direct.ready(600000,utc));
 // The current 10 minute normal interval is fully enforced with unknown UTC;
 // a new attempt establishes a fresh full interval and blocks duplicates.
 direct.recordAttempt(0,0,600);CHECK(direct.remainingSeconds(0,0)==600);CHECK(!direct.ready(599999,utc+100000));CHECK(direct.ready(600000,0));
 direct.recordAttempt(600000,0,600);CHECK(direct.remainingSeconds(600000,utc)==600);CHECK(!direct.ready(1199999,0));CHECK(direct.ready(1200000,0));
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
 // Exhaust all legal cooldowns, using the configured interval independently
 // of the old saved interval and enforcing each same-run attempt in full.
 for(uint32_t seconds=600;seconds<=10800;seconds+=60){
  CHECK(encodeJournal(utc,10800,j));gate.begin(0,utc+1,seconds,&j);CHECK(gate.remainingSeconds(0,utc+1)==seconds-1);
  gate.recordAttempt(0,utc,seconds);CHECK(gate.remainingSeconds(0,utc)==seconds);
  gate.begin(0,0,seconds);CHECK(gate.remainingSeconds(0,0)==600);
  CHECK(encodeJournal(0,seconds,j));gate.begin(0,utc,seconds,&j);CHECK(gate.remainingSeconds(0,utc)==600);
 }
 std::printf("auto resume: %u checks passed\n",checks);
}
