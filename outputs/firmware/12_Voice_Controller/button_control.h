#pragma once
#include <stdint.h>

// Pure command state. All methods and the PWM update must share the owner's
// task mutex. pulseUs() is a commanded pulse, never measured shaft feedback.
namespace button {
enum Phase { Idle, Preparing, Pressing, Holding, Returning, Settling,
             Completed, Cancelled, Calibrating, Fault, Intermission };
inline const char* phaseName(Phase p) {
  switch(p) {
    case Idle:return "idle"; case Preparing:return "preparing";
    case Pressing:return "pressing"; case Holding:return "holding";
    case Returning:return "returning"; case Settling:return "settling";
    case Completed:return "completed"; case Cancelled:return "cancelled";
    case Calibrating:return "calibrating"; case Fault:return "fault";
    case Intermission:return "intermission";
  }
  return "fault";
}
class Controller {
 public:
  static const uint32_t kStepMs=20, kPrepareMs=300, kHoldMs=250,
      kSettleMs=300, kCooldownMs=2000, kCalibrationLeaseMs=15000;
  static const uint16_t kStepUs=5;
  Controller():phase_(Idle),enabled_(false),valid_(false),hasFinished_(false),
      cancelled_(false),hasTemporaryRelease_(false),pulse_(0),target_(0),release_(0),press_(0),
      temporaryRelease_(0),returnPulse_(0),completedCycles_(0),totalCycles_(0),
      phaseAt_(0),stepAt_(0),startedAt_(0),finishedAt_(0),jogAt_(0),
      arrivedAt_(0),budget_(0),arrived_(false) {}
  uint8_t completedCycles()const{return completedCycles_;}
  uint8_t totalCycles()const{return totalCycles_;}
  bool calibrated()const{return valid_;}
  uint16_t releaseUs()const{return release_;}
  uint16_t pressUs()const{return press_;}
  uint16_t pulseUs()const{return pulse_;}
  Phase phase()const{return phase_;}
  bool enabled()const{return enabled_;}
  bool busy()const{return phase_==Preparing||phase_==Pressing||phase_==Holding||
      phase_==Returning||phase_==Settling||phase_==Calibrating||phase_==Intermission;}
  bool cooling(uint32_t now)const{return hasFinished_&&elapsed(now,finishedAt_)<kCooldownMs;}
  // Current action/return deadline budget, measured from its last transition.
  uint32_t deadlineMs()const{return budget_;}
  bool saveCalibration(uint16_t release,uint16_t press){
    if(enabled_||busy()||phase_==Fault||!validPulse(release)||!validPulse(press)||release==press)return false;
    release_=release;press_=press;valid_=true;hasTemporaryRelease_=false;return true;
  }
  // Owner must persist its dirty marker before calling this at the beginning
  // of a new installation calibration. It revokes the old pair immediately,
  // including the old release point, while preserving any cooldown.
  bool beginCalibration(){
    if(enabled_||busy()||phase_==Fault)return false;
    valid_=false;hasTemporaryRelease_=false;
    release_=press_=temporaryRelease_=returnPulse_=pulse_=target_=0;
    arrived_=false;budget_=0;phase_=Idle;return true;
  }
  bool start(uint32_t now,uint8_t cycles=1){
    if((cycles!=1&&cycles!=4)||!valid_||enabled_||busy()||phase_==Fault||cooling(now))return false;
    // Progress belongs to one accepted request. Rejected requests, calibration,
    // cancellation and faults never erase its partial completion history.
    completedCycles_=0;totalCycles_=cycles;cancelled_=false;
    beginCycle(now);return true;
  }
  bool jog(uint16_t pulse,uint32_t now){
    if(!validPulse(pulse)||phase_==Fault||cooling(now)||(busy()&&phase_!=Calibrating))return false;
    if(phase_!=Calibrating){
      // First pulse is explicitly selected by the person at the mechanism.
      // No software estimate can guarantee a gentle first physical movement.
      pulse_=pulse;enabled_=true;phase_=Calibrating;stepAt_=now;
    }
    target_=pulse;jogAt_=lastNow_=now;
    arrived_=pulse_==target_;arrivedAt_=now;
    return true;
  }
  // Captures the position the person has just verified as fully released.
  // This enables calibration return only. It neither persists a calibration
  // nor enables a formal press. Existing saved calibration stays unchanged.
  bool rememberRelease(){
    if(!recordable())return false;
    temporaryRelease_=pulse_;hasTemporaryRelease_=true;return true;
  }
  bool recordable()const{return phase_==Calibrating&&arrived_&&elapsed(lastNow_,arrivedAt_)>=kSettleMs;}
  bool cancel(uint32_t now){
    if(!busy())return false;
    if(phase_==Intermission){finish(now,true);return true;}
    if(phase_==Calibrating&&!valid_&&!hasTemporaryRelease_){finish(now,true);return true;}
    if(phase_==Returning||phase_==Settling){cancelled_=true;return true;}
    beginReturn(now,true);return true;
  }
  void fault(){enabled_=false;phase_=Fault;budget_=0;}
  void tick(uint32_t now){
    lastNow_=now;
    // Intermission intentionally has PWM disabled but remains busy. Process it
    // before enabled_ so the next cycle starts locally without network input.
    if(phase_==Intermission){
      if(elapsed(now,phaseAt_)>=kCooldownMs)beginCycle(now);
      return; // A delayed tick never catches up multiple cycles or ramp steps.
    }
    if(!enabled_)return;
    if(phase_==Calibrating){
      if(elapsed(now,jogAt_)>=kCalibrationLeaseMs){cancel(now);return;}
      if(elapsed(now,stepAt_)>=kStepMs){
        stepAt_=now;stepToward(target_);
        if(pulse_==target_&&!arrived_){arrived_=true;arrivedAt_=now;}
      }
      return;
    }
    if((phase_==Preparing||phase_==Pressing||phase_==Holding)&&elapsed(now,startedAt_)>=budget_){
      beginReturn(now,true);return;
    }
    if((phase_==Returning||phase_==Settling)&&elapsed(now,startedAt_)>=budget_){fault();return;}
    if(phase_==Preparing&&elapsed(now,phaseAt_)>=kPrepareMs){
      phase_=Pressing;phaseAt_=stepAt_=now;return;
    }
    if(phase_==Holding&&elapsed(now,phaseAt_)>=kHoldMs){beginReturn(now,false);return;}
    if(phase_==Settling&&elapsed(now,phaseAt_)>=kSettleMs){
      if(cancelled_){finish(now,true);return;}
      ++completedCycles_;
      if(completedCycles_<totalCycles_){
        enabled_=false;phase_=Intermission;phaseAt_=now;budget_=0;
      }else finish(now,false);
      return;
    }
    if((phase_==Pressing||phase_==Returning)&&elapsed(now,stepAt_)>=kStepMs){
      stepAt_=now;stepToward(phase_==Pressing?press_:returnPulse_);
      if(phase_==Pressing&&pulse_==press_){phase_=Holding;phaseAt_=now;}
      else if(phase_==Returning&&pulse_==returnPulse_){phase_=Settling;phaseAt_=now;}
    }
  }
 private:
  static bool validPulse(uint16_t p){return p>=1000&&p<=2000;}
  static uint32_t elapsed(uint32_t now,uint32_t then){return uint32_t(now-then);}
  static uint32_t travel(uint16_t a,uint16_t b){uint32_t d=a>b?a-b:b-a;return ((d+4)/5)*20;}
  void beginCycle(uint32_t now){
    // No shaft feedback: command the manually verified release pulse at the
    // start of EACH cycle. The 300ms wait is not a physical arrival sensor.
    pulse_=target_=release_;enabled_=true;phase_=Preparing;
    phaseAt_=stepAt_=startedAt_=now;
    budget_=4*(kPrepareMs+2*travel(release_,press_)+kHoldMs+kSettleMs)+2000;
  }
  void stepToward(uint16_t p){
    if(pulse_<p){uint16_t gap=p-pulse_;pulse_+=gap<kStepUs?gap:kStepUs;}
    else if(pulse_>p){uint16_t gap=pulse_-p;pulse_-=gap<kStepUs?gap:kStepUs;}
  }
  void beginReturn(uint32_t now,bool cancelled){
    returnPulse_=(phase_==Calibrating&&hasTemporaryRelease_)?temporaryRelease_:release_;
    cancelled_=cancelled_||cancelled;phase_=Returning;target_=returnPulse_;
    startedAt_=phaseAt_=stepAt_=now;
    budget_=4*(travel(pulse_,returnPulse_)+kSettleMs)+2000;
  }
  void finish(uint32_t now,bool cancelled){
    enabled_=false;phase_=cancelled?Cancelled:Completed;
    hasFinished_=true;finishedAt_=now;budget_=0;
  }
  Phase phase_;bool enabled_,valid_,hasFinished_,cancelled_,hasTemporaryRelease_;
  uint16_t pulse_,target_,release_,press_,temporaryRelease_,returnPulse_;
  uint8_t completedCycles_,totalCycles_;
  uint32_t phaseAt_,stepAt_,startedAt_,finishedAt_,jogAt_,arrivedAt_,budget_;
  bool arrived_;
  uint32_t lastNow_=0;
};
}
