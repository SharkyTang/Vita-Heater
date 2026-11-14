#include "../bench_control.h"

#include <cstdlib>
#include <iostream>
#include <limits>

using bench::Controller;
using bench::Result;

static unsigned checks = 0;

static void check(bool passed, const char* description) {
  ++checks;
  if (!passed) {
    std::cerr << "FAIL: " << description << '\n';
    std::exit(1);
  }
}

int main() {
  {
    Controller c;
    check(!c.enabled() && c.pulseUs() == 1500 && c.targetPosition() == 50 &&
              c.generation() == 1 && c.sequence() == 0,
          "boot is disabled at neutral command history");
    check(c.heartbeat(1, 10) == Result::Inactive && !c.enabled(),
          "heartbeat cannot enable a booted controller");
    check(c.heartbeat(0, 10) == Result::StaleGeneration && !c.enabled(),
          "old heartbeat cannot enable a booted controller");
    c.tick(20000, false);
    check(!c.enabled() && c.generation() == 1 && c.pulseUs() == 1500,
          "idle ticks never enable, center, or repeatedly revoke");
  }
  {
    Controller c;
    check(c.setTarget(-1, 1, 1, 0) == Result::InvalidPosition &&
              c.setTarget(101, 1, 1, 0) == Result::InvalidPosition &&
              c.setTarget(std::numeric_limits<int>::min(), 1, 1, 0) ==
                  Result::InvalidPosition &&
              c.setTarget(std::numeric_limits<int>::max(), 1, 1, 0) ==
                  Result::InvalidPosition,
          "positions outside 0..100 are rejected before pulse arithmetic");
    check(!c.enabled() && c.targetPosition() == 50 && c.sequence() == 0,
          "invalid target has no command effects");
    check(c.setTarget(100, 0, 1, 0) == Result::StaleGeneration && !c.enabled(),
          "old generation target cannot enable");
    check(c.setTarget(100, 1, 0, 0) == Result::StaleSequence && !c.enabled(),
          "initial sequence must advance beyond zero");
    check(c.setTarget(100, 1, 1, 100) == Result::Accepted && c.enabled() &&
              c.pulseUs() == 1500 && c.targetPosition() == 100,
          "manual target enables without jumping commanded pulse");
    c.tick(119, true);
    check(c.pulseUs() == 1500, "no slew before 20 ms");
    c.tick(120, true);
    check(c.pulseUs() == 1505, "first slew is 5 us at 20 ms");
    c.tick(120, true);
    check(c.pulseUs() == 1505, "same-time repeated tick does not slew");
    c.tick(1120, true);
    check(c.pulseUs() == 1510, "delayed tick takes one step without catch-up");
    check(c.setTarget(0, 1, 2, 1121) == Result::Accepted && c.pulseUs() == 1510,
          "manual target change preserves pulse history");
    c.tick(1140, true);
    check(c.pulseUs() == 1505, "target change reverses with bounded slew");
  }
  {
    Controller low;
    low.setTarget(0, 1, 1, 0);
    for (uint32_t time = 20; time <= 2020; time += 20) low.tick(time, true);
    check(low.pulseUs() == 1000, "position zero reaches 1000 us without overshoot");
    Controller high;
    high.setTarget(100, 1, 1, 0);
    for (uint32_t time = 20; time <= 2020; time += 20) high.tick(time, true);
    check(high.pulseUs() == 2000, "position 100 reaches 2000 us without overshoot");
    Controller center;
    center.setTarget(50, 1, 1, 0);
    center.tick(20, true);
    check(center.pulseUs() == 1500 && center.enabled(),
          "position 50 holds nominal neutral without oscillation");
  }
  {
    Controller c;
    c.setTarget(60, 1, 10, 0);
    check(c.setTarget(0, 1, 10, 1) == Result::StaleSequence &&
              c.setTarget(0, 1, 9, 1) == Result::StaleSequence &&
              c.targetPosition() == 60 && c.sequence() == 10,
          "duplicate and out-of-order targets cannot change the target");
    check(c.setTarget(0, 1, 0x8000000Au, 1) == Result::StaleSequence,
          "ambiguous half-range sequence jump is rejected");
    Controller wrap;
    check(wrap.setTarget(60, 1, 0x7FFFFFFFu, 0) == Result::Accepted &&
              wrap.setTarget(60, 1, 0xFFFFFFFEu, 1) == Result::Accepted &&
              wrap.setTarget(60, 1, 0xFFFFFFFFu, 2) == Result::Accepted &&
              wrap.setTarget(70, 1, 0, 3) == Result::Accepted,
          "strictly newer sequences work across uint32 wrap");
    check(wrap.setTarget(0, 1, 0xFFFFFFFFu, 4) == Result::StaleSequence &&
              wrap.targetPosition() == 70,
          "pre-wrap sequence is stale after sequence wrap");
  }
  {
    Controller c;
    c.setTarget(100, 1, 1, 0);
    c.tick(20, true);
    c.release();
    check(!c.enabled() && c.generation() == 2 && c.sequence() == 0 &&
              c.pulseUs() == 1505 && c.targetPosition() == 100,
          "STOP releases, revokes generation, and retains display/history");
    check(c.setTarget(0, 1, 2, 21) == Result::StaleGeneration && !c.enabled(),
          "target pending before STOP cannot resume motion");
    check(c.heartbeat(1, 21) == Result::StaleGeneration &&
              c.heartbeat(2, 21) == Result::Inactive && !c.enabled(),
          "neither old nor current heartbeat can undo STOP");
    c.tick(1000, true);
    check(c.pulseUs() == 1505 && !c.enabled(), "STOP never centers automatically");
    check(c.setTarget(0, 2, 1, 1001) == Result::Accepted && c.pulseUs() == 1505,
          "fresh manual target resumes from last commanded pulse");
    c.tick(1020, true);
    check(c.pulseUs() == 1505, "resumed controller gets a fresh slew deadline");
    c.tick(1021, true);
    check(c.pulseUs() == 1500, "resumed target slews rather than jumping");
    c.release();
    c.release();
    check(c.generation() == 4 && !c.enabled(),
          "release invalidates pending targets even when already off");
  }
  {
    Controller c;
    c.setTarget(100, 1, 1, 0);
    check(c.heartbeat(1, 14999) == Result::Accepted,
          "heartbeat before expiry refreshes an active lease");
    c.tick(29998, true);
    check(c.enabled(), "lease remains active just before refreshed deadline");
    const uint16_t heldPulse = c.pulseUs();
    c.tick(29999, true);
    check(!c.enabled() && c.generation() == 2 && c.pulseUs() == heldPulse &&
              c.targetPosition() == 100,
          "lease expires at exactly 15000 ms without centering");
    check(c.heartbeat(2, 30000) == Result::Inactive &&
              c.setTarget(0, 1, 2, 30000) == Result::StaleGeneration && !c.enabled(),
          "heartbeat and old pending target cannot undo timeout");
    check(c.setTarget(0, 2, 1, 30000) == Result::Accepted && c.enabled(),
          "fresh manual target can resume after timeout");
    c.tick(30001, false);
    check(!c.enabled() && c.generation() == 3 && c.targetPosition() == 0,
          "station loss releases and retains target display");
    c.tick(30002, false);
    check(c.generation() == 3, "continued station loss does not keep incrementing");
    check(c.heartbeat(3, 30003) == Result::Inactive &&
              c.setTarget(100, 2, 2, 30003) == Result::StaleGeneration,
          "old requests and heartbeat cannot resume after disconnect");
    check(c.setTarget(25, 3, 1, 30004) == Result::Accepted && c.enabled(),
          "fresh manual target can resume after reconnection");
  }
  {
    Controller heartbeatLate;
    heartbeatLate.setTarget(100, 1, 1, 0);
    check(heartbeatLate.heartbeat(1, 15000) == Result::StaleGeneration &&
              !heartbeatLate.enabled() && heartbeatLate.generation() == 2,
          "late heartbeat expires lease even before next motor tick");
    Controller targetLate;
    targetLate.setTarget(100, 1, 1, 0);
    check(targetLate.setTarget(0, 1, 2, 15000) == Result::StaleGeneration &&
              !targetLate.enabled() && targetLate.generation() == 2,
          "late pending target cannot refresh expired lease before next tick");
    Controller invalidLate;
    invalidLate.setTarget(100, 1, 1, 0);
    check(invalidLate.setTarget(101, 1, 2, 15000) == Result::InvalidPosition &&
              !invalidLate.enabled() && invalidLate.generation() == 2,
          "even an invalid timed input first expires an overdue lease");
    Controller duplicate;
    duplicate.setTarget(100, 1, 1, 0);
    duplicate.setTarget(0, 1, 1, 14999);
    duplicate.heartbeat(0, 14999);
    duplicate.tick(15000, true);
    check(!duplicate.enabled(), "rejected target or heartbeat never refreshes lease");
  }
  {
    const uint32_t start = std::numeric_limits<uint32_t>::max() - 10;
    Controller c;
    c.setTarget(100, 1, 1, start);
    c.tick(static_cast<uint32_t>(start + 19u), true);
    check(c.pulseUs() == 1500, "slew waits across millis wrap");
    c.tick(static_cast<uint32_t>(start + 20u), true);
    check(c.pulseUs() == 1505, "slew deadline works across millis wrap");
    c.tick(static_cast<uint32_t>(start + 14999u), true);
    check(c.enabled(), "lease is valid just before deadline across millis wrap");
    c.tick(static_cast<uint32_t>(start + 15000u), true);
    check(!c.enabled() && c.generation() == 2,
          "lease expires across millis wrap");
  }
  std::cout << "PASS: " << checks << " bench-control checks (no hardware)\n";
}
