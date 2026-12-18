// Display picker tests: choices, areas, frames, a stand-in display.
#include <ArduinoJson.h>

#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

#include "apps.h"
#include "board_layout.h"
#include "health.h"
#include "set_request.h"
#include "split.h"
#include "team_summary.h"

using namespace espn;
using esphome::gameday::rows_geom;
using esphome::gameday::rows_y;
using esphome::gameday::RowsGeom;
using esphome::gameday::rows_cells;
using esphome::gameday::RowsCells;

namespace {

int checks = 0;
int failures = 0;

#define ACHECK(cond)                                         \
  do {                                                       \
    checks++;                                                \
    if (!(cond)) {                                           \
      failures++;                                            \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    }                                                        \
  } while (0)

void test_displays() {
  ACHECK(std::string(display_key(Display::GAMEDAY)) == "gameday");
  ACHECK(std::string(display_key(Display::F1)) == "f1");
  ACHECK(std::string(display_key(Display::MARKETS)) == "markets");
  ACHECK(std::string(display_key(Display::FLIGHTS)) == "flights");
  ACHECK(std::string(display_name(Display::MARKETS)) == "Stocks & Crypto");
  ACHECK(std::string(display_name(Display::FLIGHTS)) == "Flight Tracker");
  ACHECK(std::string(display_key(Display::WEATHER)) == "weather");
  ACHECK(std::string(display_name(Display::WEATHER)) == "Weather");
  ACHECK(std::string(display_key(Display::GOLF)) == "golf" && std::string(display_name(Display::GOLF)) == "Golf");
  ACHECK(std::string(display_key(Display::NASCAR)) == "nascar" &&
         std::string(display_name(Display::NASCAR)) == "NASCAR");
  ACHECK(std::string(display_key(Display::CREATORS)) == "creators" &&
         std::string(display_name(Display::CREATORS)) == "Creator Stats");
  ACHECK((int) Display::GOLF == 5 && (int) Display::NASCAR == 6 && (int) Display::CREATORS == 7 && (int) Display::LAUNCHES == 8 &&
         kDisplayCount == 9);
  ACHECK(std::string(display_key(Display::LAUNCHES)) == "launches");
  ACHECK(std::string(display_name(Display::LAUNCHES)) == "Rocket Launches");
  // Saved bytes: a display the firmware lacks shows Game Day.
  ACHECK(display_has(kGameDayOnly, 0) && !display_has(kGameDayOnly, 1) && !display_has(0x1F, 5));
  ACHECK(!display_has(0xFF, -1));
  {
    // The idle display's pick: weather, flights or in turn.
    const uint8_t both = (uint8_t) (kGameDayOnly | (1u << (int) Display::FLIGHTS) | (1u << (int) Display::WEATHER));
    const uint8_t w = (uint8_t) IdleShow::WEATHER, f = (uint8_t) IdleShow::FLIGHTS, r = (uint8_t) IdleShow::ROTATE;
    ACHECK(idle_app_pick(w, both, true, false, 0) == Display::WEATHER);
    ACHECK(idle_app_pick(f, both, true, false, 0) == Display::FLIGHTS);
    ACHECK(idle_app_pick(f, both, true, true, 0) == Display::WEATHER);  // empty sky
    ACHECK(idle_app_pick(r, both, true, false, 0) == Display::WEATHER);
    ACHECK(idle_app_pick(r, both, true, false, 1) == Display::FLIGHTS);
    ACHECK(idle_app_pick(r, both, true, true, 1) == Display::WEATHER);
    ACHECK(idle_app_pick(r, both, true, false, 2) == Display::WEATHER);
    // No home: nothing to show.
    ACHECK(idle_app_pick(r, both, false, false, 1) == Display::GAMEDAY);
    // Not an app choice.
    ACHECK(idle_app_pick((uint8_t) IdleShow::CLOCK, both, true, false, 0) == Display::GAMEDAY);
    // A build without one display uses the other.
    const uint8_t fly = (uint8_t) (kGameDayOnly | (1u << (int) Display::FLIGHTS));
    const uint8_t wx = (uint8_t) (kGameDayOnly | (1u << (int) Display::WEATHER));
    ACHECK(idle_app_pick(w, fly, true, false, 0) == Display::FLIGHTS);
    ACHECK(idle_app_pick(f, fly, true, true, 0) == Display::FLIGHTS);  // no weather to fall to
    ACHECK(idle_app_pick(f, wx, true, false, 1) == Display::WEATHER);
    ACHECK(idle_app_pick(r, kGameDayOnly, true, false, 0) == Display::GAMEDAY);
  }
  ACHECK(display_effective(0, kGameDayOnly) == Display::GAMEDAY);
  ACHECK(display_effective(2, kGameDayOnly) == Display::GAMEDAY);
  ACHECK(display_effective(2, 0b101) == Display::MARKETS);
  ACHECK(display_effective(200, 0xFF) == Display::GAMEDAY);
  // A host of its own each, after Game Day's three.
  ACHECK(display_source(Display::GAMEDAY) == Source::ESPN);
  ACHECK(display_source(Display::F1) == Source::F1);
  ACHECK(display_source(Display::MARKETS) == Source::MARKETS);
  ACHECK(display_source(Display::FLIGHTS) == Source::FLIGHTS);
  ACHECK(display_source(Display::WEATHER) == Source::WEATHER);
  ACHECK(display_source(Display::GOLF) == Source::GOLF && display_source(Display::NASCAR) == Source::NASCAR);
  ACHECK(display_source(Display::CREATORS) == Source::CREATORS);
  ACHECK(display_source(Display::LAUNCHES) == Source::LAUNCHES);
  ACHECK((size_t) Source::LAUNCHES + 1 == kSourceCount && kGameSourceCount == 3);
}

void test_main_view() {
  ACHECK(main_view(Display::GAMEDAY, false, true, false) == MainView::GAMEDAY);
  ACHECK(main_view(Display::F1, false, false, false) == MainView::APP);
  // Night hours show the clock, unless the display is busy.
  ACHECK(main_view(Display::F1, false, true, false) == MainView::CLOCK);
  ACHECK(main_view(Display::F1, false, true, true) == MainView::APP);
  // The demo plays on the board, whatever the choice.
  ACHECK(main_view(Display::MARKETS, true, false, false) == MainView::GAMEDAY);
  const uint8_t off = (uint8_t) IdleShow::OFF;
  ACHECK(app_main_dim(off, true, true, false, false));
  ACHECK(!app_main_dim(off, true, true, true, false));   // busy stays lit
  ACHECK(!app_main_dim(off, true, true, false, true));   // so does a busy area
  ACHECK(!app_main_dim(off, true, false, false, false)); // never dark offline
  ACHECK(!app_main_dim(off, false, true, false, false));
  ACHECK(!app_main_dim((uint8_t) IdleShow::CLOCK, true, true, false, false));
}

void test_split_values() {
  // Appended: the old values keep their numbers.
  ACHECK((int) SplitShow::CLOCK == 4 && (int) SplitShow::GAMEDAY == 5 && (int) SplitShow::FLIGHTS == 8);
  ACHECK((int) SplitShow::WEATHER == 9 && split_of_display(Display::WEATHER) == SplitShow::WEATHER);
  ACHECK((int) SplitShow::GOLF == 10 && (int) SplitShow::NASCAR == 11 && (int) SplitShow::CREATORS == 12 &&
         (int) SplitShow::LAUNCHES == 13 && kSplitCount == 14);
  Display d = Display::F1;
  ACHECK(!split_display(SplitShow::CLOCK, d) && d == Display::F1);
  ACHECK(split_display(SplitShow::GAMEDAY, d) && d == Display::GAMEDAY);
  ACHECK(split_display(SplitShow::MARKETS, d) && d == Display::MARKETS);
  ACHECK(split_of_display(Display::FLIGHTS) == SplitShow::FLIGHTS);
  ACHECK(!area_app(SplitShow::GAMEDAY, d) && area_app(SplitShow::F1, d) && d == Display::F1);
  for (int s = 0; s <= 5; s++)
    ACHECK(split_allowed(s, kGameDayOnly));
  ACHECK(!split_allowed(6, kGameDayOnly) && !split_allowed(14, 0x1FF) && !split_allowed(-1, 0xFF));
  ACHECK(split_allowed(12, 0xFF) && !split_allowed(12, 0x7F));
  ACHECK(split_allowed(10, 0xFF) && !split_allowed(11, 0x3F));
  ACHECK(split_allowed(13, 0x1FF) && !split_allowed(13, 0xFF));
  ACHECK(split_allowed(7, 0b101) && !split_allowed(6, 0b101));
  SetOp op;
  ACHECK(parse_set("display", "3", op, 16) && op.kind == SetKind::MAIN_DISPLAY && op.value == 3);
  ACHECK(parse_set("display", "4", op, 16) && op.value == 4);
  ACHECK(parse_set("display", "6", op, 16) && op.value == 6);
  ACHECK(parse_set("display", "7", op, 16) && op.value == 7);
  ACHECK(parse_set("display", "8", op, 16) && op.value == 8 &&
         !parse_set("display", "9", op, 16) && !parse_set("display", "", op, 16));
  ACHECK(!parse_set("display", "01", op, 16) && !parse_set("display", "1 ", op, 16));
  ACHECK(parse_set("split", "12", op, 16) && op.value == 12 && parse_set("split", "13", op, 16) &&
         op.value == 13 && !parse_set("split", "14", op, 16));
  bool listed = false;
  for (const char *k : kSetKeys)
    listed = listed || std::string(k) == "display";
  ACHECK(listed);
  // Each new choice turns the area on, three wide up.
  for (int s = 5; s < kSplitCount; s++) {
    ACHECK(split_area(3, 1, (uint8_t) s).on && split_area(4, 1, (uint8_t) s).w == 128);
    ACHECK(!split_area(2, 1, (uint8_t) s).on);
    ACHECK(split_effective((uint8_t) s, SplitAt::BOTTOM) == (SplitShow) s);
  }
}

void test_area_views() {
  AreaInputs in;
  in.show = SplitShow::GAMEDAY;
  // The board's Game Day while the main area shows another.
  ACHECK(area_view(in) == AreaView::CLOCK);
  in.main_clock = true;
  ACHECK(area_view(in) == AreaView::DATE);
  in.main_clock = false;
  in.main = Display::F1;
  ACHECK(area_view(in) == AreaView::GAME);
  in.night = true;  // its own idle rules decide at night
  ACHECK(area_view(in) == AreaView::GAME);
  ACHECK(std::string(area_view_key(AreaView::GAME)) == "game" && std::string(area_view_key(AreaView::APP)) == "app");

  in = AreaInputs{};
  in.show = SplitShow::MARKETS;
  ACHECK(area_view(in) == AreaView::CLOCK);  // the firmware lacks it
  in.displays = 0b101;
  ACHECK(area_view(in) == AreaView::APP);
  in.main = Display::MARKETS;  // never on both
  ACHECK(area_view(in) == AreaView::CLOCK);
  in.main = Display::F1;
  ACHECK(area_view(in) == AreaView::APP);
  in.night = true;
  ACHECK(area_view(in) == AreaView::CLOCK);
  in.app_busy = true;
  ACHECK(area_view(in) == AreaView::APP);
  // Under the board's night clock: the date, still the night clock.
  in.app_busy = false;
  in.main_clock = true;
  ACHECK(area_view(in) == AreaView::DATE && area_clock(AreaView::DATE) && area_clock(AreaView::CLOCK));
  ACHECK(!area_clock(AreaView::APP) && !area_clock(AreaView::NONE));
  // The old choices ignore the displays.
  in = AreaInputs{};
  in.show = SplitShow::CLOCK;
  in.main = Display::F1;
  in.displays = 0xF;
  ACHECK(area_view(in) == AreaView::CLOCK);
  in.show = SplitShow::SCORES;
  in.scores = true;
  ACHECK(area_view(in) == AreaView::SCORES);
}

void test_frame_helpers() {
  // A square keeps its shape, centered in the box.
  const std::vector<float> xs = {0, 10, 10, 0, 0}, ys = {0, 0, 10, 10, 0};
  std::vector<AppPoint> sq = app_line_fit(xs, ys, AppBox{0, 8, 128, 48}, true);
  ACHECK(sq.size() == 5);
  if (sq.size() == 5) {
    ACHECK(sq[0].x == 40 && sq[0].y == 55);  // y up: the first corner low
    ACHECK(sq[1].x == 87 && sq[1].y == 55);
    ACHECK(sq[2].x == 87 && sq[2].y == 8);
    ACHECK(sq[0] == sq[4]);
  }
  // Stretched, it fills the box.
  std::vector<AppPoint> wide = app_line_fit(xs, ys, AppBox{0, 0, 64, 32}, false);
  ACHECK(wide.size() == 5 && wide[1].x == 63 && wide[2].y == 0 && wide[0].y == 31);
  // A sparkline: left to right, the high at the top.
  std::vector<AppPoint> sp = app_sparkline({1, 3, 2}, AppBox{2, 10, 61, 21});
  ACHECK(sp.size() == 3);
  if (sp.size() == 3)
    ACHECK(sp[0].x == 2 && sp[0].y == 30 && sp[1].x == 32 && sp[1].y == 10 && sp[2].x == 62 && sp[2].y == 20);
  // A flat series sits in the middle.
  std::vector<AppPoint> flat = app_sparkline({5, 5, 5}, AppBox{0, 0, 64, 21});
  ACHECK(flat.size() == 3 && flat[0].y == 10 && flat[2].y == 10);
  ACHECK(app_sparkline({5}, AppBox{0, 0, 64, 21}).empty());
  ACHECK(app_line_fit(xs, ys, AppBox{0, 0, 1, 40}, true).empty());
  // Too many points: the first and last kept, evenly between.
  std::vector<float> many_x, many_y;
  for (int i = 0; i < 500; i++) {
    many_x.push_back((float) i);
    many_y.push_back((float) (i % 7));
  }
  std::vector<AppPoint> thin = app_line_fit(many_x, many_y, AppBox{0, 0, 256, 64}, false);
  ACHECK(thin.size() == kAppLinePoints && thin.front().x == 0 && thin.back().x == 255);
  ACHECK(app_line_thin(thin, 1).empty() && app_line_thin(thin, 100).size() == kAppLinePoints);
  // Flattened inside the area, clipped.
  AppLine line;
  line.pts = {{-5, 3}, {70, 80}, {10, 10}};
  std::vector<int16_t> xy = app_line_xy(line, 64, 64);
  ACHECK(xy == std::vector<int16_t>({0, 3, 63, 63, 10, 10}));
  line.pts.resize(1);
  ACHECK(app_line_xy(line, 64, 64).empty());
  // Rows cut to six; a lone line counts too.
  AppFrame f;
  ACHECK(!app_frame_board(f));
  for (int i = 0; i < 9; i++) {
    f.rows.pos.push_back(std::to_string(i + 1));
    f.rows.name.push_back("N");
    f.rows.value_color.push_back(0xFFFFFF);
  }
  app_frame_trim(f);
  ACHECK(f.rows.pos.size() == 6 && f.rows.name.size() == 6 && f.rows.value_color.size() == 6);
  ACHECK(app_frame_board(f));
  AppFrame g;
  g.line.pts = {{0, 0}, {1, 1}};
  ACHECK(app_frame_board(g));
  // A boxed map: kept, or dropped when off or unboxed
  auto photo = [](const char *url, int w, int h) {
    AppFrame p;
    p.photo.url = url;
    p.photo.w = (uint8_t) w;
    p.photo.h = (uint8_t) h;
    app_frame_trim(p);
    return p.photo;
  };
  ACHECK(photo("https://a/b.png", 56, 21).w == 56);
  ACHECK(photo("https://a/b.png", 56, 0).url.empty() && photo("", 56, 21).w == 0);
  ACHECK(photo("https://a/b.png", kAppPhotoMaxW + 1, 21).url.empty());
}

// Full screen: the rows become labels at their own pitch.
void test_rows_texts() {
  AppFrame f;
  f.rows.title = "Drivers";
  f.rows.status = "Round 20";
  f.rows.status_color = 0x00FF00;
  for (int i = 0; i < 10; i++) {
    f.rows.pos.push_back(std::to_string(i + 1));
    f.rows.name.push_back("Name");
    f.rows.value.push_back(i < 3 ? "1W" : "");
    f.rows.detail.push_back("99");
    f.rows.name_color.push_back(0xFF0000);
    f.rows.value_color.push_back(0xA0A0A0);
  }
  app_rows_texts(f, 128, 11, 11);
  ACHECK(f.rows.name.empty() && f.rows.title.empty() && f.rows.status.empty());
  ACHECK(f.texts.size() == 2 + 10 * 3 + 3);
  ACHECK(f.texts[0].text == "Drivers" && f.texts[0].x == 2 && f.texts[0].y == 0 && f.texts[0].align == AppAlign::LEFT);
  ACHECK(f.texts[1].text == "Round 20" && f.texts[1].align == AppAlign::RIGHT && f.texts[1].color == 0x00FF00);
  const AppText &last = f.texts.back();
  ACHECK(last.text == "99" && last.y == 11 + 9 * 11 && last.x == 94 && last.align == AppAlign::RIGHT);
  // The leaderboard's dimmer place and name, as gd_board draws them
  ACHECK(f.texts[2].text == "1" && f.texts[2].color == 0x777777 && f.texts[3].color == 0xE60000);
  ACHECK(app_frame_board(f));
  // A display's own columns keep their colors.
  AppFrame own;
  own.rows.name = {"AAPL"};
  own.rows.name_color = {0xFFFFFF};
  own.rows.cols = {0, 0, 9, 30, 39, 49, 88, 40};
  app_rows_texts(own, 128, 8, 16);
  ACHECK(own.texts.size() == 1 && own.texts[0].x == 9 && own.texts[0].y == 8 && own.texts[0].color == 0xFFFFFF);
}

void test_rows_geom() {
  // The same places gameday-live.yaml gives the board's rows.
  const RowsGeom one = rows_geom(64);
  ACHECK(!one.wide && one.status.w == 64 && one.pos.x == 0 && one.name.x == 12 && one.name.w == 35);
  ACHECK(one.value.x == 49 && one.value.w == 15 && one.name_no_value == 52);
  const RowsGeom two = rows_geom(128);
  ACHECK(two.wide && two.title.x == 2 && two.title.w == 124 && two.status.w == 126);
  ACHECK(two.pos.x == 2 && two.name.x == 16 && two.name.w == 55 && two.value.x == 74 && two.detail.x == 94);
  const RowsGeom four = rows_geom(256);
  ACHECK(four.pos.x == 66 && four.detail.x == 158 && four.title.w == 252);
  ACHECK(rows_y(0) == 8 && rows_y(5) == 48);
  // Golf and racing keep the leaderboard's own cells.
  const RowsCells golf = rows_cells(64, true, {});
  ACHECK(!golf.own && golf.cell[0].x == 0 && golf.cell[1].w == 35 && golf.cell[2].x == 49 && golf.cell[2].w == 15);
  ACHECK(golf.cell[3].w == 0);
  const RowsCells race = rows_cells(64, false, {});
  ACHECK(race.cell[1].w == 52 && race.cell[2].w == 0 && race.cell[3].w == 0);
  const RowsCells wide = rows_cells(128, false, {});
  ACHECK(wide.cell[0].x == 2 && wide.cell[1].w == 55 && wide.cell[2].w == 15 && wide.cell[3].x == 94);
  ACHECK(wide.cell[3].w == 30 && rows_cells(256, true, {}).cell[3].x == 158);
}

void test_units() {
  // US and UK: miles and mph; US alone: Fahrenheit.
  ACHECK(tz_miles(0) && tz_fahrenheit(0) && tz_miles(6) && tz_fahrenheit(6));
  ACHECK(tz_miles(10) && !tz_fahrenheit(10));
  ACHECK(!tz_miles(7) && !tz_fahrenheit(7) && !tz_miles(13) && !tz_miles(-1) && !tz_fahrenheit(200));
  // Every Canadian row: Celsius and km
  for (int tz = 14; tz <= 17; tz++)
    ACHECK(strncmp(kTimezones[tz].name, "Canada ", 7) == 0 && !tz_miles(tz) && !tz_fahrenheit(tz));
}

void test_hosts() {
  ACHECK(url_host("https://API.Example.com:8443/v1?x=1") == "api.example.com");
  ACHECK(url_host("http://example.com") == "example.com");
  ACHECK(url_host("https://example.com/path") == "example.com");
  ACHECK(url_source("https://site.api.espn.com/apis/site/v2/sports/football/nfl/scoreboard") == Source::ESPN);
  ACHECK(url_source("https://statsapi.mlb.com/api/v1/schedule") == Source::MLB_STATS);
  ACHECK(url_source("https://lscluster.hockeytech.com/feed/") == Source::HOCKEYTECH);
  ACHECK(url_source("https://api.example.com/x") == Source::ESPN);
}

void test_timing() {
  ACHECK(app_due(5000, 0, 60000));
  ACHECK(!app_due(5000, 1, 60000) && app_due(60001, 1, 60000));
  ACHECK(app_due(0x00000100u, 0xFFFFFF00u, 0x100));  // across the wrap
  AppTimes t;
  ACHECK(t.expect(Display::F1) == AppTimes::kFirstMs);
  t.took(Display::F1, 1200, true);
  ACHECK(t.expect(Display::F1) == 2200);
  t.took(Display::F1, 900, false);  // a quick failure says nothing
  ACHECK(t.expect(Display::F1) == 2200);
  t.took(Display::F1, 9000, false);  // a slow one does
  ACHECK(t.expect(Display::F1) == 10000);
  t.skip(Display::F1);
  t.cycle();
  ACHECK(t.ms[(int) Display::F1] == 9000 - 9000 / 8);
  t.started(Display::F1);
  t.cycle();
  ACHECK(t.ms[(int) Display::F1] == 9000 - 9000 / 8);
  t.took(Display::MARKETS, 999999, true);
  ACHECK(t.ms[(int) Display::MARKETS] == AppTimes::kMaxMs);
}

// A stand-in display: a number from a small JSON body.
class TestApp final : public App {
 public:
  struct Prefs {
    uint8_t unit;
  };
  Prefs saved{0};
  int value{0}, pending{0};
  bool got{false}, on_screen{false};
  Display id() const override { return Display::MARKETS; }
  const char *const *hosts() const override {
    static const char *const kHosts[] = {"example.com", nullptr};
    return kHosts;
  }
  void *prefs() override { return &this->saved; }
  size_t prefs_size() const override { return sizeof(Prefs); }
  const char *const *set_keys() const override {
    static const char *const kKeys[] = {"testunit", nullptr};
    return kKeys;
  }
  AppSet set(const std::string &key, const std::string &v) override {
    if (key != "testunit" || v.size() != 1 || v[0] < '0' || v[0] > '1')
      return AppSet::REFUSED;
    const uint8_t u = (uint8_t) (v[0] - '0');
    if (u == this->saved.unit)
      return AppSet::SAME;
    this->saved.unit = u;
    return AppSet::CHANGED;
  }
  void state(JsonObject out, int64_t /*now*/) const override { out["v"] = this->value; }
  void shown(bool on) override { this->on_screen = on; }
  uint32_t poll_ms(int64_t) const override { return this->got ? 60000 : 0; }
  bool request(int64_t, AppRequest &out) override {
    out.url = "https://api.example.com/v1/price?unit=" + std::to_string(this->saved.unit);
    out.headers.push_back({"User-Agent", "gameday-scoreboard"});
    return true;
  }
  bool parse(AppStream &in, int64_t) override {
    JsonDocument doc;
    if (deserializeJson(doc, in))
      return false;
    this->pending = doc["price"] | -1;
    return this->pending >= 0;
  }
  void apply(bool ok, int64_t) override {
    if (ok) {
      this->value = this->pending;
      this->got = true;
    }
  }
  void frame(int w, int h, int64_t, AppFrame &out) const override {
    out.rows.title = "PRICE";
    out.rows.pos.push_back("1");
    out.rows.name.push_back("TEST");
    out.rows.value.push_back(std::to_string(this->value));
    out.rows.value_color.push_back(0x2ED573);
    out.rows.name_color.push_back(0xFFFFFF);
    out.ticker = "TEST " + std::to_string(this->value);
    out.spans.push_back({"TEST", 0x2ED573});
    out.line.pts = app_sparkline({1, 2, 3}, AppBox{0, 8, (int16_t) w, (int16_t) (h - 16)});
  }
};

void test_app_slots() {
  AppSlots slots;
  ACHECK(slots.mask() == kGameDayOnly && slots.get(Display::F1) == nullptr);
  TestApp a;
  ACHECK(app_register(slots, &a));
  ACHECK(!app_register(slots, &a));  // its slot is taken
  ACHECK(!app_register(slots, nullptr));
  ACHECK(slots.mask() == 0b101 && slots.get(Display::MARKETS) == &a);
  ACHECK(std::string(slots.get(Display::MARKETS)->hosts()[0]) == "example.com");
  ACHECK(app_for_key(slots, "testunit") == Display::MARKETS && app_for_key(slots, "split") == Display::GAMEDAY);
  ACHECK(!a.lit(0));  // busy's answer by default

  // Through the interface, as the firmware runs it.
  ACHECK(a.set("testunit", "1") == AppSet::CHANGED && a.set("testunit", "1") == AppSet::SAME);
  ACHECK(a.set("testunit", "7") == AppSet::REFUSED && a.saved.unit == 1);
  ACHECK(app_due(1000, 0, a.poll_ms(0)));
  AppRequest req;
  ACHECK(a.request(0, req) && req.url == "https://api.example.com/v1/price?unit=1" && req.body.empty());
  AppTextStream body("{\"price\": 42, \"extra\": [1, 2, 3]}");
  ACHECK(a.parse(body, 0));
  ACHECK(a.value == 0);  // nothing shows before apply
  a.apply(true, 0);
  ACHECK(a.value == 42 && a.poll_ms(0) == 60000);
  AppTextStream bad("not json");
  ACHECK(!a.parse(bad, 0));
  a.apply(false, 0);
  ACHECK(a.value == 42);
  AppFrame f;
  a.frame(128, 64, 0, f);
  app_frame_trim(f);
  ACHECK(app_frame_board(f) && f.rows.value[0] == "42" && f.line.pts.size() == 3);
  ACHECK(app_line_xy(f.line, 128, 64).size() == 6);
  JsonDocument doc;
  a.state(doc[display_key(a.id())].to<JsonObject>(), 0);
  ACHECK(doc["markets"]["v"].as<int>() == 42);
}

// Sixteen displays fit the mask and the skipped bits.
void test_wide_mask() {
  ACHECK((std::is_same<decltype(AppSlots{}.mask()), uint16_t>::value));
  ACHECK((std::is_same<decltype(AppTimes::skipped), uint16_t>::value));
  ACHECK((std::is_same<decltype(AreaInputs::displays), uint16_t>::value));
  ACHECK(display_has(0xFFFF, kDisplayCount - 1) && !display_has(0xFFFF, kDisplayCount));
  ACHECK(split_allowed(kSplitCount - 1, 0xFFFF) && !split_allowed(kSplitCount, 0xFFFF));
  // Bits past the eighth survive skip and started.
  AppTimes t;
  t.skipped = 0x0100;
  t.skip(Display::F1);
  ACHECK(t.skipped == 0x0102);
  t.started(Display::F1);
  ACHECK(t.skipped == 0x0100);
  // Saved display bytes read as before.
  for (int d = 0; d < kDisplayCount; d++) {
    ACHECK(display_effective((uint8_t) d, 0xFFFF) == (Display) d);
    ACHECK(display_effective((uint8_t) d, kGameDayOnly) == Display::GAMEDAY);
  }
  ACHECK(display_effective(255, 0xFFFF) == Display::GAMEDAY);
}

// A display whose every read is ESPN's.
class EspnApp final : public App {
 public:
  bool espn{true};
  Display id() const override { return Display::F1; }
  const char *const *hosts() const override {
    static const char *const kHosts[] = {nullptr};
    return kHosts;
  }
  bool reads_espn() const override { return this->espn; }
  uint32_t poll_ms(int64_t) const override { return 60000; }
  bool request(int64_t, AppRequest &out) override {
    out.url = "https://site.api.espn.com/apis/v2/scoreboard/header?sport=golf&league=pga";
    return true;
  }
  void apply(bool, int64_t) override {}
  void frame(int, int, int64_t, AppFrame &) const override {}
};

void test_espn_wait() {
  EspnApp a;
  HostWait w;
  // Game Day's ESPN wait holds it.
  ACHECK(app_read_due(a, true, false, w, 0, 0, 1000, 0));
  ACHECK(!app_read_due(a, true, false, w, 30000, 0, 1000, 0));
  ACHECK(!app_read_due(a, false, true, w, 1, 0, 1000, 0));
  // Other hosts' displays read on.
  a.espn = false;
  ACHECK(app_read_due(a, true, false, w, 30000, 0, 1000, 0));
  // Only ESPN's 403 or 429 starts Game Day's wait.
  const std::string url = "https://site.api.espn.com/apis/v2/scoreboard/header?sport=racing&league=nascar-premier";
  ACHECK(app_refused_espn(url, 429));
  ACHECK(app_refused_espn(url, 403));
  ACHECK(app_refused_espn("https://sports.core.api.espn.com/v2/x", 429));
  ACHECK(!app_refused_espn(url, 500) && !app_refused_espn(url, 200) && !app_refused_espn(url, 404));
  ACHECK(!app_refused_espn("https://api.jolpi.ca/ergast/f1/current/next.json", 429));
  ACHECK(!app_refused_espn("https://notespn.com/x", 429));
  // The board's ESPN read due sooner waits too
  ACHECK(app_refusal_moves_board(true, 30000, 1000, 600000));
  ACHECK(!app_refusal_moves_board(false, 30000, 1000, 600000));
  ACHECK(!app_refusal_moves_board(true, 700000, 1000, 600000));
  ACHECK(app_refusal_moves_board(true, 0xFFFFFF00u + 30000, 0xFFFFFF00u, 600000));
  // Whole seconds, rounded up.
  app_env().espn_wait_ms = 0;
  ACHECK(app_espn_wait_until(100) == 0);
  app_env().espn_wait_ms = 1500;
  ACHECK(app_espn_wait_until(100) == 102);
  app_env().espn_wait_ms = 0;
}

void test_health_apps() {
  std::string out = "{";
  health_app_json(out, "f1", 200, -1);  // none read yet
  health_app_json(out, nullptr, 200, 7);
  ACHECK(out == "{");
  health_app_json(out, "f1", 200, 7);
  health_app_json(out, "markets", 999, 4000000000LL);
  out += "}";
  JsonDocument doc;
  out[1] = ' ';  // the leading comma
  ACHECK(!deserializeJson(doc, out));
  ACHECK(doc["f1"].as<int>() == 200 && doc["f1_ago"].as<int>() == 7);
  ACHECK(doc["markets"].as<int>() == 999 && doc["markets_ago"].as<int64_t>() == 4000000000LL);
  ACHECK(doc["flights"].isNull());
}


void test_team_summary() {
  const uint8_t both = (uint8_t) (kGameDayOnly | (1u << (int) Display::WEATHER) | (1u << (int) Display::FLIGHTS));
  const uint8_t r = (uint8_t) IdleShow::ROTATE, t = (uint8_t) IdleShow::TEAMS;
  // Weather 120 s, flights 120 s, then 3 teams at 20 s: a 300 s cycle.
  RotTurn turn;
  auto pick = [&](uint8_t show, int64_t now, int teams, bool home = true) {
    return idle_pick(show, both, home, false, now, 120, teams, 20, kRotDefault, false, false, false, &turn);
  };
  ACHECK(pick(r, 3000, 3).app == Display::WEATHER && pick(r, 3000, 3).team == -1);
  ACHECK(pick(r, 3000, 3).cycle == 300);
  ACHECK(pick(r, 3119, 3).app == Display::WEATHER);
  ACHECK(pick(r, 3120, 3).app == Display::FLIGHTS);
  ACHECK(pick(r, 3240, 3).team == 0 && pick(r, 3240, 3).app == Display::GAMEDAY);
  ACHECK(pick(r, 3260, 3).team == 1);
  ACHECK(pick(r, 3299, 3).team == 2);
  ACHECK(pick(r, 3300, 3).app == Display::WEATHER);
  // No teams: weather and flights as before.
  turn = RotTurn{};
  ACHECK(pick(r, 0, 0).app == Display::WEATHER && pick(r, 120, 0).app == Display::FLIGHTS && pick(r, 120, 0).team == -1);
  ACHECK(pick(r, 240, 0).app == Display::WEATHER);
  // No home: the teams alone.
  turn = RotTurn{};
  ACHECK(pick(r, 0, 2, false).team == 0 && pick(r, 25, 2, false).team == 1);
  ACHECK(pick(r, 40, 2, false).team == 0);
  turn = RotTurn{};
  ACHECK(pick(r, 0, 0, false).app == Display::GAMEDAY && turn.bit == -1);
  // Teams only, home or not.
  ACHECK(pick(t, 0, 2).team == 0 && pick(t, 20, 2).team == 1 && pick(t, 40, 2).team == 0);
  ACHECK(pick(t, 5, 0).team == -1 && pick(t, 5, 0).app == Display::GAMEDAY);
  // Weather alone ignores teams.
  ACHECK(pick((uint8_t) IdleShow::WEATHER, 3240, 3).app == Display::WEATHER);
  // Rotating's picked pages: flights, clock, scores and logo.
  auto rot = [&](uint16_t pages, int64_t now, bool empty = false, const int *secs = nullptr) {
    return idle_pick(r, both, true, empty, now, 120, 2, 20, pages, false, false, false, &turn, secs);
  };
  const uint16_t fcsl = kRotFlights | kRotClock | kRotScores | kRotLogo;
  turn = RotTurn{};
  ACHECK(rot(fcsl, 0).app == Display::FLIGHTS);
  ACHECK(rot(fcsl, 120).view == IdleView::CLOCK && rot(fcsl, 120).app == Display::GAMEDAY);
  ACHECK(rot(fcsl, 240).view == IdleView::SCORES && rot(fcsl, 360).view == IdleView::LOGO);
  ACHECK(rot(fcsl, 480).app == Display::FLIGHTS && rot(fcsl, 480).team == -1);
  // No planes: flights is skipped, the clock comes up.
  ACHECK(rot(fcsl, 600, true).view == IdleView::CLOCK);
  turn = RotTurn{};
  ACHECK(rot(kRotWeather | kRotFlights, 0, true).app == Display::WEATHER);
  ACHECK(rot(kRotWeather | kRotFlights, 120, true).app == Display::WEATHER && turn.start == 120);
  // Flights alone with none near: the clock.
  turn = RotTurn{};
  ACHECK(rot(kRotFlights, 0, true).app == Display::GAMEDAY && rot(kRotFlights, 0, true).cycle == 0);
  // Teams and the clock: 2 teams at 20 s, then 120 s.
  turn = RotTurn{};
  ACHECK(rot(kRotTeams | kRotClock, 0).team == 0);
  ACHECK(rot(kRotTeams | kRotClock, 25).team == 1 && rot(kRotTeams | kRotClock, 40).view == IdleView::CLOCK);
  ACHECK(rot(kRotTeams | kRotClock, 160).team == 0);
  // Teams unpicked: no team pages.
  turn = RotTurn{};
  ACHECK(rot(kRotWeather, 3000).app == Display::WEATHER && rot(kRotWeather, 3000).team == -1);
  // A time per page: weather 60 s, flights 15 s, clock default.
  int secs[kRotBits];
  for (int &v : secs)
    v = 0;
  secs[0] = 60;
  secs[1] = 15;
  const uint16_t wfc = kRotWeather | kRotFlights | kRotClock;
  turn = RotTurn{};
  ACHECK(rot(wfc, 1000, false, secs).app == Display::WEATHER && rot(wfc, 1000, false, secs).cycle == 195);
  ACHECK(rot(wfc, 1059, false, secs).app == Display::WEATHER && rot(wfc, 1060, false, secs).app == Display::FLIGHTS);
  ACHECK(rot(wfc, 1074, false, secs).app == Display::FLIGHTS && rot(wfc, 1075, false, secs).view == IdleView::CLOCK);
  // A longer time mid-turn doesn't stretch the turn.
  secs[3] = 300;
  ACHECK(rot(wfc, 1194, false, secs).view == IdleView::CLOCK && rot(wfc, 1195, false, secs).app == Display::WEATHER);
  // Nor does a shorter one cut it.
  secs[0] = 10;
  ACHECK(rot(wfc, 1250, false, secs).app == Display::WEATHER && rot(wfc, 1255, false, secs).app == Display::FLIGHTS);
  // A page gone mid-turn: the next one now.
  ACHECK(rot(wfc, 1260, true, secs).view == IdleView::CLOCK && turn.start == 1260);
  // The clock set back: a fresh turn.
  ACHECK(rot(wfc, 500, false, secs).app == Display::WEATHER && turn.start == 500);
  // Saved times
  ACHECK(rot_time_byte(0) == kRotTimeDefault && rot_time_byte(-1) == kRotTimeRound);
  ACHECK(rot_time_seconds(rot_time_byte(30)) == 30 && rot_time_seconds(rot_time_byte(3)) == kRotTimeMin);
  ACHECK(rot_time_seconds(rot_time_byte(5000)) == kRotTimeMax && rot_time_seconds(rot_time_byte(47)) == 45);
  ACHECK(rot_time_seconds(0) == 0 && rot_time_seconds(kRotTimeRound) == -1 && rot_time_seconds(200) == 0);
  ACHECK(rot_turn_seconds(0, rot_time_byte(20), 120, 62) == 20 && rot_turn_seconds(0, 0, 120, 62) == 120);
  // One round: weather, flights, calendar only, when known.
  ACHECK(rot_turn_seconds(0, kRotTimeRound, 120, 62) == 62 && rot_turn_seconds(0, kRotTimeRound, 120, 0) == 120);
  ACHECK(rot_turn_seconds(8, kRotTimeRound, 120, 16) == 16 && rot_turn_seconds(7, kRotTimeRound, 120, 16) == 120);
  ACHECK(idle_rot_pages(0) == kRotDefault && idle_rot_pages(idle_rot_byte(9)) == 9);
  ACHECK(idle_rot_pages(kRotSaved) == kRotDefault && idle_rot_pages(9) == kRotDefault);

  // Bayern in the Bundesliga and the Champions League: one page.
  const uint8_t bund = (uint8_t) League::BUND, ucl = (uint8_t) League::UCL;
  ACHECK(same_club(bund, 132, ucl, 132) && same_club((uint8_t) League::EPL, 359, ucl, 359));
  ACHECK(!same_club(bund, 132, bund, 132) && !same_club(bund, 132, ucl, 124));
  ACHECK(!same_club((uint8_t) League::NFL, 132, ucl, 132));
  ACHECK(club_page_first(bund, ucl) && !club_page_first(ucl, bund));
  TeamCard league_card, cup_card;
  league_card.place = "1st BUND";
  league_card.kickoff = 2000;
  league_card.next_opp = "BMG";
  league_card.last.valid = true;
  league_card.last.epoch = 900;
  league_card.last.opp_abbr = "SGE";
  cup_card.place = "3rd UCL";
  cup_card.kickoff = 1500;
  cup_card.next_opp = "RMA";
  cup_card.next_side = true;
  cup_card.last.valid = true;
  cup_card.last.epoch = 1000;
  cup_card.last.opp_abbr = "PSG";
  merge_card(league_card, cup_card);
  ACHECK(league_card.next_opp == "RMA" && league_card.kickoff == 1500 && league_card.next_side);
  ACHECK(league_card.last.opp_abbr == "PSG" && league_card.place == "1st BUND");
  // A later cup game leaves the sooner one.
  cup_card.kickoff = 3000;
  cup_card.next_opp = "INT";
  merge_card(league_card, cup_card);
  ACHECK(league_card.next_opp == "RMA");
  ACHECK(team_page_seconds(0) == kTeamPageDefault && team_page_seconds(1) == kTeamPageMin &&
         team_page_seconds(200) == kTeamPageMax && team_page_seconds(30) == 30);

  // Hidden once the season is over.
  const int64_t now = 1800000000;
  ACHECK(team_card_due(true, GameState::PRE, now + 3600, now, 0));
  ACHECK(team_card_due(true, GameState::IN, now - 3600, now, kSeasonHorizon));
  ACHECK(!team_card_due(true, GameState::POST, now - 3600, now, 0));
  ACHECK(!team_card_due(false, GameState::PRE, now + 3600, now, 0));
  ACHECK(!team_card_due(true, GameState::PRE, now + kSeasonHorizon + 86400, now, kSeasonHorizon));

  // Day and time labels.
  struct tm n{};
  n.tm_year = 126;
  n.tm_mon = 11;
  n.tm_mday = 7;
  n.tm_hour = 9;
  n.tm_wday = 1;  // Mon Dec 7 2026
  struct tm k = n;
  k.tm_mday = 13;
  k.tm_wday = 0;
  k.tm_hour = 13;
  ACHECK(summary_when(k, n, false) == "Su 1PM");
  k.tm_hour = 19;
  k.tm_min = 30;
  ACHECK(summary_when(k, n, false) == "Su 7:30P");
  ACHECK(summary_when(k, n, true) == "Su TBD");
  k.tm_mday = 14;
  k.tm_wday = 1;
  ACHECK(summary_when(k, n, false) == "Dec 14");
  k.tm_hour = 0;
  k.tm_min = 5;
  ACHECK(summary_time(k) == "12:05A");

  LastResult w;
  w.valid = true;
  w.us = 31;
  w.them = 24;
  w.result = 'W';
  ACHECK(summary_score(w, 8) == "W 31-24");
  w.us = 108;
  w.them = 112;
  w.result = 'L';
  ACHECK(summary_score(w, 8) == "L108-112");
  ACHECK(summary_opp(true, "MIA") == "vs MIA" && summary_opp(false, "KC") == "@ KC");

  // A finished game as the last result.
  GameSnapshot g;
  g.valid = true;
  g.state = GameState::POST;
  g.completed = true;
  g.opp_abbr = "NE";
  g.team_score = 24;
  g.opp_score = 26;
  LastResult seen;
  ACHECK(last_of(g, seen) && seen.result == 'L' && !seen.home && seen.opp_abbr == "NE");
  g.completed = false;  // postponed
  ACHECK(!last_of(g, seen));

  // The frame: logo, labels, page count.
  TeamCard c;
  c.league = 0;
  c.espn_id = 2;
  c.abbr = "BUF";
  c.record = "9-4";
  c.color = 0x2060FF;
  c.place = "2nd Metro";
  c.last = w;
  c.last.opp_abbr = "OKC";
  c.next_opp = "KC";
  c.next_side = true;
  AppFrame f;
  team_summary_frame(c, "Su 1PM", 64, 64, f,
                     [](const char *, uint8_t, uint8_t, char *, size_t) -> size_t { return 0; });
  ACHECK(f.icons.size() == 1 && f.icons[0].x == 0 && f.icons[0].y == 0 && std::string(f.icons[0].key) == "0:2");
  ACHECK(f.icons[0].alt >= 0 && f.texts[f.icons[0].alt].text == "BUF");
  ACHECK(f.bar.w == 64 && f.bar.h == 32);
  bool page = false, when = false, opp = false, group = false;
  for (const AppText &x : f.texts) {
    page = page || (x.text == "2nd" && x.y == 17);
    group = group || (x.text == "Metro" && x.y == 25);
    when = when || (x.text == "Su 1PM" && x.y == 48);
    opp = opp || x.text == "@ KC";
    ACHECK(x.x >= 0 && x.x + x.w <= 64 && x.y >= 0 && x.y + 8 <= 64);
  }
  ACHECK(page && group && when && opp);
  ACHECK(app_frame_board(f));
  std::string rank, grp;
  summary_place("1st", rank, grp);
  ACHECK(rank == "1st" && grp.empty());
  summary_place("", rank, grp);
  ACHECK(rank.empty() && grp.empty());
  // A past week's finals: the newest with us.
  std::vector<Final> finals(3);
  finals[0].kickoff_epoch = 100;
  finals[0].away_id = 4;  // NYR at PHI
  finals[0].home_id = 15;
  finals[0].away_abbr = "NYR";
  finals[0].home_abbr = "PHI";
  finals[0].away_score = 3;
  finals[0].home_score = 2;
  finals[1] = finals[0];
  finals[1].kickoff_epoch = 50;
  finals[2].kickoff_epoch = 200;
  finals[2].away_id = 1;
  finals[2].home_id = 5;
  LastResult got;
  ACHECK(last_from_finals(finals, 4, got) && got.epoch == 100 && got.result == 'W' && !got.home && got.opp_abbr == "PHI");
  ACHECK(got.us == 3 && got.them == 2);
  ACHECK(last_from_finals(finals, 15, got) && got.result == 'L' && got.home && got.opp_abbr == "NYR");
  ACHECK(!last_from_finals(finals, 99, got));
  // Centered on a wider area.
  AppFrame wide;
  team_summary_frame(c, "", 128, 64, wide, nullptr);
  ACHECK(wide.icons.empty() && wide.bar.x == 32);
}

}  // namespace

int run_app_tests(int &total_checks) {
  test_displays();
  test_main_view();
  test_split_values();
  test_area_views();
  test_frame_helpers();
  test_rows_geom();
  test_rows_texts();
  test_units();
  test_hosts();
  test_timing();
  test_app_slots();
  test_health_apps();
  test_team_summary();
  test_wide_mask();
  test_espn_wait();
  total_checks += checks;
  return failures;
}
