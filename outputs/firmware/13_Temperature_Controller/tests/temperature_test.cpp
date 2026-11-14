#include "../temperature_policy.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits>

using namespace temperature;
static unsigned checks = 0;
#define CHECK(condition) do { ++checks; assert(condition); } while (0)

static Reading sample(float c, uint32_t now) { return Reading{true, c, now, "ok"}; }
static void padFor(float c, uint8_t (&pad)[9]) {
  const int16_t raw = int16_t(c * 16);
  pad[0] = uint8_t(raw); pad[1] = uint8_t(uint16_t(raw) >> 8);
  pad[2] = 75; pad[3] = 70; pad[4] = 0x7f;
  pad[5] = 0xff; pad[6] = 0x0c; pad[7] = 0x10;
  pad[8] = crc8(pad, 8);
}
static void quietLow(Reminder& r, uint32_t first, uint32_t duration) {
  for (uint32_t elapsed = 0; elapsed < duration; elapsed += 5000)
    CHECK(!r.update(sample(17.5f, first + elapsed), first + elapsed));
}


static void quietAt(Reminder& r, float celsius, uint32_t first, uint32_t duration) {
  for (uint32_t elapsed = 0; elapsed < duration; elapsed += 5000)
    CHECK(!r.update(sample(celsius, uint32_t(first + elapsed)), uint32_t(first + elapsed)));
}

static void configurableReminderChecks() {
  const AlertConfig defaults;
  CHECK(defaults.low == 18.0 && defaults.recovery == 19.0);
  CHECK(defaults.continuousMs == 600000 && defaults.cooldownMs == 3600000);

  Reminder minimum;
  CHECK(minimum.configure({0.0, 1.0, 60000, 3600000})); // Actual main-call brace form.
  CHECK(!minimum.update(sample(0.0, 0), 0)); // Threshold is strictly below low.
  CHECK(!minimum.tracking());
  quietAt(minimum, -0.0625f, 5000, 60000);
  CHECK(minimum.update(sample(-0.0625f, 65000), 65000));
  CHECK(!minimum.update(sample(0.5f, 70000), 70000));
  CHECK(minimum.episode() && !minimum.tracking());
  CHECK(!minimum.update(sample(1.0f, 75000), 75000));
  CHECK(!minimum.episode());

  Reminder allowedBounds;
  CHECK(allowedBounds.configure({-55.0, 125.0, 60000, 86400000}));
  CHECK(!allowedBounds.update(sample(-55.0f, 0), 0));
  CHECK(!allowedBounds.tracking());
  CHECK(!allowedBounds.update(sample(125.0f, 5000), 5000));
  CHECK(!allowedBounds.episode());
  CHECK(allowedBounds.configure({124.0, 125.0, 3600000, 3600000}));
  quietAt(allowedBounds, 123.0f, 10000, 3600000);
  CHECK(allowedBounds.update(sample(123.0f, 3610000), 3610000));

  // A changed threshold starts a new continuous observation, even if old
  // observations were one sample away from qualifying under the original rule.
  Reminder thresholdChange;
  quietLow(thresholdChange, 0, 595000);
  CHECK(thresholdChange.tracking());
  CHECK(thresholdChange.configure({20.0, 21.0, 600000, 3600000}));
  CHECK(!thresholdChange.tracking() && !thresholdChange.episode());
  quietAt(thresholdChange, 19.5f, 600000, 600000);
  CHECK(thresholdChange.update(sample(19.5f, 1200000), 1200000));

  Reminder durationChange;
  CHECK(durationChange.configure({18.0, 19.0, 60000, 3600000}));
  quietAt(durationChange, 17.5f, 0, 55000);
  CHECK(durationChange.configure({18.0, 19.0, 120000, 3600000}));
  CHECK(!durationChange.tracking());
  quietAt(durationChange, 17.5f, 55000, 120000);
  CHECK(durationChange.update(sample(17.5f, 175000), 175000));

  Reminder sameRule;
  quietLow(sameRule, 0, 595000);
  CHECK(sameRule.configure(defaults)); // Unrelated settings revisions cannot starve alerts.
  CHECK(sameRule.tracking());
  CHECK(sameRule.update(sample(17.5f, 600000), 600000));

  // Invalid configuration is atomic: neither the selected threshold nor the
  // in-progress observation nor the established cooldown may be replaced.
  Reminder rejected;
  CHECK(rejected.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(rejected, 19.5f, 0, 60000);
  const AlertConfig invalidConfigs[] = {
    {NAN, 19.0, 60000, 3600000}, {18.0, NAN, 60000, 3600000},
    {INFINITY, 19.0, 60000, 3600000}, {-INFINITY, 19.0, 60000, 3600000},
    {18.0, INFINITY, 60000, 3600000}, {18.0, -INFINITY, 60000, 3600000},
    {-55.0001, 19.0, 60000, 3600000}, {18.0, 125.0001, 60000, 3600000},
    {18.0, 18.0, 60000, 3600000}, {19.0, 18.0, 60000, 3600000},
    {125.0, 125.0, 60000, 3600000}, {-55.0, -55.0, 60000, 3600000},
    {18.0, 19.0, 0, 3600000}, {18.0, 19.0, 59999, 3600000},
    {18.0, 19.0, 3600001, 3600000}, {18.0, 19.0, UINT32_MAX, 3600000},
    {18.0, 19.0, 60000, 0}, {18.0, 19.0, 60000, 3599999},
    {18.0, 19.0, 60000, 86400001}, {18.0, 19.0, 60000, UINT32_MAX}
  };
  for (const AlertConfig& badConfig : invalidConfigs) {
    CHECK(!rejected.configure(badConfig));
    CHECK(rejected.tracking());
  }
  CHECK(rejected.update(sample(19.5f, 60000), 60000));
  CHECK(!rejected.configure({18.0, 19.0, 60000, 1000}));
  CHECK(!rejected.update(sample(19.5f, 65000), 65000));

  Reminder hourSurvivesEdits;
  CHECK(hourSurvivesEdits.configure({18.0, 19.0, 60000, 3600000}));
  quietAt(hourSurvivesEdits, 17.5f, 0, 60000);
  CHECK(hourSurvivesEdits.update(sample(17.5f, 60000), 60000));
  CHECK(hourSurvivesEdits.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(hourSurvivesEdits, 19.5f, 65000, 3595000);
  CHECK(hourSurvivesEdits.update(sample(19.5f, 3660000), 3660000));

  // Shortening a new rule cannot revoke the cooldown promised by an alert
  // already emitted under an older, longer setting.
  Reminder oldCooldown;
  CHECK(oldCooldown.configure({18.0, 19.0, 60000, 7200000}));
  quietAt(oldCooldown, 17.5f, 0, 60000);
  CHECK(oldCooldown.update(sample(17.5f, 60000), 60000));
  CHECK(oldCooldown.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(oldCooldown, 19.5f, 65000, 60000);
  CHECK(!oldCooldown.update(sample(19.5f, 125000), 125000));
  quietAt(oldCooldown, 19.5f, 3660000, 60000); // A gap starts a fresh observation.
  CHECK(!oldCooldown.update(sample(19.5f, 3720000), 3720000));
  quietAt(oldCooldown, 19.5f, 7200000, 60000);
  CHECK(oldCooldown.update(sample(19.5f, 7260000), 7260000));

  Reminder staleConfigured;
  CHECK(staleConfigured.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(staleConfigured, 19.5f, 0, 55000);
  CHECK(!staleConfigured.update(sample(19.5f, 24999), 55000));
  CHECK(!staleConfigured.tracking());
  quietAt(staleConfigured, 19.5f, 60000, 60000);
  CHECK(staleConfigured.update(sample(19.5f, 120000), 120000));

  Reminder nanConfigured;
  CHECK(nanConfigured.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(nanConfigured, 19.5f, 0, 55000);
  CHECK(!nanConfigured.update(sample(NAN, 55000), 55000));
  CHECK(!nanConfigured.tracking());
  quietAt(nanConfigured, 19.5f, 60000, 60000);
  CHECK(nanConfigured.update(sample(19.5f, 120000), 120000));

  Reminder missingConfigured;
  CHECK(missingConfigured.configure({20.0, 21.0, 60000, 3600000}));
  quietAt(missingConfigured, 19.5f, 0, 55000);
  CHECK(!missingConfigured.update(invalid("missing"), 55000));
  CHECK(!missingConfigured.tracking());
  quietAt(missingConfigured, 19.5f, 60000, 60000);
  CHECK(missingConfigured.update(sample(19.5f, 120000), 120000));

  Reminder wrappedConfiguration;
  CHECK(wrappedConfiguration.configure({20.0, 21.0, 60000, 3600000}));
  const uint32_t wrappedStart = UINT32_MAX - 30000;
  quietAt(wrappedConfiguration, 19.5f, wrappedStart, 60000);
  CHECK(wrappedConfiguration.update(sample(19.5f, uint32_t(wrappedStart + 60000)),
                                    uint32_t(wrappedStart + 60000)));
  CHECK(wrappedConfiguration.configure({22.0, 23.0, 60000, 3600000}));
  quietAt(wrappedConfiguration, 21.5f, uint32_t(wrappedStart + 65000), 60000);
  CHECK(!wrappedConfiguration.update(sample(21.5f, uint32_t(wrappedStart + 125000)),
                                     uint32_t(wrappedStart + 125000)));
}

int main() {
  uint8_t rom[8] = {0x28, 0x12, 0x34, 0x56, 0x78, 0x90, 0xab, 0};
  rom[7] = crc8(rom, 7);
  CHECK(validRom(rom));
  CHECK(!validRom(nullptr));
  uint8_t bad[8]; memcpy(bad, rom, 8); bad[3] ^= 1;
  CHECK(!validRom(bad));
  bad[0] = 0x10; bad[7] = crc8(bad, 7);
  CHECK(!validRom(bad));
  uint8_t pad[9]; padFor(21.375f, pad);
  Reading a = decode(rom, pad, true, true, 750, 900);
  CHECK(a.valid && a.celsius == 21.375f && a.measuredAt == 900);
  CHECK(!decode(bad, pad, true, true, 750, 900).valid);
  CHECK(!decode(rom, nullptr, true, true, 750, 900).valid);
  pad[8] ^= 1;
  CHECK(!decode(rom, pad, true, true, 750, 900).valid);
  memset(pad, 0, 9);
  CHECK(!decode(rom, pad, true, true, 750, 900).valid);
  padFor(21, pad); pad[4] = 0x1f; pad[8] = crc8(pad, 8);
  CHECK(!decode(rom, pad, true, true, 750, 900).valid);
  padFor(85, pad);
  CHECK(!decode(rom, pad, false, true, 750, 900).valid);
  CHECK(!decode(rom, pad, true, false, 750, 900).valid);
  CHECK(!decode(rom, pad, true, true, 749, 900).valid);
  CHECK(decode(rom, pad, true, true, 750, 900).celsius == 85);
  CHECK(!decodeConversion(rom, pad, true, true, 1000, 1749).valid);
  Reading onTime = decodeConversion(rom, pad, true, true, 1000, 1750);
  CHECK(onTime.valid && onTime.measuredAt == 1750);
  Reading lateRead = decodeConversion(rom, pad, true, true, 1000, 5000);
  CHECK(lateRead.valid && lateRead.measuredAt == 1750); // Reading time does not refresh age.
  CHECK(decodeConversion(rom, pad, true, true, 1000, 31750).valid);
  CHECK(!decodeConversion(rom, pad, true, true, 1000, 31751).valid);
  CHECK(strcmp(decodeConversion(rom, pad, true, true, 1000, 31751).error, "stale") == 0);
  const uint32_t convertedNearWrap = UINT32_MAX - 400;
  Reading wrappedConversion = decodeConversion(rom, pad, true, true, convertedNearWrap,
                                                uint32_t(convertedNearWrap + 5000));
  CHECK(wrappedConversion.valid && wrappedConversion.measuredAt == uint32_t(convertedNearWrap + 750));
  // The deployed timed-completion path does not require an observed busy bit.
  padFor(20.9375f, pad);
  Reading timed = decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false);
  CHECK(timed.valid && timed.celsius == 20.9375f && timed.measuredAt == 1750);
  padFor(21.0f, pad);
  CHECK(decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false).celsius == 21.0f);
  CHECK(!decodeTimedCompletion(rom, pad, false, true, 1000, 1750, false, false).valid);
  CHECK(strcmp(decodeTimedCompletion(rom, pad, false, true, 1000, 1750, false, false).error,
               "conversion_not_requested") == 0);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 1749, false, false).valid);
  CHECK(!decodeTimedCompletion(rom, pad, true, false, 1000, 1750, false, false).valid);
  CHECK(!decodeTimedCompletion(bad, pad, true, true, 1000, 1750, false, false).valid);
  CHECK(!decodeTimedCompletion(rom, nullptr, true, true, 1000, 1750, false, false).valid);
  pad[8] ^= 1;
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false).valid);
  padFor(21.0f, pad); pad[4] = 0x1f; pad[8] = crc8(pad, 8);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false).valid);
  padFor(126.0f, pad);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false).valid);
  padFor(85.0f, pad);
  Reading first85 = decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false);
  CHECK(!first85.valid && strcmp(first85.error, "power_on_85_unconfirmed") == 0);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, false).valid);
  CHECK(decodeTimedCompletion(rom, pad, true, true, 1000, 1750, false, true).valid);
  CHECK(decodeTimedCompletion(rom, pad, true, true, 1000, 1750, true, false).valid);
  // After a missing/CRC/stale attempt, the driver resets established=false.
  bool established = true;
  Reading missing = decodeTimedCompletion(rom, nullptr, true, true, 2000, 2750, established, false);
  if (!missing.valid) established = false;
  CHECK(!established);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 3000, 3750, established, false).valid);
  padFor(21.0f, pad);
  CHECK(decodeTimedCompletion(rom, pad, true, true, 1000, 31750, true, false).valid);
  CHECK(!decodeTimedCompletion(rom, pad, true, true, 1000, 31751, true, false).valid);
  CHECK(strcmp(decodeTimedCompletion(rom, pad, true, true, 1000, 31751, true, false).error, "stale") == 0);
  Reading timedWrapped = decodeTimedCompletion(rom, pad, true, true, convertedNearWrap,
                                                uint32_t(convertedNearWrap + 5000), false, false);
  CHECK(timedWrapped.valid && timedWrapped.measuredAt == uint32_t(convertedNearWrap + 750));
  padFor(-55, pad); CHECK(decode(rom, pad, true, true, 750, 900).celsius == -55);
  padFor(125, pad); CHECK(decode(rom, pad, true, true, 750, 900).valid);
  padFor(126, pad); CHECK(!decode(rom, pad, true, true, 750, 900).valid);
  CHECK(fresh(a, 30900).valid);
  CHECK(!fresh(a, 30901).valid);
  CHECK(strcmp(fresh(a, 30901).error, "stale") == 0);
  CHECK(!fresh(invalid("missing"), 40000).valid);
  CHECK(!fresh(sample(NAN, 0), 0).valid);
  CHECK(!fresh(sample(-127, 0), 0).valid);
  CHECK(fresh(sample(0, 0), 0).valid); // A real zero is valid; missing is not zero.
  const uint32_t nearWrap = UINT32_MAX - 1000;
  CHECK(fresh(sample(20, nearWrap), uint32_t(nearWrap + 30000)).valid);
  CHECK(!fresh(sample(20, nearWrap), uint32_t(nearWrap + 30001)).valid);

  Reminder r;
  quietLow(r, 0, 600000);
  CHECK(r.update(sample(17.5, 600000), 600000));
  CHECK(!r.update(sample(17.5, 600000), 600000));
  quietLow(r, 605000, 3595000);
  CHECK(r.update(sample(17.5, 4200000), 4200000));
  CHECK(!r.update(sample(19, 4205000), 4205000));
  CHECK(!r.episode());
  quietLow(r, 4210000, 600000);
  CHECK(!r.update(sample(17.5, 4810000), 4810000)); // New round respects global hourly cap.

  Reminder interrupted;
  quietLow(interrupted, 0, 595000);
  CHECK(!interrupted.update(invalid("missing"), 595000));
  CHECK(!interrupted.tracking());
  quietLow(interrupted, 600000, 600000);
  CHECK(interrupted.update(sample(17, 1200000), 1200000));

  Reminder stale;
  quietLow(stale, 0, 595000);
  CHECK(!stale.update(sample(17, 560000), 595000));
  CHECK(!stale.tracking());
  quietLow(stale, 600000, 600000);
  CHECK(stale.update(sample(17, 1200000), 1200000));

  Reminder hysteresis;
  quietLow(hysteresis, 0, 595000);
  CHECK(!hysteresis.update(sample(18, 595000), 595000));
  CHECK(hysteresis.episode() && !hysteresis.tracking());
  CHECK(!hysteresis.update(sample(18.5, 600000), 600000));
  quietLow(hysteresis, 605000, 600000);
  CHECK(hysteresis.update(sample(17, 1205000), 1205000));

  Reminder offline;
  quietLow(offline, 0, 595000);
  offline.resetContinuous();
  quietLow(offline, 600000, 600000);
  CHECK(offline.update(sample(17, 1200000), 1200000));

  Reminder delayed;
  CHECK(!delayed.update(sample(17, 0), 0));
  CHECK(!delayed.update(sample(17, 600000), 600000)); // Unobserved gap cannot count as continuous.
  quietLow(delayed, 605000, 595000);
  CHECK(delayed.update(sample(17, 1200000), 1200000));

  Reminder wrapped;
  const uint32_t start = UINT32_MAX - 300000;
  quietLow(wrapped, start, 600000);
  CHECK(wrapped.update(sample(17, uint32_t(start + 600000)), uint32_t(start + 600000)));
  Reminder exact;
  CHECK(!exact.update(sample(18, 0), 0));
  CHECK(!exact.episode());
  CHECK(!exact.update(sample(17, 5000), 5000));
  CHECK(!exact.update(sample(19, 10000), 10000));
  CHECK(!exact.episode());
  const unsigned defaultChecks = checks;
  configurableReminderChecks();
  printf("temperature policy: %u checks passed (%u unchanged default checks)\n", checks, defaultChecks);
}
