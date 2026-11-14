#pragma once
#include <stdint.h>
#include <stddef.h>

// One-time installation of the positions explicitly confirmed by the user.
// The owner opens the existing Preferences namespace "button10", calls apply
// before creating any motor/cloud tasks, and then loads calibration normally.
// Failed => skip loading/enabling calibration on this boot. Applied and
// AlreadyApplied => normal load must STILL honor the persistent dirty flag.
// This helper never operates PWM, starts a motion, or assumes shaft feedback.
namespace confirmed_profile {
struct Calibration {
  uint32_t magic;
  uint16_t release, press;
  uint32_t checksum;
};
inline uint32_t checksum(const Calibration& c) {
  return c.magic ^ (uint32_t(c.release) << 16) ^ c.press ^ 0xBD256A31UL;
}
enum Result { Applied, AlreadyApplied, Failed };
static const uint32_t kRevision = 2026111301UL;

// Store has the Preferences getUInt/getBytes/getBool/putUInt/putBytes/putBool
// signatures. It must already be opened successfully for read/write access.
template<class Store> Result apply(Store& store) {
  // The marker is deliberately authoritative: never repair/reinstall a profile
  // on subsequent boots, including an interrupted install whose dirty bit is
  // still set, or a later user calibration with different values.
  if (store.getUInt("confirmed_rev", 0) == kRevision) return AlreadyApplied;

  if (store.putBool("dirty", true) != sizeof(uint8_t)) return Failed;
  if (!store.getBool("dirty", false)) return Failed;

  Calibration expected = {0x42543130UL, 1000, 1200, 0};
  expected.checksum = checksum(expected);
  if (store.putBytes("cal", &expected, sizeof expected) != sizeof expected) return Failed;
  if (store.putUInt("confirmed_rev", kRevision) != sizeof(uint32_t)) return Failed;

  Calibration actual = {};
  if (store.getBytes("cal", &actual, sizeof actual) != sizeof actual) return Failed;
  if (store.getUInt("confirmed_rev", 0) != kRevision) return Failed;
  if (actual.magic != expected.magic || actual.release != expected.release ||
      actual.press != expected.press || actual.checksum != expected.checksum ||
      actual.checksum != checksum(actual)) return Failed;

  // Commit last. If power is lost after writing the revision but before this
  // commit, subsequent boots return AlreadyApplied without clearing dirty;
  // the owner's normal loader must keep that calibration disabled.
  if (store.putBool("dirty", false) != sizeof(uint8_t)) return Failed;
  if (store.getBool("dirty", true)) return Failed;
  return Applied;
}
}  // namespace confirmed_profile
