#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>

namespace temperature {
constexpr uint32_t kSampleMs = 5000;
constexpr uint32_t kConversionMs = 750;
constexpr uint32_t kStaleMs = 30000;

struct Reading {
  bool valid;
  float celsius;
  uint32_t measuredAt;
  const char* error;
};

inline uint8_t crc8(const uint8_t* bytes, size_t length) {
  uint8_t crc = 0;
  while (length--) {
    uint8_t in = *bytes++;
    for (uint8_t bit = 0; bit < 8; ++bit) {
      const uint8_t mix = (crc ^ in) & 1;
      crc >>= 1;
      if (mix) crc ^= 0x8c;
      in >>= 1;
    }
  }
  return crc;
}

inline bool validRom(const uint8_t* rom) {
  return rom && rom[0] == 0x28 && crc8(rom, 7) == rom[7];
}

inline Reading invalid(const char* reason, uint32_t lastMeasuredAt = 0) {
  return Reading{false, NAN, lastMeasuredAt, reason};
}

// Accept only a CRC-valid 12-bit DS18B20 scratchpad following a newly
// requested conversion whose busy and completed states were both observed.
// In particular, an unconverted power-on 85 C register is never a reading.
// 85 C after a verified conversion remains a legitimate measurement.
inline Reading decode(const uint8_t* rom, const uint8_t* scratch,
                      bool sawBusy, bool completed, uint32_t conversionElapsed,
                      uint32_t measuredAt) {
  if (!validRom(rom)) return invalid("rom_crc_or_family");
  if (!sawBusy || !completed || conversionElapsed < kConversionMs)
    return invalid("conversion_not_verified");
  if (!scratch) return invalid("missing");
  bool nonzero = false;
  for (uint8_t i = 0; i < 9; ++i) nonzero |= scratch[i] != 0;
  if (!nonzero || crc8(scratch, 8) != scratch[8])
    return invalid("scratchpad_crc");
  if ((scratch[4] & 0x60) != 0x60) return invalid("resolution_not_12bit");
  const uint16_t bits = uint16_t(scratch[0]) | (uint16_t(scratch[1]) << 8);
  const int32_t signedRaw = (bits & 0x8000) ? int32_t(bits) - 65536 : bits;
  const float c = float(signedRaw) / 16.0f;
  if (!isfinite(c) || c < -55.0f || c > 125.0f) return invalid("temperature_range");
  return Reading{true, c, measuredAt, "ok"};
}

inline Reading fresh(Reading reading, uint32_t now) {
  if (!reading.valid) return reading;
  if (!isfinite(reading.celsius) || reading.celsius < -55.0f || reading.celsius > 125.0f)
    return invalid("temperature_range", reading.measuredAt);
  if (uint32_t(now - reading.measuredAt) > kStaleMs)
    return invalid("stale", reading.measuredAt);
  return reading;
}

// The conversion has completed by startedAt + 750 ms. A delayed host read
// cannot turn that older sample into a new measurement by stamping read time.
inline Reading decodeConversion(const uint8_t* rom, const uint8_t* scratch,
                                bool sawBusy, bool completed,
                                uint32_t startedAt, uint32_t now) {
  return fresh(decode(rom, scratch, sawBusy, completed,
                      uint32_t(now - startedAt),
                      uint32_t(startedAt + kConversionMs)), now);
}

// Standard asynchronous, time-based conversion completion: a fresh Convert T
// request plus the full 12-bit conversion interval and a completed status bit.
// Busy polling remains useful diagnostic evidence, but some observed modules
// never report busy. Reject an initial, unconfirmed power-on 85 C register;
// permit 85 C after this continuously connected device has a valid conversion,
// or when a busy-to-complete transition provided direct conversion evidence.
inline Reading decodeTimedCompletion(const uint8_t* rom, const uint8_t* scratch,
                                     bool newConvertRequested, bool completed,
                                     uint32_t startedAt, uint32_t now,
                                     bool established, bool sawBusy) {
  if (!newConvertRequested) return invalid("conversion_not_requested");
  Reading reading = fresh(decode(rom, scratch, true, completed,
                                 uint32_t(now - startedAt),
                                 uint32_t(startedAt + kConversionMs)), now);
  if (reading.valid && reading.celsius == 85.0f && !established && !sawBusy)
    return invalid("power_on_85_unconfirmed");
  return reading;
}

struct AlertConfig {
  double low, recovery;
  uint32_t continuousMs, cooldownMs;
  // An explicit defaulted constructor also supports configure({...}) in C++11.
  AlertConfig(double lowValue = 18.0, double recoveryValue = 19.0,
              uint32_t continuousValue = 600000, uint32_t cooldownValue = 3600000)
      : low(lowValue), recovery(recoveryValue), continuousMs(continuousValue),
        cooldownMs(cooldownValue) {}
};

class Reminder {
 public:
  static constexpr uint32_t kLowMs = 600000;
  static constexpr uint32_t kRateMs = 3600000;
  Reminder() : config_(), sentCooldownMs_(kRateMs),
               tracking_(false), episode_(false), sent_(false), observed_(false),
               lowAt_(0), lastSentAt_(0), lastObservedAt_(0) {}

  bool configure(const AlertConfig& candidate) {
    if (!isfinite(candidate.low) || !isfinite(candidate.recovery)
        || candidate.low < -55.0 || candidate.low >= candidate.recovery
        || candidate.recovery > 125.0
        || candidate.continuousMs < 60000 || candidate.continuousMs > 3600000
        || candidate.cooldownMs < kRateMs || candidate.cooldownMs > 86400000)
      return false;
    if (config_.low == candidate.low && config_.recovery == candidate.recovery
        && config_.continuousMs == candidate.continuousMs
        && config_.cooldownMs == candidate.cooldownMs)
      return true;
    config_ = candidate;
    // No old low-temperature observations may satisfy a newly selected rule.
    // Preserve the last emitted event and its promised cooldown across edits.
    tracking_ = false;
    episode_ = false;
    observed_ = false;
    lowAt_ = lastObservedAt_ = 0;
    return true;
  }

  // This produces a transient event, never an action request or a queue.
  // Call resetContinuous() while cloud is offline: reconnection then starts a
  // new ten-minute observation period and cannot replay a historical alert.
  bool update(Reading reading, uint32_t now) {
    if (observed_ && uint32_t(now - lastObservedAt_) > kStaleMs) tracking_ = false;
    observed_ = true;
    lastObservedAt_ = now;
    reading = fresh(reading, now);
    if (!reading.valid) { resetContinuous(); return false; }
    if (reading.celsius >= config_.recovery) {
      tracking_ = false;
      episode_ = false;
      return false;
    }
    if (reading.celsius >= config_.low) {
      // Hysteresis: keep the episode, but the reading is no longer below low.
      tracking_ = false;
      return false;
    }
    episode_ = true;
    if (!tracking_) { tracking_ = true; lowAt_ = now; return false; }
    if (uint32_t(now - lowAt_) < config_.continuousMs) return false;
    const uint32_t cooldown = config_.cooldownMs > sentCooldownMs_
        ? config_.cooldownMs : sentCooldownMs_;
    if (sent_ && uint32_t(now - lastSentAt_) < cooldown) return false;
    sent_ = true;
    lastSentAt_ = now;
    sentCooldownMs_ = config_.cooldownMs;
    return true;
  }

  void resetContinuous() { tracking_ = false; }
  bool episode() const { return episode_; }
  bool tracking() const { return tracking_; }

 private:
  AlertConfig config_;
  uint32_t sentCooldownMs_;
  bool tracking_, episode_, sent_, observed_;
  uint32_t lowAt_, lastSentAt_, lastObservedAt_;
};
}  // namespace temperature
