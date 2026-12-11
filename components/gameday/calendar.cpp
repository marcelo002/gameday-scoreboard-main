// Today's calendar page (calendar.h).
#include "calendar.h"

#include <algorithm>
#include <cstdio>

#include "board_layout.h"
#include "ha_pages.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("Os")
#endif

namespace espn {

using esphome::gameday::BoardFont;
using esphome::gameday::font_px;

namespace {

constexpr uint32_t kWhite = 0xFFFFFF, kDim = 0x9A9A9A, kYellow = 0xFAD200, kGreen = 0x28DC3C;
constexpr uint32_t kRule = 0x282828, kDot = 0x3C3C3C;
// Page geometry: rows
constexpr int kTop = 9, kLine = 8, kAllDayPitch = 9, kRuleRows = 2, kTimedRows = 16, kTimedPitch = 18;

// 2x2 and 3x3, all ink 1.
const uint8_t kDotBits[1] = {0x55};
const uint8_t kSquareBits[3] = {0x55, 0x55, 0x01};

// Below this the ticker's rows.
int bottom(int h) { return h - esphome::gameday::guard_rows(false); }

std::string trim(const std::string &s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r'))
    a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r'))
    b--;
  return s.substr(a, b - a);
}

// UTF-8 safe, at most n bytes.
std::string head(const std::string &s, size_t n) {
  if (s.size() <= n)
    return s;
  while (n > 0 && (((unsigned char) s[n]) & 0xC0) == 0x80)
    n--;
  return s.substr(0, n);
}

size_t glyphs(const std::string &s) {
  size_t n = 0;
  for (char c : s)
    if ((((unsigned char) c) & 0xC0) != 0x80)
      n++;
  return n;
}

// "15:30" to 930; -1 for anything else.
int minute_of(const std::string &s) {
  const std::string t = trim(s);
  const size_t c = t.find(':');
  if (c == std::string::npos || c == 0 || c > 2 || t.size() != c + 3)
    return -1;
  int h = 0, m = 0;
  for (size_t i = 0; i < t.size(); i++) {
    if (i == c)
      continue;
    if (t[i] < '0' || t[i] > '9')
      return -1;
    if (i < c)
      h = h * 10 + (t[i] - '0');
    else
      m = m * 10 + (t[i] - '0');
  }
  if (m > 59 || h > 24 || (h == 24 && m != 0))
    return -1;
  return h * 60 + m;
}

std::vector<std::string> split(const std::string &s, char sep, size_t most) {
  std::vector<std::string> out;
  size_t at = 0;
  while (out.size() + 1 < most) {
    const size_t p = s.find(sep, at);
    if (p == std::string::npos)
      break;
    out.push_back(s.substr(at, p - at));
    at = p + 1;
  }
  out.push_back(s.substr(at));
  return out;
}

// "3:30", with "A" or "P" if marked.
std::string hm(int minute, bool mark) {
  const int m = minute % 1440;
  int h = (m / 60) % 12;
  if (h == 0)
    h = 12;
  char buf[12];
  snprintf(buf, sizeof buf, "%d:%02d%s", h, m % 60, mark ? (m < 720 ? "A" : "P") : "");
  return buf;
}

void put(AppFrame &f, int x, int y, int w, uint32_t color, const std::string &s, BoardFont font = BoardFont::S8,
         AppAlign al = AppAlign::LEFT, bool scroll = false) {
  AppText t;
  t.x = (int16_t) x;
  t.y = (int16_t) y;
  t.w = (int16_t) w;
  t.font = font;
  t.align = al;
  t.color = color;
  t.text = s;
  t.scroll = scroll;
  f.texts.push_back(std::move(t));
}

void art(AppFrame &f, int x, int y, int side, const uint8_t *bits, uint32_t color) {
  AppArt a;
  a.x = (int16_t) x;
  a.y = (int16_t) y;
  a.w = a.h = (uint8_t) side;
  a.bits = bits;
  a.ink[0] = color;
  f.art.push_back(a);
}

void rule(AppFrame &f, int y, int w) {
  f.line.pts = {AppPoint{0, (int16_t) y}, AppPoint{(int16_t) (w - 1), (int16_t) y}};
  f.line.color = kRule;
}

// Long names scroll in place.
void title(AppFrame &f, int x, int y, int w, const std::string &s) {
  put(f, x, y, w, kWhite, s, BoardFont::S8, AppAlign::LEFT, (int) glyphs(s) * font_px(BoardFont::S8) > w);
}

}  // namespace

Agenda cal_parse(const std::string &events, const std::string &next, int32_t day) {
  Agenda a;
  a.day = day;
  const std::string text = head(events, kCalTextMax);
  for (const std::string &raw : split(text, '\n', kCalEvents * 4)) {
    const std::string line = trim(raw);
    if (line.empty())
      continue;
    const std::vector<std::string> p = split(line, '|', 4);
    CalEvent e;
    if (p.size() == 4) {
      e.color = ha_color(trim(p[0]), kCalColor);
      e.start = (int16_t) minute_of(p[1]);
      e.end = (int16_t) minute_of(p[2]);
      e.title = head(trim(p[3]), kCalTitleMax);
    } else {
      // A bare line: all day
      e.title = head(line, kCalTitleMax);
    }
    if (e.title.empty())
      continue;
    if (e.start < 0)
      e.end = -1;
    else if (e.end < e.start)
      e.end = e.start;
    a.events.push_back(std::move(e));
    if (a.events.size() >= kCalEvents)
      break;
  }
  // All-day first, then by start.
  std::stable_sort(a.events.begin(), a.events.end(),
                   [](const CalEvent &x, const CalEvent &y) { return x.start < y.start; });
  const std::vector<std::string> n = split(trim(next), '|', 2);
  if (n.size() == 2) {
    a.next_when = head(trim(n[0]), kCalTitleMax);
    a.next_title = head(trim(n[1]), kCalTitleMax);
  } else {
    a.next_title = head(trim(next), kCalTitleMax);
  }
  return a;
}

std::vector<const CalEvent *> cal_left(const Agenda &a, int minute) {
  std::vector<const CalEvent *> out;
  for (const CalEvent &e : a.events)
    if (e.start < 0 || e.end > minute || (e.end == e.start && e.start >= minute))
      out.push_back(&e);
  return out;
}

std::string cal_when(const CalEvent &e, int minute, size_t chars) {
  if (e.start < 0)
    return "";
  std::string s;
  if (e.start <= minute && minute < e.end) {
    s = "NOW to " + hm(e.end, true);
    if (s.size() > chars)
      s = "NOW-" + hm(e.end, true);
    return s;
  }
  if (e.end <= e.start)
    return hm(e.start, true);
  const bool same = (e.start < 720) == (e.end < 720);
  s = hm(e.start, !same) + "-" + hm(e.end, true);
  if (s.size() > chars)
    s = hm(e.start, true);
  return s;
}

std::vector<CalPage> cal_pages(const Agenda &a, int minute, int h) {
  std::vector<CalPage> pages;
  std::vector<const CalEvent *> allday, timed;
  for (const CalEvent *e : cal_left(a, minute))
    (e->start < 0 ? allday : timed).push_back(e);
  if (allday.empty() && timed.empty())
    return pages;
  const int end = bottom(h);
  CalPage first;
  if ((int) allday.size() <= kCalAllDayLines) {
    first.allday = allday;
  } else {
    first.allday.assign(allday.begin(), allday.begin() + (kCalAllDayLines - 1));
    first.more_allday = (int) allday.size() - (kCalAllDayLines - 1);
  }
  const int lines = (int) first.allday.size() + (first.more_allday > 0 ? 1 : 0);
  size_t i = 0;
  int y = kTop + lines * kAllDayPitch + (lines > 0 && !timed.empty() ? kRuleRows : 0);
  for (; i < timed.size() && y + kTimedRows <= end; i++, y += kTimedPitch)
    first.timed.push_back(timed[i]);
  pages.push_back(std::move(first));
  while (i < timed.size() && (int) pages.size() < kCalPagesMax) {
    CalPage p;
    for (y = kTop; i < timed.size() && y + kTimedRows <= end; i++, y += kTimedPitch)
      p.timed.push_back(timed[i]);
    if (p.timed.empty())
      break;  // too short for one
    pages.push_back(std::move(p));
  }
  if (i < timed.size()) {
    CalPage &last = pages.back();
    // The last slot counts the rest
    if (!last.timed.empty()) {
      last.timed.pop_back();
      i--;
    }
    last.more = (int) (timed.size() - i);
    last.next = timed[i];
  }
  return pages;
}

void cal_frame(const Agenda &a, int minute, int page, const std::string &date, int w, int h, AppFrame &f) {
  const int px = font_px(BoardFont::S8);
  const size_t chars = (size_t) (w / px);
  put(f, 0, 0, w, kYellow, date);
  const std::vector<CalPage> pages = cal_pages(a, minute, h);
  if (pages.empty()) {
    // Nothing left today
    const bool none = a.events.empty();
    put(f, 0, 10, w, kDim, none ? "Nothing" : "All done", BoardFont::S12, AppAlign::CENTER);
    put(f, 0, 22, w, kDim, none ? "today" : "for today", BoardFont::S12, AppAlign::CENTER);
    if (!a.next_title.empty() || !a.next_when.empty()) {
      rule(f, 36, w);
      put(f, 0, 38, w, kCalColor, a.next_when.empty() ? std::string("Next") : a.next_when);
      title(f, 0, 46, w, a.next_title);
    }
    return;
  }
  const int n = (int) pages.size();
  const int at = ((page % n) + n) % n;
  const CalPage &p = pages[(size_t) at];
  if (n > 1)
    for (int i = 0; i < n; i++)
      art(f, w - 2 - (n - 1 - i) * 3, 3, 2, kDotBits, i == at ? kWhite : kDot);
  int y = kTop;
  for (const CalEvent *e : p.allday) {
    art(f, 0, y + 3, 3, kSquareBits, e->color);
    title(f, 5, y, w - 5, e->title);
    y += kAllDayPitch;
  }
  if (p.more_allday > 0) {
    put(f, 0, y, w, kDim, "+" + std::to_string(p.more_allday) + " all-day");
    y += kAllDayPitch;
  }
  if (y > kTop && (!p.timed.empty() || p.more > 0)) {
    rule(f, y, w);
    y += kRuleRows;
  }
  for (const CalEvent *e : p.timed) {
    const bool now = e->start <= minute && minute < e->end;
    put(f, 0, y, w, now ? kGreen : e->color, cal_when(*e, minute, chars));
    title(f, 0, y + kLine, w, e->title);
    y += kTimedPitch;
  }
  if (p.more > 0 && p.next != nullptr) {
    put(f, 0, y, w, kYellow, "+" + std::to_string(p.more) + " more");
    put(f, 0, y + kLine, w, kDim, "next " + hm(p.next->start, true));
  }
}

}  // namespace espn
