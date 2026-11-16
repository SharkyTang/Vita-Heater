#include "../button_control.h"
#include <cstdio>
#include <cstdlib>
using namespace button;
int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static void run(Controller& c,uint32_t a,uint32_t b,uint32_t dt=20){for(uint32_t n=a;n<=b;n+=dt)c.tick(n);}
int main(){
 Controller c;CHECK(!c.enabled());CHECK(!c.calibrated());CHECK(c.pulseUs()==0);CHECK(!c.start(0));CHECK(!c.busy());
 CHECK(!c.saveCalibration(999,1500));CHECK(!c.saveCalibration(1000,2001));CHECK(!c.saveCalibration(1200,1200));
 CHECK(c.saveCalibration(1000,2000));CHECK(!c.enabled());CHECK(c.start(0));CHECK(c.phase()==Preparing);CHECK(c.pulseUs()==1000);
 CHECK(c.deadlineMs()>8000);CHECK(!c.start(1));CHECK(!c.jog(1200,1));CHECK(!c.saveCalibration(1100,1500));
 c.tick(299);CHECK(c.phase()==Preparing);c.tick(300);CHECK(c.phase()==Pressing);c.tick(319);CHECK(c.pulseUs()==1000);
 c.tick(320);CHECK(c.pulseUs()==1005);c.tick(1000);CHECK(c.pulseUs()==1010); // no delayed catch-up
 run(c,1020,4980);CHECK(c.phase()==Holding);CHECK(c.pulseUs()==2000);
 c.tick(5209);CHECK(c.phase()==Holding);c.tick(5210);CHECK(c.phase()==Returning);
 run(c,5230,9210);CHECK(c.phase()==Settling);CHECK(c.pulseUs()==1000);CHECK(c.enabled());
 c.tick(9509);CHECK(c.enabled());c.tick(9510);CHECK(!c.enabled());CHECK(c.phase()==Completed);
 CHECK(c.cooling(11509));CHECK(!c.start(11509));CHECK(!c.cooling(11510));CHECK(c.start(11510));
 CHECK(c.cancel(11511));CHECK(c.phase()==Returning);c.tick(11531);CHECK(c.phase()==Settling);c.tick(11831);CHECK(c.phase()==Cancelled);CHECK(!c.enabled());
 // No calibration: first manual pulse uses explicit value, and expiry merely stops PWM.
 Controller j;CHECK(j.jog(1777,0));CHECK(j.pulseUs()==1777);CHECK(!j.recordable());j.tick(299);CHECK(!j.recordable());j.tick(300);CHECK(j.recordable());
 CHECK(j.jog(1777,301));CHECK(!j.recordable());j.tick(601);CHECK(j.recordable());
 CHECK(!j.saveCalibration(1000,2000));CHECK(j.jog(1600,602));j.tick(622);CHECK(j.pulseUs()==1772);CHECK(!j.recordable());
 j.tick(15602);CHECK(j.phase()==Cancelled);CHECK(!j.enabled());CHECK(!j.calibrated());CHECK(!j.start(18000));
 // A manually marked temporary release enables return before full calibration.
 Controller r;CHECK(!r.rememberRelease());CHECK(r.jog(1777,0));CHECK(!r.rememberRelease());r.tick(300);
 CHECK(r.rememberRelease());CHECK(!r.calibrated());CHECK(!r.start(301));CHECK(r.jog(1600,301));
 run(r,321,1341);CHECK(r.pulseUs()==1600);CHECK(r.recordable());CHECK(r.cancel(1342));CHECK(r.phase()==Returning);
 run(r,1362,2502);CHECK(r.phase()==Cancelled);CHECK(r.pulseUs()==1777);CHECK(!r.enabled());CHECK(!r.calibrated());CHECK(!r.start(5000));
 // The same temporary release is used when the calibration lease expires.
 CHECK(r.jog(1700,5000));run(r,5020,5400);r.tick(20000);CHECK(r.phase()==Returning);
 run(r,20020,21000);CHECK(r.phase()==Cancelled);CHECK(r.pulseUs()==1777);CHECK(!r.calibrated());CHECK(!r.start(24000));
 // Temporary return points never mutate an older persisted calibration.
 Controller saved;CHECK(saved.saveCalibration(1000,1100));CHECK(saved.jog(1300,0));saved.tick(300);CHECK(saved.rememberRelease());
 CHECK(saved.releaseUs()==1000);CHECK(saved.pressUs()==1100);CHECK(saved.jog(1400,301));run(saved,321,1001);CHECK(saved.cancel(1002));run(saved,1022,1802);CHECK(saved.pulseUs()==1300);CHECK(saved.phase()==Cancelled);
 CHECK(saved.saveCalibration(1250,1350));CHECK(saved.jog(1400,4000));CHECK(saved.cancel(4001));run(saved,4021,5001);CHECK(saved.pulseUs()==1250);CHECK(saved.phase()==Cancelled);
 // Calibration lease return uses an existing verified release pulse.
 Controller k;CHECK(k.saveCalibration(1800,1600));CHECK(k.jog(1700,0));k.tick(15000);CHECK(k.phase()==Returning);run(k,15020,15700);CHECK(k.phase()==Cancelled);CHECK(k.pulseUs()==1800);CHECK(!k.enabled());
 // Cancelling at the press end returns; a repeated cancel does not shorten its deadline.
 Controller d;CHECK(d.saveCalibration(2000,1000));CHECK(d.start(0));run(d,20,4320);CHECK(d.phase()==Holding);CHECK(d.cancel(4321));uint32_t budget=d.deadlineMs();CHECK(d.cancel(4322));CHECK(d.deadlineMs()==budget);run(d,4341,8641);CHECK(d.phase()==Cancelled);CHECK(d.pulseUs()==2000);
 // Wall-clock action timeout changes to return instead of detaching in the press position.
 Controller t;CHECK(t.saveCalibration(1000,2000));CHECK(t.start(0));t.tick(300);t.tick(320);CHECK(t.pulseUs()==1005);t.tick(40000);CHECK(t.phase()==Returning);CHECK(t.enabled());CHECK(t.deadlineMs()>=3280);t.tick(40020);CHECK(t.phase()==Settling);t.tick(40320);CHECK(t.phase()==Cancelled);CHECK(!t.enabled());
 // A second, independently budgeted return timeout becomes a visible fault.
 Controller f;CHECK(f.saveCalibration(1000,2000));CHECK(f.start(0));f.tick(300);f.tick(320);CHECK(f.cancel(321));f.tick(10000);CHECK(f.phase()==Fault);CHECK(!f.enabled());CHECK(!f.start(20000));CHECK(!f.jog(1500,20000));
 // Timer wrap works for prepare, movement, completion and cooldown.
 Controller w;CHECK(w.saveCalibration(1500,1510));uint32_t n=0xFFFFFF00UL;CHECK(w.start(n));for(int i=1;i<=60;++i)w.tick(n+uint32_t(i*20));CHECK(w.phase()==Completed);CHECK(!w.enabled());CHECK(w.cooling(n+1200));
 // Slow but bounded scheduling preserves 5us maximum increments and eventually completes.
 Controller s;CHECK(s.saveCalibration(1000,1100));CHECK(s.start(0));uint16_t old=1000;for(uint32_t now=50;now<10000;now+=50){s.tick(now);int diff=int(s.pulseUs())-int(old);CHECK(diff>=-5&&diff<=5);old=s.pulseUs();}CHECK(s.phase()==Completed);CHECK(!s.enabled());
 // Beginning a new installation calibration revokes the old pair and return point.
 Controller edit;CHECK(edit.saveCalibration(1000,1100));CHECK(edit.beginCalibration());CHECK(!edit.calibrated());
 CHECK(edit.releaseUs()==0);CHECK(edit.pressUs()==0);CHECK(edit.pulseUs()==0);CHECK(!edit.start(0));CHECK(edit.jog(1600,0));
 CHECK(!edit.beginCalibration());edit.tick(300);CHECK(edit.rememberRelease());CHECK(edit.cancel(301));run(edit,321,721);
 CHECK(edit.phase()==Cancelled);CHECK(edit.cooling(722));CHECK(edit.beginCalibration());CHECK(edit.cooling(722));CHECK(!edit.jog(1500,722));
 CHECK(!edit.calibrated());CHECK(!edit.start(5000));CHECK(edit.jog(1700,3000));CHECK(edit.cancel(3001));
 CHECK(!edit.enabled());CHECK(edit.phase()==Cancelled); // no old or temporary return survives beginCalibration()
 CHECK(edit.saveCalibration(1300,1400));CHECK(edit.calibrated());CHECK(edit.start(6000));CHECK(!edit.beginCalibration());
 edit.fault();CHECK(!edit.beginCalibration());
 // Fault never auto-recovers, and no API call can start PWM afterwards.
 c.fault();CHECK(!c.enabled());CHECK(c.phase()==Fault);CHECK(!c.start(20000));CHECK(!c.saveCalibration(1100,1500));
 CHECK(!j.jog(999,20000));CHECK(!j.jog(2001,20000));
 std::printf("control: %d checks passed\n",checks);
}
