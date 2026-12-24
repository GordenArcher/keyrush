#pragma once

#include <string>
#include <unistd.h>

#include "harness/TestRunner.hpp"
#include "input/keys/KeyReader.hpp"

namespace key_reader_test {

// A pipe gives the reader a real fd without needing a terminal. Closing the
// write end after feeding bytes makes EOF immediate for escape sequence tests.
struct PipeFeed {
    int readFd = -1;
    int writeFd = -1;

    explicit PipeFeed(const std::string& bytes) {
        int fds[2] = {-1, -1};
        if (pipe(fds) != 0) return;
        readFd = fds[0];
        writeFd = fds[1];
        if (!bytes.empty()) {
            // Test strings are tiny, well under the pipe buffer, so one write
            // is expected to succeed; cast silences unused-result warnings.
            const ssize_t written = write(writeFd, bytes.data(), bytes.size());
            (void)written;
        }
        close(writeFd);
        writeFd = -1;
    }

    ~PipeFeed() {
        if (readFd >= 0) close(readFd);
        if (writeFd >= 0) close(writeFd);
    }
};

inline void registerTests(TestRunner& runner) {
    runner.add("key reader parses basic keys", [] {
        PipeFeed feed("a\r\t\x7f");
        KeyReader reader(feed.readFd);

        const auto first = reader.next(100);
        CHECK(first.has_value());
        CHECK(first->kind == KeyKind::Char);
        CHECK_EQ(first->text, "a");

        const auto enter = reader.next(100);
        CHECK(enter.has_value());
        CHECK(enter->kind == KeyKind::Char);
        CHECK_EQ(enter->text, " ");

        const auto tab = reader.next(100);
        CHECK(tab.has_value());
        CHECK(tab->kind == KeyKind::Tab);

        const auto backspace = reader.next(100);
        CHECK(backspace.has_value());
        CHECK(backspace->kind == KeyKind::Backspace);

        CHECK(!reader.next(10).has_value());
    });

    runner.add("key reader ignores arrow keys instead of quitting", [] {
        PipeFeed feed("\x1b[A" "x");
        KeyReader reader(feed.readFd);

        const auto arrow = reader.next(100);
        CHECK(arrow.has_value());
        CHECK(arrow->kind == KeyKind::Ignore);

        const auto letter = reader.next(100);
        CHECK(letter.has_value());
        CHECK(letter->kind == KeyKind::Char);
        CHECK_EQ(letter->text, "x");
    });

    runner.add("key reader treats a lone escape as quit", [] {
        PipeFeed feed("\x1b");
        KeyReader reader(feed.readFd);
        const auto escape = reader.next(100);
        CHECK(escape.has_value());
        CHECK(escape->kind == KeyKind::Escape);
    });

    runner.add("key reader consumes a full utf8 char as one key", [] {
        PipeFeed feed("\xc3\xa9");
        KeyReader reader(feed.readFd);
        const auto key = reader.next(100);
        CHECK(key.has_value());
        CHECK(key->kind == KeyKind::Char);
        CHECK_EQ(key->text, "\xc3\xa9");
    });

    runner.add("key reader handles ctrl+c and ctrl+h", [] {
        PipeFeed feed("\x03\x08");
        KeyReader reader(feed.readFd);
        const auto ctrlC = reader.next(100);
        CHECK(ctrlC.has_value());
        CHECK(ctrlC->kind == KeyKind::CtrlC);
        const auto ctrlH = reader.next(100);
        CHECK(ctrlH.has_value());
        CHECK(ctrlH->kind == KeyKind::Backspace);
    });

    runner.add("key reader ignores unknown control keys", [] {
        PipeFeed feed("\x01z");
        KeyReader reader(feed.readFd);
        const auto control = reader.next(100);
        CHECK(control.has_value());
        CHECK(control->kind == KeyKind::Ignore);
        const auto letter = reader.next(100);
        CHECK(letter.has_value());
        CHECK_EQ(letter->text, "z");
    });
}

}
