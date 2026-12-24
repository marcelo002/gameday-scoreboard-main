// Home Assistant's messages, timers and tiles.
#include <cstdio>
#include <string>
#include <vector>

#include "ha_pages.h"
#include "team_summary.h"

using namespace espn;

namespace {

int checks = 0;
int failures = 0;

#define HCHECK(cond)                                              \
  do {                                                            \
    checks++;                                                     \
    if (!(cond)) {                                                \
      failures++;                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
    }                                                             \
  } while (0)

HaMessage msg(const std::string &text, int seconds = 10, HaIcon icon = HaIcon::NONE) {
  HaMessage m;
  m.text = text;
  m.seconds = (uint16_t) seconds;
  m.icon = icon;
  return m;
}

size_t glyphs(const std::string &s) {
  size_t n = 0;
  for (char c : s)
    n += ((unsigned char) c & 0xC0) != 0x80 ? 1 : 0;
  return n;
}

bool texts_fit(const AppFrame &f, int w, int h) {
  for (const AppText &t : f.texts) {
    const int px = esphome::gameday::font_px(t.font), rows = esphome::gameday::font_rows(t.font);
    if (t.x < 0 || t.y < 0 || t.y + rows > h || (int) glyphs(t.text) * px > w || t.x + t.w > w)
      return false;
  }
  for (const AppArt &a : f.art)
    if (a.x < 0 || a.y < 0 || a.x + a.w > w || a.y + a.h > h || a.bits == nullptr)
      return false;
  return true;
}

void test_names() {
  HCHECK(ha_icon("bell") == HaIcon::BELL && ha_icon("Door") == HaIcon::DOOR && ha_icon("HOME") == HaIcon::HOME);
  HCHECK(ha_icon("") == HaIcon::NONE && ha_icon("rocket") == HaIcon::NONE);
  for (int i = 1; i < kHaIconCount; i++) {
    HCHECK(ha_icon(ha_icon_name((HaIcon) i)) == (HaIcon) i);
    HCHECK(ha_icon_art((HaIcon) i, 0, 0, 0xFF0000).bits != nullptr);
  }
  HCHECK(ha_icon_art(HaIcon::NONE, 0, 0, 0).bits == nullptr);
  HCHECK(ha_color("red", 1) == 0xF03228 && ha_color("Green", 1) == 0x28DC3C);
  HCHECK(ha_color("#FF8C1E", 1) == 0xFF8C1E && ha_color("ff8c1e", 1) == 0xFF8C1E);
  HCHECK(ha_color("", 7) == 7 && ha_color("#12345", 7) == 7 && ha_color("#GG0000", 7) == 7);
  // Black would be invisible
  HCHECK(ha_color("#000000", 7) == 7);
}

void test_queue() {
  HaPages p;
  HCHECK(p.front() == nullptr && ha_cover(p) == HaCover::NONE);
  p.message(msg(""));
  HCHECK(p.front() == nullptr);
  p.message(msg("Washer done", 5));
  HCHECK(ha_cover(p) == HaCover::MESSAGE && p.front()->text == "Washer done");
  // Time runs only while shown
  HCHECK(!p.message_tick(1000, false, false) && !p.message_tick(90000, false, false));
  HCHECK(!p.message_tick(1001, true, false) && !p.message_tick(6000, true, false));
  HCHECK(p.message_tick(6001, true, false) && p.front() == nullptr);
  // Same text replaces; a fifth drops the oldest
  p.message(msg("A"));
  p.message(msg("B"));
  p.message(msg("A", 20));
  HCHECK(p.waiting() == 2 && p.front()->seconds == 20);
  p.message(msg("C"));
  p.message(msg("D"));
  p.message(msg("E"));
  HCHECK(p.waiting() == kHaQueue && p.front()->text == "B");
  // The ticker gives a pass at least
  HCHECK(!p.message_tick(101, true, true) && !p.message_tick(20101, true, true));
  HCHECK(p.message_tick(30101, true, true) && p.front()->text == "C");
  p.clear_messages();
  HCHECK(p.front() == nullptr);
  // Seconds kept in range; text cut
  p.message(msg(std::string(100, 'x'), 0));
  HCHECK(p.front()->seconds == kHaSecondsDefault && p.front()->text.size() == kHaTextMax);
  p.clear_messages();
  // Never a broken character
  p.message(msg(std::string(63, 'x') + "\xC2\xB0\xC2\xB0"));
  HCHECK(p.front()->text == std::string(63, 'x') + "\xC2\xB0");
  p.clear_messages();
  p.message(msg("long", 60000));
  HCHECK(p.front()->seconds == kHaSecondsMax);
}

void test_timers() {
  HaPages p;
  p.set_timer("Pasta", 480, false, 1000);
  HCHECK(ha_cover(p) == HaCover::TIMER && ha_left(p.timers()[0], 1000) == 480);
  HCHECK(ha_left(p.timers()[0], 1200) == 280);
  // Paused stands still
  p.set_timer("Pasta", 100, true, 1200);
  HCHECK(p.timers().size() == 1 && ha_left(p.timers()[0], 5000) == 100);
  HCHECK(!p.timer_tick(5000));
  p.set_timer("Pasta", 100, false, 5000);
  HCHECK(!p.timer_tick(5099) && p.timer_tick(5100) && p.timers()[0].done_at == 5100);
  HCHECK(ha_left(p.timers()[0], 5101) == 0);
  // Done shows 30 s, then goes
  HCHECK(!p.timer_tick(5129) && p.timer_tick(5130) && p.timers().empty());
  // Ended in Home Assistant: done now
  p.set_timer("Eggs", 0, false, 100);
  HCHECK(p.timers()[0].done_at == 100);
  uint32_t color = 0;
  HCHECK(ha_ticker_text(p, 110, color) == "Eggs done" && color != 0);
  p.clear_timer("Eggs");
  HCHECK(p.timers().empty());
  // Two at most: the one ending last goes
  p.set_timer("A", 60, false, 0);
  p.set_timer("B", 600, false, 0);
  p.set_timer("C", 30, false, 0);
  HCHECK(p.timers().size() == 2 && p.timers()[0].name == "A" && p.timers()[1].name == "C");
  p.clear_timer("");
  HCHECK(p.timers().empty());
  // Names cut to fit
  p.set_timer("A very long timer name", 60, false, 0);
  HCHECK(p.timers()[0].name.size() == kHaNameMax);
  p.clear_timer("A very long timer name");
  HCHECK(p.timers().empty());
  // A message covers a timer
  p.set_timer("T", 60, false, 0);
  p.message(msg("Hi"));
  HCHECK(ha_cover(p) == HaCover::MESSAGE);
}

void test_clock() {
  HCHECK(ha_clock(0) == "0:00" && ha_clock(65) == "1:05" && ha_clock(599) == "9:59");
  HCHECK(ha_clock(3599) == "59:59" && ha_clock(3600) == "1:00:00" && ha_clock(3723) == "1:02:03");
  HCHECK(ha_clock(-5) == "0:00");
}

void test_wrap() {
  HCHECK(ha_wrap("Washer done", 12) == std::vector<std::string>({"Washer done"}));
  HCHECK(ha_wrap("Someone is at the door", 12) == std::vector<std::string>({"Someone is", "at the door"}));
  HCHECK(ha_wrap("  two   spaces ", 12) == std::vector<std::string>({"two spaces"}));
  HCHECK(ha_wrap("abcdefghijklmn", 5) == std::vector<std::string>({"abcde", "fghij", "klmn"}));
  HCHECK(ha_wrap("", 12).empty() && ha_wrap("x", 0).empty());
}

void test_frames() {
  for (int w : {64, 128}) {
    const int h = 64;
    for (const char *text : {"Hi", "Dinner!", "Washer done", "Someone is at the front door",
                             "A very long message that keeps going well past the panel's room to show it all"}) {
      for (HaIcon ic : {HaIcon::NONE, HaIcon::BELL}) {
        AppFrame f;
        ha_message_frame(msg(text, 10, ic), w, h, f);
        HCHECK(!f.texts.empty() && texts_fit(f, w, h));
        HCHECK(f.art.size() == (ic == HaIcon::NONE ? 0u : 1u));
      }
    }
    // Short words get the big font
    AppFrame big;
    ha_message_frame(msg("Hi"), w, h, big);
    HCHECK(big.texts.size() == 1 && big.texts[0].font == esphome::gameday::BoardFont::S32);
    // Too long: cut with dots
    AppFrame cut;
    ha_message_frame(msg(std::string(64, 'a') + " b c d e f g h i j k"), 64, h, cut);
    HCHECK(texts_fit(cut, 64, h));

    std::vector<HaTimer> ts(1);
    ts[0].name = "Pasta";
    ts[0].ends = 1000 + 754;
    AppFrame one;
    ha_timer_frame(ts, 1000, w, h, one);
    HCHECK(texts_fit(one, w, h) && one.texts.size() == 2 && one.texts[1].text == "12:34");
    ts[0].ends = 1000 + 3723;
    AppFrame hour;
    ha_timer_frame(ts, 1000, w, h, hour);
    HCHECK(texts_fit(hour, w, h) && hour.texts[1].text == "1:02:03");
    ts[0].paused = true;
    ts[0].left = 42;
    AppFrame paused;
    ha_timer_frame(ts, 1000, w, h, paused);
    HCHECK(texts_fit(paused, w, h) && paused.texts.back().text == "PAUSED");
    ts.push_back(HaTimer());
    ts[1].name = "Eggs";
    ts[1].done_at = 990;
    AppFrame two;
    ha_timer_frame(ts, 1000, w, h, two);
    // Done first, on top
    HCHECK(texts_fit(two, w, h) && two.texts.size() == 4 && two.texts[0].text == "Eggs" &&
           two.texts[1].text == "DONE");

    HaPages p;
    AppFrame none;
    HCHECK(!ha_tiles_frame(p.tiles(), w, h, none));
    for (int n = 1; n <= kHaTiles; n++) {
      HaTile t;
      t.label = "Inside";
      t.value = n == 2 ? "1.2 kW" : "71\xC2\xB0" "F";
      p.set_tile(n, t);
      AppFrame f;
      HCHECK(ha_tiles_frame(p.tiles(), w, h, f));
      HCHECK((int) f.texts.size() == 2 * n && texts_fit(f, w, h));
    }
    HCHECK(p.tile_count() == 4);
    HCHECK(!p.set_tile(0, HaTile()) && !p.set_tile(5, HaTile()));
    HCHECK(p.clear_tile(2) && p.tile_count() == 3 && p.clear_tile(0) && p.tile_count() == 0);
  }
}

void test_rotation() {
  const uint8_t both = (uint8_t) (kGameDayOnly | (1u << (int) Display::WEATHER) | (1u << (int) Display::FLIGHTS));
  const uint8_t r = (uint8_t) IdleShow::ROTATE, tl = (uint8_t) IdleShow::TILES;
  // Tiles alone: shown once one is set
  HCHECK(idle_pick(tl, both, true, false, 0, 120, 0, 20, kRotDefault, true).view == IdleView::TILES);
  HCHECK(idle_pick(tl, both, true, false, 0, 120, 0, 20, kRotDefault, false).view == IdleView::APP);
  HCHECK(idle_pick(tl, both, true, false, 0, 120, 0, 20, kRotDefault, false).app == Display::GAMEDAY);
  // Rotating: weather, then tiles, then the clock
  const uint8_t pages = kRotWeather | kRotTiles | kRotClock;
  RotTurn turn;
  auto rot = [&](int64_t now, bool tiles) {
    return idle_pick(r, both, true, false, now, 120, 0, 20, pages, tiles, false, false, &turn);
  };
  HCHECK(rot(0, true).app == Display::WEATHER);
  HCHECK(rot(120, true).view == IdleView::TILES && rot(120, true).app == Display::GAMEDAY);
  HCHECK(rot(240, true).view == IdleView::CLOCK);
  // No tiles: skips its turn
  turn = RotTurn{};
  HCHECK(rot(0, false).app == Display::WEATHER);
  HCHECK(rot(120, false).view == IdleView::CLOCK && rot(240, false).app == Display::WEATHER);
  HCHECK(idle_rot_pages(idle_rot_byte(kRotTiles)) == kRotTiles);
  HCHECK(idle_shows_app(tl) && idle_choice(tl, false).view == IdleView::APP);
  HCHECK(idle_choice(tl, true).view == IdleView::CLOCK);
  HCHECK(std::string(idle_view_key(IdleView::TILES)) == "tiles");
}

void test_alerts() {
  using esphome::gameday::TickerSpan;
  using esphome::gameday::panel_text;
  // Icons by name, each a private-use glyph
  HCHECK(ha_alert_icon("package") == 1 && ha_alert_icon("Water") == kHaAlertIconCount);
  HCHECK(ha_alert_icon("") == 0 && ha_alert_icon("none") == 0 && ha_alert_icon("rocket") == 0);
  HCHECK(ha_alert_glyph(0).empty() && ha_alert_glyph((uint8_t) (kHaAlertIconCount + 1)).empty());
  HCHECK(ha_alert_glyph(1) == "\xEE\x80\x80" && ha_alert_glyph(16) == "\xEE\x80\x8F");
  // panel_text keeps the icons, and only those
  for (uint8_t i = 1; i <= kHaAlertIconCount; i++)
    HCHECK(panel_text(ha_alert_glyph(i)) == ha_alert_glyph(i));
  HCHECK(panel_text("\xEE\x80\x90") != "\xEE\x80\x90");

  HaPages p;
  HaAlert a;
  a.name = "package";
  a.text = "Package out front";
  a.color = 0xE69632;
  a.icon = ha_alert_icon("package");
  HCHECK(p.set_alert(a) && p.alerts().size() == 1);
  HCHECK(!p.set_alert(a));  // the same again changes nothing
  a.text = "2 packages out front";
  HCHECK(p.set_alert(a) && p.alerts().size() == 1 && p.alerts()[0].text == "2 packages out front");
  HaAlert none;
  none.name = "x";
  HCHECK(!p.set_alert(none));  // no words, no icon
  HaAlert unnamed = a;
  unnamed.name = "";
  HCHECK(!p.set_alert(unnamed) && p.alerts().size() == 1);
  HaAlert w;
  w.name = "washer";
  w.text = "Washer done";
  w.color = 0x00C8DC;
  w.icon = ha_alert_icon("washer");
  HCHECK(p.set_alert(w) && p.alerts().size() == 2);
  // Long words cut
  HaAlert lng;
  lng.name = std::string(40, 'n');
  lng.text = std::string(80, 'a');
  HCHECK(p.set_alert(lng) && p.alerts().back().text.size() <= kHaAlertTextMax &&
         p.alerts().back().name.size() <= kHaAlertNameMax);

  // Newest first, each its own color
  HaPages two;
  two.set_alert(a);
  two.set_alert(w);
  std::vector<TickerSpan> spans;
  const std::string lead = ha_alert_lead(two.alerts(), spans);
  HCHECK(lead == ha_alert_glyph(2) + " Washer done | " + ha_alert_glyph(1) + " 2 packages out front");
  HCHECK(spans.size() == 2 && spans[0].rgb == 0x00C8DC && spans[1].rgb == 0xE69632);
  HCHECK(esphome::gameday::ticker_markup(lead, spans).find("`00C8DC " + ha_alert_glyph(2) + " Washer done`") !=
         std::string::npos);
  std::vector<TickerSpan> empty;
  HCHECK(ha_alert_lead({}, empty).empty() && empty.empty());

  // At night, only the ones kept up for it
  HCHECK(ha_alert_top({}, false) == nullptr && ha_alert_top({}, true) == nullptr);
  HCHECK(ha_alert_top(two.alerts(), false)->name == "washer" && ha_alert_top(two.alerts(), true) == nullptr);
  HCHECK(ha_alert_lead(two.alerts(), empty, true).empty() && empty.empty());
  HaAlert bins;
  bins.name = "bins";
  bins.text = "Recycling out tonight";
  bins.icon = ha_alert_icon("trash");
  bins.color = 0x3C78FF;
  HCHECK(two.set_alert(bins) && ha_alert_top(two.alerts(), true) == nullptr);
  bins.night = true;
  HCHECK(two.set_alert(bins) && !two.set_alert(bins));  // night alone is a change
  HCHECK(ha_alert_top(two.alerts(), true)->name == "bins");
  HaAlert late = w;
  late.name = "late";
  HCHECK(two.set_alert(late) && ha_alert_top(two.alerts(), false)->name == "late");
  HCHECK(ha_alert_top(two.alerts(), true)->name == "bins");
  std::vector<esphome::gameday::TickerSpan> dark;
  HCHECK(ha_alert_lead(two.alerts(), dark, true) == ha_alert_glyph(bins.icon) + " Recycling out tonight");
  HCHECK(dark.size() == 1 && dark[0].rgb == 0x3C78FF);
  HCHECK(two.clear_alert("bins") && ha_alert_top(two.alerts(), true) == nullptr);

  // A fifth drops the oldest
  HaPages full;
  for (int i = 0; i < 5; i++) {
    HaAlert x;
    x.name = "a" + std::to_string(i);
    x.text = "Alert " + std::to_string(i);
    HCHECK(full.set_alert(x));
  }
  HCHECK(full.alerts().size() == kHaAlerts && full.alerts().front().name == "a1" && full.alerts().back().name == "a4");
  HCHECK(full.clear_alert("a2") && full.alerts().size() == 3 && !full.clear_alert("a2"));
  HCHECK(!full.clear_alert("nope") && full.clear_alert("") && full.alerts().empty() && !full.clear_alert(""));

  // Words wait while play runs; the dot never does
  HCHECK(ha_alert_words(true, "IN", "STATUS_HALFTIME") && ha_alert_words(true, "PRE", "STATUS_SCHEDULED"));
  HCHECK(!ha_alert_words(true, "IN", "STATUS_IN_PROGRESS") && !ha_alert_words(false, "PRE", ""));
  HCHECK(ha_alert_words(true, "APP", "STATUS_IN_PROGRESS"));
  // The dot: rows centered, room for a gap and an edge
  HCHECK(alert_dot_dy(8) == 2 && alert_dot_dy(12) == 4);
  HCHECK(kAlertDotRoom == kAlertDotGap + kAlertDotPx + 1);

  // A page using the ticker's rows keeps them
  TeamCard c;
  c.abbr = "BUF";
  c.next_opp = "KC";
  AppFrame team;
  team_summary_frame(c, "Su 1PM", 64, 64, team, nullptr);
  HCHECK(ha_ticker_row_busy(team.texts, 64));
  HCHECK(!ha_ticker_row_busy(team.texts, 128));
  HaTile tiles[kHaTiles];
  tiles[0].set = true;
  tiles[0].label = "Porch";
  tiles[0].value = "72F";
  AppFrame tf;
  HCHECK(ha_tiles_frame(tiles, 64, 64, tf) && !ha_ticker_row_busy(tf.texts, 64));
  HCHECK(!ha_ticker_row_busy({}, 64));
}

}  // namespace

int run_ha_tests(int &total_checks) {
  test_alerts();
  test_names();
  test_queue();
  test_timers();
  test_clock();
  test_wrap();
  test_frames();
  test_rotation();
  total_checks += checks;
  printf("ha pages: %d checks, %d failures\n", checks, failures);
  return failures;
}
