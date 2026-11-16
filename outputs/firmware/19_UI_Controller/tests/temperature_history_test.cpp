#include "../temperature_history.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <limits>
using temperature_history::History;
using temperature_history::Point;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static temperature::Reading sample(float c,uint32_t at){return {true,c,at,"ok"};}
static Point point(const History& h,uint16_t index){Point out{};CHECK(h.point(index,out));return out;}
static bool near(float a,float b){return std::fabs(a-b)<0.0001f;}
int main(){
 CHECK(sizeof(History)<=12*1024);CHECK(temperature_history::kCapacity==1440);
 History empty;CHECK(empty.size()==0&&empty.recordedSeconds()==0);Point out{};CHECK(!empty.point(0,out));
 empty.begin(1000);CHECK(empty.size()==1&&!point(empty,0).valid);CHECK(!empty.point(1,out));
 CHECK(!empty.update(temperature::invalid("starting"),1000));CHECK(!point(empty,0).valid);
 // The current partial minute is available immediately, with real sample age.
 History mean;mean.begin(1000);CHECK(mean.update(sample(19,1250),1250));CHECK(near(point(mean,0).celsius,19));
 CHECK(!mean.update(sample(90,1250),1500));CHECK(near(point(mean,0).celsius,19)); // Same measuredAt cannot be reweighted.
 CHECK(mean.update(sample(21,4250),4250));CHECK(near(point(mean,0).celsius,20));
 CHECK(mean.advance(6000));CHECK(point(mean,0).ageSeconds==1&&mean.recordedSeconds()==5);
 // All invalid values and stale/future timestamps remain gaps, not zeroes.
 History invalid;invalid.begin(0);
 CHECK(!invalid.update(sample(std::numeric_limits<float>::quiet_NaN(),0),0));
 CHECK(!invalid.update(sample(std::numeric_limits<float>::infinity(),1),1));
 CHECK(!invalid.update(sample(126,2),2));CHECK(!invalid.update(sample(-56,3),3));
 CHECK(!invalid.update(sample(20,0),30001));CHECK(!invalid.update(sample(20,40001),40000));
 CHECK(!point(invalid,0).valid);CHECK(invalid.update(sample(-55,40001),40001));
 CHECK(invalid.update(sample(125,40002),40002));CHECK(near(point(invalid,0).celsius,35));
 // Delayed conversion crossing a minute boundary belongs to the prior minute.
 History delayed;delayed.begin(0);CHECK(delayed.update(sample(18,59000),59000));
 CHECK(delayed.update(sample(22,59990),60010));CHECK(delayed.size()==2);
 CHECK(point(delayed,0).valid&&near(point(delayed,0).celsius,20));CHECK(!point(delayed,1).valid);
 CHECK(delayed.update(sample(24,60020),60020));CHECK(near(point(delayed,1).celsius,24));
 CHECK(!delayed.update(sample(100,60000),60030));CHECK(near(point(delayed,1).celsius,24));
 // Equal temperatures with distinct sample timestamps both contribute.
 History weights;weights.begin(0);CHECK(weights.update(sample(18,1000),1000));
 CHECK(weights.update(sample(18,6000),6000));CHECK(weights.update(sample(24,11000),11000));
 for(uint32_t now=11001;now<15000;++now)CHECK(!weights.update(sample(24,11000),now));
 CHECK(near(point(weights,0).celsius,20));
 // Missing minutes use null points rather than connecting across missing time.
 History gaps;gaps.begin(0);CHECK(gaps.update(sample(19,0),0));CHECK(gaps.advance(180000));
 CHECK(gaps.size()==4&&gaps.recordedSeconds()==180);CHECK(point(gaps,0).valid&&point(gaps,0).ageSeconds==180);
 for(uint16_t i=1;i<4;++i){auto p=point(gaps,i);CHECK(!p.valid&&p.ageSeconds==uint32_t(3-i)*60);}
 CHECK(gaps.update(sample(21,181000),181000));CHECK(near(point(gaps,3).celsius,21));
 // Capacity always includes the current minute and the most recent 1439 ones.
 History rolling;rolling.begin(0);
 for(uint32_t minute=0;minute<1540;++minute){
  const uint32_t at=minute*60000+1000;CHECK(rolling.update(sample(20+float(minute)/1000,at),at));
  CHECK(rolling.size()==(minute<1440?minute+1:1440));
 }
 CHECK(rolling.recordedSeconds()==86400);CHECK(rolling.size()==1440);
 CHECK(near(point(rolling,0).celsius,20.1f));CHECK(point(rolling,0).ageSeconds==86340);
 CHECK(near(point(rolling,1439).celsius,21.539f)&&point(rolling,1439).ageSeconds==0);
 for(uint16_t i=1;i<rolling.size();++i)CHECK(point(rolling,i-1).ageSeconds>=point(rolling,i).ageSeconds);
 // A long scheduler gap cannot preserve stale data outside the 24-hour window.
 CHECK(rolling.advance(rolling.recordedSeconds()*1000+200000000));CHECK(rolling.size()==1440);
 for(uint16_t i=0;i<rolling.size();++i)CHECK(!point(rolling,i).valid);
 // Ordinary uint32 millis wrap is monotonic; stale callers cannot move time.
 History wrap;const uint32_t base=0xFFFFFF00UL;wrap.begin(base);
 CHECK(wrap.update(sample(20,uint32_t(base+750)),uint32_t(base+751)));
 CHECK(wrap.advance(uint32_t(base+60100)));CHECK(wrap.size()==2&&wrap.recordedSeconds()==60);
 CHECK(point(wrap,0).ageSeconds==59);CHECK(!point(wrap,1).valid);
 CHECK(wrap.update(sample(22,uint32_t(base+60500)),uint32_t(base+60500)));
 CHECK(!wrap.advance(uint32_t(base+60499)));CHECK(wrap.recordedSeconds()==60);
 CHECK(near(point(wrap,1).celsius,22));
 // Fresh data predating collection must not be borrowed as pre-boot history.
 History start;start.begin(10000);CHECK(!start.update(sample(18,9000),10001));
 CHECK(!point(start,0).valid);CHECK(start.update(sample(20,10001),10001));
 start.begin(20000);CHECK(start.recordedSeconds()==0&&start.size()==1&&!point(start,0).valid);
 CHECK(!start.update(sample(20,10001),20001));CHECK(start.update(sample(21,20001),20001));
 std::printf("temperature history: %u checks passed; RAM=%zu bytes; minute means/dedup/partial/gaps/rolling/reboot/millis-wrap\n",checks,sizeof(History));
}
