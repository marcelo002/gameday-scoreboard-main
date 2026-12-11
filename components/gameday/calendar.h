// Today's calendar events from Home Assistant; pure.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "apps.h"

namespace espn {

constexpr size_t kCalEvents = 24;
constexpr size_t kCalTitleMax = 48;
constexpr size_t kCalTextMax = 2048;
// Seconds each page stays up.
constexpr int kCalPageSeconds = 8;
constexpr int kCalPagesMax = 4;
// All-day lines before "+N all-day".
constexpr int kCalAllDayLines = 3;
constexpr uint32_t kCalColor = 0x28D2E6;

// start -1: all day.
struct CalEvent {
  int16_t start{-1}, end{-1};  // minutes past midnight
  uint32_t color{kCalColor};
  std::string title;
};

struct Agenda {
  std::vector<CalEvent> events;  // all-day first, then by start
  std::string next_when, next_title;  // after today
  int32_t day{0};  // the local date sent, yyyymmdd; 0 none
};

// Lines of "color|start|end|title"; "" start is all day.
// next: "when|title" for the next event after today.
Agenda cal_parse(const std::string &events, const std::string &next, int32_t day);

// Still to show at minute: all-day, or not yet ended.
std::vector<const CalEvent *> cal_left(const Agenda &a, int minute);

// "3:30-5:00P", "11:55A-2:25P", "NOW to 5:00P".
std::string cal_when(const CalEvent &e, int minute, size_t chars);

// One page's lines.
struct CalPage {
  std::vector<const CalEvent *> allday, timed;
  int more_allday{0};  // past kCalAllDayLines
  int more{0};          // timed events past the last page
  const CalEvent *next{nullptr};  // the first of those
};
// At least one page; empty with nothing left today.
std::vector<CalPage> cal_pages(const Agenda &a, int minute, int h);

// page wraps; date like "THU DEC 10".
void cal_frame(const Agenda &a, int minute, int page, const std::string &date, int w, int h, AppFrame &f);

}  // namespace espn
