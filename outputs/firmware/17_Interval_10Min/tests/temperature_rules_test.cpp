#include "../temperature_rules.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace temperature_rules;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static temperature::Reading at(float c,uint32_t now){return {true,c,now,"ok"};}
static Decision feed(Rule& r,float c,uint32_t now){return r.update(at(c,now),now);}
static unsigned run(Rule& r,float c,uint32_t first,uint32_t duration,uint32_t step=5000){
 unsigned fires=0;for(uint32_t d=0;d<=duration;d+=step)if(feed(r,c,first+d)==Fire)++fires;return fires;
}
static Settings quick(){return Settings(180,10,180,1,4,30);}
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
 // Default Off observes recovery but cannot accumulate a low-temperature event.
 Rule off;CHECK(off.mode()==Off);CHECK(!off.firedEpisode()&&!off.watchingLow()&&!off.cooling(0));
 CHECK(run(off,17,0,3600000)==0);CHECK(!off.watchingLow());CHECK(off.lowElapsedMs(3600000)==0);
 // Exact default five-minute duration and one Fire for an entire low episode.
 Rule normal;CHECK(normal.setMode(Preview,0));CHECK(feed(normal,17.9f,0)==None);CHECK(normal.watchingLow());
 CHECK(run(normal,17.9f,5000,290000)==0);CHECK(normal.lowElapsedMs(299999)==299999);
 CHECK(feed(normal,17.9f,299999)==None);CHECK(feed(normal,17.9f,300000)==Fire);
 CHECK(normal.firedEpisode()&&!normal.watchingLow()&&normal.cooling(300000));
 CHECK(run(normal,17,305000,3600000)==0);CHECK(normal.firedEpisode());
 // Hysteresis: exactly threshold resets continuous time but not the fired episode.
 CHECK(feed(normal,18,3910000)==None);CHECK(normal.firedEpisode());CHECK(feed(normal,18.99f,3915000)==None);CHECK(normal.firedEpisode());
 CHECK(feed(normal,19,3920000)==None);CHECK(!normal.firedEpisode());CHECK(!normal.watchingLow());
 CHECK(run(normal,17,3925000,300000)==1);
 // A neutral-threshold interruption restarts the full duration before qualification.
 Rule jitter;CHECK(jitter.configure(quick()));CHECK(jitter.setMode(Preview,0));CHECK(run(jitter,17.9f,0,55000)==0);
 CHECK(feed(jitter,18.0f,59999)==None);CHECK(!jitter.watchingLow());CHECK(feed(jitter,17.99f,60000)==None);
 CHECK(run(jitter,17.99f,65000,50000)==0);CHECK(feed(jitter,17.99f,119999)==None);CHECK(feed(jitter,17.99f,120000)==Fire);
 // Invalid/stale/nonfinite data interrupt continuous low time, never clear fired.
 Rule gap;CHECK(gap.configure(quick()));CHECK(gap.setMode(Preview,0));CHECK(run(gap,17,0,55000)==0);
 CHECK(gap.update(temperature::invalid("missing"),60000)==None);CHECK(!gap.watchingLow());
 CHECK(run(gap,17,65000,60000)==1);CHECK(gap.firedEpisode());
 CHECK(gap.update(temperature::invalid("crc"),130000)==None);CHECK(gap.firedEpisode());
 CHECK(gap.update(at(20,0),130000)==None);CHECK(gap.firedEpisode());
 CHECK(gap.update(at(std::numeric_limits<float>::quiet_NaN(),135000),135000)==None);CHECK(gap.firedEpisode());
 CHECK(gap.update(at(std::numeric_limits<float>::infinity(),140000),140000)==None);CHECK(gap.firedEpisode());
 CHECK(gap.update(at(126,145000),145000)==None);CHECK(gap.firedEpisode());
 CHECK(feed(gap,19,150000)==None);CHECK(!gap.firedEpisode());
 // No update for >30 seconds cannot be treated as continuous observation.
 Rule absent;CHECK(absent.configure(quick()));CHECK(absent.setMode(Preview,0));CHECK(feed(absent,17,0)==None);
 CHECK(feed(absent,17,30000)==None);CHECK(feed(absent,17,60001)==None);CHECK(absent.lowElapsedMs(60001)==0);
 CHECK(run(absent,17,65001,50000)==0);CHECK(feed(absent,17,120001)==Fire);
 // A repeated mode selection is idempotent and cannot hide an observation gap.
 Rule same;CHECK(same.configure(quick()));CHECK(same.setMode(Preview,0));CHECK(feed(same,17,0)==None);
 CHECK(same.setMode(Preview,50000));CHECK(feed(same,17,60000)==None);CHECK(same.lowElapsedMs(60000)==0);
 // Mode transitions clear tracking but preserve fired and cooldown, including Off.
 Rule mode;CHECK(mode.configure(quick()));CHECK(mode.setMode(Preview,0));CHECK(run(mode,17,0,60000)==1);
 CHECK(mode.setMode(On,60001));CHECK(mode.firedEpisode()&&mode.cooling(60001));CHECK(run(mode,17,65000,60000)==0);
 CHECK(mode.setMode(Off,130000));CHECK(mode.firedEpisode());CHECK(feed(mode,18.9f,135000)==None);CHECK(mode.firedEpisode());
 CHECK(feed(mode,19,140000)==None);CHECK(!mode.firedEpisode()&&mode.cooling(140000));
 CHECK(mode.setMode(Preview,145000));CHECK(!mode.watchingLow());
 CHECK(!mode.setMode(static_cast<Mode>(255),146000));CHECK(mode.mode()==Preview);
 // Cooldown suppresses AND CONSUMES qualification, so expiry never causes catch-up.
 Rule cool;CHECK(cool.configure(quick()));CHECK(cool.setMode(Preview,0));CHECK(run(cool,17,0,60000)==1);
 CHECK(feed(cool,19,61000)==None);CHECK(run(cool,17,62000,60000)==0);CHECK(cool.firedEpisode());
 CHECK(cool.cooling(1859999));CHECK(!cool.cooling(1860000));CHECK(run(cool,17,127000,2000000)==0);CHECK(cool.firedEpisode());
 CHECK(feed(cool,19,2132000)==None);CHECK(run(cool,17,2133000,60000)==1);
 // Reconfiguration resets tracking but preserves episode and last Fire cooldown.
 Rule config;CHECK(config.configure(quick()));CHECK(config.setMode(Preview,0));CHECK(run(config,17,0,55000)==0);
 Settings changed=quick();changed.pressCount=2;CHECK(config.configure(changed));CHECK(config.settings().pressCount==2);CHECK(!config.watchingLow());
 CHECK(feed(config,17,60000)==None);CHECK(run(config,17,65000,55000)==1);CHECK(config.firedEpisode());
 changed.pressCount=3;changed.boostC10=170;changed.cooldownMinutes=60;CHECK(config.configure(changed));
 CHECK(config.firedEpisode()&&config.cooling(1920000));CHECK(config.settings().pressCount==3);
 CHECK(!config.configure(Settings(49)));CHECK(config.settings().boostC10==170&&config.mode()==Preview&&config.firedEpisode());
 CHECK(feed(config,18,125000)==None);CHECK(!config.firedEpisode()); // recovery uses new threshold +1C
 // An explicitly saved interval replaces the old duration without losing the
 // last Fire timestamp or clearing the consumed low episode.
 Rule established;Settings longCooldown=quick();longCooldown.cooldownMinutes=180;
 CHECK(established.configure(longCooldown));CHECK(established.setMode(Preview,0));CHECK(run(established,17,0,60000)==1);
 Settings tenMinutes=quick();tenMinutes.cooldownMinutes=10;
 CHECK(established.configure(tenMinutes));CHECK(established.firedEpisode());
 CHECK(established.cooling(60000+600000-1));CHECK(!established.cooling(60000+600000));
 CHECK(established.setMode(Off,100000));CHECK(established.cooling(60000+599999));
 CHECK(established.setMode(Preview,100001));CHECK(established.cooling(60000+599999));
 // Active mode changes restart unfinished timing rather than inheriting partial low time.
 Rule switcher;CHECK(switcher.configure(quick()));CHECK(switcher.setMode(Preview,0));CHECK(run(switcher,17,0,55000)==0);
 CHECK(switcher.setMode(On,55001));CHECK(!switcher.watchingLow());CHECK(feed(switcher,17,60000)==None);
 CHECK(run(switcher,17,65000,55000)==1);
 // uint32 wrap covers low duration, cooldown and stale measurements.
 Rule wrap;CHECK(wrap.configure(quick()));uint32_t base=0xFFFF9000UL;CHECK(wrap.setMode(Preview,base));
 CHECK(run(wrap,17,base,60000)==1);CHECK(wrap.firedEpisode());CHECK(wrap.cooling(base+60000+1799999));CHECK(!wrap.cooling(base+60000+1800000));
 CHECK(wrap.update(at(20,base),base+100000)==None);CHECK(wrap.firedEpisode());CHECK(feed(wrap,19,base+100001)==None);CHECK(!wrap.firedEpisode());
 // Custom temperature/duration/count/cooldown settings stay independent of alerts.
 Rule custom;Settings c(50,60,215,2,1,180);CHECK(custom.configure(c));CHECK(custom.setMode(Preview,0));
 CHECK(run(custom,21.49f,0,115000)==0);CHECK(feed(custom,21.5f,119999)==None);CHECK(!custom.watchingLow());
 CHECK(run(custom,21.49f,120000,120000)==1);CHECK(custom.firedEpisode());CHECK(feed(custom,22.49f,245000)==None);CHECK(custom.firedEpisode());
 CHECK(feed(custom,22.5f,250000)==None);CHECK(!custom.firedEpisode());CHECK(custom.cooling(250000));
 std::printf("temperature rules: %u checks passed; storage/episodes/freshness/modes/cooldown/no-catch-up/rollover\n",checks);
}
