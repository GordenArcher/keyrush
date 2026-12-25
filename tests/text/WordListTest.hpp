#pragma once

#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

#include "harness/TestRunner.hpp"
#include "text/words/WordListFile.hpp"

namespace word_list_test {

inline std::string tempPath(const std::string& tag) {
    return "/tmp/keyrush_words_test_" + std::to_string(getpid()) + "_" + tag + ".txt";
}

inline void writeFile(const std::string& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary);
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
}

inline void registerTests(TestRunner& runner) {
    runner.add("word list splits on spaces, commas, and newlines", [] {
        const std::vector<std::string> words = text_words::splitWords(
            "alpha beta\n  gamma,delta\t\repsilon,, zeta\n");
        CHECK_EQ(words.size(), 6u);
        CHECK_EQ(words[0], "alpha");
        CHECK_EQ(words[1], "beta");
        CHECK_EQ(words[2], "gamma");
        CHECK_EQ(words[3], "delta");
        CHECK_EQ(words[4], "epsilon");
        CHECK_EQ(words[5], "zeta");
    });

    runner.add("word list preserves utf8 and punctuation words", [] {
        const std::vector<std::string> words =
            text_words::splitWords("caf\xc3\xa9,don't,code,test.\n");
        CHECK_EQ(words.size(), 4u);
        CHECK_EQ(words[0], "caf\xc3\xa9");
        CHECK_EQ(words[1], "don't");
        CHECK_EQ(words[2], "code");
        CHECK_EQ(words[3], "test.");
    });

    runner.add("word list loader loads and validates files", [] {
        const WordListResult missing = loadWordListFile(tempPath("missing"));
        CHECK(!missing.ok);
        CHECK(missing.error.find("cannot open") != std::string::npos);

        const std::string validPath = tempPath("valid");
        writeFile(validPath, "alpha\nbeta, gamma\n\tdelta\n");
        const WordListResult loaded = loadWordListFile(validPath);
        CHECK(loaded.ok);
        CHECK_EQ(loaded.words.size(), 4u);
        CHECK_EQ(loaded.words[0], "alpha");
        CHECK_EQ(loaded.words[3], "delta");
        std::remove(validPath.c_str());

        const std::string emptyPath = tempPath("empty");
        writeFile(emptyPath, "  ,\n\t\n");
        const WordListResult empty = loadWordListFile(emptyPath);
        CHECK(!empty.ok);
        std::remove(emptyPath.c_str());

        const std::string binaryPath = tempPath("binary");
        writeFile(binaryPath, std::string("ok\0bad", 6));
        const WordListResult binary = loadWordListFile(binaryPath);
        CHECK(!binary.ok);
        std::remove(binaryPath.c_str());

        const std::string largePath = tempPath("large");
        writeFile(largePath, std::string(text_words::MAX_WORD_LIST_BYTES + 1, 'a'));
        const WordListResult large = loadWordListFile(largePath);
        CHECK(!large.ok);
        CHECK(large.error.find("too large") != std::string::npos);
        std::remove(largePath.c_str());
    });
}

}
