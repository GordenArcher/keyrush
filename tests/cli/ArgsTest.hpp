#pragma once

#include <initializer_list>
#include <string>
#include <vector>

#include "cli/args/Args.hpp"
#include "harness/TestRunner.hpp"

namespace args_test {

// parseArgs takes a mutable argv vector, so build owned strings and pointers
// from a concise initializer list. The storage outlives the call for the test.
inline ParseResult parse(std::initializer_list<std::string> raw) {
    std::vector<std::string> storage(raw);
    std::vector<char*> argv;
    argv.push_back(const_cast<char*>("keyrush"));
    for (std::string& value : storage) argv.push_back(value.data());
    return parseArgs(static_cast<int>(argv.size()), argv.data());
}

inline void registerTests(TestRunner& runner) {
    runner.add("args defaults to 25 words", [] {
        const ParseResult result = parse({});
        CHECK(result.ok);
        CHECK(result.args.mode == Args::Mode::Words);
        CHECK_EQ(result.args.wordCount, 25);
        CHECK(!result.args.hasSeed);
        CHECK(!result.args.showHelp);
    });

    runner.add("args accepts a word count", [] {
        const ParseResult result = parse({"50"});
        CHECK(result.ok);
        CHECK_EQ(result.args.wordCount, 50);
    });

    runner.add("args accepts timed seconds with and without s", [] {
        const ParseResult plain = parse({"-t", "20"});
        CHECK(plain.ok);
        CHECK(plain.args.mode == Args::Mode::Timed);
        CHECK_EQ(plain.args.durationSeconds, 20.0);

        const ParseResult suffixed = parse({"-t", "15s"});
        CHECK(suffixed.ok);
        CHECK(suffixed.args.mode == Args::Mode::Timed);
        CHECK_EQ(suffixed.args.durationSeconds, 15.0);
    });

    runner.add("args accepts punctuation and numbers flags", [] {
        const ParseResult defaults = parse({});
        CHECK(defaults.ok);
        CHECK(!defaults.args.punctuation);
        CHECK(!defaults.args.numbers);

        const ParseResult shortFlags = parse({"-p", "-n"});
        CHECK(shortFlags.ok);
        CHECK(shortFlags.args.punctuation);
        CHECK(shortFlags.args.numbers);

        const ParseResult longFlags = parse({"--punctuation", "--numbers"});
        CHECK(longFlags.ok);
        CHECK(longFlags.args.punctuation);
        CHECK(longFlags.args.numbers);
    });

    runner.add("args accepts text flags with word and timed modes", [] {
        const ParseResult words = parse({"25", "--punctuation"});
        CHECK(words.ok);
        CHECK_EQ(words.args.wordCount, 25);
        CHECK(words.args.punctuation);
        CHECK(!words.args.numbers);

        const ParseResult timed = parse({"-t", "30s", "--numbers"});
        CHECK(timed.ok);
        CHECK(timed.args.mode == Args::Mode::Timed);
        CHECK_EQ(timed.args.durationSeconds, 30.0);
        CHECK(timed.args.numbers);
        CHECK(!timed.args.punctuation);
    });

    runner.add("args parses --text and --words", [] {
        const ParseResult text = parse({"--text", "Hello, world!"});
        CHECK(text.ok);
        CHECK(text.args.hasCustomText);
        CHECK_EQ(text.args.customText, "Hello, world!");

        const ParseResult words =
            parse({"--words", " alpha, beta ,gamma"});
        CHECK(words.ok);
        CHECK_EQ(words.args.customWords.size(), 3u);
        CHECK_EQ(words.args.customWords[0], "alpha");
        CHECK_EQ(words.args.customWords[1], "beta");
        CHECK_EQ(words.args.customWords[2], "gamma");

        const ParseResult combined = parse({"-t", "20s", "--words", "a,b", "-p"});
        CHECK(combined.ok);
        CHECK(combined.args.mode == Args::Mode::Timed);
        CHECK(combined.args.punctuation);
        CHECK_EQ(combined.args.customWords.size(), 2u);

        const ParseResult fromFile =
            parse({"30", "--words-file", "words.txt", "--seed", "4"});
        CHECK(fromFile.ok);
        CHECK_EQ(fromFile.args.wordCount, 30);
        CHECK_EQ(fromFile.args.wordsFilePath, "words.txt");
        CHECK_EQ(fromFile.args.seed, 4u);
    });

    runner.add("args validates and rejects conflicting custom flags", [] {
        CHECK(!parse({"--text"}).ok);
        CHECK(!parse({"--text", "a", "--text", "b"}).ok);
        CHECK(!parse({"--words"}).ok);
        CHECK(!parse({"--words", "a,b", "--words", "c"}).ok);
        CHECK(!parse({"--words", "a,,b"}).ok);
        CHECK(!parse({"--words", "two words,b"}).ok);
        CHECK(!parse({"--text", "hello", "--words", "a,b"}).ok);
        CHECK(!parse({"--text", "hello", "25"}).ok);
        CHECK(!parse({"--text", "hello", "-t", "20s"}).ok);
        CHECK(!parse({"--text", "hello", "-p"}).ok);
        CHECK(!parse({"--text", "hello", "main.go"}).ok);
        CHECK(!parse({"--words", "a,b", "main.go"}).ok);
        CHECK(!parse({"--words-file"}).ok);
        CHECK(!parse({"--words-file", "a.txt", "--words-file", "b.txt"}).ok);
        CHECK(!parse({"--words", "a,b", "--words-file", "w.txt"}).ok);
        CHECK(!parse({"--text", "hello", "--words-file", "w.txt"}).ok);
        CHECK(!parse({"--words-file", "w.txt", "main.go"}).ok);
    });

    runner.add("args accepts a seed", [] {
        const ParseResult result = parse({"--seed", "42"});
        CHECK(result.ok);
        CHECK(result.args.hasSeed);
        CHECK_EQ(result.args.seed, 42u);
    });

    runner.add("args accepts help", [] {
        const ParseResult result = parse({"--help"});
        CHECK(result.ok);
        CHECK(result.args.showHelp);
    });

    runner.add("args rejects bad word counts", [] {
        CHECK(!parse({"0"}).ok);
        CHECK(!parse({"201"}).ok);
        CHECK(!parse({"25", "30"}).ok);
    });

    runner.add("args accepts a source file positional and --code", [] {
        const ParseResult positional = parse({"main.go"});
        CHECK(positional.ok);
        CHECK_EQ(positional.args.codePath, "main.go");

        const ParseResult explicitFlag = parse({"--code", "src/main.cpp"});
        CHECK(explicitFlag.ok);
        CHECK_EQ(explicitFlag.args.codePath, "src/main.cpp");

        CHECK(!parse({"--code"}).ok);
        CHECK(!parse({"--code", "a.txt", "--code", "b.txt"}).ok);
        CHECK(!parse({"a.txt", "b.txt"}).ok);
    });

    runner.add("args rejects timed and text flags with code file", [] {
        CHECK(!parse({"-t", "20s", "main.go"}).ok);
        CHECK(!parse({"main.go", "-p"}).ok);
        CHECK(!parse({"main.go", "--numbers"}).ok);
        CHECK(!parse({"25", "--code", "main.go"}).ok);
    });

    runner.add("args rejects bad timed durations", [] {
        CHECK(!parse({"-t"}).ok);
        CHECK(!parse({"-t", "0"}).ok);
        CHECK(!parse({"-t", "301"}).ok);
        CHECK(!parse({"-t", "abc"}).ok);
        CHECK(!parse({"-t", "10s", "-t", "20s"}).ok);
    });

    runner.add("args rejects timed with a word count", [] {
        CHECK(!parse({"-t", "20s", "50"}).ok);
        CHECK(!parse({"50", "-t", "20s"}).ok);
    });

    runner.add("args rejects bad seeds and unknown options", [] {
        CHECK(!parse({"--seed"}).ok);
        CHECK(!parse({"--seed", "-1"}).ok);
        CHECK(!parse({"--seed", "junk"}).ok);
        CHECK(!parse({"--seed", "99999999999999999999"}).ok);
        CHECK(!parse({"--seed", "1", "--seed", "2"}).ok);
        CHECK(!parse({"--nope"}).ok);
    });
}

}
