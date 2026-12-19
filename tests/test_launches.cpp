// Rocket launches: the schedule, the page and the countdown.
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>

#include "app_flights.h"
#include "app_launches.h"
#include "launches.h"
#include "team_summary.h"

using namespace launch;
using espn::AppFrame;
using espn::AppText;

namespace {

int checks = 0;
int failures = 0;

#define LCHECK(cond)                                         \
  do {                                                       \
    checks++;                                                \
    if (!(cond)) {                                           \
      failures++;                                            \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    }                                                        \
  } while (0)

std::string slurp(const char *path) {
  std::ifstream f(path, std::ios::binary);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}

// Eastern standard time, as the fixture's panel.
struct tm eastern(int64_t t) {
  const time_t x = (time_t) (t - 5 * 3600);
  struct tm out {};
  gmtime_r(&x, &out);
  return out;
}

// Falcon 9, Amazon Leo LF-04: 2026-12-19 08:53 UTC.
const int64_t kNet = 1797670380;
// The fixture's read: 2026-12-10 12:00 UTC.
const int64_t kRead = 1796904000;

bool read_into(LaunchesApp &a, const std::string &body, int64_t now) {
  espn::AppRequest req;
  if (!a.request(now, req))
    return false;
  JsonDocument filter, doc;
  const bool ok = a.filter(filter) &&
                  !deserializeJson(doc, body, DeserializationOption::Filter(filter),
                                   DeserializationOption::NestingLimit(40)) &&
                  a.parse_doc(doc.as<JsonObjectConst>(), now);
  a.apply(ok, now);
  return ok;
}

size_t glyphs(const std::string &s) {
  size_t n = 0;
  for (char c : s)
    n += ((unsigned char) c & 0xC0) != 0x80 ? 1 : 0;
  return n;
}

bool has_text(const AppFrame &f, const std::string &s) {
  for (const AppText &t : f.texts)
    if (t.text == s)
      return true;
  return false;
}

bool fits(const AppFrame &f, int w, int h) {
  for (const AppText &t : f.texts) {
    const int px = esphome::gameday::font_px(t.font), rows = esphome::gameday::font_rows(t.font);
    if (t.x < 0 || t.y < 0 || t.y + rows > h || (int) glyphs(t.text) * px > t.w || t.x + t.w > w)
      return false;
    // The big fonts carry only digits and a few letters
    if ((int) t.font >= (int) esphome::gameday::BoardFont::S24 && !esphome::gameday::big_glyphs(t.text))
      return false;
  }
  for (const espn::AppArt &a : f.art)
    if (a.x < 0 || a.y < 0 || a.x + a.w > w || a.y + a.h > h || a.bits == nullptr)
      return false;
  return true;
}

Launch make(const char *rocket, int64_t net, Status st, uint8_t prec = kPrecMinute) {
  Launch l;
  snprintf(l.rocket, sizeof l.rocket, "%s", rocket);
  snprintf(l.mission, sizeof l.mission, "%s", "Test Sat");
  snprintf(l.pad, sizeof l.pad, "%s", "SLC-40");
  snprintf(l.site, sizeof l.site, "%s", "CCSFS");
  l.net = net;
  l.status = st;
  l.prec = prec;
  l.lat_e4 = 285619;
  l.lon_e4 = -805774;
  l.where = true;
  return l;
}

void test_parse() {
  const std::string body = slurp("fixtures/launches_florida.json");
  LCHECK(!body.empty());
  JsonDocument filter, doc;
  fill_filter(filter);
  LCHECK(!deserializeJson(doc, body, DeserializationOption::Filter(filter)));
  Schedule s;
  LCHECK(schedule_from_doc(doc.as<JsonObjectConst>(), s));
  LCHECK(s.n == 5);
  const Launch &a = s.l[0];
  LCHECK(std::string(a.rocket) == "Falcon 9" && std::string(a.mission) == "Amazon Leo");
  LCHECK(std::string(a.pad) == "SLC-40" && std::string(a.site) == "CCSFS");
  LCHECK(a.net == kNet && a.status == Status::GO && a.prec == kPrecMinute && a.where);
  LCHECK(a.lat_e4 == 285619 && a.lon_e4 == -805774);
  LCHECK(s.l[1].status == Status::TBD && s.l[1].prec == kPrecMonth);
  LCHECK(std::string(s.l[1].mission) == "Globalstar 2-R Mission 2");
  // An unknown pad keeps the site alone
  LCHECK(std::string(s.l[2].pad).empty() && std::string(s.l[2].site) == "CCSFS");
  LCHECK(std::string(s.l[3].rocket) == "Atlas V N22" && s.l[3].prec == kPrecDay);
  // Not a schedule
  JsonDocument bad;
  deserializeJson(bad, "{\"detail\":\"Request was throttled.\"}");
  LCHECK(!schedule_from_doc(bad.as<JsonObjectConst>(), s) && s.n == 0);
}

void test_names() {
  LCHECK(pad_short("Space Launch Complex 40") == "SLC-40");
  LCHECK(pad_short("Launch Complex 39A") == "LC-39A");
  LCHECK(pad_short("Unknown Pad").empty() && pad_short("").empty());
  LCHECK(pad_short("Orbital Launch Mount A") == "Orbital Launch Mount A");
  LCHECK(site_short(27, "Kennedy Space Center, FL, USA") == "KSC");
  LCHECK(site_short(99, "Satish Dhawan Space Centre, India") == "Satish Dhawan Space Centre");
  LCHECK(mission_short("Amazon Leo (LF-04)") == "Amazon Leo" && mission_short("USSF-31") == "USSF-31");
  LCHECK(std::string(compass16(0)) == "N" && std::string(compass16(67.5)) == "ENE");
  LCHECK(std::string(compass16(359)) == "N" && std::string(compass16(-90)) == "W");
  LCHECK(std::string(compass16(191)) == "S" && std::string(compass16(192)) == "SSW");
  LCHECK(schedule_url(0).find("location__ids=12,27") != std::string::npos);
  LCHECK(schedule_url(4).find("location__ids") == std::string::npos);
  LCHECK(std::string(site(99).key) == "florida");
}

void test_text() {
  espn::app_env().local = eastern;
  Launch l = make("Falcon 9", kNet, Status::GO);
  // Saturday 3:53 AM Eastern
  LCHECK(when_text(l, kNet - 3 * 86400) == "Sat 3:53AM");
  LCHECK(when_text(l, kRead) == "Sat Dec 19");
  l.prec = kPrecMonth;
  LCHECK(when_text(l, kRead) == "December");
  l.prec = kPrecDay;
  LCHECK(when_text(l, kRead) == "Sat Dec 19");
  l.prec = 14;
  LCHECK(when_text(l, kRead) == "2026");
  l.prec = 9;
  LCHECK(when_text(l, kRead) == "Q2 2026");
  LCHECK(until_text(kNet, kNet - 42 * 60) == "in 42m");
  LCHECK(until_text(kNet, kNet - (2 * 3600 + 14 * 60)) == "in 2h 14m");
  LCHECK(until_text(kNet, kRead) == "in 8d 20h");
  LCHECK(until_text(kNet, kNet + 1).empty());
  LCHECK(countdown_text(42 * 60 + 18) == "T-42:18");
  LCHECK(countdown_text(3723) == "T-1:02:03");
  LCHECK(countdown_text(9) == "0:09" && countdown_text(60) == "1:00" && countdown_text(-5) == "0:00");
  uint32_t c = 0;
  LCHECK(std::string(status_text(Status::GO, c)) == "GO" && c == 0x28DC3C);
  LCHECK(std::string(status_text(Status::TBD, c)) == "TBD");
  // The ticker on launch day
  l = make("Falcon 9", kNet, Status::GO);
  LCHECK(day_line(l, kNet - 10 * 3600) == "Falcon 9 tonight 3:53 AM, Go");
  LCHECK(day_line(l, kNet - 23 * 3600).empty());  // the morning before
  LCHECK(day_line(l, kNet + 60).empty());
  l.status = Status::TBD;
  LCHECK(day_line(l, kNet - 3600).empty());
  // Midday: today
  l = make("Falcon 9", kNet + 10 * 3600, Status::GO);
  LCHECK(day_line(l, kNet + 6 * 3600) == "Falcon 9 today 1:53 PM, Go");
  espn::app_env().local = nullptr;
}

void test_phases() {
  Rules r;
  r.lead_s = 3600;
  r.after_s = 300;
  Launch l = make("Falcon 9", kNet, Status::GO);
  LCHECK(launch_phase(l, kNet - 3601, r) == Phase::NONE);
  LCHECK(launch_phase(l, kNet - 3600, r) == Phase::COUNTDOWN);
  LCHECK(launch_phase(l, kNet - 61, r) == Phase::COUNTDOWN);
  LCHECK(launch_phase(l, kNet - 60, r) == Phase::LAST);
  LCHECK(launch_phase(l, kNet, r) == Phase::LIFTOFF);
  LCHECK(launch_phase(l, kNet + 299, r) == Phase::LIFTOFF);
  LCHECK(launch_phase(l, kNet + 300, r) == Phase::NONE);
  // Off, rough, or held
  Rules off = r;
  off.lead_s = 0;
  LCHECK(launch_phase(l, kNet - 30, off) == Phase::NONE);
  Launch tbd = make("Falcon 9", kNet, Status::TBD);
  LCHECK(launch_phase(tbd, kNet - 30, r) == Phase::NONE);
  Launch month = make("Falcon 9", kNet, Status::GO, kPrecMonth);
  LCHECK(launch_phase(month, kNet - 30, r) == Phase::NONE);
  Launch hold = make("Falcon 9", kNet, Status::HOLD);
  LCHECK(launch_phase(hold, kNet - 600, r) == Phase::HOLD && launch_phase(hold, kNet - 7200, r) == Phase::NONE);
  // In flight still shows liftoff
  Launch up = make("Falcon 9", kNet, Status::FLIGHT);
  LCHECK(launch_phase(up, kNet + 100, r) == Phase::LIFTOFF);
  // The next one: past and rough ones skipped
  Schedule s;
  s.l[0] = make("Old", kNet - 7200, Status::SUCCESS);
  s.l[1] = make("Rough", kNet - 3600, Status::TBD, kPrecMonth);
  s.l[2] = l;
  s.n = 3;
  LCHECK(next_launch(s, kNet - 100, r) == 2);
  Rules all = r;
  all.go_only = false;
  LCHECK(next_launch(s, kNet - 100, all) == 1);
  LCHECK(next_launch(s, kNet + 300, r) == -1);
  // Where to look from Orlando
  Look look;
  LCHECK(launch_look(l, 285383, -813792, true, look));
  LCHECK(std::string(look.dir) == "E" && look.dist >= 45 && look.dist <= 52 && look.miles);
  LCHECK(launch_look(l, 285383, -813792, false, look) && look.dist >= 75 && look.dist <= 82);
  LCHECK(!launch_look(l, 0, 0, true, look));
  l.where = false;
  LCHECK(!launch_look(l, 285383, -813792, true, look));
  // The ticker's lines
  l.where = true;
  LCHECK(phase_line(l, Phase::COUNTDOWN, kNet - 42 * 60, nullptr, 0) == "Falcon 9 liftoff in 42 min");
  LCHECK(phase_line(l, Phase::COUNTDOWN, kNet - 90 * 60, nullptr, 0) == "Falcon 9 liftoff in 1 h 30 min");
  Look e;
  e.dir = "ENE";
  LCHECK(phase_line(l, Phase::LIFTOFF, kNet + 5, &e, 0) == "Falcon 9 has lifted off, look ENE");
  LCHECK(phase_line(l, Phase::NONE, kNet, nullptr, 0).empty());
}

// Rows above the board's 8-row ticker
constexpr int kAbove = 64 - 8;

void test_frames() {
  espn::app_env().local = eastern;
  Look look;
  look.dir = "ENE";
  look.dist = 52;
  for (int w : {64, 128}) {
    AppFrame f;
    page_frame(make("Falcon 9", kNet, Status::GO), kNet - 9 * 86400, w, 64, f);
    LCHECK(fits(f, w, kAbove) && has_text(f, "FALCON 9") && has_text(f, "GO") && has_text(f, "in 9d 0h"));
    LCHECK(!has_text(f, "CCSFS SLC-40") && f.ticker.find("CCSFS SLC-40") != std::string::npos && f.art.size() == 1);
    AppFrame m;
    page_frame(make("Falcon 9", kNet, Status::TBD, kPrecMonth), kRead, w, 64, m);
    LCHECK(fits(m, w, kAbove) && has_text(m, "December") && has_text(m, "NET") && has_text(m, "TBD"));
    // A long rocket name takes the mission's line
    AppFrame lng;
    page_frame(make("Falcon Heavy", kNet, Status::GO), kRead, w, 64, lng);
    LCHECK(fits(lng, w, kAbove) && has_text(lng, "FALCON HEAVY"));
    const Phase ps[] = {Phase::COUNTDOWN, Phase::LAST, Phase::LIFTOFF, Phase::HOLD, Phase::SCRUB};
    const int64_t at[] = {kNet - 42 * 60 - 18, kNet - 9, kNet + 10, kNet - 300, kNet - 300};
    for (int i = 0; i < 5; i++) {
      AppFrame a, b;
      phase_frame(make("Falcon 9", kNet, Status::GO), ps[i], at[i], &look, kNet + 86400, w, 64, a);
      phase_frame(make("Falcon 9", kNet, Status::GO), ps[i], at[i], nullptr, 0, w, 64, b);
      LCHECK(fits(a, w, kAbove) && fits(b, w, kAbove) && !a.texts.empty() && a.art.size() == 1);
    }
    AppFrame c;
    phase_frame(make("Falcon 9", kNet, Status::GO), Phase::COUNTDOWN, kNet - 42 * 60 - 18, &look, 0, w, 64, c);
    LCHECK(fits(c, w, kAbove) && has_text(c, "T-42:18") && has_text(c, "GO  Look ENE"));
    AppFrame hr;
    phase_frame(make("Falcon 9", kNet, Status::GO), Phase::COUNTDOWN, kNet - 3723, &look, 0, w, 64, hr);
    LCHECK(fits(hr, w, kAbove) && has_text(hr, "T-1:02:03"));
    AppFrame last;
    phase_frame(make("Falcon 9", kNet, Status::GO), Phase::LAST, kNet - 9, &look, 0, w, 64, last);
    LCHECK(fits(last, w, kAbove) && has_text(last, "0:09") && has_text(last, "Look ENE"));
    AppFrame up;
    phase_frame(make("Falcon 9", kNet, Status::GO), Phase::LIFTOFF, kNet + 10, &look, 0, w, 64, up);
    LCHECK(fits(up, w, kAbove) && has_text(up, "LIFTOFF") && has_text(up, "52 mi away"));
    AppFrame sc;
    phase_frame(make("Falcon 9", kNet, Status::GO), Phase::SCRUB, kNet, &look, kNet + 86400, w, 64, sc);
    LCHECK(fits(sc, w, kAbove) && has_text(sc, "SCRUB") && has_text(sc, "Sun 3:53AM"));
  }
  espn::app_env().local = nullptr;
}

// Rotating skips the page until a launch is near.
void test_window() {
  espn::app_env().local = eastern;
  LaunchesApp a;
  a.setup();
  LCHECK(a.settings().within == kWithinDefault);
  LCHECK(a.set("lwithin", "5") == espn::AppSet::REFUSED && a.set("lwithin", "x") == espn::AppSet::REFUSED);
  LCHECK(a.set("lwithin", "0") == espn::AppSet::REFUSED && a.set("lwithin", "14") == espn::AppSet::REFUSED);
  LCHECK(a.set("lwithin", "2") == espn::AppSet::SAME);
  // Unread: skipped, read while idle
  LCHECK(a.idle_skip(kRead) && a.idle_poll_ms(kRead) == 0);
  LCHECK(a.content(kRead) == espn::AppContent::UNREAD);
  LCHECK(read_into(a, slurp("fixtures/launches_florida.json"), kRead));
  // Rotate displays: a turn only within the window
  LCHECK(a.content(kRead) == espn::AppContent::NONE && a.content(kNet - 3600) == espn::AppContent::READY);
  LCHECK(a.idle_poll_ms(kRead) == kPollMs);
  // The next Go launch is almost 9 days out
  LCHECK(a.idle_skip(kRead) && a.idle_skip(kNet - 2 * 86400 - 1) && !a.idle_skip(kNet - 2 * 86400) &&
         !a.idle_skip(kNet - 3600));
  LCHECK(a.set("lwithin", "7") == espn::AppSet::CHANGED && a.idle_skip(kRead) && !a.idle_skip(kNet - 7 * 86400));
  LCHECK(a.set("lwithin", "3") == espn::AppSet::CHANGED && a.idle_skip(kNet - 3 * 86400 - 1) &&
         !a.idle_skip(kNet - 3 * 86400));
  LCHECK(a.set("lwithin", "1") == espn::AppSet::CHANGED && a.idle_skip(kNet - 86401) && !a.idle_skip(kNet - 86400));
  JsonDocument doc;
  a.set("lwithin", "7");
  a.state(doc.to<JsonObject>(), kRead);
  LCHECK(doc["within"] == 7);
  // Older saved choices: Always is 2 days, a month is a week
  LaunchesApp old;
  memcpy(old.prefs(), &a.settings(), sizeof(Prefs));
  static_cast<Prefs *>(old.prefs())->within = 0;
  old.setup();
  LCHECK(old.settings().within == 2);
  static_cast<Prefs *>(old.prefs())->within = 30;
  old.setup();
  LCHECK(old.settings().within == 7);
  espn::app_env().local = nullptr;
}

// The display: settings, reads, the takeover and a scrub.
void test_app() {
  espn::app_env().local = eastern;
  LaunchesApp a;
  a.setup();
  const std::string body = slurp("fixtures/launches_florida.json");
  // Defaults: Florida, countdown off, Go only
  LCHECK(a.settings().site == 0 && a.rules().lead_s == 0 && a.rules().go_only && a.rules().after_s == 300);
  LCHECK(a.light_at_night() && !a.takeover_in_game());
  LCHECK(a.poll_ms(kRead) == 0 && a.idle_poll_ms(kRead) == 0);
  // Never read: skipped, read while idle
  LCHECK(a.idle_skip(kRead));
  LCHECK(read_into(a, body, kRead));
  // Nine days out: past the 2-day window
  LCHECK(a.schedule().n == 5 && a.idle_skip(kRead) && !a.idle_skip(kNet - 86400));
  LCHECK(a.poll_ms(kRead) == kPollMs && a.idle_poll_ms(kRead) == kPollMs);
  AppFrame f;
  a.frame(64, 64, kRead, f);
  LCHECK(has_text(f, "FALCON 9") && f.message.empty());
  // Settings
  LCHECK(a.set("llead", "45") == espn::AppSet::REFUSED && a.set("llead", "x") == espn::AppSet::REFUSED);
  LCHECK(a.set("llead", "60") == espn::AppSet::CHANGED && a.set("llead", "60") == espn::AppSet::SAME);
  LCHECK(a.idle_poll_ms(kRead) == kPollMs);
  LCHECK(a.set("lafter", "3") == espn::AppSet::REFUSED && a.set("lafter", "10") == espn::AppSet::CHANGED);
  LCHECK(a.set("lafter", "5") == espn::AppSet::CHANGED);
  LCHECK(a.set("lgame", "1") == espn::AppSet::CHANGED && a.takeover_in_game());
  LCHECK(a.set("lnight", "0") == espn::AppSet::CHANGED && !a.light_at_night());
  LCHECK(a.set("lgo", "2") == espn::AppSet::REFUSED && a.set("nope", "1") == espn::AppSet::REFUSED);
  LCHECK(a.set("lsite", "5") == espn::AppSet::REFUSED);
  // Near liftoff: every 10 minutes, and the countdown
  LCHECK(a.poll_ms(kNet - 3 * 3600) == kPollMs && a.poll_ms(kNet - 3600) == kNearPollMs);
  LCHECK(a.phase(kNet - 3601) == Phase::NONE && a.phase(kNet - 1800) == Phase::COUNTDOWN);
  LCHECK(a.busy(kNet - 1800) && !a.busy(kNet - 7200));
  uint32_t color = 0;
  LCHECK(a.ticker_warning(kNet - 1800, color) == "Falcon 9 liftoff in 30 min");
  LCHECK(a.ticker_warning(kNet - 10 * 3600, color).empty());
  LCHECK(a.set("lday", "1") == espn::AppSet::CHANGED);
  LCHECK(a.ticker_warning(kNet - 10 * 3600, color) == "Falcon 9 tonight 3:53 AM, Go");
  AppFrame cd;
  a.frame(64, 64, kNet - 1800, cd);
  LCHECK(has_text(cd, "T-30:00"));
  // A read in the countdown, then the T-0 moves a day: a scrub
  LCHECK(read_into(a, body, kNet - 1800));
  std::string moved = body;
  const size_t at = moved.find("2026-12-19T08:53:00Z");
  moved.replace(at, 20, "2026-12-20T08:53:00Z");
  LCHECK(read_into(a, moved, kNet - 1200));
  LCHECK(a.phase(kNet - 1100) == Phase::SCRUB && a.phase(kNet - 1200 + kScrubShowS) == Phase::NONE);
  LCHECK(a.ticker_warning(kNet - 1100, color) == "Falcon 9 scrubbed, next try Sun 3:53 AM");
  JsonDocument doc;
  a.state(doc.to<JsonObject>(), kNet - 1100);
  LCHECK(std::string(doc["phase"] | "") == "scrub" && std::string(doc["status"] | "") == "ok");
  LCHECK(doc["lead"] == 60 && doc["sites"].size() == (size_t) kSites);
  LCHECK(std::string(doc["next"]["rocket"] | "") == "Falcon 9");
  // A failed read keeps the schedule
  espn::AppRequest req;
  a.request(kNet, req);
  LCHECK(req.url.find("ll.thespacedevs.com") != std::string::npos);
  bool named = false;
  for (const espn::AppHeader &h : req.headers)
    named = named || (h.name == "User-Agent" && h.value.find("ApolloPulse/") == 0);
  LCHECK(named);
  a.apply(false, kNet);
  LCHECK(a.schedule().n == 5);
  // Another site: dropped, read now
  LCHECK(a.set("lsite", "1") == espn::AppSet::CHANGED && a.schedule().n == 0 && a.poll_ms(kNet) == 0);
  AppFrame none;
  a.frame(64, 64, kNet, none);
  LCHECK(none.message == "Looking up launches");
  espn::app_env().local = nullptr;
}

void test_rotation() {
  using namespace espn;
  const uint16_t both = 0x1FF;
  const uint8_t r = (uint8_t) IdleShow::ROTATE, ls = (uint8_t) IdleShow::LAUNCHES;
  // On its own, even with no home
  LCHECK(idle_pick(ls, both, false, false, 0, 120, 0, 20).app == Display::LAUNCHES);
  LCHECK(idle_pick(ls, kGameDayOnly, false, false, 0, 120, 0, 20).app == Display::GAMEDAY);
  LCHECK(idle_shows_app(ls) && idle_choice(ls, false).view == IdleView::APP);
  // Rotating: weather, flights, launches, then the clock
  const uint8_t pages = kRotWeather | kRotFlights | kRotLaunches | kRotClock;
  RotTurn turn;
  auto rot = [&](int64_t now, bool any) {
    return idle_pick(r, both, true, false, now, 120, 0, 20, pages, false, any, false, &turn);
  };
  LCHECK(rot(0, true).app == Display::WEATHER && rot(120, true).app == Display::FLIGHTS);
  LCHECK(rot(240, true).app == Display::LAUNCHES && rot(360, true).view == IdleView::CLOCK);
  // No launch: skips its turn
  turn = RotTurn{};
  LCHECK(rot(0, false).app == Display::WEATHER && rot(120, false).app == Display::FLIGHTS);
  LCHECK(rot(240, false).view == IdleView::CLOCK);
  // Its own time: 20 s, then the clock
  int secs[kRotBits] = {0, 0, 0, 0, 0, 0, 0, 20, 0};
  turn = RotTurn{};
  auto timed = [&](int64_t now) {
    return idle_pick(r, both, true, false, now, 120, 0, 20, pages, false, true, false, &turn, secs);
  };
  LCHECK(timed(0).app == Display::WEATHER && timed(120).app == Display::FLIGHTS);
  LCHECK(timed(240).app == Display::LAUNCHES);
  LCHECK(timed(259).app == Display::LAUNCHES && timed(260).view == IdleView::CLOCK);
  // The launches bit lives in its own byte
  LCHECK(idle_rot_byte(kRotLaunches | kRotClock) == (kRotSaved | kRotClock) && idle_rot_hi(kRotLaunches) == 1);
  LCHECK(idle_rot_pages(idle_rot_byte(kRotLaunches), idle_rot_hi(kRotLaunches)) == kRotLaunches);
  LCHECK(idle_rot_pages(0, 1) == kRotDefault && idle_rot_pages(idle_rot_byte(kRotClock), 0) == kRotClock);
}

// The big fonts' list matches the firmware's.
void test_big_glyphs() {
  const std::string yaml = slurp("../firmware/gameday-common.yaml");
  const size_t at = yaml.find("glyphs: &digit_glyphs");
  LCHECK(at != std::string::npos);
  const size_t q = yaml.find('\'', at), e = yaml.find('\'', q + 1);
  const std::string list = yaml.substr(q + 1, e - q - 1);
  LCHECK(list == std::string(esphome::gameday::kBigGlyphs) + "\xC2\xB0");
  LCHECK(esphome::gameday::big_glyphs("12:34") && esphome::gameday::big_glyphs("72\xC2\xB0"));
  LCHECK(!esphome::gameday::big_glyphs("DONE") && !esphome::gameday::big_glyphs("71\xC2\xB0" "F"));
}

}  // namespace

int run_launch_tests(int &total_checks) {
  test_parse();
  test_names();
  test_text();
  test_phases();
  test_frames();
  test_app();
  test_window();
  test_rotation();
  test_big_glyphs();
  total_checks += checks;
  printf("launches: %d checks, %d failures\n", checks, failures);
  return failures;
}
