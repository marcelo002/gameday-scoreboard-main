// Today's calendar page.
#include <cstdio>
#include <string>
#include <vector>

#include "calendar.h"
#include "team_summary.h"

using namespace espn;

namespace {

int checks = 0;
int failures = 0;

#define CCHECK(cond)                                              \
  do {                                                            \
    checks++;                                                     \
    if (!(cond)) {                                                \
      failures++;                                                 \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
    }                                                             \
  } while (0)

bool has_text(const AppFrame &f, const std::string &s) {
  for (const AppText &t : f.texts)
    if (t.text == s)
      return true;
  return false;
}

const AppText *find_text(const AppFrame &f, const std::string &s) {
  for (const AppText &t : f.texts)
    if (t.text == s)
      return &t;
  return nullptr;
}

// Nothing reaches the ticker's rows.
bool clear_of_ticker(const AppFrame &f, int h) {
  for (const AppText &t : f.texts)
    if (t.y + 8 > h - 9)
      return false;
  return true;
}

const char *kToday =
    "cyan|15:30|17:00|Max's Holiday Shop\n"
    "blue|||Recycling\n"
    "orange|||Dentist Appointment\n"
    "purple|||Marcus&Roseana trip to Reston\n";

void test_parse() {
  const Agenda a = cal_parse(kToday, "Sat 8:30A|Swim Lesson", 20261210);
  CCHECK(a.day == 20261210);
  CCHECK(a.events.size() == 4);
  // All-day first, in the order sent
  CCHECK(a.events[0].title == "Recycling" && a.events[0].start == -1);
  CCHECK(a.events[2].title == "Marcus&Roseana trip to Reston");
  CCHECK(a.events[3].start == 930 && a.events[3].end == 1020 && a.events[3].color == 0x28D2E6);
  CCHECK(a.next_when == "Sat 8:30A" && a.next_title == "Swim Lesson");
  // Bad times, bare lines, blanks
  const Agenda b = cal_parse("red|9:5|10:00|Odd\n\nJust a title\n|25:00||Late\n#FF8000|7:00|6:00|Back", "", 1);
  CCHECK(b.events.size() == 4);
  CCHECK(b.events[0].title == "Odd" && b.events[0].start == -1 && b.events[0].end == -1);
  CCHECK(b.events[1].title == "Just a title" && b.events[1].color == kCalColor);
  CCHECK(b.events[2].title == "Late" && b.events[2].start == -1);
  CCHECK(b.events[3].start == 420 && b.events[3].end == 420 && b.events[3].color == 0xFF8000);
  // A pipe in the title stays
  CCHECK(cal_parse("cyan|||A|B", "", 1).events[0].title == "A|B");
  // Capped
  std::string many;
  for (int i = 0; i < 40; i++)
    many += "cyan|10:00|11:00|Event\n";
  CCHECK(cal_parse(many, "", 1).events.size() == kCalEvents);
  CCHECK(cal_parse("", "Tomorrow", 1).next_title == "Tomorrow");
}

void test_when() {
  CalEvent e;
  e.start = 930;
  e.end = 1020;
  CCHECK(cal_when(e, 600, 12) == "3:30-5:00P");
  CCHECK(cal_when(e, 960, 12) == "NOW to 5:00P");
  e.start = 715;
  e.end = 865;
  CCHECK(cal_when(e, 0, 12) == "11:55A-2:25P");
  e.start = 630;
  e.end = 750;
  CCHECK(cal_when(e, 0, 12) == "10:30A");  // "10:30A-12:30P" too long
  CCHECK(cal_when(e, 700, 12) == "NOW-12:30P");
  e.start = 0;
  e.end = 60;
  CCHECK(cal_when(e, 1000, 12) == "12:00-1:00A");
  e.end = 0;
  CCHECK(cal_when(e, 1000, 12) == "12:00A");
}

void test_pages() {
  const Agenda a = cal_parse(kToday, "", 1);
  // 2 PM: one page
  std::vector<CalPage> p = cal_pages(a, 840, 64);
  CCHECK(p.size() == 1 && p[0].allday.size() == 3 && p[0].timed.size() == 1);
  // After 5 PM the shop is gone
  p = cal_pages(a, 1020, 64);
  CCHECK(p.size() == 1 && p[0].timed.empty());
  // A busy day: 4 all-day, 10 timed
  std::string busy = "a|||One\nb|||Two\nc|||Three\nd|||Four\n";
  for (int i = 0; i < 10; i++) {
    char line[48];
    snprintf(line, sizeof line, "cyan|%02d:00|%02d:30|Event %d\n", 8 + i, 8 + i, i);
    busy += line;
  }
  const Agenda b = cal_parse(busy, "", 1);
  p = cal_pages(b, 0, 64);
  CCHECK((int) p.size() == kCalPagesMax);
  CCHECK(p[0].allday.size() == 2 && p[0].more_allday == 2 && p[0].timed.size() == 1);
  CCHECK(p[1].timed.size() == 2 && p[2].timed.size() == 2);
  // 7 slots: 6 shown and the rest counted
  CCHECK(p[3].timed.size() == 1 && p[3].more == 4 && p[3].next != nullptr && p[3].next->start == 14 * 60);
  // No all-day: two on the first page
  const Agenda c = cal_parse("cyan|08:00|09:00|A\ncyan|10:00|11:00|B\ncyan|12:00|13:00|C", "", 1);
  p = cal_pages(c, 0, 64);
  CCHECK(p.size() == 2 && p[0].timed.size() == 2 && p[1].timed.size() == 1);
  CCHECK(cal_pages(cal_parse("", "", 1), 0, 64).empty());
}

void test_frames() {
  const Agenda a = cal_parse(kToday, "", 1);
  AppFrame f;
  cal_frame(a, 960, 0, "THU DEC 10", 64, 64, f);
  CCHECK(has_text(f, "THU DEC 10") && has_text(f, "Recycling") && has_text(f, "NOW to 5:00P"));
  CCHECK(clear_of_ticker(f, 64));
  // Squares for all-day; no dots for one page
  CCHECK(f.art.size() == 3 && f.line.pts.size() == 2);
  const AppText *shop = find_text(f, "Max's Holiday Shop");
  CCHECK(shop != nullptr && shop->scroll);
  const AppText *rec = find_text(f, "Recycling");
  CCHECK(rec != nullptr && !rec->scroll && rec->x == 5);
  // Busy: every page clear of the ticker, dots on top
  std::string busy = "a|||One\nb|||Two\nc|||Three\nd|||Four\n";
  for (int i = 0; i < 10; i++) {
    char line[48];
    snprintf(line, sizeof line, "cyan|%02d:00|%02d:30|Event %d\n", 8 + i, 8 + i, i);
    busy += line;
  }
  const Agenda b = cal_parse(busy, "", 1);
  for (int pg = 0; pg < kCalPagesMax; pg++) {
    AppFrame g;
    cal_frame(b, 0, pg, "SAT DEC 12", 64, 64, g);
    CCHECK(clear_of_ticker(g, 64));
    CCHECK(g.art.size() >= (size_t) kCalPagesMax && g.art.size() <= kAppArt);
    CCHECK(g.texts.size() <= kAppTexts);
  }
  AppFrame last;
  cal_frame(b, 0, 3, "SAT DEC 12", 64, 64, last);
  CCHECK(has_text(last, "+4 more") && has_text(last, "next 2:00P"));
  AppFrame first;
  cal_frame(b, 0, 4, "SAT DEC 12", 64, 64, first);  // wraps
  CCHECK(has_text(first, "+2 all-day"));
  // Empty day, and a day that's over
  AppFrame e;
  cal_frame(cal_parse("", "Sat 8:30A|Swim Lesson", 1), 0, 0, "FRI DEC 11", 64, 64, e);
  CCHECK(has_text(e, "Nothing") && has_text(e, "Sat 8:30A") && has_text(e, "Swim Lesson"));
  CCHECK(clear_of_ticker(e, 64));
  AppFrame d;
  cal_frame(cal_parse("cyan|08:00|09:00|Gym", "", 1), 600, 0, "FRI DEC 11", 64, 64, d);
  CCHECK(has_text(d, "All done") && !has_text(d, "Gym"));
}

void test_rotation() {
  const uint8_t cal = (uint8_t) IdleShow::CALENDAR;
  const uint8_t both = (uint8_t) ((1 << (int) Display::WEATHER) | (1 << (int) Display::FLIGHTS));
  CCHECK(idle_pick(cal, both, true, false, 0, 120, 0, 20, kRotDefault, false, false, true).view == IdleView::CALENDAR);
  CCHECK(idle_pick(cal, both, true, false, 0, 120, 0, 20, kRotDefault, false, false, false).app == Display::GAMEDAY);
  const uint16_t pages = kRotWeather | kRotCalendar | kRotClock;
  const uint8_t rot = (uint8_t) IdleShow::ROTATE;
  CCHECK(idle_pick(rot, both, true, false, 10, 120, 0, 20, pages, false, false, true).app == Display::WEATHER);
  CCHECK(idle_pick(rot, both, true, false, 130, 120, 0, 20, pages, false, false, true).view == IdleView::CALENDAR);
  CCHECK(idle_pick(rot, both, true, false, 250, 120, 0, 20, pages, false, false, true).view == IdleView::CLOCK);
  // Nothing sent today: skipped
  CCHECK(idle_pick(rot, both, true, false, 130, 120, 0, 20, pages, false, false, false).view == IdleView::CLOCK);
  CCHECK(idle_rot_pages(idle_rot_byte(kRotCalendar), idle_rot_hi(kRotCalendar)) == kRotCalendar);
  CCHECK(idle_rot_hi(kRotCalendar | kRotLaunches) == 3 && idle_rot_byte(kRotCalendar) == kRotSaved);
  CCHECK(idle_rot_pages(idle_rot_byte(kRotEvery), idle_rot_hi(kRotEvery)) == kRotEvery);
  CCHECK(idle_shows_app(cal) && idle_choice(cal, false).view == IdleView::APP);
  CCHECK(idle_choice(cal, true).view == IdleView::CLOCK);
  CCHECK(std::string(idle_view_key(IdleView::CALENDAR)) == "calendar");
}

}  // namespace

int run_calendar_tests(int &total_checks) {
  test_parse();
  test_when();
  test_pages();
  test_frames();
  test_rotation();
  total_checks += checks;
  printf("calendar: %d checks, %d failures\n", checks, failures);
  return failures;
}
