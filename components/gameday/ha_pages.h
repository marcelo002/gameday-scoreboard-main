// Home Assistant's messages, timers and tiles; pure.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "apps.h"
#include "panel_text.h"

namespace espn {

// The icons a message can carry (ha_pages.cpp).
enum class HaIcon : uint8_t { NONE = 0, BELL, DOOR, WASHER, CAR, WARNING, CHECK, INFO, TIMER, MAIL, TRASH, HOME };
constexpr int kHaIconCount = 12;
// By name, like "bell"; NONE for others.
HaIcon ha_icon(const std::string &name);
const char *ha_icon_name(HaIcon i);
// A 16-square icon; ink 1 is color.
AppArt ha_icon_art(HaIcon i, int x, int y, uint32_t color);

// "red" or "#FF2020"; dflt for anything else.
uint32_t ha_color(const std::string &s, uint32_t dflt);

constexpr size_t kHaQueue = 4;
constexpr size_t kHaTextMax = 64;
constexpr int kHaSecondsDefault = 10;
constexpr int kHaSecondsMax = 600;
// In the ticker: time for a pass.
constexpr int kHaTickerSeconds = 30;
constexpr size_t kHaTimers = 2;
constexpr size_t kHaNameMax = 12;
constexpr int64_t kHaDoneSeconds = 30;
constexpr int kHaTiles = 4;
constexpr size_t kHaTileMax = 12;

struct HaMessage {
  std::string text;
  uint32_t color{0xFFFFFF};
  HaIcon icon{HaIcon::NONE};
  uint16_t seconds{kHaSecondsDefault};
};

// Running, paused, or done since done_at.
struct HaTimer {
  std::string name;
  int64_t ends{0};   // running: its end
  int32_t left{0};   // paused: seconds left
  bool paused{false};
  int64_t done_at{0};  // 0 until it ends
};

struct HaTile {
  std::string label, value;
  uint32_t color{0xFFFFFF};
  bool set{false};
};

// Stays in the ticker until cleared.
struct HaAlert {
  std::string name;  // Home Assistant's key, like "package"
  std::string text;
  uint32_t color{0xFFFFFF};
  uint8_t icon{0};  // 0 none, else kHaAlertIcons index + 1
  bool night{false};  // shows, and lights the panel, at night
};
constexpr size_t kHaAlerts = 4;
constexpr size_t kHaAlertNameMax = 24;
constexpr size_t kHaAlertTextMax = 32;
// Ticker glyphs from U+E000 (fonts/panel-icons-*.bdf)
constexpr uint32_t kHaGlyphBase = 0xE000;
constexpr const char *kHaAlertIcons[] = {"package", "washer", "garage", "battery", "ac",    "door",
                                         "bell",    "warning", "trash", "mail",    "car",   "home",
                                         "check",   "info",    "timer", "water"};
constexpr size_t kHaAlertIconCount = sizeof(kHaAlertIcons) / sizeof(kHaAlertIcons[0]);
// By name; 0 for none or unknown.
uint8_t ha_alert_icon(const std::string &name);
// The icon's glyph as UTF-8; "" for 0.
std::string ha_alert_glyph(uint8_t icon);

// What covers the panel now.
enum class HaCover : uint8_t { NONE = 0, MESSAGE, TIMER };

class HaPages {
 public:
  // Same text again replaces it; a fifth drops the oldest.
  void message(HaMessage m);
  void clear_messages() {
    this->queue_.clear();
    this->shown_ms_ = 0;
  }
  const HaMessage *front() const { return this->queue_.empty() ? nullptr : &this->queue_.front(); }
  size_t waiting() const { return this->queue_.size(); }
  // Showing now: true when its time ran out.
  bool message_tick(uint32_t ms, bool showing, bool ticker);

  // seconds <= 0: it just ended.
  void set_timer(const std::string &name, int32_t seconds, bool paused, int64_t now);
  // "" clears them all.
  void clear_timer(const std::string &name);
  // Ends and drops timers; true on a change.
  bool timer_tick(int64_t now);
  const std::vector<HaTimer> &timers() const { return this->timers_; }

  // slot 1 to 4.
  bool set_tile(int slot, HaTile t);
  bool clear_tile(int slot);
  int tile_count() const;
  const HaTile *tiles() const { return this->tiles_; }

  // Same name updates it; a fifth drops the oldest.
  bool set_alert(HaAlert a);
  // "" clears them all; true on a change.
  bool clear_alert(const std::string &name);
  const std::vector<HaAlert> &alerts() const { return this->alerts_; }

 private:
  std::vector<HaAlert> alerts_;
  std::vector<HaMessage> queue_;
  uint32_t shown_ms_{0};
  std::vector<HaTimer> timers_;
  HaTile tiles_[kHaTiles];
};

// The cover, if any, when nothing else holds the panel.
inline HaCover ha_cover(const HaPages &p) {
  if (p.front() != nullptr)
    return HaCover::MESSAGE;
  return p.timers().empty() ? HaCover::NONE : HaCover::TIMER;
}

// "4:05", or "1:02:03" past an hour.
std::string ha_clock(int64_t seconds);
// Seconds left; 0 once done.
int64_t ha_left(const HaTimer &t, int64_t now);
// Word wrapped; long words cut.
std::vector<std::string> ha_wrap(const std::string &text, size_t chars);
// The ticker's line for a busy board.
std::string ha_ticker_text(const HaPages &p, int64_t now, uint32_t &color);

// The dot: a gap, 3 square, a free column.
constexpr int kAlertDotPx = 3, kAlertDotGap = 1, kAlertDotRoom = 5;
// Its rows centered in the ticker's.
inline int alert_dot_dy(int rows) { return (rows - kAlertDotPx) / 2; }

// The newest alert to show now; nullptr for none.
const HaAlert *ha_alert_top(const std::vector<HaAlert> &alerts, bool night);
// Alerts for the ticker, newest first, each its color.
std::string ha_alert_lead(const std::vector<HaAlert> &alerts, std::vector<esphome::gameday::TickerSpan> &spans,
                          bool night = false);
// Words in the ticker: not while play runs.
inline bool ha_alert_words(bool shown, const std::string &game_state, const std::string &status_name) {
  return shown && !(game_state == "IN" && status_name == "STATUS_IN_PROGRESS");
}

// A page's own words on the ticker's rows
inline bool ha_ticker_row_busy(const std::vector<AppText> &texts, int h) {
  for (const AppText &t : texts)
    if (!t.text.empty() && t.y + esphome::gameday::font_rows(t.font) > h - 8)
      return true;
  return false;
}

void ha_message_frame(const HaMessage &m, int w, int h, AppFrame &f);
void ha_timer_frame(const std::vector<HaTimer> &timers, int64_t now, int w, int h, AppFrame &f);
// false with no tile set.
bool ha_tiles_frame(const HaTile *tiles, int w, int h, AppFrame &f);

}  // namespace espn
