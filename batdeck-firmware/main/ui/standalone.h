#pragma once
#include <stdint.h>

// All intervals use elapsed milliseconds, independent of PC clock corrections.
struct Standalone {
    enum Page { Clock, Stopwatch, Timer };
    Page page = Clock;
    bool linked = false, running = false, expired = false;
    uint32_t idleSince = 0, sleepAfter = 300000;
    uint32_t started = 0, elapsed = 0, duration = 60000;
    int localMinutes = -1;
    uint32_t clockStart = 0;

    constexpr void link(bool online, uint32_t now) {
        if (online == linked) return;
        linked = online;
        if (online) {
            page = Clock;
            running = expired = false;
            elapsed = 0;
            localMinutes = -1;
        } else {
            idleSince = now;
            sleepAfter = 30000;
        }
    }
    constexpr void touch(uint32_t now) {
        idleSince = now;
        sleepAfter = 300000;
    }
    constexpr bool sleepDue(uint32_t now) const {
        return !linked && now - idleSince >= sleepAfter;
    }
    constexpr void select(Page next, uint32_t now) {
        if (page != next) {
            page = next;
            running = expired = false;
            elapsed = 0;
        }
        touch(now);
    }
    constexpr void adjust(int delta) {
        if (running || page != Timer) return;
        int minutes = static_cast<int>(duration / 60000) + delta;
        if (minutes >= 1 && minutes <= 99) duration = minutes * 60000;
        elapsed = 0;
        expired = false;
    }
    constexpr void reset() {
        running = expired = false;
        elapsed = 0;
    }
    constexpr void toggle(uint32_t now) {
        if (expired) reset();
        if (running) elapsed += now - started;
        else started = now;
        running = !running;
    }
    constexpr uint32_t passed(uint32_t now) const {
        return elapsed + (running ? now - started : 0);
    }
    constexpr uint32_t seconds(uint32_t now) const {
        const auto ms = passed(now);
        if (page != Timer) return ms / 1000;
        return ms >= duration ? 0 : (duration - ms + 999) / 1000;
    }
    constexpr bool finished(uint32_t now) {
        if (page != Timer || !running || passed(now) < duration) return false;
        running = false;
        expired = true;
        elapsed = duration;
        touch(now);
        return true;
    }
    constexpr void setClock(int hour, int minute, uint32_t now) {
        localMinutes = hour * 60 + minute;
        clockStart = now;
    }
    constexpr int minutes(uint32_t now) const {
        return (localMinutes + (now - clockStart) / 60000) % 1440;
    }
};
