#ifndef BENCH_SERVO_CONTROL_H
#define BENCH_SERVO_CONTROL_H

#include <stdint.h>

namespace bench {

enum class Result {
  Accepted, InvalidPosition, StaleGeneration, StaleSequence, Inactive
};

// Pure command state; no PWM, networking, allocation, or internal locking.
// Serialize every call externally. Only the motor task applies the snapshot:
// disabled means detach, enabled means the returned pulse may be commanded.
// Pulse history is not a measurement of physical position or movement speed.
class Controller {
 public:
  static const uint32_t kLeaseMs = 15000;
  static const uint32_t kStepMs = 20;
  static const uint16_t kStepUs = 5;

  Controller()
      : enabled_(false), pulseUs_(1500), targetPosition_(50), generation_(1),
        sequence_(0), leaseAt_(0), lastStepAt_(0) {}

  Result setTarget(int position, uint32_t generation, uint32_t sequence,
                   uint32_t now) {
    expireLease(now);
    if (position < 0 || position > 100) return Result::InvalidPosition;
    if (generation != generation_) return Result::StaleGeneration;
    if (!newer(sequence, sequence_)) return Result::StaleSequence;
    if (!enabled_) {
      enabled_ = true;
      lastStepAt_ = now;
    }
    targetPosition_ = position;
    sequence_ = sequence;
    leaseAt_ = now;
    return Result::Accepted;
  }

  // A heartbeat can maintain an existing lease, never start or resume one.
  // Timed inputs also expire overdue leases before validating their generation.
  Result heartbeat(uint32_t generation, uint32_t now) {
    expireLease(now);
    if (generation != generation_) return Result::StaleGeneration;
    if (!enabled_) return Result::Inactive;
    leaseAt_ = now;
    return Result::Accepted;
  }

  // Every release revokes prior requests, even if already disabled. Preserve
  // pulse and target for display; a fresh manual request starts sequence 1 in
  // the new generation. Release never commands centering or physical return.
  void release() {
    enabled_ = false;
    ++generation_;
    sequence_ = 0;
  }

  void tick(uint32_t now, bool stationConnected) {
    if (!enabled_) return;
    if (!stationConnected) {
      release();
      return;
    }
    expireLease(now);
    if (!enabled_ || elapsed(now, lastStepAt_) < kStepMs) return;
    lastStepAt_ = now;  // One step only; delayed ticks never catch up in a burst.
    const uint16_t target = static_cast<uint16_t>(1000 + targetPosition_ * 10);
    if (pulseUs_ < target) {
      const uint16_t gap = static_cast<uint16_t>(target - pulseUs_);
      pulseUs_ = static_cast<uint16_t>(pulseUs_ + (gap < kStepUs ? gap : kStepUs));
    } else if (pulseUs_ > target) {
      const uint16_t gap = static_cast<uint16_t>(pulseUs_ - target);
      pulseUs_ = static_cast<uint16_t>(pulseUs_ - (gap < kStepUs ? gap : kStepUs));
    }
  }

  bool enabled() const { return enabled_; }
  uint16_t pulseUs() const { return pulseUs_; }
  int targetPosition() const { return targetPosition_; }
  uint32_t generation() const { return generation_; }
  uint32_t sequence() const { return sequence_; }

 private:
  static uint32_t elapsed(uint32_t now, uint32_t then) {
    return static_cast<uint32_t>(now - then);
  }
  static bool newer(uint32_t candidate, uint32_t previous) {
    const uint32_t difference = static_cast<uint32_t>(candidate - previous);
    // Portable equivalent of an int32_t sequence difference > 0. Sequence
    // increments must stay within the usual unsigned half-range window.
    return difference != 0 && difference < 0x80000000UL;
  }
  void expireLease(uint32_t now) {
    if (enabled_ && elapsed(now, leaseAt_) >= kLeaseMs) release();
  }

  bool enabled_;
  uint16_t pulseUs_;
  int targetPosition_;
  uint32_t generation_;
  uint32_t sequence_;
  uint32_t leaseAt_;
  uint32_t lastStepAt_;
};

}  // namespace bench

#endif  // BENCH_SERVO_CONTROL_H
