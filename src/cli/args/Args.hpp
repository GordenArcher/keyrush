#pragma once

#include <charconv>
#include <cstdint>
#include <string>
#include <vector>

// Bounds live beside the parser so validation and help text cannot drift.
// 200 words keeps the text long enough to measure without crowding the screen;
// 300 seconds is a generous timed ceiling that still exercises text extension.
constexpr int DEFAULT_WORDS = 25;
constexpr int MAX_WORDS = 200;
constexpr int MAX_TIMED_SECONDS = 300;

struct Args {
    enum class Mode { Words, Timed };

    Mode mode = Mode::Words;
    int wordCount = DEFAULT_WORDS;
    double durationSeconds = 0.0;
    bool punctuation = false;
    bool numbers = false;
    bool hasSeed = false;
    uint32_t seed = 0;
    bool showHelp = false;
    // Empty means generated word/timed mode. Non-empty names a source file
    // for code mode, either positional (`keyrush main.go`) or via --code.
    std::string codePath;
    // --text holds an exact custom target; --words replaces the random word
    // bank with a comma-separated list. They are mutually exclusive.
    bool hasCustomText = false;
    std::string customText;
    std::vector<std::string> customWords;
    std::string wordsFilePath;
};

struct ParseResult {
    bool ok = true;
    Args args;
    std::string error;
};

namespace args_detail {

// std::from_chars gives a pointer to where parsing stopped, so callers can
// reject partial parses like "12abc" and negatives without exceptions.
inline bool parseUint64(const std::string& raw, uint64_t& value) {
    // Empty input has no digit to parse; fail before calling from_chars so
    // callers get the same false path as other invalid values.
    if (raw.empty()) return false;
    const char* begin = raw.data();
    const char* end = begin + raw.size();
    const auto result = std::from_chars(begin, end, value);
    // Reject trailing junk and leading '-' since from_chars leaves them
    // unconsumed rather than failing on its own.
    return result.ec == std::errc() && result.ptr == end;
}

// Builds the error result in one place so every validation branch in
// parseArgs stays a single return statement.
// Splits --words on commas and trims outer spaces around each entry. Words
// cannot contain internal whitespace because word mode tokenizes on spaces and
// newlines; allowing that would silently split one custom word into several.
inline bool parseCustomWords(const std::string& raw,
                             std::vector<std::string>& out) {
    size_t start = 0;
    if (raw.empty()) return false;
    while (start <= raw.size()) {
        size_t comma = raw.find(',', start);
        if (comma == std::string::npos) comma = raw.size();
        size_t left = start;
        size_t right = comma;
        while (left < right && (raw[left] == ' ' || raw[left] == '\t')) ++left;
        while (right > left && (raw[right - 1] == ' ' || raw[right - 1] == '\t')) {
            --right;
        }
        if (left == right) return false;
        std::string word = raw.substr(left, right - left);
        for (const char ch : word) {
            if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') return false;
        }
        out.push_back(std::move(word));
        if (comma == raw.size()) break;
        start = comma + 1;
    }
    return !out.empty();
}

inline ParseResult fail(const std::string& message) {
    ParseResult result;
    result.ok = false;
    result.error = message;
    // Args stays default-initialized because callers must not use anything
    // from a failed parse; keeping it untouched avoids half-parsed state.
    return result;
}

}

// Hand-rolled instead of atoi() because atoi silently maps junk to 0 and
// gives no way to report which argument was wrong.
inline ParseResult parseArgs(int argc, char** argv) {
    ParseResult result;
    bool hasWordCount = false;
    bool hasDuration = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            result.args.showHelp = true;
            // Short-circuit so help works without validating anything after it.
            return result;
        }
        if (arg == "--code") {
            if (!result.args.codePath.empty()) {
                return args_detail::fail("duplicate code file");
            }
            if (i + 1 >= argc) {
                return args_detail::fail("missing value for --code");
            }
            result.args.codePath = argv[++i];
            continue;
        }
        if (arg == "-t") {
            if (hasDuration) return args_detail::fail("duplicate -t option");
            if (i + 1 >= argc) return args_detail::fail("missing value for -t");
            std::string value = argv[++i];
            // Accept the 20s form shown in help while still rejecting 20ss:
            // only one trailing s/S is stripped before numeric parsing.
            if (!value.empty() && (value.back() == 's' || value.back() == 'S')) {
                value.pop_back();
            }
            uint64_t seconds = 0;
            if (!args_detail::parseUint64(value, seconds)) {
                return args_detail::fail("invalid duration: " + std::string(argv[i]));
            }
            if (seconds < 1 || seconds > MAX_TIMED_SECONDS) {
                // One second minimum prevents an instant zero-length run; the
                // upper bound keeps accidental huge durations from being accepted.
                return args_detail::fail("duration must be between 1 and " +
                                         std::to_string(MAX_TIMED_SECONDS) +
                                         " seconds");
            }
            hasDuration = true;
            result.args.mode = Args::Mode::Timed;
            result.args.durationSeconds = static_cast<double>(seconds);
            continue;
        }
        if (arg == "-p" || arg == "--punctuation") {
            // Boolean flags are idempotent so repeating them is harmless;
            // unlike value options there is no ambiguity to reject.
            result.args.punctuation = true;
            continue;
        }
        if (arg == "-n" || arg == "--numbers") {
            // Kept separate from punctuation so a player can practise digits
            // on their own without sentence capitals and symbols.
            result.args.numbers = true;
            continue;
        }
        if (arg == "--text") {
            if (result.args.hasCustomText) {
                return args_detail::fail("duplicate --text option");
            }
            if (i + 1 >= argc) {
                return args_detail::fail("missing value for --text");
            }
            result.args.hasCustomText = true;
            result.args.customText = argv[++i];
            continue;
        }
        if (arg == "--words") {
            if (!result.args.customWords.empty()) {
                return args_detail::fail("duplicate --words option");
            }
            if (i + 1 >= argc) {
                return args_detail::fail("missing value for --words");
            }
            if (!args_detail::parseCustomWords(argv[++i],
                                              result.args.customWords)) {
                return args_detail::fail(
                    "invalid --words list (expected comma-separated non-empty words)");
            }
            continue;
        }
        if (arg == "--words-file") {
            if (!result.args.wordsFilePath.empty()) {
                return args_detail::fail("duplicate --words-file option");
            }
            if (i + 1 >= argc) {
                return args_detail::fail("missing value for --words-file");
            }
            result.args.wordsFilePath = argv[++i];
            continue;
        }
        if (arg == "--seed") {
            if (result.args.hasSeed) return args_detail::fail("duplicate --seed option");
            if (i + 1 >= argc) return args_detail::fail("missing value for --seed");
            uint64_t seed = 0;
            // mt19937 accepts a 32-bit seed; check the bound before casting so
            // oversized values fail loudly instead of wrapping silently.
            if (!args_detail::parseUint64(argv[i + 1], seed) ||
                seed > UINT32_MAX) {
                return args_detail::fail("invalid seed: " + std::string(argv[i + 1]));
            }
            result.args.hasSeed = true;
            result.args.seed = static_cast<uint32_t>(seed);
            ++i;
            continue;
        }
        if (!arg.empty() && arg[0] == '-') {
            return args_detail::fail("unknown option: " + arg);
        }
        // Positional args are either an integer word count or a source path.
        // Checking numeric first keeps existing `keyrush 25` behavior intact
        // and lets any non-numeric value fall through to file loading where
        // missing-file errors are much clearer than "invalid word count".
        uint64_t words = 0;
        if (args_detail::parseUint64(arg, words)) {
            if (hasWordCount) {
                return args_detail::fail("unexpected argument: " + arg);
            }
            if (words < 1 || words > static_cast<uint64_t>(MAX_WORDS)) {
                // Validate after parsing rather than clamping; a typo like 250
                // should tell the user the limit instead of silently using 200.
                return args_detail::fail("word count must be between 1 and " +
                                         std::to_string(MAX_WORDS));
            }
            hasWordCount = true;
            result.args.wordCount = static_cast<int>(words);
            continue;
        }
        if (!result.args.codePath.empty()) {
            return args_detail::fail("unexpected argument: " + arg);
        }
        result.args.codePath = arg;
    }

    // Timed mode generates its own stream of words, so a word count has no
    // meaning there. Rejecting the combination avoids surprising precedence.
    if (hasDuration && hasWordCount) {
        return args_detail::fail("cannot combine a word count with -t");
    }
    if (!result.args.customWords.empty() &&
        !result.args.wordsFilePath.empty()) {
        return args_detail::fail("cannot combine --words and --words-file");
    }
    if (result.args.hasCustomText && !result.args.wordsFilePath.empty()) {
        return args_detail::fail("cannot combine --text and --words-file");
    }
    if (!result.args.codePath.empty() &&
        (result.args.hasCustomText || !result.args.customWords.empty() ||
         !result.args.wordsFilePath.empty())) {
        return args_detail::fail(
            "cannot combine a code file with --text, --words, or --words-file");
    }
    if (!result.args.codePath.empty()) {
        if (hasWordCount) {
            return args_detail::fail("cannot combine a word count with a code file");
        }
        if (hasDuration) {
            return args_detail::fail("timed mode is not supported with a code file");
        }
        if (result.args.punctuation || result.args.numbers) {
            return args_detail::fail(
                "punctuation and numbers options are not supported with a code file");
        }
    }
    if (result.args.hasCustomText) {
        if (!result.args.customWords.empty()) {
            return args_detail::fail("cannot combine --text and --words");
        }
        if (hasWordCount) {
            return args_detail::fail("cannot combine a word count with --text");
        }
        if (hasDuration) {
            return args_detail::fail("timed mode is not supported with --text");
        }
        if (result.args.punctuation || result.args.numbers) {
            return args_detail::fail(
                "punctuation and numbers options are not supported with --text");
        }
    }
    return result;
}
