#pragma once
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "temperature_policy.h"

namespace temperature {
class Sensor {
 public:
  explicit Sensor(uint8_t pin = 26)
      : wire_(pin), dallas_(&wire_), current_(invalid("starting")),
        found_(false), converting_(false), sawBusy_(false),
        attempted_(false), startedAt_(0), attemptedAt_(0),
        lastRomSeen_(false), lastScratchRead_(false), lastScratchCrc_(false),
        asynchronous_(false), cachedParasite_(false), firstBusy_(false),
        established_(false), requestUs_(0) {
    for (uint8_t i = 0; i < 8; ++i) rom_[i] = 0;
    for (uint8_t i = 0; i < 9; ++i) lastScratch_[i] = 0;
  }

  // begin() is setup-only. Conversion waits are disabled before any request.
  void begin() {
    dallas_.setWaitForConversion(false);
    dallas_.setCheckForConversion(true);
    dallas_.setAutoSaveScratchPad(false); // No repeated sensor EEPROM writes.
    dallas_.begin();
    established_ = false;
    asynchronous_ = !dallas_.getWaitForConversion();
    cachedParasite_ = dallas_.isParasitePowerMode();
    current_ = invalid("awaiting_conversion");
  }

  void tick(uint32_t now) {
    if (current_.valid && !fresh(current_, now).valid) established_ = false;
    if (converting_) {
      if (uint32_t(now - startedAt_) < kConversionMs) {
        // Poll without ROM commands or bus reset. A first high bit alone is
        // not enough evidence to conclude that the conversion failed to start.
        sawBusy_ |= !dallas_.isConversionComplete();
        return;
      }
      const bool requested = converting_;
      const bool completed = dallas_.isConversionComplete();
      converting_ = false;
      if (!completed) { fail("conversion_timeout"); return; }
      uint8_t scratch[9];
      if (!dallas_.readScratchPad(rom_, scratch)) { fail("missing"); return; }
      rememberScratch(scratch);
      Reading next = decodeTimedCompletion(rom_, scratch, requested, completed,
                                           startedAt_, now, established_, sawBusy_);
      if (!next.valid) { fail(next.error); return; }
      current_ = next;
      established_ = true;
      return;
    }
    if (attempted_ && uint32_t(now - attemptedAt_) < kSampleMs) return;
    attempted_ = true;
    attemptedAt_ = now;
    if (!found_ && !discover()) return;
    if (!wire_.reset()) { fail("missing"); return; }
    // readPowerSupply performs its own ROM selection and reset.
    if (dallas_.readPowerSupply(rom_)) { fail("requires_three_wire_power"); return; }
    if (!wire_.reset()) { fail("missing"); return; }
    asynchronous_ = !dallas_.getWaitForConversion();
    cachedParasite_ = dallas_.isParasitePowerMode();
    const uint32_t requestedUs = micros();
    // discover() admits exactly one CRC-valid DS18B20. Use the library's
    // standard broadcast Convert T command for this single-sensor bus.
    auto request = dallas_.requestTemperatures();
    requestUs_ = uint32_t(micros() - requestedUs);
    if (!request) { fail("conversion_request_failed"); return; }
    startedAt_ = request.timestamp;
    sawBusy_ = !dallas_.isConversionComplete();
    firstBusy_ = sawBusy_;
    converting_ = true;
  }

  Reading reading(uint32_t now) const { return fresh(current_, now); }

  // The ROM identifier is not a credential. Empty while no validated ROM exists.
  void romHex(char out[17]) const {
    if (!found_) { out[0] = '\0'; return; }
    static const char hex[] = "0123456789ABCDEF";
    for (uint8_t i = 0; i < 8; ++i) {
      out[i * 2] = hex[rom_[i] >> 4];
      out[i * 2 + 1] = hex[rom_[i] & 15];
    }
    out[16] = '\0';
  }

  // Read-only diagnostic snapshot. "lastROM" survives an invalid reading and
  // must not be interpreted as proof of a currently present/working sensor.
  // This method performs no bus transactions, and never interrupts conversion.
  void diagnostics(char out[160]) const {
    char rom[17] = "none", raw[19] = "none";
    if (lastRomSeen_) hexBytes(rom_, 8, rom);
    if (lastScratchRead_) hexBytes(lastScratch_, 9, raw);
    snprintf(out, 160,
             "mode=broadcast lastROM=%s lastRaw=%s crc=%u async=%u parasite=%u firstBusy=%u busySeen=%u req_us=%lu",
             rom, raw, unsigned(lastScratchCrc_), unsigned(asynchronous_),
             unsigned(cachedParasite_), unsigned(firstBusy_), unsigned(sawBusy_),
             static_cast<unsigned long>(requestUs_));
  }

 private:
  static void hexBytes(const uint8_t* bytes, uint8_t count, char* out) {
    static const char hex[] = "0123456789ABCDEF";
    for (uint8_t i = 0; i < count; ++i) {
      out[i * 2] = hex[bytes[i] >> 4];
      out[i * 2 + 1] = hex[bytes[i] & 15];
    }
    out[count * 2] = '\0';
  }

  void rememberScratch(const uint8_t* scratch) {
    for (uint8_t i = 0; i < 9; ++i) lastScratch_[i] = scratch[i];
    lastScratchRead_ = true;
    lastScratchCrc_ = crc8(scratch, 8) == scratch[8];
  }

  bool discover() {
    established_ = false; // Reconnection/replacement never inherits 85 C eligibility.
    uint8_t candidate[8];
    uint8_t count = 0;
    bool badRom = false;
    wire_.reset_search();
    while (wire_.search(candidate)) {
      if (!validRom(candidate)) { badRom = true; continue; }
      if (++count > 1) { fail("multiple_ds18b20"); return false; }
      for (uint8_t i = 0; i < 8; ++i) rom_[i] = candidate[i];
      lastRomSeen_ = true;
    }
    if (count != 1) { fail(badRom ? "rom_crc_or_family" : "missing"); return false; }
    if (!dallas_.setResolution(rom_, 12) || dallas_.getResolution(rom_) != 12) {
      fail("resolution_configuration_failed"); return false;
    }
    found_ = true;
    return true;
  }

  void fail(const char* error) {
    // Failure has ended this measurement attempt, so diagnostic scratchpad
    // access may now reset the bus. Never do this while awaiting conversion.
    converting_ = false;
    established_ = false;
    if (lastRomSeen_) {
      uint8_t scratch[9];
      if (dallas_.readScratchPad(rom_, scratch)) rememberScratch(scratch);
    }
    current_ = invalid(error, current_.measuredAt);
    found_ = false; // Allows a replaced/reconnected module to be discovered.
  }

  OneWire wire_;
  DallasTemperature dallas_;
  uint8_t rom_[8];
  Reading current_;
  bool found_, converting_, sawBusy_, attempted_;
  uint32_t startedAt_, attemptedAt_;
  bool lastRomSeen_, lastScratchRead_, lastScratchCrc_;
  bool asynchronous_, cachedParasite_, firstBusy_, established_;
  uint8_t lastScratch_[9];
  uint32_t requestUs_;
};
}  // namespace temperature
