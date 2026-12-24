#pragma once

#include "harness/TestRunner.hpp"
#include "terminal/render/Render.hpp"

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

    runner.add("render content column is centered and capped on wide screens", [] {
        const render::ContentColumn wide = render::contentColumn(180);
        CHECK_EQ(wide.width, 54);
        CHECK_EQ(wide.left, 62);
        // The column plus guard column must fit inside the terminal.
        CHECK(wide.left + wide.width < 180);

        const render::ContentColumn narrow = render::contentColumn(40);
        CHECK_EQ(narrow.left, 3);
        CHECK_EQ(narrow.width, 33);

        const render::ContentColumn tiny = render::contentColumn(10);
        CHECK_EQ(tiny.left, 1);
        CHECK_EQ(tiny.width, 7);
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
    });
}

}
