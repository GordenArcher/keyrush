#pragma once

#include <cctype>
#include <chrono>
#include <string>

#include "game/state/GameState.hpp"
#include "game/stats/Stats.hpp"
#include "harness/TestRunner.hpp"

namespace game_state_test {

using Clock = GameState::Clock;
using TimePoint = GameState::TimePoint;

inline TimePoint baseTime() {
    return TimePoint{} + std::chrono::seconds(100);
}

inline GameConfig wordConfig(int words = 5, uint32_t seed = 7) {
    GameConfig config;
    config.timed = false;
    config.wordCount = words;
    config.seed = seed;
    return config;
}

inline GameConfig timedConfig(double seconds, uint32_t seed = 7) {
    GameConfig config;
    config.timed = true;
    config.durationSeconds = seconds;
    config.seed = seed;
    return config;
}

// Types the expected character at the current cursor. Used by tests that do
// not care about the exact generated text, only the resulting state.
inline void typeExpected(GameState& game, TimePoint now) {
    const std::string expected(1, game.text()[game.typed().size()]);
    game.typeChar(expected, now);
}

inline void registerTests(TestRunner& runner) {
    runner.add("game completes a word test and computes stats", [] {
        GameState game(wordConfig(5));
        const TimePoint start = baseTime();
        const std::string expectedText = game.text();

        game.typeChar(std::string(1, expectedText[0]), start);
        CHECK(game.started());
        CHECK(!game.finished());
        // Finish after ten seconds so WPM is a concrete number.
        const TimePoint finish = start + std::chrono::seconds(10);
        for (size_t i = 1; i < expectedText.size(); ++i) {
            game.typeChar(std::string(1, expectedText[i]), finish);
        }
        CHECK(game.finished());
        CHECK_EQ(game.keys(), static_cast<int>(expectedText.size()));
        CHECK_EQ(game.mistakes(), 0);
        CHECK_EQ(game.accuracy(), 100.0);
        CHECK_EQ(game.correctChars(), static_cast<int>(expectedText.size()));
        CHECK_EQ(game.elapsedSeconds(finish), 10.0);
        CHECK_EQ(game.wpm(finish),
                 stats::computeWpm(static_cast<int>(expectedText.size()), 10.0));
    });

    runner.add("game counts mistakes at press time after backspace fixes", [] {
        GameState game(wordConfig(1, 11));
        const TimePoint now = baseTime();
        const std::string expectedText = game.text();

        game.typeChar("z", now);
        CHECK_EQ(game.keys(), 1);
        CHECK_EQ(game.mistakes(), 1);
        CHECK_EQ(game.typed().size(), 1u);

        game.backspace();
        CHECK_EQ(game.typed().size(), 0u);
        CHECK_EQ(game.mistakes(), 1);

        game.typeChar(std::string(1, expectedText[0]), now);
        CHECK_EQ(game.keys(), 2);
        CHECK_EQ(game.mistakes(), 1);
        CHECK_EQ(game.accuracy(), 50.0);
    });

    runner.add("game backspace on empty input is a no-op", [] {
        GameState game(wordConfig(1));
        game.backspace();
        CHECK_EQ(game.typed().size(), 0u);
        CHECK_EQ(game.keys(), 0);
        CHECK_EQ(game.accuracy(), 0.0);
        CHECK_EQ(game.wpm(baseTime()), 0.0);
    });

    runner.add("game timed mode counts down and finishes at deadline", [] {
        GameState game(timedConfig(20.0));
        const TimePoint start = baseTime();

        game.tick(start);
        CHECK(!game.finished());
        game.typeChar("a", start);
        CHECK(game.started());
        CHECK_EQ(game.remainingSeconds(start), 20.0);

        const TimePoint almost = start + std::chrono::milliseconds(19900);
        game.tick(almost);
        CHECK(!game.finished());
        CHECK(game.remainingSeconds(almost) > 0.09);
        CHECK(game.remainingSeconds(almost) < 0.11);

        const TimePoint deadline = start + std::chrono::seconds(20);
        game.tick(deadline);
        CHECK(game.finished());
        CHECK_EQ(game.elapsedSeconds(deadline), 20.0);
        CHECK_EQ(game.remainingSeconds(deadline), 0.0);

        // Input after the deadline must not change the score.
        const int keysBefore = game.keys();
        game.typeChar("b", deadline);
        CHECK_EQ(game.keys(), keysBefore);
    });

    runner.add("game timed mode accepts keys right before the deadline", [] {
        GameState game(timedConfig(5.0));
        const TimePoint start = baseTime();
        game.typeChar("a", start);
        const TimePoint last = start + std::chrono::milliseconds(4999);
        game.tick(last);
        CHECK(!game.finished());
        const int keysBefore = game.keys();
        game.typeChar("b", last);
        CHECK_EQ(game.keys(), keysBefore + 1);
    });

    runner.add("game timed mode extends text while typing", [] {
        GameState game(timedConfig(20.0, 3));
        const TimePoint start = baseTime();
        const size_t initialSize = game.text().size();
        for (int i = 0; i < 600; ++i) {
            // Copy the expected char first because extension can reallocate text.
            const std::string expected(1, game.text()[game.typed().size()]);
            game.typeChar(expected, start);
        }
        CHECK_EQ(game.typed().size(), 600u);
        CHECK(game.text().size() > initialSize);
        CHECK_EQ(game.correctChars(), 600);
        CHECK_EQ(game.mistakes(), 0);
    });

    runner.add("game counts a utf8 char as one keypress", [] {
        GameState game(wordConfig(1));
        game.typeChar("\xc3\xa9", baseTime());
        CHECK_EQ(game.keys(), 1);
        CHECK_EQ(game.mistakes(), 1);
        CHECK_EQ(game.typed().size(), 1u);
    });

    runner.add("game passes text options through to generated text", [] {
        GameConfig config = wordConfig(120, 42);
        config.text.punctuation = true;
        config.text.numbers = true;
        GameState game(config);
        const std::string& text = game.text();
        CHECK(text.find_first_of(".,!?;:") != std::string::npos);
        bool hasDigit = false;
        for (const char c : text) {
            if (std::isdigit(static_cast<unsigned char>(c))) hasDigit = true;
        }
        CHECK(hasDigit);
    });

    runner.add("game restart clears state and text", [] {
        GameState game(wordConfig(2));
        const TimePoint now = baseTime();
        while (!game.finished()) typeExpected(game, now);
        CHECK(game.finished());

        game.restart();
        CHECK(!game.finished());
        CHECK(!game.started());
        CHECK(game.typed().empty());
        CHECK_EQ(game.keys(), 0);
        CHECK_EQ(game.mistakes(), 0);
        CHECK(!game.text().empty());
    });
}

}
