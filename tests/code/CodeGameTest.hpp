#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"

namespace code_game_test {

using Clock = GameState::Clock;
using TimePoint = GameState::TimePoint;

inline GameConfig codeConfig(const std::string& source) {
    GameConfig config;
    config.code = true;
    config.sourceText = source;
    config.codeName = "demo.py";
    config.seed = 1;
    return config;
}

inline TimePoint baseTime() {
    return TimePoint{} + std::chrono::seconds(100);
}

inline void typeExact(GameState& game, const std::string& text, TimePoint now) {
    for (const char ch : text) {
        game.typeChar(std::string(1, ch), now);
    }
}

inline void registerTests(TestRunner& runner) {
    runner.add("code game loads source verbatim and finishes with newline", [] {
        const std::string source = "if (x) {\n  y := x\n}";
        GameState game(codeConfig(source));
        CHECK(game.code());
        CHECK_EQ(game.codeName(), "demo.py");
        CHECK_EQ(game.text(), source);

        const TimePoint start = baseTime();
        for (size_t i = 0; i < source.size(); ++i) {
            const std::string key(1, source[i]);
            game.typeChar(key, i == 0 ? start : start + std::chrono::seconds(10));
        }
        CHECK(game.finished());
        CHECK_EQ(game.keys(), static_cast<int>(source.size()));
        CHECK_EQ(game.mistakes(), 0);
        CHECK_EQ(game.correctChars(), static_cast<int>(source.size()));
        CHECK_EQ(game.accuracy(), 100.0);
        CHECK_EQ(game.elapsedSeconds(start + std::chrono::seconds(10)), 10.0);
    });

    runner.add("code game requires Enter for newline and tracks symbol errors", [] {
        const std::string source = "a\nb";
        GameState game(codeConfig(source));
        const TimePoint now = baseTime();
        game.typeChar("a", now);
        // Space is not accepted as the newline in code mode.
        game.typeChar(" ", now);
        CHECK_EQ(game.mistakes(), 1);
        CHECK_EQ(game.typed().size(), 2u);
        game.backspace();
        game.typeChar("\n", now);
        CHECK_EQ(game.mistakes(), 1);
        game.typeChar("b", now);
        CHECK(game.finished());
        CHECK_EQ(game.accuracy(), 75.0);
    });

    runner.add("code enter newline auto-fills next line indentation", [] {
        const std::string source = "if (x) {\n    y();\n    z();\n}";
        GameState game(codeConfig(source));
        const TimePoint now = baseTime();
        typeExact(game, "if (x) {", now);
        const size_t beforeEnter = game.typed().size();
        game.enterNewline(now);
        // Cursor landed after the newline and the 4-space indent.
        CHECK_EQ(game.typed().size(), beforeEnter + 5u);
        CHECK_EQ(game.text()[game.typed().size()], 'y');
        CHECK_EQ(game.keys(), static_cast<int>(game.typed().size()));
        CHECK_EQ(game.mistakes(), 0);

        typeExact(game, "y();", now);
        game.enterNewline(now);
        CHECK_EQ(game.text()[game.typed().size()], 'z');
    });

    runner.add("code enter newline on blank/zero indent does not invent spaces", [] {
        GameState game(codeConfig("a\nb\n  c"));
        const TimePoint now = baseTime();
        game.typeChar("a", now);
        const size_t before = game.typed().size();
        game.enterNewline(now);
        CHECK_EQ(game.typed().size(), before + 1u);
        game.typeChar("b", now);
        game.enterNewline(now);
        CHECK_EQ(game.typed().size(), before + 1u + 1u + 1u + 2u);
    });

    runner.add("code restore progress fills prefix and resets session stats", [] {
        GameState game(codeConfig("ab\ncd"));
        const TimePoint now = baseTime();
        game.restoreProgress(3);
        CHECK_EQ(game.typed().size(), 3u);
        CHECK(!game.started());
        CHECK_EQ(game.keys(), 0);
        CHECK_EQ(game.mistakes(), 0);
        CHECK_EQ(game.correctChars(), 0);
        // Continue from restored prefix: new chars count this session.
        game.typeChar("c", now);
        CHECK_EQ(game.keys(), 1);
        CHECK_EQ(game.correctChars(), 1);
        game.typeChar("d", now);
        CHECK(game.finished());
        CHECK_EQ(game.elapsedSeconds(now), 0.0);
    });

    runner.add("code tab fills leading indentation and ignores mid-line", [] {
        const std::string source = "void f() {\n    int x;\n}";
        GameState game(codeConfig(source));
        const TimePoint now = baseTime();
        // Reach the start of line 2 by typing the first line and newline.
        typeExact(game, "void f() {\n", now);
        const size_t before = game.typed().size();
        game.fillIndentation(now);
        CHECK_EQ(game.typed().size(), before + 4u);
        CHECK_EQ(game.typed().back(), " ");
        CHECK_EQ(game.text()[game.typed().size()], 'i');

        // Once inside code text Tab does nothing.
        game.typeChar("i", now);
        const size_t midLine = game.typed().size();
        game.fillIndentation(now);
        CHECK_EQ(game.typed().size(), midLine);
    });

    runner.add("code tab does nothing on lines without indentation", [] {
        GameState game(codeConfig("{\n}"));
        const TimePoint now = baseTime();
        game.typeChar("{", now);
        game.typeChar("\n", now);
        const size_t before = game.typed().size();
        game.fillIndentation(now);
        CHECK_EQ(game.typed().size(), before);
    });

    runner.add("code game treats utf8 glyphs as single characters", [] {
        const std::string source = "// caf\xc3\xa9\nlet x = 1";
        const std::vector<std::string> chars = utf8::splitChars(source);
        GameState game(codeConfig(source));
        CHECK_EQ(game.charCount(), chars.size());

        const TimePoint now = baseTime();
        for (const std::string& ch : chars) {
            game.typeChar(ch, now);
        }
        CHECK(game.finished());
        CHECK_EQ(game.keys(), static_cast<int>(chars.size()));
        CHECK_EQ(game.mistakes(), 0);
        CHECK_EQ(game.correctChars(), static_cast<int>(chars.size()));
        CHECK_EQ(game.accuracy(), 100.0);
    });

    runner.add("code utf8 wrong key counts one mistake", [] {
        GameState game(codeConfig("\xc3\xa9x"));
        game.typeChar("e", baseTime());
        CHECK_EQ(game.keys(), 1);
        CHECK_EQ(game.mistakes(), 1);
        CHECK_EQ(game.typed().size(), 1u);
        game.backspace();
        game.typeChar("\xc3\xa9", baseTime());
        CHECK_EQ(game.mistakes(), 1);
        game.typeChar("x", baseTime());
        CHECK(game.finished());
    });

    runner.add("code restart reuses the same source text", [] {
        GameState game(codeConfig("ab"));
        const TimePoint now = baseTime();
        game.typeChar("a", now);
        game.typeChar("b", now);
        CHECK(game.finished());
        game.restart();
        CHECK(!game.finished());
        CHECK(!game.started());
        CHECK_EQ(game.text(), "ab");
        CHECK_EQ(game.typed().size(), 0u);
    });
}

}
