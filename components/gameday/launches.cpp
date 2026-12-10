// Rocket launches (launches.h); the rocket drawn for this project.
#include "launches.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "board_layout.h"
#include "flights.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("Os")
#endif

namespace launch {

using espn::AppAlign;
using espn::AppFrame;
using espn::AppText;
using esphome::gameday::BoardFont;
using esphome::gameday::font_px;
using esphome::gameday::font_rows;

namespace {

constexpr uint32_t kWhite = 0xFFFFFF, kDim = 0x9A9A9A, kGray = 0x8C8C8C;
constexpr uint32_t kGreen = 0x28DC3C, kYellow = 0xFAD200, kRed = 0xF03228, kOrange = 0xFF8C1E;
constexpr uint32_t kAmber = 0xFAC800, kCyan = 0x28D2E6;

template<int W, int H> struct Art {
  uint8_t bits[(W * H + 3) / 4]{};
};

// . clear, then inks 1 to 3.
template<int W, int H> constexpr Art<W, H> pack(const char (&s)[W * H + 1]) {
  Art<W, H> a{};
  for (int i = 0; i < W * H; i++) {
    const char c = s[i];
    const uint8_t v = c >= '1' && c <= '3' ? (uint8_t) (c - '0') : 0;
    a.bits[i / 4] = (uint8_t) (a.bits[i / 4] | (v << (2 * (i % 4))));
  }
  return a;
}

constexpr auto kRocket = pack<16, 16>(
    ".......11......."
    "......1111......"
    "......1111......"
    ".....111111....."
    ".....12..21....."
    ".....12..21....."
    ".....111111....."
    ".....111111....."
    ".....111111....."
    "....11111111...."
    "...1111111111..."
    "...11.1111.11..."
    "..11..1111..11.."
    "......3333......"
    ".....333333....."
    "......3..3......");

constexpr auto kFire = pack<16, 16>(
    ".......11......."
    "......1111......"
    "......1111......"
    ".....111111....."
    ".....12..21....."
    ".....12..21....."
    ".....111111....."
    ".....111111....."
    "....11111111...."
    "...1111111111..."
    "..11.111111.11.."
    "..1...3333...1.."
    ".....333333....."
    "....33333333...."
    "...3333333333..."
    "....3.3333.3....");

const Site kSiteList[kSites] = {
    {"florida", "Florida: Cape Canaveral and Kennedy", "12,27"},
    {"california", "California: Vandenberg", "11"},
    {"texas", "Texas: Starbase and Van Horn", "143,29"},
    {"virginia", "Virginia: Wallops", "21"},
    {"anywhere", "Anywhere in the world", ""},
};

size_t glyphs(const std::string &s) {
  size_t n = 0;
  for (char c : s)
    n += ((unsigned char) c & 0xC0) != 0x80 ? 1 : 0;
  return n;
}

// The first n characters.
std::string head(const std::string &s, size_t n) {
  size_t i = 0, k = 0;
  for (; i < s.size(); i++) {
    if (((unsigned char) s[i] & 0xC0) != 0x80) {
      if (k == n)
        break;
      k++;
    }
  }
  return s.substr(0, i);
}

// Whole words up to n characters; one long word cut.
std::string fit_words(const std::string &s, size_t n) {
  if (glyphs(s) <= n)
    return s;
  std::string out;
  size_t at = 0;
  while (at < s.size()) {
    size_t sp = s.find(' ', at);
    if (sp == std::string::npos)
      sp = s.size();
    const std::string next = out.empty() ? s.substr(at, sp - at) : out + " " + s.substr(at, sp - at);
    if (glyphs(next) > n)
      break;
    out = next;
    at = sp + 1;
  }
  return out.empty() ? head(s, n) : out;
}

std::string upper(const std::string &s) {
  std::string out = s;
  for (char &c : out)
    if (c >= 'a' && c <= 'z')
      c = (char) (c - 'a' + 'A');
  return out;
}

void put(AppFrame &f, int x, int y, int w, BoardFont font, uint32_t color, const std::string &s,
         AppAlign al = AppAlign::CENTER) {
  if (s.empty() || w < font_px(font))
    return;
  AppText t;
  t.x = (int16_t) x;
  t.y = (int16_t) y;
  t.w = (int16_t) w;
  t.font = font;
  t.align = al;
  t.color = color;
  t.text = head(s, (size_t) (w / font_px(font)));
  f.texts.push_back(std::move(t));
}

void copy(char *dst, size_t n, const std::string &s) {
  // Whole characters only
  std::string v = s;
  while (v.size() >= n) {
    size_t i = v.size() - 1;
    while (i > 0 && ((unsigned char) v[i] & 0xC0) == 0x80)
      i--;
    v.resize(i);
  }
  memcpy(dst, v.c_str(), v.size() + 1);
}

struct tm local_tm(int64_t t) {
  const espn::AppEnv &e = espn::app_env();
  if (e.local != nullptr)
    return e.local(t);
  const time_t x = (time_t) t;
  struct tm out {};
  gmtime_r(&x, &out);
  return out;
}

const char *const kDays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
const char *const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char *const kMonthNames[] = {"January", "February", "March",     "April",   "May",      "June",
                                   "July",    "August",   "September", "October", "November", "December"};

// "3:53AM"; spaced, "3:53 AM".
std::string clock_text(const struct tm &t, bool spaced) {
  int h = t.tm_hour % 12;
  if (h == 0)
    h = 12;
  char buf[12];
  snprintf(buf, sizeof buf, "%d:%02d%s%s", h, t.tm_min, spaced ? " " : "", t.tm_hour < 12 ? "AM" : "PM");
  return buf;
}

// Local days since 1970, for comparing dates.
int64_t day_of(const struct tm &t) {
  int y = t.tm_year + 1900;
  const int m = t.tm_mon + 1;
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t.tm_mday - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t) era * 146097 + doe - 719468;
}

std::string about(const Launch &l) {
  std::string s = std::string(l.rocket) + ", " + l.mission;
  if (l.site[0] != '\0')
    s += std::string(" from ") + l.site;
  if (l.pad[0] != '\0')
    s += std::string(" ") + l.pad;
  return s;
}

}  // namespace

const Site &site(int i) { return kSiteList[i >= 0 && i < kSites ? i : 0]; }

std::string schedule_url(int s) {
  std::string url = "https://ll.thespacedevs.com/2.3.0/launches/upcoming/?format=json&mode=normal&limit=5";
  const char *ids = site(s).ids;
  if (*ids != '\0')
    url += std::string("&location__ids=") + ids;
  return url;
}

void fill_filter(JsonDocument &f) {
  JsonObject r = f["results"][0].to<JsonObject>();
  r["id"] = true;
  r["status"]["id"] = true;
  r["net"] = true;
  r["net_precision"]["id"] = true;
  r["rocket"]["configuration"]["name"] = true;
  r["mission"]["name"] = true;
  JsonObject pad = r["pad"].to<JsonObject>();
  pad["name"] = true;
  pad["latitude"] = true;
  pad["longitude"] = true;
  pad["location"]["id"] = true;
  pad["location"]["name"] = true;
}

bool schedule_from_doc(JsonObjectConst root, Schedule &out) {
  out = Schedule();
  JsonArrayConst rs = root["results"];
  if (rs.isNull())
    return false;
  for (JsonObjectConst r : rs) {
    if (out.n >= kLaunches)
      break;
    Launch l;
    l.net = espn::parse_iso8601_z(r["net"] | "");
    if (l.net <= 0)
      continue;
    // FNV-1a of the launch's id
    uint32_t key = 2166136261u;
    for (const char *p = r["id"] | ""; *p != '\0'; p++)
      key = (key ^ (uint8_t) *p) * 16777619u;
    l.key = key;
    const int st = r["status"]["id"] | 0;
    l.status = st >= 1 && st <= 9 ? (Status) st : Status::UNKNOWN;
    l.prec = (uint8_t) (r["net_precision"]["id"] | kPrecMonth);
    copy(l.rocket, sizeof l.rocket, r["rocket"]["configuration"]["name"] | "");
    copy(l.mission, sizeof l.mission, mission_short(r["mission"]["name"] | ""));
    JsonObjectConst pad = r["pad"];
    copy(l.pad, sizeof l.pad, pad_short(pad["name"] | ""));
    copy(l.site, sizeof l.site, site_short(pad["location"]["id"] | 0, pad["location"]["name"] | ""));
    // Coordinates come as numbers or strings
    JsonVariantConst la = pad["latitude"], lo = pad["longitude"];
    const double lat = la.is<const char *>() ? atof(la.as<const char *>()) : la.as<double>();
    const double lon = lo.is<const char *>() ? atof(lo.as<const char *>()) : lo.as<double>();
    if (!la.isNull() && !lo.isNull() && std::isfinite(lat) && std::isfinite(lon) && fabs(lat) <= 90 &&
        fabs(lon) <= 180 && (lat != 0 || lon != 0)) {
      l.lat_e4 = (int32_t) lround(lat * 1e4);
      l.lon_e4 = (int32_t) lround(lon * 1e4);
      l.where = true;
    }
    out.l[out.n++] = l;
  }
  return true;
}

std::string pad_short(const std::string &name) {
  static const struct {
    const char *from, *to;
  } kWords[] = {{"Space Launch Complex ", "SLC-"}, {"Launch Complex ", "LC-"}, {"Launch Area ", "LA-"},
                {"Launch Pad ", "LP-"}};
  if (name.empty() || name.find("Unknown") != std::string::npos)
    return "";
  for (const auto &w : kWords)
    if (name.compare(0, strlen(w.from), w.from) == 0)
      return std::string(w.to) + name.substr(strlen(w.from));
  return name;
}

std::string site_short(int id, const std::string &name) {
  switch (id) {
    case 12:
      return "CCSFS";
    case 27:
      return "KSC";
    case 11:
      return "VSFB";
    case 143:
      return "Starbase";
    case 21:
      return "Wallops";
    default:
      break;
  }
  // The place's first words, to the comma
  return name.substr(0, name.find(','));
}

std::string mission_short(const std::string &name) {
  std::string s = name;
  const size_t p = s.find(" (");
  if (p != std::string::npos && p > 0)
    s.resize(p);
  return s;
}

const char *compass16(double deg) {
  static const char *const k[] = {"N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
                                  "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
  if (!std::isfinite(deg))
    return "";
  double d = fmod(deg, 360.0);
  if (d < 0)
    d += 360.0;
  return k[(int) ((d + 11.25) / 22.5) % 16];
}

bool launch_over(const Launch &l, int64_t now, int after_s) {
  const bool flown = l.status == Status::SUCCESS || l.status == Status::FAILURE || l.status == Status::PARTIAL ||
                     l.status == Status::DEPLOYED || l.status == Status::FLIGHT;
  // A timed launch's liftoff page, then gone
  if (launch_timed(l) && (l.status == Status::GO || flown))
    return now >= l.net + after_s;
  if (flown)
    return true;
  // Rough dates stay until the next read moves them
  return launch_timed(l) && now >= l.net + after_s;
}

int next_launch(const Schedule &s, int64_t now, const Rules &r) {
  for (int i = 0; i < s.n; i++) {
    const Launch &l = s.l[i];
    if (launch_over(l, now, r.after_s))
      continue;
    if (r.go_only && (launch_rough(l) || l.status == Status::UNKNOWN))
      continue;
    return i;
  }
  return -1;
}

Phase launch_phase(const Launch &l, int64_t now, const Rules &r) {
  if (r.lead_s <= 0 || !launch_timed(l))
    return Phase::NONE;
  const int64_t left = l.net - now;
  if (l.status == Status::HOLD)
    return left <= r.lead_s && left > -30 * 60 ? Phase::HOLD : Phase::NONE;
  const bool up = l.status == Status::GO || l.status == Status::FLIGHT || l.status == Status::SUCCESS ||
                  l.status == Status::DEPLOYED;
  if (!up)
    return Phase::NONE;
  if (left > r.lead_s)
    return Phase::NONE;
  if (left > 60)
    return Phase::COUNTDOWN;
  if (left > 0)
    return Phase::LAST;
  return -left < r.after_s ? Phase::LIFTOFF : Phase::NONE;
}

bool launch_look(const Launch &l, int32_t hlat, int32_t hlon, bool miles, Look &out) {
  if (!l.where || (hlat == 0 && hlon == 0))
    return false;
  const double a = hlat / 1e4, b = hlon / 1e4, c = l.lat_e4 / 1e4, d = l.lon_e4 / 1e4;
  const double nm = ::flights::distance_nm(a, b, c, d);
  out.dir = compass16(::flights::bearing_deg(a, b, c, d));
  out.miles = miles;
  out.dist = (int) lround(miles ? nm * 1.15078 : nm * 1.852);
  return true;
}

std::string when_text(const Launch &l, int64_t now) {
  const struct tm t = local_tm(l.net);
  char buf[24];
  if (l.prec <= 2) {
    // Within six days: the weekday and time
    if (l.net - now < 6 * 86400)
      return std::string(kDays[t.tm_wday % 7]) + " " + clock_text(t, false);
    snprintf(buf, sizeof buf, "%s %s %d", kDays[t.tm_wday % 7], kMonths[t.tm_mon % 12], t.tm_mday);
    return buf;
  }
  if (l.prec <= kPrecWeek) {
    snprintf(buf, sizeof buf, "%s %s %d", kDays[t.tm_wday % 7], kMonths[t.tm_mon % 12], t.tm_mday);
    return l.prec == kPrecWeek ? std::string("Wk ") + kMonths[t.tm_mon % 12] + " " + std::to_string(t.tm_mday) : buf;
  }
  if (l.prec == kPrecMonth)
    return kMonthNames[t.tm_mon % 12];
  // Quarters and halves, from the date's year
  const int year = t.tm_year + 1900;
  if (l.prec >= 8 && l.prec <= 11)
    snprintf(buf, sizeof buf, "Q%d %d", l.prec - 7, year);
  else if (l.prec == 12 || l.prec == 13)
    snprintf(buf, sizeof buf, "H%d %d", l.prec - 11, year);
  else
    snprintf(buf, sizeof buf, "%d", year);
  return buf;
}

std::string until_text(int64_t net, int64_t now) {
  int64_t s = net - now;
  if (s < 0)
    return "";
  const int64_t m = (s + 59) / 60;
  char buf[20];
  if (m < 60)
    snprintf(buf, sizeof buf, "in %dm", (int) m);
  else if (m < 24 * 60)
    snprintf(buf, sizeof buf, "in %dh %dm", (int) (m / 60), (int) (m % 60));
  else
    snprintf(buf, sizeof buf, "in %dd %dh", (int) (m / 1440), (int) (m % 1440 / 60));
  return buf;
}

std::string countdown_text(int64_t left) {
  if (left < 0)
    left = 0;
  char buf[16];
  if (left <= 60) {
    snprintf(buf, sizeof buf, "%d:%02d", (int) (left / 60), (int) (left % 60));
    return buf;
  }
  if (left >= 3600)
    snprintf(buf, sizeof buf, "T-%d:%02d:%02d", (int) (left / 3600), (int) (left % 3600 / 60), (int) (left % 60));
  else
    snprintf(buf, sizeof buf, "T-%d:%02d", (int) (left / 60), (int) (left % 60));
  return buf;
}

const char *status_text(Status s, uint32_t &color) {
  switch (s) {
    case Status::GO:
      color = kGreen;
      return "GO";
    case Status::HOLD:
      color = kAmber;
      return "HOLD";
    case Status::TBC:
      color = kAmber;
      return "TBC";
    case Status::FLIGHT:
      color = kOrange;
      return "FLYING";
    case Status::SUCCESS:
    case Status::DEPLOYED:
      color = kGreen;
      return "SUCCESS";
    case Status::FAILURE:
    case Status::PARTIAL:
      color = kRed;
      return "FAILED";
    default:
      color = kGray;
      return "TBD";
  }
}

std::string day_line(const Launch &l, int64_t now) {
  if (!launch_timed(l) || !launch_go(l) || l.net <= now || l.net - now > 24 * 3600)
    return "";
  const struct tm t = local_tm(l.net), n = local_tm(now);
  const bool small_hours = t.tm_hour < 5;
  // Today, or before dawn after today
  if (day_of(t) != day_of(n) && !(small_hours && day_of(t) == day_of(n) + 1 && n.tm_hour >= 12))
    return "";
  const bool night = small_hours || t.tm_hour >= 18;
  return std::string(l.rocket) + (night ? " tonight " : " today ") + clock_text(t, true) + ", Go";
}

std::string phase_line(const Launch &l, Phase p, int64_t now, const Look *look, int64_t scrub_net) {
  const std::string name = l.rocket;
  std::string dir = look != nullptr ? std::string(", look ") + look->dir : std::string();
  switch (p) {
    case Phase::COUNTDOWN: {
      const int64_t m = (l.net - now + 59) / 60;
      if (m >= 60)
        return name + " liftoff in " + std::to_string(m / 60) + " h " + std::to_string(m % 60) + " min" + dir;
      return name + " liftoff in " + std::to_string(m) + " min" + dir;
    }
    case Phase::LAST:
      return name + " liftoff in under a minute" + dir;
    case Phase::LIFTOFF:
      return name + " has lifted off" + dir;
    case Phase::HOLD:
      return name + " is holding";
    case Phase::SCRUB: {
      if (scrub_net <= 0)
        return name + " scrubbed";
      const struct tm t = local_tm(scrub_net);
      return name + " scrubbed, next try " + kDays[t.tm_wday % 7] + " " + clock_text(t, true);
    }
    default:
      return "";
  }
}

espn::AppArt rocket_art(int x, int y, bool fire, bool gray) {
  espn::AppArt a;
  a.x = (int16_t) x;
  a.y = (int16_t) y;
  a.w = a.h = 16;
  a.bits = fire ? kFire.bits : kRocket.bits;
  a.ink[0] = gray ? kGray : kWhite;
  a.ink[1] = kCyan;
  a.ink[2] = gray ? kGray : kOrange;
  return a;
}

void page_frame(const Launch &l, int64_t now, int w, int h, AppFrame &f) {
  (void) h;
  uint32_t sc = kGray;
  const char *st = status_text(l.status, sc);
  const std::string rocket = upper(l.rocket);
  const size_t side = (size_t) ((w - 20) / font_px(BoardFont::S8));
  const size_t line = (size_t) (w / font_px(BoardFont::S8));
  f.art.push_back(rocket_art(2, 1, false, false));
  if (glyphs(rocket) <= side) {
    put(f, 20, 1, w - 20, BoardFont::S8, kWhite, rocket, AppAlign::LEFT);
    put(f, 20, 9, w - 20, BoardFont::S8, sc, st, AppAlign::LEFT);
    put(f, 0, 20, w, BoardFont::S8, kDim, fit_words(l.mission, line));
  } else {
    // A long name takes the mission's line
    put(f, 20, 3, w - 20, BoardFont::S12, sc, st, AppAlign::LEFT);
    put(f, 0, 20, w, BoardFont::S8, kWhite, fit_words(rocket, line));
  }
  put(f, 0, 30, w, BoardFont::S12, kWhite, when_text(l, now));
  const std::string until = launch_timed(l) && !launch_rough(l) ? until_text(l.net, now) : std::string();
  if (!until.empty())
    put(f, 0, 44, w, BoardFont::S12, kYellow, until);
  else
    put(f, 0, 44, w, BoardFont::S12, kGray, "NET");
  std::string where = l.site;
  if (l.pad[0] != '\0')
    where = glyphs(where) + 1 + glyphs(l.pad) <= line ? where + " " + l.pad : std::string(l.pad);
  put(f, 0, 56, w, BoardFont::S8, kDim, where);
  f.ticker = about(l);
}

void phase_frame(const Launch &l, Phase p, int64_t now, const Look *look, int64_t scrub_net, int w, int h,
                 AppFrame &f) {
  (void) h;
  const int mid = (w - 16) / 2;
  const std::string rocket = upper(l.rocket);
  const size_t line = (size_t) (w / font_px(BoardFont::S8));
  std::string dir = look != nullptr ? std::string("Look ") + look->dir : std::string();
  switch (p) {
    case Phase::COUNTDOWN: {
      f.art.push_back(rocket_art(mid, 1, false, false));
      put(f, 0, 18, w, BoardFont::S8, kWhite, fit_words(rocket, line));
      put(f, 0, 26, w, BoardFont::S8, kDim, fit_words(l.mission, line));
      const std::string c = countdown_text(l.net - now);
      const BoardFont ft = (int) glyphs(c) * font_px(BoardFont::S16) <= w ? BoardFont::S16 : BoardFont::S12;
      put(f, 0, 36 + (16 - font_rows(ft)) / 2, w, ft, kWhite, c);
      const std::string go = dir.empty() ? std::string("GO") : glyphs(dir) + 4 <= line ? "GO  " + dir : dir;
      put(f, 0, 55, w, BoardFont::S8, kGreen, go);
      break;
    }
    case Phase::LAST: {
      f.art.push_back(rocket_art(mid, 1, false, false));
      put(f, 0, 18, w, BoardFont::S8, kWhite, fit_words(rocket, line));
      put(f, 0, 26, w, BoardFont::S8, kDim, fit_words(l.mission, line));
      put(f, 0, 34, w, BoardFont::S24, kYellow, countdown_text(l.net - now));
      put(f, 0, 56, w, BoardFont::S8, kGreen, dir.empty() ? std::string("GO") : dir);
      break;
    }
    case Phase::LIFTOFF: {
      f.art.push_back(rocket_art(mid, 1, true, false));
      put(f, 0, 18, w, BoardFont::S16, kOrange, "LIFTOFF");
      if (look != nullptr) {
        put(f, 0, 36, w, BoardFont::S8, kWhite, dir);
        put(f, 0, 44, w, BoardFont::S8, kDim, std::to_string(look->dist) + (look->miles ? " mi away" : " km away"));
      } else {
        put(f, 0, 40, w, BoardFont::S8, kDim, fit_words(l.mission, line));
      }
      put(f, 0, 54, w, BoardFont::S8, kDim, fit_words(rocket, line));
      break;
    }
    case Phase::HOLD:
    case Phase::SCRUB: {
      const bool scrub = p == Phase::SCRUB;
      f.art.push_back(rocket_art(mid, 1, false, true));
      put(f, 0, 18, w, BoardFont::S8, kWhite, fit_words(rocket, line));
      put(f, 0, 28, w, BoardFont::S16, scrub ? kRed : kAmber, scrub ? "SCRUB" : "HOLD");
      if (scrub && scrub_net > 0) {
        const struct tm t = local_tm(scrub_net);
        put(f, 0, 46, w, BoardFont::S8, kDim, "Next try");
        put(f, 0, 54, w, BoardFont::S8, kWhite, std::string(kDays[t.tm_wday % 7]) + " " + clock_text(t, false));
      } else {
        put(f, 0, 46, w, BoardFont::S8, kDim, "Waiting for");
        put(f, 0, 54, w, BoardFont::S8, kDim, "a new time");
      }
      break;
    }
    default:
      break;
  }
  // The countdown's line leads every ticker
  f.ticker = about(l);
}

}  // namespace launch
