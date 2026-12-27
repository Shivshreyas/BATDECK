#include "ui/standalone.h"

constexpr bool sleep_and_wake() {
    Standalone desk;
    desk.link(false, 0);
    if (desk.sleepDue(299999) || !desk.sleepDue(300000)) return false;
    desk.touch(300001);
    if (desk.sleepDue(300002)) return false;
    desk.link(true, 310000);
    if (desk.sleepDue(999999)) return false;
    desk.link(false, 320000);
    return !desk.sleepDue(349999) && desk.sleepDue(350000);
}

constexpr bool countdown_wakes_once() {
    Standalone desk;
    desk.link(false, 0);
    desk.select(Standalone::Timer, 0);
    desk.adjust(1);
    desk.toggle(0);
    desk.toggle(15000);
    if (desk.seconds(50000) != 105) return false;
    desk.toggle(50000);
    return !desk.finished(154999) && desk.finished(155000) &&
           !desk.finished(155001) && desk.seconds(155001) == 0;
}

constexpr bool stopwatch_and_clock() {
    Standalone desk;
    desk.select(Standalone::Stopwatch, 0);
    desk.toggle(100);
    desk.toggle(3100);
    if (desk.seconds(5000) != 3) return false;
    desk.toggle(6000);
    if (desk.seconds(8000) != 5) return false;
    desk.select(Standalone::Clock, 8000);
    desk.setClock(23, 59, 8000);
    return desk.minutes(68000) == 0;
}

static_assert(sleep_and_wake());
static_assert(countdown_wakes_once());
static_assert(stopwatch_and_clock());
