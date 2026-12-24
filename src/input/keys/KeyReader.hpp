#pragma once

#include <poll.h>
#include <unistd.h>

#include <deque>
#include <optional>
#include <string>

#include "input/keys/KeyEvent.hpp"
#include "input/utf8/Utf8.hpp"

// Reads raw key events with a timeout so the countdown and resize/signal
// flags can still be checked while no key is pressed. Escape sequences are
// consumed as a unit so arrow keys do not trigger the standalone ESC quit.
class KeyReader {
public:
    // Holds the descriptor by value but never closes it; stdin or a test pipe
    // is owned by whoever constructed the reader.
    explicit KeyReader(int fd) : fd_(fd) {}

    // Returns nullopt when the poll timeout expires with no input, which is the
    // idle wakeup the main loop uses for countdown ticks. Errors and EOF look
    // the same to the caller, so the loop exits through the normal signal path.
    std::optional<KeyEvent> next(int timeoutMs) {
        unsigned char lead = 0;
        if (!readByte(lead, timeoutMs)) return std::nullopt;

        // ESC can be either the quit key or the start of an escape sequence;
        // readEscape peeks ahead to tell the two apart.
        if (lead == KEY_ESC) return readEscape();
        // Control keys map to explicit kinds before the generic printable path
        // so Ctrl+C never becomes a wrong character in the score.
        if (lead == KEY_CTRL_C) return makeEvent(KeyKind::CtrlC);
        if (lead == KEY_BACKSPACE || lead == KEY_CTRL_H) {
            return makeEvent(KeyKind::Backspace);
        }
        if (lead == KEY_TAB) return makeEvent(KeyKind::Tab);
        if (lead == KEY_ENTER || lead == KEY_LINE_FEED) {
            // Enter is treated as space because text never stores newlines;
            // line breaks are visual and decided at render time.
            KeyEvent event;
            event.kind = KeyKind::Char;
            event.text = " ";
            return event;
        }
        // Other control bytes have no typing meaning; dropping them keeps
        // them from being counted as wrong characters.
        if (lead < KEY_SPACE) return makeEvent(KeyKind::Ignore);

        // Multi-byte UTF-8 arrives as a lead byte plus continuation bytes.
        // Collect the whole sequence so one key maps to one typed entry.
        const int length = utf8::sequenceLength(lead);
        if (length == 0) return makeEvent(KeyKind::Ignore);

        std::string bytes(1, static_cast<char>(lead));
        for (int i = 1; i < length; ++i) {
            unsigned char continuation = 0;
            if (!readByte(continuation, UTF8_TIMEOUT_MS)) {
                return makeEvent(KeyKind::Ignore);
            }
            // Malformed input can put an ASCII byte after a short sequence.
            // Pushing it back preserves that byte for the next key event.
            if (!utf8::isContinuation(continuation)) {
                pushBack(continuation);
                return makeEvent(KeyKind::Ignore);
            }
            bytes += static_cast<char>(continuation);
        }
        KeyEvent event;
        event.kind = KeyKind::Char;
        event.text = std::move(bytes);
        return event;
    }

private:
    static constexpr unsigned char KEY_CTRL_C = 3;
    static constexpr unsigned char KEY_CTRL_H = 8;
    static constexpr unsigned char KEY_TAB = 9;
    static constexpr unsigned char KEY_LINE_FEED = 10;
    static constexpr unsigned char KEY_ENTER = 13;
    static constexpr unsigned char KEY_ESC = 27;
    static constexpr unsigned char KEY_SPACE = 32;
    static constexpr unsigned char KEY_BACKSPACE = 127;
    static constexpr int ESC_TIMEOUT_MS = 30;
    static constexpr int ESC_CSI_TIMEOUT_MS = ESC_TIMEOUT_MS;
    static constexpr int UTF8_TIMEOUT_MS = 20;
    static constexpr int MAX_CSI_BYTES = 8;

    int fd_;
    std::deque<unsigned char> pushback_;

    // Builds a kind-only event. Keeping text empty for non-Char kinds means
    // callers only inspect text after checking kind.
    static KeyEvent makeEvent(KeyKind kind) {
        KeyEvent event;
        event.kind = kind;
        return event;
    }

    // Pushes one byte back to the front so malformed UTF-8 does not lose the
    // next ASCII character; deque because more than one pushback can queue up.
    void pushBack(unsigned char byte) { pushback_.push_back(byte); }

    // Polls before read so callers get a timeout without setting O_NONBLOCK on
    // shared stdin flags. Pushback is drained first so consumed-ahead bytes are
    // treated as if they just arrived from the terminal.
    bool readByte(unsigned char& out, int timeoutMs) {
        // Bytes pushed back came from the terminal already, so consume them
        // before polling the fd again.
        if (!pushback_.empty()) {
            out = pushback_.front();
            pushback_.pop_front();
            return true;
        }
        pollfd descriptor{};
        descriptor.fd = fd_;
        descriptor.events = POLLIN;
        // A signal interrupts poll with -1. Returning false lets the main
        // loop re-check the signal flags instead of spinning here.
        if (poll(&descriptor, 1, timeoutMs) <= 0) return false;
        unsigned char byte = 0;
        const ssize_t count = read(fd_, &byte, 1);
        if (count != 1) return false;
        out = byte;
        return true;
    }

    // Consumes an ESC-prefixed sequence and reports Ignore. A short timeout
    // separates a real standalone ESC press from the fast bytes of a CSI/SS3
    // sequence; 30ms is enough for local terminals without adding quit lag.
    std::optional<KeyEvent> readEscape() {
        unsigned char next = 0;
        // A lone ESC is a real quit key; a sequence arrives with bytes
        // close together, so a short poll tells the two cases apart.
        if (!readByte(next, ESC_TIMEOUT_MS)) {
            return makeEvent(KeyKind::Escape);
        }
        if (next == '[') {
            consumeCsi();
            return makeEvent(KeyKind::Ignore);
        }
        if (next == 'O') {
            // SS3 sequences are short and fixed length, e.g. F1-F4, so one
            // trailing byte is enough to drain them.
            unsigned char finalByte = 0;
            readByte(finalByte, ESC_TIMEOUT_MS);
            return makeEvent(KeyKind::Ignore);
        }
        // Alt+key and other ESC-prefixed input is not a typing key.
        return makeEvent(KeyKind::Ignore);
    }

    // Drains a CSI sequence up to its final byte. Parameter bytes vary in
    // length, so consuming until the final-byte range avoids decoding every
    // key code just to throw it away.
    void consumeCsi() {
        // CSI ends at the first byte in the 0x40..0x7E range. Bounding the
        // loop keeps malformed input from eating the rest of the session.
        for (int i = 0; i < MAX_CSI_BYTES; ++i) {
            unsigned char byte = 0;
            if (!readByte(byte, ESC_CSI_TIMEOUT_MS)) return;
            if (byte >= 0x40 && byte <= 0x7E) return;
        }
    }
};
