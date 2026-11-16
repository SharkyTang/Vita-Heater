#include "../temperature_rules.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <initializer_list>
using namespace temperature_rules;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static temperature::Reading at(float c,uint32_t now){return {true,c,now,"ok"};}
static Decision feed(Rule& r,float c,uint32_t now){return r.update(at(c,now),now);}
static unsigned run(Rule& r,float c,uint32_t first,uint32_t duration,uint32_t step=5000){
 unsigned fires=0;for(uint32_t d=0;d<=duration;d+=step)if(feed(r,c,first+d)==Fire)++fires;return fires;
}
static Settings quick(){return Settings(185,1,190,1,4,10);}
int main(){
 CHECK(sizeof(Settings)==12);CHECK(sizeof(Stored)==20);
 Settings defaults;CHECK(defaults.alertC10==180&&defaults.alertMinutes==10);CHECK(defaults.boostC10==180&&defaults.boostMinutes==5);
 CHECK(defaults.pressCount==4&&defaults.cooldownMinutes==10);CHECK(validate(defaults));
 CHECK(validate(Settings(50,1,50,1,1,10)));CHECK(validate(Settings(300,60,300,60,4,180)));
 const Settings bad[]={Settings(49),Settings(301),Settings(180,0),Settings(180,61),Settings(180,10,49),Settings(180,10,301),
  Settings(180,10,180,0),Settings(180,10,180,61),Settings(180,10,180,5,0),Settings(180,10,180,5,5),
  Settings(180,10,180,5,4,9),Settings(180,10,180,5,4,181),Settings(65535,65535,65535,65535,65535,65535)};
 for(const auto& value:bad){CHECK(!validate(value));Stored s;CHECK(!encode(value,s));Settings decoded;CHECK(!decode(s,decoded));}
 Stored stored;CHECK(encode(defaults,stored));CHECK(stored.magic==kMagic&&stored.checksum==checksum(stored));
 Settings decoded(100,2,150,3,2,60);CHECK(decode(stored,decoded));CHECK(std::memcmp(&decoded,&defaults,sizeof defaults)==0);
 // Every bit in the fixed-size record is covered by magic, ranges and checksum.
 for(unsigned byte=0;byte<sizeof(Stored);++byte)for(unsigned bit=0;bit<8;++bit){
  Stored corrupt=stored;reinterpret_cast<unsigned char*>(&corrupt)[byte]^=static_cast<unsigned char>(1U<<bit);
  Settings prior(120,12,160,6,2,90);Settings copy=prior;CHECK(!decode(corrupt,prior));CHECK(std::memcmp(&copy,&prior,sizeof copy)==0);
 }
 Stored invalidRange=stored;invalidRange.settings.pressCount=5;invalidRange.checksum=checksum(invalidRange);CHECK(!decode(invalidRange,decoded));
 // Default Off cannot accumulate a low-temperature window.
 Rule off;CHECK(off.mode()==Off);CHECK(!off.firedEpisode()&&!off.watchingLow()&&!off.cooling(0));
 CHECK(run(off,17,0,3600000)==0);CHECK(!off.watchingLow());CHECK(off.lowElapsedMs(3600000)==0);
 CHECK(off.configure(quick()));CHECK(off.setMode(On,3600001));CHECK(feed(off,18.9f,3605000)==None);
 CHECK(run(off,18.9f,3610000,50000)==0);CHECK(feed(off,18.9f,3664999)==None);CHECK(feed(off,18.9f,3665000)==Fire);
 // Default five-minute observation repeats only after ten minutes of cooldown
 // followed by a whole new five minutes, even when temperature never recovers.
 Rule normal;CHECK(normal.setMode(Preview,0));CHECK(feed(normal,17.9f,0)==None);CHECK(normal.watchingLow());
 CHECK(run(normal,17.9f,5000,290000)==0);CHECK(normal.lowElapsedMs(299999)==299999);
 CHECK(feed(normal,17.9f,299999)==None);CHECK(feed(normal,17.9f,300000)==Fire);
 CHECK(normal.firedEpisode()&&!normal.watchingLow()&&normal.cooling(300000));
 CHECK(run(normal,17,305000,590000)==0);CHECK(normal.firedEpisode()&&!normal.watchingLow());CHECK(normal.lowElapsedMs(895000)==0);
 CHECK(feed(normal,17,899999)==None);CHECK(feed(normal,17,900000)==None);CHECK(normal.watchingLow()&&!normal.firedEpisode());CHECK(normal.lowElapsedMs(900000)==0);
 CHECK(run(normal,17,905000,290000)==0);CHECK(feed(normal,17,1199999)==None);CHECK(feed(normal,17,1200000)==Fire);
 CHECK(run(normal,17,1205000,895000)==1);CHECK(normal.firedEpisode());
 // Actual and preview decisions follow the same repeat policy. With a
 // one-minute observation, Fire times are 1, 12, 23 and 34 minutes.
 for(Mode selected:{On,Preview}){
  Rule repeated;CHECK(repeated.configure(quick()));CHECK(repeated.setMode(selected,0));
  CHECK(run(repeated,18.9f,0,2040000)==4);CHECK(repeated.firedEpisode());CHECK(repeated.cooling(2040000));CHECK(!repeated.watchingLow());
 }
 // Exact threshold interrupts the unfinished window; no partial low time is
 // inherited when temperature falls below it again.
 Rule jitter;CHECK(jitter.configure(quick()));CHECK(jitter.setMode(Preview,0));CHECK(run(jitter,18.9f,0,55000)==0);
 CHECK(feed(jitter,19.0f,59999)==None);CHECK(!jitter.watchingLow());CHECK(feed(jitter,18.99f,60000)==None);
 CHECK(run(jitter,18.99f,65000,50000)==0);CHECK(feed(jitter,18.99f,119999)==None);CHECK(feed(jitter,18.99f,120000)==Fire);
 // A rise to 19.2 C followed by another low window can repeat after the
 // interval. It never needs to reach 20 C, and high time is not low time.
 Rule secondDip;CHECK(secondDip.configure(quick()));CHECK(secondDip.setMode(On,0));CHECK(run(secondDip,18.9f,0,60000)==1);
 CHECK(run(secondDip,19.2f,65000,595000)==0);CHECK(!secondDip.firedEpisode()&&!secondDip.watchingLow());
 CHECK(feed(secondDip,18.9f,665000)==None);CHECK(run(secondDip,18.9f,670000,50000)==0);
 CHECK(feed(secondDip,18.9f,724999)==None);CHECK(feed(secondDip,18.9f,725000)==Fire);
 // Each invalid/stale/nonfinite reading breaks continuity before a Fire.
 const temperature::Reading invalids[]={temperature::invalid("crc"),at(18.9f,29999),
  at(std::numeric_limits<float>::quiet_NaN(),60000),at(std::numeric_limits<float>::infinity(),60000),at(126,60000),at(-56,60000)};
 for(const auto& invalid:invalids){
  Rule gap;CHECK(gap.configure(quick()));CHECK(gap.setMode(Preview,0));CHECK(run(gap,18.9f,0,55000)==0);
  CHECK(gap.update(invalid,60000)==None);CHECK(!gap.watchingLow());CHECK(gap.lowElapsedMs(60000)==0);
  CHECK(run(gap,18.9f,65000,55000)==0);CHECK(feed(gap,18.9f,124999)==None);CHECK(feed(gap,18.9f,125000)==Fire);
 }
 // Invalid data cannot masquerade as recovery or provide post-cooldown time.
 Rule gap;CHECK(gap.configure(quick()));CHECK(gap.setMode(On,0));CHECK(run(gap,18.9f,0,60000)==1);
 CHECK(gap.update(at(21,0),65000)==None);CHECK(gap.firedEpisode());
 CHECK(gap.update(temperature::invalid("missing"),660000)==None);CHECK(!gap.watchingLow());
 CHECK(run(gap,18.9f,665000,55000)==0);CHECK(feed(gap,18.9f,725000)==Fire);
 // No update for >30 seconds cannot be treated as continuous observation.
 Rule absent;CHECK(absent.configure(quick()));CHECK(absent.setMode(Preview,0));CHECK(feed(absent,18.9f,0)==None);
 CHECK(feed(absent,18.9f,30000)==None);CHECK(feed(absent,18.9f,60001)==None);CHECK(absent.lowElapsedMs(60001)==0);
 CHECK(run(absent,18.9f,65001,50000)==0);CHECK(feed(absent,18.9f,120001)==Fire);
 // A repeated mode selection is idempotent and cannot hide an observation gap.
 Rule same;CHECK(same.configure(quick()));CHECK(same.setMode(Preview,0));CHECK(feed(same,18.9f,0)==None);
 CHECK(same.setMode(Preview,50000));CHECK(feed(same,18.9f,60000)==None);CHECK(same.lowElapsedMs(60000)==0);
 // Off/On/Preview transitions preserve the last Fire time and cannot bypass
 // cooldown. The first post-cooldown low sample begins a full new window.
 Rule mode;CHECK(mode.configure(quick()));CHECK(mode.setMode(Preview,0));CHECK(run(mode,18.9f,0,60000)==1);
 CHECK(mode.setMode(On,60001));CHECK(mode.firedEpisode()&&mode.cooling(60001));CHECK(run(mode,18.9f,65000,60000)==0);CHECK(!mode.watchingLow());
 CHECK(mode.setMode(Off,130000));CHECK(feed(mode,18.9f,300000)==None);CHECK(mode.cooling(300000));
 CHECK(mode.setMode(Preview,600000));CHECK(!mode.watchingLow());CHECK(!mode.setMode(static_cast<Mode>(255),600001));CHECK(mode.mode()==Preview);
 CHECK(feed(mode,18.9f,659999)==None);CHECK(!mode.watchingLow());CHECK(feed(mode,18.9f,660000)==None);
 CHECK(run(mode,18.9f,665000,55000)==1);
 // Cooldown never tracks low time, including when its duration is shorter
 // than the observation window. Expiry is a new start, not a queued Fire.
 Rule cool;Settings longWindow=quick();longWindow.boostMinutes=20;CHECK(cool.configure(longWindow));CHECK(cool.setMode(Preview,0));
 CHECK(run(cool,18.9f,0,1200000)==1);CHECK(run(cool,18.9f,1205000,590000)==0);CHECK(!cool.watchingLow());
 CHECK(feed(cool,18.9f,1799999)==None);CHECK(feed(cool,18.9f,1800000)==None);CHECK(cool.lowElapsedMs(1800000)==0);
 CHECK(run(cool,18.9f,1805000,1190000)==0);CHECK(feed(cool,18.9f,3000000)==Fire);
 // Reconfiguration resets an unfinished window without forgetting the last
 // Fire. Changing count/threshold or repeatedly saving cannot evade cooldown.
 Rule config;CHECK(config.configure(quick()));CHECK(config.setMode(Preview,0));CHECK(run(config,18.9f,0,55000)==0);
 Settings changed=quick();changed.pressCount=2;CHECK(config.configure(changed));CHECK(config.settings().pressCount==2);CHECK(!config.watchingLow());
 CHECK(feed(config,18.9f,60000)==None);CHECK(run(config,18.9f,65000,55000)==1);CHECK(config.firedEpisode());
 changed.pressCount=3;changed.boostC10=180;CHECK(config.configure(changed));
 CHECK(!config.configure(Settings(49)));CHECK(config.settings().boostC10==180&&config.mode()==Preview&&config.firedEpisode());
 for(uint32_t now=220000;now<=620000;now+=100000){CHECK(config.configure(changed));CHECK(feed(config,17.9f,now)==None);CHECK(config.cooling(now));CHECK(!config.watchingLow());}
 CHECK(feed(config,17.9f,720000)==None);CHECK(config.lowElapsedMs(720000)==0);CHECK(run(config,17.9f,725000,55000)==1);
 // Explicitly saving a different legal interval retains v14's current-value
 // semantics, measured from the last Fire rather than resetting its time.
 Rule established;Settings longCooldown=quick();longCooldown.cooldownMinutes=180;
 CHECK(established.configure(longCooldown));CHECK(established.setMode(Preview,0));CHECK(run(established,18.9f,0,60000)==1);
 Settings tenMinutes=quick();
 CHECK(established.configure(tenMinutes));CHECK(established.firedEpisode());
 CHECK(established.setMode(Off,100000));CHECK(established.setMode(Preview,100001));
 CHECK(established.cooling(659999));CHECK(!established.cooling(660000));
 CHECK(feed(established,18.9f,659999)==None);CHECK(feed(established,18.9f,660000)==None);CHECK(run(established,18.9f,665000,55000)==1);
 // Active mode changes restart unfinished timing rather than inheriting partial low time.
 Rule switcher;CHECK(switcher.configure(quick()));CHECK(switcher.setMode(Preview,0));CHECK(run(switcher,18.9f,0,55000)==0);
 CHECK(switcher.setMode(On,55001));CHECK(!switcher.watchingLow());CHECK(feed(switcher,18.9f,60000)==None);
 CHECK(run(switcher,18.9f,65000,55000)==1);
 // Simulate the owner's longer recovery/journal gate by invalidating samples:
 // its blocked time cannot leak into the next observation even after this
 // policy's own cooldown has expired.
 Rule upstream;CHECK(upstream.configure(quick()));CHECK(upstream.setMode(On,0));CHECK(run(upstream,18.9f,0,60000)==1);
 CHECK(upstream.update(temperature::invalid("resume_cooldown"),700000)==None);CHECK(!upstream.watchingLow());
 CHECK(run(upstream,18.9f,705000,55000)==0);CHECK(feed(upstream,18.9f,765000)==Fire);
 // uint32 wrap covers low duration, cooldown and stale measurements.
 Rule wrap;CHECK(wrap.configure(quick()));uint32_t base=0xFFFF9000UL;CHECK(wrap.setMode(Preview,base));
 CHECK(run(wrap,18.9f,base,60000)==1);CHECK(wrap.firedEpisode());CHECK(wrap.update(at(21,base),base+65000)==None);CHECK(wrap.firedEpisode());
 CHECK(wrap.cooling(base+659999));CHECK(!wrap.cooling(base+660000));CHECK(feed(wrap,18.9f,base+659999)==None);
 CHECK(feed(wrap,18.9f,base+660000)==None);CHECK(wrap.lowElapsedMs(base+660000)==0);CHECK(run(wrap,18.9f,base+665000,55000)==1);
 // Custom temperature/duration/count/cooldown settings stay independent of alerts.
 Rule custom;Settings c(50,60,215,2,1,180);CHECK(custom.configure(c));CHECK(custom.setMode(Preview,0));
 CHECK(run(custom,21.49f,0,115000)==0);CHECK(feed(custom,21.5f,119999)==None);CHECK(!custom.watchingLow());
 CHECK(run(custom,21.49f,120000,120000)==1);CHECK(custom.firedEpisode());CHECK(feed(custom,21.6f,245000)==None);CHECK(custom.cooling(245000));
 CHECK(feed(custom,21.6f,11040000)==None);CHECK(!custom.watchingLow());CHECK(feed(custom,21.49f,11045000)==None);
 CHECK(run(custom,21.49f,11050000,110000)==0);CHECK(feed(custom,21.49f,11165000)==Fire);
 std::printf("temperature rules: %u checks passed; storage/repeat/freshness/modes/full-window-after-cooldown/no-recovery-threshold/rollover\n",checks);
}
