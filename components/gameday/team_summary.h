// The idle display's favorite teams summary; pure, for host tests.
#pragma once

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "apps.h"
#include "espn_parse.h"
#include "idle.h"
#include "offseason.h"

namespace espn {

// What the idle display shows now.
struct IdlePick {
  Display app{Display::GAMEDAY};
  int team{-1};                // index into the shown teams, -1 none
  IdleView view{IdleView::APP};  // CLOCK, SCORES or LOGO for those turns
  int cycle{0};                // Rotating's full cycle now, seconds
};

// Rotating's page up and since when.
struct RotTurn {
  int8_t bit{-1};  // kRot* bit index, -1 none yet
  int64_t start{0};
  int32_t len{0};  // fixed when the turn starts
};

// Turn order, as kRot* bit indexes.
constexpr uint8_t kRotOrder[kRotBits] = {0, 1, 7, 2, 8, 6, 3, 4, 5};

// Rotating: each page its secs[bit] (turn_s if none), each team team_s.
// A page with nothing to show is skipped at its turn.
// tiles: Home Assistant's tiles have one set.
// launches: a launch to show. calendar: today's events sent.
inline IdlePick idle_pick(uint8_t show, uint16_t mask, bool home, bool sky_empty, int64_t now, int turn_s, int teams,
                          int team_s, uint16_t pages = kRotDefault, bool tiles = false, bool launches = false,
                          bool calendar = false, RotTurn *turn = nullptr, const int *secs = nullptr) {
  IdlePick p;
  if (!idle_shows_app(show))
    return p;
  if (show == (uint8_t) IdleShow::TILES) {
    if (tiles)
      p.view = IdleView::TILES;
    return p;
  }
  if (show == (uint8_t) IdleShow::CALENDAR) {
    if (calendar)
      p.view = IdleView::CALENDAR;
    return p;
  }
  if (turn_s < 1)
    turn_s = 1;
  if (team_s < 1)
    team_s = 1;
  const int64_t t = now > 0 ? now : 0;
  if (show == (uint8_t) IdleShow::TEAMS) {
    if (teams > 0)
      p.team = (int) ((t / team_s) % teams);
    return p;
  }
  if (show != (uint8_t) IdleShow::ROTATE) {
    p.app = idle_app_pick(show, mask, home, sky_empty, (uint32_t) (t / turn_s));
    return p;
  }
  if (!(pages & kRotTeams) || teams < 0)
    teams = 0;
  if (!tiles)
    pages = (uint16_t) (pages & ~kRotTiles);
  if (!calendar)
    pages = (uint16_t) (pages & ~kRotCalendar);
  const bool weather = home && display_has(mask, (int) Display::WEATHER);
  const bool flights = home && !sky_empty && display_has(mask, (int) Display::FLIGHTS);
  if (!weather)
    pages = (uint16_t) (pages & ~kRotWeather);
  if (!flights)
    pages = (uint16_t) (pages & ~kRotFlights);
  if (!launches || !display_has(mask, (int) Display::LAUNCHES))
    pages = (uint16_t) (pages & ~kRotLaunches);
  if (teams == 0)
    pages = (uint16_t) (pages & ~kRotTeams);
  int len[kRotBits];
  for (int b = 0; b < kRotBits; b++) {
    len[b] = secs != nullptr && secs[b] > 0 ? secs[b] : turn_s;
    if (pages & (1u << b))
      p.cycle += b == 2 ? teams * team_s : len[b];
  }
  len[2] = teams * team_s;
  RotTurn fresh;
  RotTurn &r = turn != nullptr ? *turn : fresh;
  const bool keep = r.bit >= 0 && (pages & (1u << r.bit)) && t >= r.start && t - r.start < r.len;
  if (!keep) {
    int at = -1;
    for (int i = 0; i < kRotBits; i++)
      if (kRotOrder[i] == r.bit)
        at = i;
    r.bit = -1;
    for (int k = 1; k <= kRotBits; k++) {
      const int b = kRotOrder[(at + k + kRotBits) % kRotBits];
      if (pages & (1u << b)) {
        r.bit = (int8_t) b;
        r.start = t;
        r.len = len[b];
        break;
      }
    }
  }
  switch (r.bit) {
    case 0:
      p.app = Display::WEATHER;
      break;
    case 1:
      p.app = Display::FLIGHTS;
      break;
    case 7:
      p.app = Display::LAUNCHES;
      break;
    case 2: {
      const int i = (int) ((t - r.start) / team_s);
      p.team = i < teams ? i : teams - 1;
      break;
    }
    case 8:
      p.view = IdleView::CALENDAR;
      break;
    case 6:
      p.view = IdleView::TILES;
      break;
    case 3:
      p.view = IdleView::CLOCK;
      break;
    case 4:
      p.view = IdleView::SCORES;
      break;
    case 5:
      p.view = IdleView::LOGO;
      break;
    default:
      break;
  }
  return p;
}

// One favorite's page.
struct TeamCard {
  uint8_t league{0};
  uint32_t espn_id{0};
  std::string abbr;
  std::string record;
  std::string place;  // "2nd Metro", place_short's
  uint32_t color{0xFFFFFF};
  LastResult last;
  bool live{false};  // its game is on now
  int64_t kickoff{0};
  bool tbd{false};
  std::string next_opp;
  bool next_home{false};
  bool next_side{false};  // home or away known
};

// One club in two soccer leagues shares a page.
inline bool same_club(uint8_t a_league, uint32_t a_id, uint8_t b_league, uint32_t b_id) {
  return a_league != b_league && a_id == b_id && a_id != 0 &&
         league_sport((League) a_league) == Sport::SOCCER && league_sport((League) b_league) == Sport::SOCCER;
}

// The page's own league over the Champions League.
inline bool club_page_first(uint8_t league, uint8_t other) {
  return league != (uint8_t) League::UCL || other == (uint8_t) League::UCL;
}

// The other league's card: sooner next game, newer final.
inline void merge_card(TeamCard &c, const TeamCard &o) {
  if (o.last.valid && (!c.last.valid || o.last.epoch > c.last.epoch))
    c.last = o.last;
  const bool o_next = o.live || o.kickoff > 0;
  if (!c.live && o_next && (o.live || c.kickoff <= 0 || o.kickoff < c.kickoff)) {
    c.live = o.live;
    c.kickoff = o.kickoff;
    c.tbd = o.tbd;
    c.next_opp = o.next_opp;
    c.next_home = o.next_home;
    c.next_side = o.next_side;
  }
  if (c.place.empty())
    c.place = o.place;
  if (c.record.empty())
    c.record = o.record;
}

// A finished game as a last result.
inline bool last_of(const GameSnapshot &g, LastResult &out) {
  if (!g.valid || g.state != GameState::POST || !g.completed || g.opp_abbr.empty())
    return false;
  out = LastResult{};
  out.valid = true;
  out.epoch = g.kickoff_epoch;
  out.event_id = g.event_id;
  out.opp_abbr = g.opp_abbr;
  out.home = g.team_home;
  out.us = g.team_score;
  out.them = g.opp_score;
  out.result = out.us > out.them ? 'W' : out.us < out.them ? 'L' : 'D';
  return true;
}

// The newest of a day's finals with us in it.
inline bool last_from_finals(const std::vector<Final> &finals, uint32_t us, LastResult &out) {
  bool found = false;
  for (const Final &f : finals) {
    const bool home = f.home_id == us;
    if ((!home && f.away_id != us) || (found && f.kickoff_epoch <= out.epoch))
      continue;
    LastResult r;
    r.valid = true;
    r.epoch = f.kickoff_epoch;
    r.home = home;
    r.us = home ? f.home_score : f.away_score;
    r.them = home ? f.away_score : f.home_score;
    r.opp_abbr = home ? f.away_abbr : f.home_abbr;
    r.result = r.us > r.them ? 'W' : r.us < r.them ? 'L' : 'D';
    out = std::move(r);
    found = true;
  }
  return found;
}

// Days a scoreboard search looks back.
constexpr int kLastDays = 7;

// "2nd Metro" as two lines; "" for none.
inline void summary_place(const std::string &place, std::string &rank, std::string &group) {
  const size_t sp = place.find(' ');
  rank = place.substr(0, sp);
  group = sp == std::string::npos ? std::string() : place.substr(sp + 1);
}

// A next game still to come, inside the season.
inline bool team_card_due(bool has_next, GameState state, int64_t kickoff, int64_t now, int64_t horizon_s) {
  if (!has_next || state == GameState::POST || state == GameState::NOT_FOUND)
    return false;
  if (state == GameState::IN)
    return true;
  return !off_season(state, kickoff, now, horizon_s);
}

// "1PM", "7:30P"
inline std::string summary_time(const struct tm &t) {
  int h = t.tm_hour % 12;
  if (h == 0)
    h = 12;
  const char *ap = t.tm_hour < 12 ? "A" : "P";
  char buf[12];
  if (t.tm_min == 0)
    snprintf(buf, sizeof buf, "%d%sM", h, ap);
  else
    snprintf(buf, sizeof buf, "%d:%02d%s", h, t.tm_min, ap);
  return buf;
}

// "Su 1PM" within the week, else "Dec 14".
inline std::string summary_when(const struct tm &kick, const struct tm &now, bool tbd) {
  static const char *const kDays[] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};
  static const char *const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  struct tm a = kick, b = now;
  a.tm_hour = b.tm_hour = 12;
  a.tm_min = b.tm_min = a.tm_sec = b.tm_sec = 0;
  a.tm_isdst = b.tm_isdst = -1;
  const double days = difftime(mktime(&a), mktime(&b)) / 86400.0;
  if (days < -0.5 || days > 6.5 || kick.tm_wday < 0 || kick.tm_wday > 6) {
    if (kick.tm_mon < 0 || kick.tm_mon > 11)
      return "";
    return std::string(kMonths[kick.tm_mon]) + " " + std::to_string(kick.tm_mday);
  }
  return std::string(kDays[kick.tm_wday]) + " " + (tbd ? std::string("TBD") : summary_time(kick));
}

// "W 31-24", or "L108-112" when tight.
inline std::string summary_score(const LastResult &r, size_t fit) {
  const std::string score = std::to_string(r.us) + "-" + std::to_string(r.them);
  std::string s = std::string(1, r.result) + " " + score;
  if (s.size() > fit)
    s = std::string(1, r.result) + score;
  return s;
}

inline std::string summary_opp(bool home, const std::string &opp) { return (home ? "vs " : "@ ") + opp; }

// Team color at a tenth, for the logo's backdrop.
inline uint32_t summary_tint(uint32_t c) {
  const uint32_t r = ((c >> 16) & 0xFF) * 12 / 100, g = ((c >> 8) & 0xFF) * 12 / 100, b = (c & 0xFF) * 12 / 100;
  return r << 16 | g << 8 | b;
}

constexpr uint32_t kSummaryDim = 0x828282;
constexpr uint32_t kSummaryWin = 0x28DC3C;
constexpr uint32_t kSummaryLoss = 0xF03228;
constexpr uint32_t kSummaryDraw = 0xFAC800;

// Logo top left, then last result and next game.
// when: summary_when's text, or "" with none.
inline void team_summary_frame(const TeamCard &c, const std::string &when, int w, int h, AppFrame &f,
                               AppIconUrl logo) {
  using esphome::gameday::BoardFont;
  const int16_t x0 = (int16_t) (w > 64 ? (w - 64) / 2 : 0);
  const int16_t y0 = (int16_t) (h > 64 ? (h - 64) / 2 : 0);
  auto text = [&f, x0, y0](int x, int y, int tw, uint32_t color, const std::string &s, BoardFont font = BoardFont::S8,
                           AppAlign al = AppAlign::LEFT) {
    AppText t;
    t.x = (int16_t) (x0 + x);
    t.y = (int16_t) (y0 + y);
    t.w = (int16_t) tw;
    t.font = font;
    t.align = al;
    t.color = color;
    t.text = s;
    f.texts.push_back(t);
    return (int8_t) (f.texts.size() - 1);
  };
  f.bar.x = x0;
  f.bar.y = y0;
  f.bar.w = 64;
  f.bar.h = 32;
  f.bar.color = summary_tint(c.color);
  // Abbreviation stands in for the logo.
  const int8_t alt = text(0, 10, 32, c.color, c.abbr, BoardFont::S12, AppAlign::CENTER);
  if (logo != nullptr) {
    AppIcon ic;
    ic.x = x0;
    ic.y = y0;
    ic.px = 0;  // the game logo, shared
    snprintf(ic.key, sizeof ic.key, "%u:%u", (unsigned) c.league, (unsigned) c.espn_id);
    ic.url = logo;
    ic.alt = alt;
    f.icons.push_back(ic);
  }
  text(34, 1, 30, c.color, c.abbr);
  text(34, 9, 30, kSummaryDim, c.record);
  // League or division place
  std::string rank, group;
  summary_place(c.place, rank, group);
  if (!rank.empty())
    text(34, 17, 30, 0xFFFFFF, rank);
  if (!group.empty())
    text(34, 25, 30, kSummaryDim, group);
  constexpr int kCol = 23, kColW = 64 - kCol;
  const size_t fit = (size_t) (kColW / 5);
  text(0, 32, 22, kSummaryDim, "LAST");
  if (c.last.valid) {
    const uint32_t rc = c.last.result == 'W' ? kSummaryWin : c.last.result == 'L' ? kSummaryLoss : kSummaryDraw;
    const std::string s = summary_score(c.last, fit);
    text(kCol, 32, 5, rc, s.substr(0, 1));
    text(kCol + 5, 32, kColW - 5, 0xFFFFFF, s.substr(1));
    text(kCol, 40, kColW, kSummaryDim, summary_opp(c.last.home, c.last.opp_abbr));
  } else {
    text(kCol, 32, kColW, kSummaryDim, "--");
  }
  text(0, 48, 22, kSummaryDim, "NEXT");
  text(kCol, 48, kColW, kSummaryDraw, c.live ? std::string("LIVE") : when);
  if (!c.next_opp.empty())
    text(kCol, 56, kColW, 0xFFFFFF, c.next_side ? summary_opp(c.next_home, c.next_opp) : c.next_opp);
}

}  // namespace espn
