#pragma once

#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>

#include "code/source/CodeSource.hpp"
#include "harness/TestRunner.hpp"

namespace code_source_test {

// Temp files use pid plus test-specific suffix so parallel runs or leftovers
// from a crashed test cannot collide.
inline std::string tempPath(const std::string& tag) {
    return "/tmp/keyrush_code_test_" + std::to_string(getpid()) + "_" + tag + ".txt";
}

inline void writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary);
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
}

inline void registerTests(TestRunner& runner) {
    runner.add("code normalizer expands tabs to tab stops", [] {
        CHECK_EQ(code_source::normalizeSource("\tint x;\n\t\treturn x;"),
                 "    int x;\n        return x;");
        CHECK_EQ(code_source::normalizeSource("a\tb"),
                 "a" + std::string(3, ' ') + "b");
    });

    runner.add("code normalizer trims whitespace and outer blank lines", [] {
        const std::string raw = "\n\n  \n\tfunc main() {  \n\n\t\treturn\n}\n\n";
        CHECK_EQ(code_source::normalizeSource(raw),
                 "    func main() {\n\n        return\n}");
    });

    runner.add("code normalizer handles CRLF and lone CR", [] {
        CHECK_EQ(code_source::normalizeSource("a\r\nb\rc"), "a\nb\nc");
    });

    runner.add("code loader rejects missing, empty, binary, and large files", [] {
        const CodeLoadResult missing =
            loadCodeSource(tempPath("does_not_exist"));
        CHECK(!missing.ok);
        CHECK(missing.error.find("cannot open") != std::string::npos);

        const std::string emptyPath = tempPath("empty");
        writeFile(emptyPath, "  \n\t\n");
        const CodeLoadResult empty = loadCodeSource(emptyPath);
        CHECK(!empty.ok);
        std::remove(emptyPath.c_str());

        const std::string binaryPath = tempPath("binary");
        writeFile(binaryPath, std::string("ok\0bad", 6));
        const CodeLoadResult binary = loadCodeSource(binaryPath);
        CHECK(!binary.ok);
        CHECK(binary.error.find("must be text") != std::string::npos);
        std::remove(binaryPath.c_str());

        const std::string invalidUtf8Path = tempPath("bad_utf8");
        writeFile(invalidUtf8Path, "int x = \xc3;\n");
        const CodeLoadResult invalidUtf8 = loadCodeSource(invalidUtf8Path);
        CHECK(!invalidUtf8.ok);
        std::remove(invalidUtf8Path.c_str());

        const std::string largePath = tempPath("large");
        writeFile(largePath,
                  std::string(code_source::MAX_SOURCE_CHARS + 1, 'a'));
        const CodeLoadResult large = loadCodeSource(largePath);
        CHECK(!large.ok);
        CHECK(large.error.find("too large") != std::string::npos);
        std::remove(largePath.c_str());
    });

    runner.add("code loader reads and normalizes a source file", [] {
        const std::string path = tempPath("valid");
        writeFile(path, "\n\tint x = 1;\r\n\n\treturn x;\n");
        const CodeLoadResult loaded = loadCodeSource(path);
        CHECK(loaded.ok);
        CHECK_EQ(loaded.text, "    int x = 1;\n\n    return x;");
        std::remove(path.c_str());
    });

    runner.add("code loader accepts utf8 source text", [] {
        const std::string path = tempPath("utf8");
        writeFile(path, "int x; // \xc3\xa9 \xc2\xb7\n");
        const CodeLoadResult loaded = loadCodeSource(path);
        CHECK(loaded.ok);
        CHECK_EQ(loaded.text, "int x; // \xc3\xa9 \xc2\xb7");
        std::remove(path.c_str());
    });
}

}
