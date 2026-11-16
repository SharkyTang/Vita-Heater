#include "../button_control.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace button;
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static void ticks(Controller& c,uint32_t start,uint32_t duration,uint32_t step=1){
 for(uint32_t d=step;d<=duration;d+=step)c.tick(start+d);
}
static uint32_t reach(Controller& c,Phase target,uint32_t& now){
 for(unsigned i=0;i<50000&&c.phase()!=target;++i)c.tick(++now);
 CHECK(c.phase()==target);return now;
}
static void configured(Controller& c,uint16_t release=1000,uint16_t press=1200){CHECK(c.saveCalibration(release,press));}
int main(){
 CHECK(std::strcmp(phaseName(Intermission),"intermission")==0);
 Controller empty;CHECK(empty.completedCycles()==0);CHECK(empty.totalCycles()==0);CHECK(!empty.start(0,4));
 Controller invalid;configured(invalid);const uint8_t bad[]={0,5,255};
 for(uint8_t n:bad){CHECK(!invalid.start(0,n));CHECK(!invalid.enabled());CHECK(invalid.completedCycles()==0);CHECK(invalid.totalCycles()==0);}
 // Exact nominal timing, all four full ramps and stable-release completions.
 Controller c;configured(c);CHECK(c.start(0,4));CHECK(c.totalCycles()==4);CHECK(c.completedCycles()==0);
 uint32_t anchor=0;
 for(unsigned cycle=0;cycle<4;++cycle){
  CHECK(c.phase()==Preparing);CHECK(c.enabled());CHECK(c.busy());CHECK(c.pulseUs()==1000);
  c.tick(anchor+299);CHECK(c.phase()==Preparing);c.tick(anchor+300);CHECK(c.phase()==Pressing);
  for(unsigned step=1;step<=40;++step){c.tick(anchor+300+20*step);CHECK(c.pulseUs()==1000+step*5);}
  CHECK(c.phase()==Holding);CHECK(c.completedCycles()==cycle);
  c.tick(anchor+1349);CHECK(c.phase()==Holding);c.tick(anchor+1350);CHECK(c.phase()==Returning);
  for(unsigned step=1;step<=40;++step){c.tick(anchor+1350+20*step);CHECK(c.pulseUs()==1200-step*5);}
  CHECK(c.phase()==Settling);CHECK(c.enabled());CHECK(c.completedCycles()==cycle);
  c.tick(anchor+2449);CHECK(c.phase()==Settling);CHECK(c.completedCycles()==cycle);
  c.tick(anchor+2450);CHECK(c.completedCycles()==cycle+1);CHECK(!c.enabled());
  if(cycle<3){
   CHECK(c.phase()==Intermission);CHECK(c.busy());CHECK(c.deadlineMs()==0);
   CHECK(!c.start(anchor+2451,1));CHECK(!c.start(anchor+2451,4));CHECK(!c.jog(1500,anchor+2451));
   CHECK(!c.beginCalibration());CHECK(!c.saveCalibration(1100,1300));
   c.tick(anchor+4449);CHECK(c.phase()==Intermission);CHECK(!c.enabled());CHECK(c.busy());
   c.tick(anchor+4450);CHECK(c.phase()==Preparing);CHECK(c.enabled());anchor+=4450;
  }else{CHECK(c.phase()==Completed);CHECK(!c.busy());}
 }
 CHECK(anchor+2450==15800);CHECK(c.cooling(17799));CHECK(!c.start(17799,4));CHECK(!c.cooling(17800));
 CHECK(c.completedCycles()==4);CHECK(c.totalCycles()==4);CHECK(!c.start(17800,5));CHECK(c.completedCycles()==4);
 CHECK(c.start(17800));CHECK(c.totalCycles()==1);CHECK(c.completedCycles()==0);ticks(c,17800,2450);
 CHECK(c.phase()==Completed);CHECK(c.completedCycles()==1);CHECK(c.totalCycles()==1);
 // Cancellation in EACH phase of the second cycle preserves exactly one
 // completed cycle; returning/settling cancellation must not count that cycle.
 const Phase phases[]={Preparing,Pressing,Holding,Returning,Settling,Intermission};
 for(Phase p:phases){
  Controller x;configured(x);CHECK(x.start(0,4));uint32_t now=0;reach(x,Intermission,now);
  CHECK(x.completedCycles()==1);CHECK(!x.enabled());
  if(p!=Intermission){reach(x,Preparing,now);reach(x,p,now);}
  const bool between=p==Intermission;CHECK(x.cancel(now));CHECK(x.completedCycles()==1);
  if(between){CHECK(x.phase()==Cancelled);CHECK(!x.enabled());}
  else {CHECK(x.enabled());reach(x,Cancelled,now);}
  CHECK(!x.enabled());CHECK(!x.busy());CHECK(x.completedCycles()==1);CHECK(x.totalCycles()==4);
  ticks(x,now,30000);CHECK(x.phase()==Cancelled);CHECK(x.completedCycles()==1);CHECK(!x.enabled());
  CHECK(!x.cancel(now+30000));CHECK(x.start(now+30001,4));CHECK(x.completedCycles()==0);CHECK(x.totalCycles()==4);
 }
 // Temperature-rule requests can choose exactly two or three cycles too.
 for(uint8_t count=2;count<=3;++count){
  Controller selected;configured(selected);CHECK(selected.start(0,count));CHECK(selected.totalCycles()==count);
  unsigned holds=0;Phase old=selected.phase();
  const uint32_t expected=uint32_t(count)*2450+uint32_t(count-1)*2000;
  for(uint32_t t=1;t<expected;++t){selected.tick(t);if(selected.phase()==Holding&&old!=Holding)++holds;old=selected.phase();}
  CHECK(selected.phase()==Settling);CHECK(selected.completedCycles()==count-1);CHECK(selected.enabled());
  selected.tick(expected);CHECK(selected.phase()==Completed);CHECK(selected.completedCycles()==count);CHECK(selected.totalCycles()==count);
  CHECK(holds==count);CHECK(!selected.enabled());CHECK(!selected.busy());CHECK(selected.cooling(expected+1999));CHECK(!selected.cooling(expected+2000));
 }
 // Cancelling the last return/settle must never produce a false 4/4 completed.
 const Phase latePhases[]={Returning,Settling};
 for(Phase p:latePhases){
  Controller x;configured(x);CHECK(x.start(0,4));uint32_t now=0;
  while(x.completedCycles()<3) x.tick(++now);
  reach(x,Preparing,now);reach(x,p,now);CHECK(x.cancel(now));reach(x,Cancelled,now);
  CHECK(x.completedCycles()==3);CHECK(x.totalCycles()==4);CHECK(!x.enabled());
 }
 // A fault at any phase is terminal; remaining cycles are never restarted.
 for(Phase p:phases){
  Controller x;configured(x);CHECK(x.start(0,4));uint32_t now=0;reach(x,Intermission,now);
  if(p!=Intermission){reach(x,Preparing,now);reach(x,p,now);}
  x.fault();CHECK(x.phase()==Fault);CHECK(!x.enabled());CHECK(!x.busy());
  CHECK(x.completedCycles()==1);CHECK(x.totalCycles()==4);ticks(x,now,30000);
  CHECK(x.phase()==Fault);CHECK(!x.enabled());CHECK(!x.start(now+30001,4));CHECK(!x.beginCalibration());
 }
 // Reboot means a NEW controller, even if only the verified pair is reloaded.
 Controller before;configured(before);CHECK(before.start(0,4));uint32_t now=0;reach(before,Intermission,now);CHECK(before.completedCycles()==1);
 Controller reboot;configured(reboot);ticks(reboot,0,60000,20);
 CHECK(reboot.phase()==Idle);CHECK(!reboot.enabled());CHECK(!reboot.busy());CHECK(reboot.completedCycles()==0);CHECK(reboot.totalCycles()==0);
 // Reverse calibration travels the same safe steps and completes four cycles.
 Controller reverse;configured(reverse,1800,1600);CHECK(reverse.start(0,4));uint16_t last=1800;unsigned holds=0;Phase old=reverse.phase();
 for(uint32_t t=1;t<=15800;++t){reverse.tick(t);int delta=int(reverse.pulseUs())-int(last);if(delta!=0)CHECK(delta>=-5&&delta<=5);last=reverse.pulseUs();
  if(reverse.phase()==Holding&&old!=Holding)++holds;old=reverse.phase();}
 CHECK(holds==4);CHECK(reverse.phase()==Completed);CHECK(reverse.completedCycles()==4);CHECK(reverse.pulseUs()==1800);
 // Timer wrap covers active cycles and both the intermission and final cooldown.
 Controller wrap;configured(wrap);const uint32_t base=0xFFFFFF00UL;CHECK(wrap.start(base,4));
 for(uint32_t d=1;d<=15800;++d)wrap.tick(base+d);
 CHECK(wrap.phase()==Completed);CHECK(wrap.completedCycles()==4);CHECK(wrap.cooling(base+17799));CHECK(!wrap.cooling(base+17800));
 // Delayed ticks do not skip ramp pulses or catch up multiple cycles.
 Controller delayed;configured(delayed);CHECK(delayed.start(0,4));delayed.tick(300);delayed.tick(320);CHECK(delayed.pulseUs()==1005);
 delayed.tick(1000);CHECK(delayed.pulseUs()==1010);CHECK(delayed.completedCycles()==0);
 now=1000;reach(delayed,Intermission,now);const uint32_t gapAt=now;
 delayed.tick(gapAt+60000);CHECK(delayed.phase()==Preparing);CHECK(delayed.pulseUs()==1000);CHECK(delayed.completedCycles()==1);
 delayed.tick(gapAt+60000);CHECK(delayed.phase()==Preparing);CHECK(delayed.completedCycles()==1);
 // Segment timeout abandons the batch and returns; a separate failed return faults.
 Controller overdue;configured(overdue);CHECK(overdue.start(0,4));overdue.tick(300);overdue.tick(320);overdue.tick(20000);
 CHECK(overdue.phase()==Returning);CHECK(overdue.enabled());CHECK(overdue.completedCycles()==0);CHECK(overdue.deadlineMs()>=3280);
 overdue.tick(20020);overdue.tick(20320);CHECK(overdue.phase()==Cancelled);CHECK(!overdue.enabled());CHECK(overdue.completedCycles()==0);
 Controller stuck;configured(stuck);CHECK(stuck.start(0,4));stuck.tick(300);stuck.tick(320);CHECK(stuck.cancel(321));stuck.tick(10000);
 CHECK(stuck.phase()==Fault);CHECK(stuck.completedCycles()==0);CHECK(!stuck.enabled());
 // All completion history survives calibration; only accepted start clears it.
 CHECK(c.completedCycles()==1);CHECK(c.beginCalibration());CHECK(c.completedCycles()==1);CHECK(c.totalCycles()==1);
 CHECK(!c.start(30000,4));CHECK(c.completedCycles()==1);CHECK(c.jog(1500,30000));CHECK(c.cancel(30001));CHECK(c.completedCycles()==1);
 std::printf("batch control: %u checks passed\n",checks);
}
