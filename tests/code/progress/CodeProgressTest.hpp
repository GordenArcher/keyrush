#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

#include "code/progress/CodeProgressStore.hpp"
#include "harness/TestRunner.hpp"
#include "text/format/TextFormat.hpp"

namespace code_progress_test {

// Isolates state in a temp directory and restores a possibly existing env var
// after the test so local user state is never touched.
struct ScopedStateDir {
    std::filesystem::path dir;
    bool hadOriginal = false;
    std::string original;

    ScopedStateDir() {
        if (const char* existing = std::getenv("KEYRUSH_STATE_DIR")) {
            hadOriginal = true;
            original = existing;
        }
        dir = std::filesystem::temp_directory_path() /
              ("keyrush_progress_test_" + std::to_string(getpid()));
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);
        setenv("KEYRUSH_STATE_DIR", dir.c_str(), 1);
    }

    ~ScopedStateDir() {
        if (hadOriginal) {
            setenv("KEYRUSH_STATE_DIR", original.c_str(), 1);
        } else {
            unsetenv("KEYRUSH_STATE_DIR");
        }
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};

inline void registerTests(TestRunner& runner) {
    runner.add("code progress saves, loads, and clears per path", [] {
        ScopedStateDir scope;
        const std::string sourceA = "/tmp/a.cpp";
        const std::string sourceB = "/tmp/b.cpp";
        const std::string textA = "int a = 1;";
        const std::string textB = "int b = 2;";

        CHECK(!code_progress::loadCodeProgress(sourceA, textA).found);
        CHECK(code_progress::saveCodeProgress(sourceA, textA, 7));
        CHECK(code_progress::saveCodeProgress(sourceB, textB, 4));

        const CodeProgress loadedA =
            code_progress::loadCodeProgress(sourceA, textA);
        CHECK(loadedA.found);
        CHECK_EQ(loadedA.cursor, 7u);
        const CodeProgress loadedB =
            code_progress::loadCodeProgress(sourceB, textB);
        CHECK(loadedB.found);
        CHECK_EQ(loadedB.cursor, 4u);

        code_progress::clearCodeProgress(sourceA);
        CHECK(!code_progress::loadCodeProgress(sourceA, textA).found);
        CHECK(code_progress::loadCodeProgress(sourceB, textB).found);
    });

    runner.add("code progress rejects stale content hash", [] {
        ScopedStateDir scope;
        const std::string path = "/tmp/changed.cpp";
        CHECK(code_progress::saveCodeProgress(path, "one", 2));
        CHECK(code_progress::loadCodeProgress(path, "one").found);
        // Same path but file content changed: the old cursor must not apply.
        CHECK(!code_progress::loadCodeProgress(path, "one changed").found);
    });

    runner.add("code progress tolerates malformed save files", [] {
        ScopedStateDir scope;
        const std::string path = "/tmp/corrupt.cpp";
        const std::filesystem::path file = code_progress::progressFile(path);
        std::ofstream out(file);
        out << "not-a-valid-progress-file\n";
        out.close();
        CHECK(!code_progress::loadCodeProgress(path, "text").found);
    });
}

}
