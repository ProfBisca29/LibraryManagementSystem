// Timer.h
// Small helpers for timing, used everywhere in the project.
//
// How we time something:
//   auto start = std::chrono::steady_clock::now();   // start the clock
//   ... do the work ...
//   double time = microsecondsSince(start);          // stop it
//
// steady_clock is a clock that never jumps (it isn't affected by the computer
// changing its time), so it's the right one for measuring how long code takes.

#pragma once

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

// Returns how many microseconds have passed since start.
// 1 second = 1,000 milliseconds = 1,000,000 microseconds.
inline double microsecondsSince(std::chrono::steady_clock::time_point start) {
    auto end = std::chrono::steady_clock::now();
    double timeTaken = std::chrono::duration<double, std::micro>(end - start).count();
    return timeTaken;
}

// Turns a time in microseconds into easy to read text, picking the best unit.
// Examples: 0.42 -> "0.42 microseconds", 2500 -> "2.50 ms", 3200000 -> "3.20 seconds"
inline std::string formatTime(double microseconds) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(2);
    if (microseconds < 1000) {
        text << microseconds << " microseconds";
    } else if (microseconds < 1000000) {
        text << microseconds / 1000 << " ms";
    } else {
        text << microseconds / 1000000 << " seconds";
    }
    std::string result = text.str();
    return result;
}

// Returns the date and time right now, like "2026-11-29 16:30:12".
// We stamp every scale-up test with this so we know when each result was measured.
inline std::string currentDateTime() {
    std::time_t now = std::time(nullptr);
    char text[32];
    std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::string result = text;
    return result;
}
