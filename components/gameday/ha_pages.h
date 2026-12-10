// Home Assistant's messages, timers and tiles; pure.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "apps.h"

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

 private:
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

void ha_message_frame(const HaMessage &m, int w, int h, AppFrame &f);
void ha_timer_frame(const std::vector<HaTimer> &timers, int64_t now, int w, int h, AppFrame &f);
// false with no tile set.
bool ha_tiles_frame(const HaTile *tiles, int w, int h, AppFrame &f);

}  // namespace espn
