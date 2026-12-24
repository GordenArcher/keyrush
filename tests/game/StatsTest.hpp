#pragma once

#include <string>
#include <vector>

#include "game/stats/Stats.hpp"
#include "harness/TestRunner.hpp"

inline void registerStatsTests(TestRunner& runner) {
    runner.add("stats wpm uses five chars per word", [] {
        CHECK_EQ(stats::computeWpm(250, 60.0), 50.0);
        CHECK_EQ(stats::computeWpm(100, 30.0), 40.0);
    });

    runner.add("stats wpm guards zero elapsed time", [] {
        CHECK_EQ(stats::computeWpm(100, 0.0), 0.0);
        CHECK_EQ(stats::computeWpm(100, -1.0), 0.0);
    });

    runner.add("stats accuracy counts mistakes", [] {
        CHECK_EQ(stats::computeAccuracy(10, 1), 90.0);
        CHECK_EQ(stats::computeAccuracy(10, 0), 100.0);
        CHECK_EQ(stats::computeAccuracy(0, 0), 0.0);
    });

    runner.add("stats counts correct chars by index", [] {
        const std::string text = "hello";
        const std::vector<std::string> typed = {"h", "x", "l", "l", "o"};
        CHECK_EQ(stats::countCorrect(text, typed), 4);
        CHECK_EQ(stats::countCorrect(text, {"h", "e"}), 2);
        CHECK_EQ(stats::countCorrect(text, {"\xc3\xa9"}), 0);
    });
}
