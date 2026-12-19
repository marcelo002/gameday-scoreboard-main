// Rocket Launches as a display; pure, for host tests.
#pragma once

#include <cstdint>
#include <string>

#include "apps.h"
#include "launches.h"

namespace launch {

// Its set keys, nullptr-ended; tests/web/mock_device.py reads this list.
constexpr const char *kLaunchSetKeys[] = {"lsite", "llead", "lafter", "lgo", "lgame", "lnight", "lday", "lwithin", nullptr};

// Rotation window's default, in days.
constexpr uint8_t kWithinDefault = 2;

// Saved as it is: a new size resets it.
struct Prefs {
  uint8_t site{0};   // index into site()
  uint8_t lead{0};   // countdown minutes; 0 off
  uint8_t after{0};  // liftoff page minutes; 0 default
  uint8_t flags{0};  // kFlag* bits; 0 the defaults
  uint8_t within{0};  // rotation window days; 0 default
  uint8_t spare[3]{};
} __attribute__((packed));
static_assert(sizeof(Prefs) == 8, "Prefs is saved as it is: a new size resets the launch settings");

constexpr uint8_t kFlagRough = 1;    // TBD launches show too
constexpr uint8_t kFlagTakeover = 2;  // the countdown covers a game
constexpr uint8_t kFlagDark = 4;     // night hours stay dark
constexpr uint8_t kFlagDay = 8;      // launch day in the ticker

constexpr int kAfterDefault = 5;
// The device page's choices.
inline bool lead_ok(int m) { return m == 0 || m == 10 || m == 30 || m == 60 || m == 120; }
inline bool after_ok(int m) { return m == 2 || m == 5 || m == 10; }
inline int after_minutes(uint8_t saved) { return after_ok(saved) ? saved : kAfterDefault; }
inline bool within_ok(int d) { return d == 1 || d == 2 || d == 3 || d == 7; }
// Older choices past a week become one.
inline uint8_t within_days(uint8_t saved) { return within_ok(saved) ? saved : saved > 7 ? 7 : kWithinDefault; }

// Hourly, and every 10 minutes near a liftoff.
constexpr uint32_t kPollMs = 60 * 60 * 1000;
constexpr uint32_t kNearPollMs = 10 * 60 * 1000;
constexpr int64_t kNearS = 2 * 3600;
// A moved T-0 says SCRUB this long.
constexpr int64_t kScrubShowS = 10 * 60;
constexpr int64_t kScrubMoveS = 5 * 60;
// Failed reads in a row before "Can't reach".
constexpr uint8_t kNoDataFails = 3;

class LaunchesApp final : public espn::App {
 public:
  espn::Display id() const override { return espn::Display::LAUNCHES; }
  const char *const *hosts() const override;
  void *prefs() override { return &this->prefs_; }
  size_t prefs_size() const override { return sizeof(Prefs); }
  void setup() override;
  const char *const *set_keys() const override { return kLaunchSetKeys; }
  espn::AppSet set(const std::string &key, const std::string &value) override;
  void state(JsonObject out, int64_t now) const override;
  void shown(bool on) override { this->on_ = on; }
  // The countdown keeps the panel up.
  bool busy(int64_t now) const override { return this->phase(now) != Phase::NONE; }
  uint32_t poll_ms(int64_t now) const override;
  uint32_t night_poll_ms(int64_t now) const override { return this->off_poll_ms_(now); }
  uint32_t idle_poll_ms(int64_t now) const override;
  bool idle_skip(int64_t now) const override;
  // Rotate displays: within the window only.
  espn::AppContent content(int64_t now) const override;
  std::string ticker_warning(int64_t now, uint32_t &color) const override;
  bool request(int64_t now, espn::AppRequest &out) override;
  bool filter(JsonDocument &f) override;
  bool parse_doc(JsonObjectConst root, int64_t now) override;
  void apply(bool ok, int64_t now) override;
  void dropped() override { this->now_ = true; }
  void frame(int w, int h, int64_t now, espn::AppFrame &out) const override;
  uint32_t redraw_ms() const override { return 1000; }

  // The takeover now, and its launch.
  Phase phase(int64_t now, const Launch **l = nullptr) const;
  Rules rules() const;
  const Schedule &schedule() const { return this->sched_; }
  const Prefs &settings() const { return this->prefs_; }
  bool takeover_in_game() const { return (this->prefs_.flags & kFlagTakeover) != 0; }
  bool light_at_night() const { return (this->prefs_.flags & kFlagDark) == 0; }

 private:
  uint32_t off_poll_ms_(int64_t now) const;
  bool look_(const Launch &l, Look &out) const;

  Prefs prefs_;
  Schedule sched_;
  Schedule read_;  // parse_doc's, taken by apply
  int64_t ok_at_{0};
  int8_t read_site_{-1};  // the site sched_ is for
  uint8_t fails_{0};
  bool on_{false};
  bool now_{true};  // the next read is due now
  // The counted launch, to spot a scrub
  Launch watch_;
  bool watching_{false};
  Launch scrub_;
  int64_t scrub_net_{0}, scrub_until_{0};
};

}  // namespace launch
