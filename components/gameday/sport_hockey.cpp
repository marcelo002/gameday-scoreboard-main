// Hockey's ticker and clock row; no ESPHome includes.
// Power plays from NHL.com; ESPN has none.
#include <algorithm>
#include <cstdio>
#include <cstring>

#include "espn_parse.h"

namespace espn {

using detail::add_last_play;
using detail::add_odds;
using detail::add_part;
using detail::records_line;

namespace detail {

void fill_hockey_filter(JsonObject ev) {
  ev["season"]["type"] = true;
  ev["competitions"][0]["series"]["summary"] = true;
}

void hockey_from_event(JsonObjectConst ev, GameSnapshot &s) {
  s.nhl.playoffs = (ev["season"]["type"] | 0) == 3;
  s.nhl.series = str_or_empty(ev["competitions"][0]["series"]["summary"]);
}

void fill_nhl_score_filter(JsonDocument &f) {
  JsonObject g = f["games"].add<JsonObject>();
  g["awayTeam"]["abbrev"] = true;
  g["homeTeam"]["abbrev"] = true;
  JsonObject sit = g["situation"].to<JsonObject>();
  sit["awayTeam"]["abbrev"] = true;
  sit["awayTeam"]["situationDescriptions"] = true;
  sit["homeTeam"]["abbrev"] = true;
  sit["homeTeam"]["situationDescriptions"] = true;
  sit["secondsRemaining"] = true;
}

static bool has_pp(JsonObjectConst side) {
  for (JsonVariantConst d : side["situationDescriptions"].as<JsonArrayConst>())
    if (d.is<const char *>() && strcmp(d.as<const char *>(), "PP") == 0)
      return true;
  return false;
}

bool nhl_pp_from_doc(JsonObjectConst root, GameSnapshot &s) {
  s.nhl.pp_side = 0;
  s.nhl.pp_secs = -1;
  for (JsonObjectConst g : root["games"].as<JsonArrayConst>()) {
    const std::string away = str_or_empty(g["awayTeam"]["abbrev"]), home = str_or_empty(g["homeTeam"]["abbrev"]);
    const bool ours_away = nhl_abbr_match(s.team_abbr, away) && nhl_abbr_match(s.opp_abbr, home);
    if (!ours_away && !(nhl_abbr_match(s.team_abbr, home) && nhl_abbr_match(s.opp_abbr, away)))
      continue;
    JsonObjectConst sit = g["situation"];
    const int secs = sit["secondsRemaining"] | -1;
    const bool away_pp = has_pp(sit["awayTeam"]), home_pp = has_pp(sit["homeTeam"]);
    // One side only, with time left
    if (away_pp == home_pp || secs <= 0)
      return true;
    s.nhl.pp_side = away_pp == ours_away ? 1 : 2;
    s.nhl.pp_secs = secs;
    return true;
  }
  return false;
}

}  // namespace detail

bool nhl_abbr_match(const std::string &espn, const std::string &nhl) {
  if (espn.empty() || nhl.empty())
    return false;
  const size_t n = std::min(espn.size(), nhl.size());
  return espn.compare(0, n, nhl, 0, n) == 0;
}

std::string nhl_score_url(int64_t kickoff_epoch) {
  int y, m, d;
  detail::civil_from_epoch(kickoff_epoch - 5 * 3600, y, m, d);
  char buf[48];
  snprintf(buf, sizeof(buf), "https://api-web.nhle.com/v1/score/%04d-%02d-%02d", y, m, d);
  return buf;
}

std::string hockey_power_play(const GameSnapshot &s) {
  const Hockey &h = s.nhl;
  if (s.state != GameState::IN || h.pp_side == 0 || h.pp_secs <= 0)
    return "";
  char buf[32];
  snprintf(buf, sizeof(buf), " PP %d:%02d", h.pp_secs / 60, h.pp_secs % 60);
  return (h.pp_side == 1 ? s.team_abbr : s.opp_abbr) + buf;
}

static bool shootout(const GameSnapshot &s) { return s.period >= 5 && !s.nhl.playoffs; }

// Between periods ESPN's shortDetail reads "End of 1st" (status END_PERIOD)
static bool intermission(const GameSnapshot &s) {
  return s.state == GameState::IN && s.short_detail.rfind("End of", 0) == 0 && !clock_running(s);
}

static std::string period_name(const GameSnapshot &s) {
  switch (s.period) {
    case 1:
      return "1st";
    case 2:
      return "2nd";
    case 3:
      return "3rd";
    case 4:
      return "OT";
    default:
      if (s.period < 1)
        return "";
      return shootout(s) ? "SO" : std::to_string(s.period - 3) + "OT";  // playoffs: 2OT, 3OT
  }
}

// "12:34 2nd", "3:10 OT", "SO", or ESPN's own words between periods ("End of 1st")
std::string hockey_clock_text(const GameSnapshot &s) {
  if (s.state == GameState::IN && shootout(s))
    return "SO";
  bool has_clock = s.display_clock.find(':') != std::string::npos && s.period > 0;
  // ESPN's shortDetail lags the clock by a poll or two.
  bool special = s.short_detail.find(':') == std::string::npos && !clock_running(s);
  if (!has_clock || special) {
    std::string t = s.short_detail;
    size_t dash = t.find(" - ");
    if (dash != std::string::npos)
      t.replace(dash, 3, " ");
    return t;
  }
  return s.display_clock + " " + period_name(s);
}

std::string hockey_status_text(const GameSnapshot &s, const TickerOptions &o, const std::string &kickoff_local) {
  const Hockey &h = s.nhl;
  // The series line replaces the W-L-OTL records in the playoffs
  const std::string standing = h.series.empty() ? records_line(s, o.team_standing) : h.series;
  std::string out;
  switch (s.state) {
    case GameState::NOT_FOUND:
      return "No upcoming game";
    case GameState::PRE:
      add_part(out, kickoff_local.empty() ? s.short_detail : kickoff_local);
      add_part(out, h.series);
      add_odds(out, s, o);
      add_part(out, s.venue);
      return out;
    case GameState::POST:
      // Postponed, Canceled or Suspended: ESPN's post state without a result.
      if (!s.completed && !s.short_detail.empty())
        return s.short_detail;
      // "Final/OT", "Final/SO", "Final/2OT"
      out = s.short_detail.rfind("Final", 0) == 0 ? s.short_detail : "Final";
      add_part(out, standing);
      return out;
    case GameState::IN:
      break;
  }
  if (intermission(s)) {
    // The clock row already says which period ended
    out = standing;
    return out.empty() ? s.short_detail : out;
  }
  if (o.clock)
    add_part(out, s.short_detail);
  if (o.power_play)
    add_part(out, hockey_power_play(s));
  if (o.last_play) {
    std::string play = s.last_play;
    // A fresh goal can arrive before its scorer: ", assists: N. Pionk (1)"
    if (play.rfind(", ", 0) == 0)
      play.erase(0, 2);
    add_last_play(out, play);
  }
  detail::add_live_extras(out, s, o, h.series);
  if (out.empty())
    out = s.short_detail.empty() ? "In Progress" : s.short_detail;
  return out;
}

}  // namespace espn
