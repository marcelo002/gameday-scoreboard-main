// Rocket launches from Launch Library 2; pure, for host tests.
#pragma once

#include <cstdint>
#include <string>

#include <ArduinoJson.h>

#include "apps.h"

namespace launch {

// Launch Library 2's status ids.
enum class Status : uint8_t {
  UNKNOWN = 0,
  GO = 1,
  TBD = 2,
  SUCCESS = 3,
  FAILURE = 4,
  HOLD = 5,
  FLIGHT = 6,
  PARTIAL = 7,
  TBC = 8,
  DEPLOYED = 9
};

// Its net_precision ids: 0 second, 1 minute, up to 16.
constexpr uint8_t kPrecMinute = 1;
constexpr uint8_t kPrecDay = 5;
constexpr uint8_t kPrecWeek = 6;
constexpr uint8_t kPrecMonth = 7;

struct Launch {
  char rocket[20]{};   // "Falcon 9"
  char mission[32]{};  // "Amazon Leo", parentheses dropped
  char pad[12]{};      // "SLC-40"
  char site[10]{};     // "CCSFS"
  uint32_t key{0};  // its id, hashed
  int64_t net{0};
  int32_t lat_e4{0}, lon_e4{0};
  uint8_t prec{0};
  Status status{Status::UNKNOWN};
  bool where{false};  // the pad's place is known
};

constexpr size_t kLaunches = 5;

struct Schedule {
  Launch l[kLaunches];
  uint8_t n{0};
};

// The launch site setting, in the device page's order.
struct Site {
  const char *key;
  const char *name;
  const char *ids;  // location__ids; "" everywhere
};
constexpr int kSites = 5;
const Site &site(int i);

// The read for a site.
std::string schedule_url(int site);
void fill_filter(JsonDocument &f);
// False when it isn't a schedule.
bool schedule_from_doc(JsonObjectConst root, Schedule &out);

// "Space Launch Complex 40" to "SLC-40".
std::string pad_short(const std::string &name);
// "Cape Canaveral SFS, FL, USA" to "CCSFS".
std::string site_short(int location_id, const std::string &name);
// "Amazon Leo (LF-04)" to "Amazon Leo".
std::string mission_short(const std::string &name);
// 16 points: "ENE".
const char *compass16(double deg);

// Gone by: landed, failed, or past the liftoff page.
bool launch_over(const Launch &l, int64_t now, int after_s);
// A time to the minute.
inline bool launch_timed(const Launch &l) { return l.prec <= kPrecMinute && l.net > 0; }
inline bool launch_go(const Launch &l) { return l.status == Status::GO; }
// Still only a rough date.
inline bool launch_rough(const Launch &l) { return l.status == Status::TBD || l.status == Status::TBC; }

// What the takeover shows now.
enum class Phase : uint8_t { NONE = 0, COUNTDOWN, LAST, LIFTOFF, HOLD, SCRUB };

// The settings the takeover follows.
struct Rules {
  int lead_s{3600};  // 0: no countdown
  int after_s{300};
  bool go_only{true};
};

// The first launch still to come under the rules; -1 none.
int next_launch(const Schedule &s, int64_t now, const Rules &r);
// The takeover for that launch.
Phase launch_phase(const Launch &l, int64_t now, const Rules &r);

// Where to look from home; false with no home.
struct Look {
  const char *dir{""};
  int dist{0};  // miles or km
  bool miles{true};
};
bool launch_look(const Launch &l, int32_t home_lat_e4, int32_t home_lon_e4, bool miles, Look &out);

// "Fri 3:53AM", "Fri Dec 19", "December", "2027".
std::string when_text(const Launch &l, int64_t now);
// "in 9d 1h", "in 2h 14m", "in 42m"; "" when rough.
std::string until_text(int64_t net, int64_t now);
// "T-42:18", "T-1:02:03"; "0:09" in the last minute.
std::string countdown_text(int64_t left);
// "GO", "TBD", "HOLD"; and its color.
const char *status_text(Status s, uint32_t &color);

// "Falcon 9 tonight 3:53 AM, Go"; "" when not today.
std::string day_line(const Launch &l, int64_t now);
// The countdown's line for every ticker; "" none.
std::string phase_line(const Launch &l, Phase p, int64_t now, const Look *look, int64_t scrub_net);

// The idle page, and the takeover.
void page_frame(const Launch &l, int64_t now, int w, int h, espn::AppFrame &f);
void phase_frame(const Launch &l, Phase p, int64_t now, const Look *look, int64_t scrub_net, int w, int h,
                 espn::AppFrame &f);
// The rocket, 16 square; fire for liftoff.
espn::AppArt rocket_art(int x, int y, bool fire, bool gray);

}  // namespace launch
