#include <iostream>

#include "cli/ArgsTest.hpp"
#include "code/CodeGameTest.hpp"
#include "code/CodeSourceTest.hpp"
#include "code/CustomTextTest.hpp"
#include "code/progress/CodeProgressTest.hpp"
#include "game/GameStateTest.hpp"
#include "game/StatsTest.hpp"
#include "game/WordsTest.hpp"
#include "harness/TestRunner.hpp"
#include "input/KeyReaderTest.hpp"
#include "input/Utf8Test.hpp"
#include "terminal/CodeTextTest.hpp"
#include "terminal/RenderTest.hpp"
#include "terminal/WordLaneTest.hpp"
#include "text/WordListTest.hpp"

// Registers groups explicitly instead of using static registration, which
// would depend on link order and hidden globals. One place lists the suite.
int main() {
    TestRunner runner;
    args_test::registerTests(runner);
    code_source_test::registerTests(runner);
    code_game_test::registerTests(runner);
    custom_text_test::registerTests(runner);
    code_progress_test::registerTests(runner);
    registerStatsTests(runner);
    registerUtf8Tests(runner);
    key_reader_test::registerTests(runner);
    words_test::registerTests(runner);
    game_state_test::registerTests(runner);
    word_lane_test::registerTests(runner);
    code_text_test::registerTests(runner);
    render_test::registerTests(runner);
    word_list_test::registerTests(runner);
    return runner.run();
}
