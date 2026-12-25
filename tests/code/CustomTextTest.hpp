#pragma once

#include <chrono>
#include <string>

#include "game/state/GameState.hpp"
#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"
#include "text/custom/CustomText.hpp"

namespace custom_text_test {

using Clock = GameState::Clock;
using TimePoint = GameState::TimePoint;

inline GameConfig customConfig(const std::string& text) {
    GameConfig config;
    config.custom = true;
    config.sourceText = text;
    config.seed = 1;
    return config;
}

inline void registerTests(TestRunner& runner) {
    runner.add("custom text normalizes spaces and keeps line breaks", [] {
        const std::string raw =
            "  Hello   world  \n\n\tSecond\tline  \n";
        const TextResult result = prepareCustomText(raw);
        CHECK(result.ok);
        CHECK_EQ(result.text, "Hello world\n\nSecond line");
    });

    runner.add("custom text preserves punctuation, utf8, and paragraphs", [] {
        const TextResult result = prepareCustomText(
            "Caf\xc3\xa9, one more!\n\nA short poem?");
        CHECK(result.ok);
        CHECK_EQ(result.text,
                 "Caf\xc3\xa9, one more!\n\nA short poem?");
    });

    runner.add("custom text rejects empty, binary, and oversized input", [] {
        const TextResult empty = prepareCustomText("   \n\t\n");
        CHECK(!empty.ok);
        CHECK(!prepareCustomText(std::string("a\0b", 3)).ok);
        CHECK(!prepareCustomText("bad \xc3 byte").ok);
        const TextResult large = prepareCustomText(
            std::string(text_format::MAX_TEXT_BYTES + 1, 'a'));
        CHECK(!large.ok);
    });

    runner.add("custom game types sentences and newlines by character", [] {
        const std::string source = "Hi,\nthere!";
        const std::vector<std::string> chars = utf8::splitChars(source);
        GameState game(customConfig(source));
        CHECK(game.custom());
        CHECK(!game.code());
        CHECK_EQ(game.charCount(), chars.size());
        const TimePoint now = TimePoint{} + std::chrono::seconds(10);
        for (const std::string& ch : chars) game.typeChar(ch, now);
        CHECK(game.finished());
        CHECK_EQ(game.keys(), static_cast<int>(chars.size()));
        CHECK_EQ(game.mistakes(), 0);
        CHECK_EQ(game.correctChars(), static_cast<int>(chars.size()));
    });

    runner.add("custom game tab indent assist works on indented lines", [] {
        GameState game(customConfig("a\n  b"));
        const TimePoint now = TimePoint{} + std::chrono::seconds(10);
        game.typeChar("a", now);
        game.typeChar("\n", now);
        const size_t before = game.typed().size();
        game.fillIndentation(now);
        CHECK_EQ(game.typed().size(), before + 2u);
        CHECK_EQ(game.typed().back(), " ");
    });
}

}
