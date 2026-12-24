// Home Assistant's pages (ha_pages.h); icons drawn for this project.
#include "ha_pages.h"

#include <algorithm>
#include <cctype>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("Os")
#endif

namespace espn {

using esphome::gameday::BoardFont;
using esphome::gameday::font_px;
using esphome::gameday::font_rows;

namespace {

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

constexpr auto kBell = pack<16, 16>(
    ".......11......."
    "......1111......"
    ".....111111....."
    "....11111111...."
    "....11111111...."
    "....11111111...."
    "....11111111...."
    "...1111111111..."
    "...1111111111..."
    "..111111111111.."
    ".11111111111111."
    ".11111111111111."
    "................"
    "......2222......"
    ".......22......."
    "................");

constexpr auto kDoor = pack<16, 16>(
    "...1111111111..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1......2.1..."
    "...1......2.1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    "...1........1..."
    ".11111111111111.");

constexpr auto kWasher = pack<16, 16>(
    ".11111111111111."
    ".1............1."
    ".1.22.2...333.1."
    ".1............1."
    ".11111111111111."
    ".1............1."
    ".1....2222....1."
    ".1...2....2...1."
    ".1..2.3333.2..1."
    ".1..2.3333.2..1."
    ".1..2.3333.2..1."
    ".1..2.3333.2..1."
    ".1...2....2...1."
    ".1....2222....1."
    ".1............1."
    ".11111111111111.");

constexpr auto kCar = pack<16, 16>(
    "................"
    "................"
    "................"
    "....11111111...."
    "...1.22..22.1..."
    "..1..22..22..1.."
    ".1...22..22...1."
    "1111111111111111"
    "1221111111111221"
    "1111111111111111"
    "1111111111111111"
    "..333......333.."
    ".33333....33333."
    "..333......333.."
    "................"
    "................");

constexpr auto kWarning = pack<16, 16>(
    ".......11......."
    "......1111......"
    "......1111......"
    ".....111111....."
    ".....11..11....."
    "....111..111...."
    "....111..111...."
    "...1111..1111..."
    "...1111..1111..."
    "..11111..11111.."
    "..111111111111.."
    ".111111..111111."
    ".11111111111111."
    "1111111111111111"
    "................"
    "................");

constexpr auto kCheck = pack<16, 16>(
    "................"
    "................"
    "................"
    "..............11"
    ".............111"
    "............111."
    "...........111.."
    "..........111..."
    ".11......111...."
    ".111....111....."
    "..111..111......"
    "...111111......."
    "....1111........"
    ".....11........."
    "................"
    "................");

constexpr auto kInfo = pack<16, 16>(
    ".....111111....."
    "...1111111111..."
    "..111111111111.."
    ".1111111..11111."
    ".1111111..11111."
    "1111111111111111"
    "111111....111111"
    "11111111..111111"
    "11111111..111111"
    "11111111..111111"
    "11111111..111111"
    ".11111......111."
    "..111111111111.."
    "...1111111111..."
    ".....111111....."
    "................");

constexpr auto kTimer = pack<16, 16>(
    "......2222......"
    ".......22......."
    ".....111111....."
    "...11......11..."
    "..1..........1.."
    ".1......2.....1."
    ".1......2.....1."
    "1.......2......1"
    "1.......2222...1"
    "1..............1"
    "1..............1"
    ".1............1."
    ".1............1."
    "..1..........1.."
    "...11......11..."
    ".....111111.....");

constexpr auto kMail = pack<16, 16>(
    "................"
    "................"
    "................"
    "1111111111111111"
    "11............11"
    "1.1..........1.1"
    "1..1........1..1"
    "1...1......1...1"
    "1....1....1....1"
    "1.....1..1.....1"
    "1......11......1"
    "1..............1"
    "1111111111111111"
    "................"
    "................"
    "................");

constexpr auto kTrash = pack<16, 16>(
    "......1111......"
    ".11111111111111."
    "................"
    "..111111111111.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..1..1....1..1.."
    "..111111111111.."
    "................");

constexpr auto kHome = pack<16, 16>(
    ".......11......."
    "......1111......"
    ".....111111....."
    "....11111111...."
    "...1111111111..."
    "..111111111111.."
    ".11111111111111."
    "1111111111111111"
    "..111111111111.."
    "..111111111111.."
    "..11111..11111.."
    "..11111..11111.."
    "..11111..11111.."
    "..11111..11111.."
    "..11111..11111.."
    "................");

struct Named {
  const char *name;
  const uint8_t *bits;
};

// In HaIcon's order, NONE first.
const Named kIcons[kHaIconCount] = {
    {"none", nullptr},        {"bell", kBell.bits},   {"door", kDoor.bits},       {"washer", kWasher.bits},
    {"car", kCar.bits},       {"warning", kWarning.bits}, {"check", kCheck.bits}, {"info", kInfo.bits},
    {"timer", kTimer.bits},   {"mail", kMail.bits},   {"trash", kTrash.bits},     {"home", kHome.bits},
};

struct ColorName {
  const char *name;
  uint32_t rgb;
};
const ColorName kColors[] = {
    {"white", 0xFFFFFF}, {"red", 0xF03228},    {"green", 0x28DC3C}, {"blue", 0x3C78FF},
    {"yellow", 0xFAD200}, {"orange", 0xFF8C1E}, {"purple", 0xA050F0}, {"cyan", 0x28D2E6},
    {"pink", 0xFF6EB4},  {"gray", 0x8C8C8C},   {"grey", 0x8C8C8C},
};

// Characters, not bytes: UTF-8 aware.
size_t ulen(const std::string &s) {
  size_t n = 0;
  for (char c : s)
    n += ((uint8_t) c & 0xC0) != 0x80 ? 1 : 0;
  return n;
}

// The first n characters.
std::string uhead(const std::string &s, size_t n) {
  size_t i = 0, k = 0;
  for (; i < s.size(); i++) {
    if (((uint8_t) s[i] & 0xC0) != 0x80) {
      if (k == n)
        break;
      k++;
    }
  }
  return s.substr(0, i);
}

std::string lower(const std::string &s) {
  std::string out;
  for (char c : s)
    if (c != ' ')
      out += (char) tolower((unsigned char) c);
  return out;
}

constexpr uint32_t kDim = 0x9A9A9A;
constexpr uint32_t kDone = 0x28DC3C;
constexpr uint32_t kPaused = 0xFAC800;

int add_text(AppFrame &f, int x, int y, int w, uint32_t color, const std::string &s, BoardFont font,
             AppAlign al = AppAlign::CENTER) {
  AppText t;
  t.x = (int16_t) x;
  t.y = (int16_t) y;
  t.w = (int16_t) w;
  t.font = font;
  t.align = al;
  t.color = color;
  t.text = s;
  f.texts.push_back(std::move(t));
  return (int) f.texts.size() - 1;
}

// The biggest font s fits w in, at most top.
BoardFont fit_font(const std::string &s, int w, BoardFont top) {
  static const BoardFont kOrder[] = {BoardFont::S32, BoardFont::S24, BoardFont::S16, BoardFont::S12, BoardFont::S8};
  const bool big = esphome::gameday::big_glyphs(s);
  for (BoardFont f : kOrder) {
    if ((int) f > (int) top || ((int) f >= (int) BoardFont::S24 && !big))
      continue;
    if ((int) ulen(s) * font_px(f) <= w)
      return f;
  }
  return BoardFont::S8;
}

// Cut to fit, ".." marking it.
std::string cut(const std::string &s, size_t n) {
  if (ulen(s) <= n)
    return s;
  return n > 2 ? uhead(s, n - 2) + ".." : uhead(s, n);
}

}  // namespace

HaIcon ha_icon(const std::string &name) {
  const std::string n = lower(name);
  for (int i = 1; i < kHaIconCount; i++)
    if (n == kIcons[i].name)
      return (HaIcon) i;
  return HaIcon::NONE;
}

const char *ha_icon_name(HaIcon i) { return (int) i < kHaIconCount ? kIcons[(int) i].name : "none"; }

AppArt ha_icon_art(HaIcon i, int x, int y, uint32_t color) {
  AppArt a;
  if ((int) i <= 0 || (int) i >= kHaIconCount)
    return a;
  a.x = (int16_t) x;
  a.y = (int16_t) y;
  a.w = a.h = 16;
  a.bits = kIcons[(int) i].bits;
  a.ink[0] = color;
  a.ink[1] = 0xFFFFFF;
  a.ink[2] = 0x707070;
  return a;
}

uint32_t ha_color(const std::string &s, uint32_t dflt) {
  const std::string n = lower(s);
  for (const ColorName &c : kColors)
    if (n == c.name)
      return c.rgb;
  const std::string hex = !n.empty() && n[0] == '#' ? n.substr(1) : n;
  if (hex.size() != 6)
    return dflt;
  uint32_t v = 0;
  for (char c : hex) {
    if (!isxdigit((unsigned char) c))
      return dflt;
    v = v * 16 + (uint32_t) (isdigit((unsigned char) c) ? c - '0' : c - 'a' + 10);
  }
  // Black would vanish on the panel
  return v == 0 ? dflt : v;
}

void HaPages::message(HaMessage m) {
  m.text = uhead(m.text, kHaTextMax);
  if (m.text.empty() && m.icon == HaIcon::NONE)
    return;
  if (m.seconds == 0)
    m.seconds = kHaSecondsDefault;
  if (m.seconds > kHaSecondsMax)
    m.seconds = kHaSecondsMax;
  for (size_t i = 0; i < this->queue_.size(); i++) {
    if (this->queue_[i].text != m.text)
      continue;
    this->queue_[i] = std::move(m);
    return;
  }
  if (this->queue_.size() >= kHaQueue) {
    this->queue_.erase(this->queue_.begin());
    this->shown_ms_ = 0;
  }
  this->queue_.push_back(std::move(m));
}

bool HaPages::message_tick(uint32_t ms, bool showing, bool ticker) {
  if (this->queue_.empty() || !showing)
    return false;
  if (this->shown_ms_ == 0)
    this->shown_ms_ = ms | 1;
  int s = this->queue_.front().seconds;
  if (ticker && s < kHaTickerSeconds)
    s = kHaTickerSeconds;
  if (ms - this->shown_ms_ < (uint32_t) s * 1000u)
    return false;
  this->queue_.erase(this->queue_.begin());
  this->shown_ms_ = 0;
  return true;
}

void HaPages::set_timer(const std::string &name, int32_t seconds, bool paused, int64_t now) {
  HaTimer t;
  t.name = uhead(name, kHaNameMax);
  if (seconds <= 0) {
    t.done_at = now;
  } else if (paused) {
    t.paused = true;
    t.left = seconds;
  } else {
    t.ends = now + seconds;
  }
  for (HaTimer &o : this->timers_) {
    if (o.name == t.name) {
      o = std::move(t);
      return;
    }
  }
  // Full: the one ending last goes.
  if (this->timers_.size() >= kHaTimers) {
    size_t last = 0;
    for (size_t i = 1; i < this->timers_.size(); i++)
      if (ha_left(this->timers_[i], now) > ha_left(this->timers_[last], now))
        last = i;
    this->timers_.erase(this->timers_.begin() + last);
  }
  this->timers_.push_back(std::move(t));
}

void HaPages::clear_timer(const std::string &name) {
  if (name.empty()) {
    this->timers_.clear();
    return;
  }
  const std::string n = uhead(name, kHaNameMax);
  this->timers_.erase(
      std::remove_if(this->timers_.begin(), this->timers_.end(), [&n](const HaTimer &t) { return t.name == n; }),
      this->timers_.end());
}

bool HaPages::timer_tick(int64_t now) {
  bool changed = false;
  for (size_t i = this->timers_.size(); i-- > 0;) {
    HaTimer &t = this->timers_[i];
    if (t.done_at == 0 && !t.paused && now >= t.ends) {
      t.done_at = t.ends;
      changed = true;
    }
    if (t.done_at != 0 && now - t.done_at >= kHaDoneSeconds) {
      this->timers_.erase(this->timers_.begin() + i);
      changed = true;
    }
  }
  return changed;
}

uint8_t ha_alert_icon(const std::string &name) {
  std::string n;
  for (char c : name)
    n += (char) tolower((unsigned char) c);
  for (size_t i = 0; i < kHaAlertIconCount; i++)
    if (n == kHaAlertIcons[i])
      return (uint8_t) (i + 1);
  return 0;
}

std::string ha_alert_glyph(uint8_t icon) {
  if (icon == 0 || icon > kHaAlertIconCount)
    return "";
  const uint32_t cp = kHaGlyphBase + icon - 1;
  std::string out;
  out += (char) (0xE0 | (cp >> 12));
  out += (char) (0x80 | ((cp >> 6) & 0x3F));
  out += (char) (0x80 | (cp & 0x3F));
  return out;
}

bool HaPages::set_alert(HaAlert a) {
  a.name = uhead(a.name, kHaAlertNameMax);
  a.text = uhead(a.text, kHaAlertTextMax);
  if (a.name.empty() || (a.text.empty() && a.icon == 0))
    return false;
  for (HaAlert &cur : this->alerts_) {
    if (cur.name != a.name)
      continue;
    const bool same = cur.text == a.text && cur.color == a.color && cur.icon == a.icon && cur.night == a.night;
    cur = std::move(a);
    return !same;
  }
  if (this->alerts_.size() >= kHaAlerts)
    this->alerts_.erase(this->alerts_.begin());
  this->alerts_.push_back(std::move(a));
  return true;
}

bool HaPages::clear_alert(const std::string &name) {
  const size_t before = this->alerts_.size();
  if (name.empty())
    this->alerts_.clear();
  else
    this->alerts_.erase(std::remove_if(this->alerts_.begin(), this->alerts_.end(),
                                       [&name](const HaAlert &a) { return a.name == name; }),
                        this->alerts_.end());
  return this->alerts_.size() != before;
}

const HaAlert *ha_alert_top(const std::vector<HaAlert> &alerts, bool night) {
  for (size_t i = alerts.size(); i-- > 0;)
    if (!night || alerts[i].night)
      return &alerts[i];
  return nullptr;
}

std::string ha_alert_lead(const std::vector<HaAlert> &alerts, std::vector<esphome::gameday::TickerSpan> &spans,
                          bool night) {
  std::string out;
  for (size_t i = alerts.size(); i-- > 0;) {
    const HaAlert &a = alerts[i];
    if (night && !a.night)
      continue;
    const std::string glyph = ha_alert_glyph(a.icon);
    std::string one = glyph;
    if (!glyph.empty() && !a.text.empty())
      one += ' ';
    one += a.text;
    if (one.empty())
      continue;
    if (!out.empty())
      out += " | ";
    out += one;
    spans.push_back({one, a.color});
  }
  return out;
}

bool HaPages::set_tile(int slot, HaTile t) {
  if (slot < 1 || slot > kHaTiles)
    return false;
  t.label = uhead(t.label, kHaTileMax);
  t.value = uhead(t.value, kHaTileMax);
  t.set = true;
  this->tiles_[slot - 1] = std::move(t);
  return true;
}

bool HaPages::clear_tile(int slot) {
  if (slot == 0) {
    for (HaTile &t : this->tiles_)
      t = HaTile();
    return true;
  }
  if (slot < 1 || slot > kHaTiles)
    return false;
  this->tiles_[slot - 1] = HaTile();
  return true;
}

int HaPages::tile_count() const {
  int n = 0;
  for (const HaTile &t : this->tiles_)
    n += t.set ? 1 : 0;
  return n;
}

std::string ha_clock(int64_t seconds) {
  if (seconds < 0)
    seconds = 0;
  const int64_t h = seconds / 3600, m = (seconds / 60) % 60, s = seconds % 60;
  char buf[24];
  if (h > 0)
    snprintf(buf, sizeof buf, "%d:%02d:%02d", (int) h, (int) m, (int) s);
  else
    snprintf(buf, sizeof buf, "%d:%02d", (int) m, (int) s);
  return buf;
}

int64_t ha_left(const HaTimer &t, int64_t now) {
  if (t.done_at != 0)
    return 0;
  if (t.paused)
    return t.left;
  return t.ends > now ? t.ends - now : 0;
}

std::vector<std::string> ha_wrap(const std::string &text, size_t chars) {
  std::vector<std::string> lines;
  if (chars == 0)
    return lines;
  std::string line;
  size_t i = 0;
  while (i < text.size()) {
    if (text[i] == ' ') {
      i++;
      continue;
    }
    size_t j = i;
    while (j < text.size() && text[j] != ' ')
      j++;
    std::string word = text.substr(i, j - i);
    i = j;
    // Too long for any line: split it
    while (ulen(word) > chars) {
      if (!line.empty()) {
        lines.push_back(line);
        line.clear();
      }
      const std::string head = uhead(word, chars);
      lines.push_back(head);
      word.erase(0, head.size());
    }
    if (word.empty())
      continue;
    if (line.empty())
      line = word;
    else if (ulen(line) + 1 + ulen(word) <= chars)
      line += " " + word;
    else {
      lines.push_back(line);
      line = word;
    }
  }
  if (!line.empty())
    lines.push_back(line);
  return lines;
}

std::string ha_ticker_text(const HaPages &p, int64_t now, uint32_t &color) {
  if (const HaMessage *m = p.front()) {
    color = m->color;
    return m->text;
  }
  for (const HaTimer &t : p.timers()) {
    if (t.done_at != 0 && now - t.done_at < kHaDoneSeconds) {
      color = kDone;
      return t.name.empty() ? std::string("Timer done") : t.name + " done";
    }
  }
  return "";
}

void ha_message_frame(const HaMessage &m, int w, int h, AppFrame &f) {
  const bool icon = m.icon != HaIcon::NONE;
  const int icon_h = icon ? 19 : 0;
  const int avail = h - icon_h;
  static const BoardFont kTry[] = {BoardFont::S32, BoardFont::S24, BoardFont::S16, BoardFont::S12, BoardFont::S8};
  BoardFont font = BoardFont::S8;
  std::vector<std::string> lines;
  for (BoardFont ft : kTry) {
    lines = ha_wrap(m.text, (size_t) (w / font_px(ft)));
    // Big fonts only for a word or two
    const size_t most = ft == BoardFont::S32 || ft == BoardFont::S24 ? 1 : 8;
    if (lines.size() <= most && (int) lines.size() * font_rows(ft) <= avail) {
      font = ft;
      break;
    }
  }
  const int rows = font_rows(font);
  const size_t fit = (size_t) std::max(1, avail / rows);
  if (lines.size() > fit) {
    lines.resize(fit);
    lines.back() = cut(lines.back() + "...", (size_t) (w / font_px(font)));
  }
  const int block = icon_h + (int) lines.size() * rows;
  int y = (h - block) / 2;
  if (y < 0)
    y = 0;
  if (icon) {
    f.art.push_back(ha_icon_art(m.icon, (w - 16) / 2, y, m.color));
    y += icon_h;
  }
  for (const std::string &l : lines) {
    add_text(f, 0, y, w, m.color, l, font);
    y += rows;
  }
}

void ha_timer_frame(const std::vector<HaTimer> &timers, int64_t now, int w, int h, AppFrame &f) {
  if (timers.empty())
    return;
  // The one ending first on top
  std::vector<const HaTimer *> order;
  for (const HaTimer &t : timers)
    order.push_back(&t);
  std::sort(order.begin(), order.end(),
            [now](const HaTimer *a, const HaTimer *b) { return ha_left(*a, now) < ha_left(*b, now); });
  if (order.size() > kHaTimers)
    order.resize(kHaTimers);
  const bool flash = (now & 1) == 0;
  const size_t chars = (size_t) (w / font_px(BoardFont::S8));
  if (order.size() == 1) {
    const HaTimer &t = *order[0];
    const bool done = t.done_at != 0;
    f.art.push_back(ha_icon_art(HaIcon::TIMER, (w - 16) / 2, 2, done ? kDone : t.paused ? kPaused : 0x28D2E6));
    add_text(f, 0, 20, w, kDim, cut(t.name.empty() ? std::string("Timer") : t.name, chars), BoardFont::S8);
    const std::string clock = done ? std::string("DONE") : ha_clock(ha_left(t, now));
    const BoardFont ft = fit_font(clock, w, BoardFont::S24);
    const uint32_t c = done ? (flash ? kDone : 0xFFFFFF) : t.paused ? kPaused : 0xFFFFFF;
    add_text(f, 0, 30 + (24 - font_rows(ft)) / 2, w, c, clock, ft);
    if (t.paused)
      add_text(f, 0, 55, w, kPaused, "PAUSED", BoardFont::S8);
    return;
  }
  const int half = h / 2;
  for (size_t i = 0; i < order.size(); i++) {
    const HaTimer &t = *order[i];
    const bool done = t.done_at != 0;
    const int y = (int) i * half;
    add_text(f, 0, y + 3, w, kDim, cut(t.name.empty() ? std::string("Timer") : t.name, chars), BoardFont::S8);
    const std::string clock = done ? std::string("DONE") : ha_clock(ha_left(t, now));
    const BoardFont ft = fit_font(clock, w, BoardFont::S16);
    const uint32_t c = done ? (flash ? kDone : 0xFFFFFF) : t.paused ? kPaused : 0xFFFFFF;
    add_text(f, 0, y + 13 + (16 - font_rows(ft)) / 2, w, c, clock, ft);
  }
}

bool ha_tiles_frame(const HaTile *tiles, int w, int h, AppFrame &f) {
  std::vector<const HaTile *> set;
  for (int i = 0; i < kHaTiles; i++)
    if (tiles[i].set)
      set.push_back(&tiles[i]);
  if (set.empty())
    return false;
  const int n = (int) set.size();
  const int band = h / n;
  // Value's biggest font by count
  const BoardFont top = n == 1 ? BoardFont::S24 : n == 2 ? BoardFont::S16 : n == 3 ? BoardFont::S12 : BoardFont::S8;
  const size_t label_chars = (size_t) (w / font_px(BoardFont::S8));
  for (int i = 0; i < n; i++) {
    const HaTile &t = *set[(size_t) i];
    const BoardFont ft = fit_font(t.value, w, top);
    const int rows = 8 + font_rows(ft);
    const int y = i * band + (band - rows) / 2;
    add_text(f, 0, y, w, kDim, cut(t.label, label_chars), BoardFont::S8);
    add_text(f, 0, y + 8, w, t.color, cut(t.value, (size_t) (w / font_px(ft))), ft);
  }
  return true;
}

}  // namespace espn
