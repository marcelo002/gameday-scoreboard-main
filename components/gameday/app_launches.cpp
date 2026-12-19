// The Rocket Launches display (app_launches.h).
#include "app_launches.h"

#include <cstring>

#include "app_flights.h"
#include "flights.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("Os")
#endif

namespace launch {

namespace {

bool flag_value(const std::string &v, bool &out) {
  if (v != "0" && v != "1")
    return false;
  out = v == "1";
  return true;
}

bool number(const std::string &v, int &out) {
  if (v.empty() || v.size() > 3 || v.find_first_not_of("0123456789") != std::string::npos)
    return false;
  out = atoi(v.c_str());
  return true;
}

bool same_launch(const Launch &a, const Launch &b) {
  if (a.key != 0 && b.key != 0)
    return a.key == b.key;
  return strcmp(a.rocket, b.rocket) == 0 && strcmp(a.mission, b.mission) == 0;
}

const char *phase_key(Phase p) {
  static const char *const k[] = {"none", "countdown", "last", "liftoff", "hold", "scrub"};
  return k[(int) p <= (int) Phase::SCRUB ? (int) p : 0];
}

}  // namespace

const char *const *LaunchesApp::hosts() const {
  static const char *const kList[] = {"ll.thespacedevs.com", nullptr};
  return kList;
}

void LaunchesApp::setup() {
  if (this->prefs_.site >= kSites)
    this->prefs_.site = 0;
  if (!lead_ok(this->prefs_.lead))
    this->prefs_.lead = 0;
  this->prefs_.within = within_days(this->prefs_.within);
}

Rules LaunchesApp::rules() const {
  Rules r;
  r.lead_s = this->prefs_.lead * 60;
  r.after_s = after_minutes(this->prefs_.after) * 60;
  r.go_only = (this->prefs_.flags & kFlagRough) == 0;
  return r;
}

espn::AppSet LaunchesApp::set(const std::string &key, const std::string &value) {
  Prefs p = this->prefs_;
  int n = 0;
  bool on = false;
  if (key == "lsite") {
    if (!number(value, n) || n >= kSites)
      return espn::AppSet::REFUSED;
    p.site = (uint8_t) n;
  } else if (key == "llead") {
    if (!number(value, n) || !lead_ok(n))
      return espn::AppSet::REFUSED;
    p.lead = (uint8_t) n;
  } else if (key == "lafter") {
    if (!number(value, n) || !after_ok(n))
      return espn::AppSet::REFUSED;
    p.after = (uint8_t) n;
  } else if (key == "lwithin") {
    if (!number(value, n) || !within_ok(n))
      return espn::AppSet::REFUSED;
    p.within = (uint8_t) n;
  } else {
    static const struct {
      const char *key;
      uint8_t bit;
      bool inverted;
    } kFlags[] = {{"lgo", kFlagRough, true},
                  {"lgame", kFlagTakeover, false},
                  {"lnight", kFlagDark, true},
                  {"lday", kFlagDay, false}};
    bool found = false;
    for (const auto &f : kFlags) {
      if (key != f.key)
        continue;
      if (!flag_value(value, on))
        return espn::AppSet::REFUSED;
      const bool set = f.inverted ? !on : on;
      p.flags = (uint8_t) (set ? (p.flags | f.bit) : (p.flags & ~f.bit));
      found = true;
    }
    if (!found)
      return espn::AppSet::REFUSED;
  }
  if (memcmp(&p, &this->prefs_, sizeof p) == 0)
    return espn::AppSet::SAME;
  const bool moved = p.site != this->prefs_.site;
  this->prefs_ = p;
  if (moved) {
    // Another site's launches: read now
    this->sched_ = Schedule();
    this->read_site_ = -1;
    this->ok_at_ = 0;
    this->fails_ = 0;
    this->watching_ = false;
    this->scrub_until_ = 0;
    this->now_ = true;
  }
  return espn::AppSet::CHANGED;
}

bool LaunchesApp::look_(const Launch &l, Look &out) const {
  int32_t lat = 0, lon = 0;
  if (!espn::app_home(espn::app_slots(), lat, lon))
    return false;
  return launch_look(l, lat, lon, espn::tz_miles(espn::app_env().tz), out);
}

Phase LaunchesApp::phase(int64_t now, const Launch **l) const {
  if (now <= 0)
    return Phase::NONE;
  if (now < this->scrub_until_ && this->prefs_.lead > 0) {
    if (l != nullptr)
      *l = &this->scrub_;
    return Phase::SCRUB;
  }
  const Rules r = this->rules();
  const int i = next_launch(this->sched_, now, r);
  if (i < 0)
    return Phase::NONE;
  if (l != nullptr)
    *l = &this->sched_.l[i];
  return launch_phase(this->sched_.l[i], now, r);
}

uint32_t LaunchesApp::poll_ms(int64_t now) const {
  if (this->now_)
    return 0;
  // Every 10 minutes near a timed liftoff
  for (int i = 0; i < this->sched_.n; i++) {
    const Launch &l = this->sched_.l[i];
    if (launch_timed(l) && !launch_over(l, now, this->rules().after_s) && l.net - now <= kNearS)
      return kNearPollMs;
  }
  return kPollMs;
}

uint32_t LaunchesApp::off_poll_ms_(int64_t now) const {
  // Off screen: only for the countdown or the ticker
  if (this->prefs_.lead == 0 && (this->prefs_.flags & kFlagDay) == 0)
    return 0;
  return this->poll_ms(now);
}

uint32_t LaunchesApp::idle_poll_ms(int64_t now) const {
  // The window needs the schedule while skipped
  return this->poll_ms(now);
}

bool LaunchesApp::idle_skip(int64_t now) const {
  // Never read: skipped until the idle read
  if (this->ok_at_ == 0)
    return true;
  const int i = next_launch(this->sched_, now, this->rules());
  if (i < 0)
    return true;
  return this->sched_.l[i].net - now > (int64_t) within_days(this->prefs_.within) * 86400;
}

espn::AppContent LaunchesApp::content(int64_t now) const {
  if (this->ok_at_ == 0)
    return this->fails_ < kNoDataFails ? espn::AppContent::UNREAD : espn::AppContent::NONE;
  return this->idle_skip(now) ? espn::AppContent::NONE : espn::AppContent::READY;
}

std::string LaunchesApp::ticker_warning(int64_t now, uint32_t &color) const {
  const Launch *l = nullptr;
  const Phase p = this->phase(now, &l);
  if (p != Phase::NONE && l != nullptr) {
    Look look;
    const bool have = this->look_(*l, look);
    color = p == Phase::HOLD || p == Phase::SCRUB ? 0xFAC800 : 0xFF8C1E;
    return phase_line(*l, p, now, have ? &look : nullptr, this->scrub_net_);
  }
  if ((this->prefs_.flags & kFlagDay) == 0)
    return "";
  const int i = next_launch(this->sched_, now, this->rules());
  if (i < 0)
    return "";
  color = 0xFF8C1E;
  return day_line(this->sched_.l[i], now);
}

bool LaunchesApp::request(int64_t now, espn::AppRequest &out) {
  (void) now;
  this->now_ = false;
  out.url = schedule_url(this->prefs_.site);
  espn::app_header(out, "User-Agent", ::flights::caller_agent(espn::app_env().version));
  return true;
}

bool LaunchesApp::filter(JsonDocument &f) {
  fill_filter(f);
  return true;
}

bool LaunchesApp::parse_doc(JsonObjectConst root, int64_t now) {
  (void) now;
  return schedule_from_doc(root, this->read_);
}

void LaunchesApp::apply(bool ok, int64_t now) {
  if (!ok) {
    if (this->fails_ < 255)
      this->fails_++;
    return;
  }
  this->fails_ = 0;
  this->ok_at_ = now;
  this->read_site_ = (int8_t) this->prefs_.site;
  this->sched_ = this->read_;
  // A counted launch moved or lost its Go: a scrub
  if (this->watching_) {
    const Launch *now_l = nullptr;
    for (int i = 0; i < this->sched_.n; i++)
      if (now_l == nullptr && same_launch(this->sched_.l[i], this->watch_))
        now_l = &this->sched_.l[i];
    const bool moved = now_l != nullptr && now_l->net > this->watch_.net + kScrubMoveS;
    const bool dropped = now_l != nullptr && (launch_rough(*now_l) || now_l->status == Status::UNKNOWN);
    if ((moved || dropped) && now < this->watch_.net + this->rules().after_s) {
      this->scrub_ = this->watch_;
      this->scrub_net_ = launch_timed(*now_l) ? now_l->net : 0;
      this->scrub_until_ = now + kScrubShowS;
    }
    this->watching_ = false;
  }
  const Launch *l = nullptr;
  const Phase p = this->phase(now, &l);
  if ((p == Phase::COUNTDOWN || p == Phase::LAST) && l != nullptr) {
    this->watch_ = *l;
    this->watching_ = true;
  }
}

void LaunchesApp::state(JsonObject out, int64_t now) const {
  out["site"] = this->prefs_.site;
  out["lead"] = this->prefs_.lead;
  out["after"] = after_minutes(this->prefs_.after);
  out["go"] = (this->prefs_.flags & kFlagRough) == 0;
  out["game"] = this->takeover_in_game();
  out["night"] = this->light_at_night();
  out["day"] = (this->prefs_.flags & kFlagDay) != 0;
  out["within"] = within_days(this->prefs_.within);
  JsonArray sites = out["sites"].to<JsonArray>();
  for (int i = 0; i < kSites; i++)
    sites.add(site(i).name);
  const bool failing = this->fails_ >= kNoDataFails;
  if (this->ok_at_ == 0) {
    out["status"] = failing ? "failing" : "waiting";
    return;
  }
  out["status"] = failing ? "failing" : "ok";
  out["read"] = this->ok_at_;
  const Launch *pl = nullptr;
  const Phase p = this->phase(now, &pl);
  out["phase"] = phase_key(p);
  const int i = next_launch(this->sched_, now, this->rules());
  if (i < 0)
    return;
  const Launch &l = this->sched_.l[i];
  JsonObject n = out["next"].to<JsonObject>();
  n["rocket"] = (const char *) l.rocket;
  n["mission"] = (const char *) l.mission;
  n["site"] = (const char *) l.site;
  n["pad"] = (const char *) l.pad;
  n["net"] = l.net;
  n["timed"] = launch_timed(l);
  n["when"] = when_text(l, now);
  uint32_t color = 0;
  n["st"] = status_text(l.status, color);
  Look look;
  if (this->look_(l, look)) {
    n["dir"] = look.dir;
    n["dist"] = look.dist;
    n["unit"] = look.miles ? "mi" : "km";
  }
}

void LaunchesApp::frame(int w, int h, int64_t now, espn::AppFrame &out) const {
  const Launch *l = nullptr;
  const Phase p = this->phase(now, &l);
  if (p != Phase::NONE && l != nullptr) {
    Look look;
    const bool have = this->look_(*l, look);
    phase_frame(*l, p, now, have ? &look : nullptr, this->scrub_net_, w, h, out);
    return;
  }
  const int i = next_launch(this->sched_, now, this->rules());
  if (i >= 0) {
    page_frame(this->sched_.l[i], now, w, h, out);
    return;
  }
  out.message = this->fails_ >= kNoDataFails ? "Can't reach the launch schedule"
                : this->ok_at_ == 0          ? "Looking up launches"
                                             : "No launches coming up";
}

}  // namespace launch
