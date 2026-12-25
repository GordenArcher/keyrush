#pragma once

#include "harness/TestRunner.hpp"
#include "terminal/render/chrome/Header.hpp"
#include "terminal/render/layout/LaneLayout.hpp"

namespace render_test {

inline void registerTests(TestRunner& runner) {
    runner.add("render vertical padding centers content", [] {
        CHECK_EQ(render::verticalTopPadding(24, 8), 8);
        CHECK_EQ(render::verticalTopPadding(25, 8), 8);
        CHECK_EQ(render::verticalTopPadding(10, 10), 0);
        CHECK_EQ(render::verticalTopPadding(10, 12), 0);
    });

    runner.add("render horizontal padding shrinks on narrow terminals", [] {
        CHECK_EQ(render::horizontalPadding(80), 3);
        CHECK_EQ(render::horizontalPadding(24), 3);
        CHECK_EQ(render::horizontalPadding(10), 1);
        CHECK_EQ(render::horizontalPadding(4), 0);
    });

    runner.add("render lane layout centers and sizes three columns", [] {
        const render::LaneLayout wide = render::laneLayout(160);
        CHECK_EQ(wide.laneWidth, 100);
        CHECK_EQ(wide.laneLeft, 29);
        CHECK_EQ(wide.ghostWidth, 14);
        CHECK_EQ(wide.telemetryWidth, 20);
        CHECK_EQ(wide.gap, 3);
        CHECK_EQ(wide.centerWidth, 60);
        CHECK_EQ(wide.ghostWidth + wide.gap + wide.centerWidth + wide.gap +
                     wide.telemetryWidth,
                 wide.laneWidth);

        const render::LaneLayout normal = render::laneLayout(80);
        CHECK_EQ(normal.laneLeft, 3);
        CHECK_EQ(normal.laneWidth, 73);
        CHECK_EQ(normal.ghostWidth, 12);
        CHECK_EQ(normal.telemetryWidth, 14);
        CHECK_EQ(normal.centerWidth, 45);

        const render::LaneLayout narrow = render::laneLayout(40);
        CHECK_EQ(narrow.laneWidth, 33);
        CHECK(narrow.ghostWidth + narrow.telemetryWidth + narrow.centerWidth +
                     2 * narrow.gap <=
                 narrow.laneWidth);
    });

    runner.add("render progress bar width clamps to content", [] {
        CHECK_EQ(render::progressBarWidth(80), 36);
        CHECK_EQ(render::progressBarWidth(10), 8);
        CHECK_EQ(render::progressBarWidth(4), 4);
    });

    runner.add("render mode label singular, plural, and timed", [] {
        GameConfig single;
        single.wordCount = 1;
        CHECK_EQ(render::modeLabel(GameState(single)), "1 word");

        GameConfig multiple;
        multiple.wordCount = 25;
        CHECK_EQ(render::modeLabel(GameState(multiple)), "25 words");

        GameConfig timed;
        timed.timed = true;
        timed.durationSeconds = 20.0;
        CHECK_EQ(render::modeLabel(GameState(timed)), "20s timed");

        GameConfig code;
        code.code = true;
        code.sourceText = "x";
        code.codeName = "main.cpp";
        CHECK_EQ(render::modeLabel(GameState(code)), "main.cpp");

        code.codeName = "this_is_a_very_long_source_file_name.cpp";
        CHECK_EQ(render::modeLabel(GameState(code)).size(), 24u);

        GameConfig custom;
        custom.custom = true;
        custom.sourceText = "hello";
        CHECK_EQ(render::modeLabel(GameState(custom)), "custom");
    });
}

}
