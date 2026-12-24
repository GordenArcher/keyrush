#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "game/stats/Stats.hpp"
#include "game/words/WordPicker.hpp"

// Defaults match a bare `keyrush` run so callers only set fields they care
// about, especially for one-off word or timed configurations.
struct GameConfig {
    bool timed = false;
    int wordCount = 25;
    double durationSeconds = 0.0;
    TextOptions text;
    uint32_t seed = 0;
};

// Owns all mutable typing-test state. Time is supplied from outside instead
// of read from a clock inside, which keeps timing deterministic.
class GameState {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    // Converts duration to a Clock::duration once here because time_point
    // arithmetic cannot use a floating-point duration directly, and converting
    // on every tick would risk rounding differences at the deadline.
    explicit GameState(const GameConfig& config)
        : picker_(config.seed, config.text),
          timed_(config.timed),
          wordCount_(config.wordCount),
          durationSeconds_(config.durationSeconds),
          timedDuration_(std::chrono::duration_cast<Clock::duration>(
              std::chrono::duration<double>(config.durationSeconds))) {
        buildText();
    }

    // Applies one typed character at the caller's timestamp. Accepting time as
    // an argument keeps the first-key clock, countdown, and tests in control
    // of the same timeline instead of racing the system clock.
    void typeChar(const std::string& key, TimePoint now) {
        if (finished_) return;
        // Check the deadline before accepting the key so input arriving after
        // the timer runs out does not extend the test.
        tick(now);
        if (finished_) return;

        // Clock starts on the first printable key, not on startup, so reading
        // time before typing does not penalise the score.
        if (!started_) {
            started_ = true;
            startTime_ = now;
        }

        const size_t index = typed_.size();
        const bool correct =
            index < text_.size() && key.size() == 1 && key[0] == text_[index];
        ++keys_;
        // Mistakes are counted on press, before any backspace can fix them,
        // so accuracy reflects raw typing rather than the final text.
        if (!correct) ++mistakes_;
        typed_.push_back(key);

        if (!timed_) {
            // Word mode has a fixed target; reaching its length is the only
            // finish condition, and finishTime freezes the final WPM.
            if (typed_.size() == text_.size()) {
                finished_ = true;
                finishTime_ = now;
            }
        } else {
            // Timed mode has no fixed end position, so top up the text before
            // the cursor can catch up and instead rely on tick's deadline.
            appendWordsIfNeeded();
        }
    }

    // Removes the last typed glyph without touching key or mistake counters:
    // accuracy is defined on raw presses, so a correction still costs points.
    void backspace() {
        // Results screen ignores backspace so the frozen stats cannot change
        // while the player is deciding whether to retry.
        if (finished_ || typed_.empty()) return;
        typed_.pop_back();
    }

    // Called every loop iteration and before accepting a key. Only timed runs
    // can finish from the clock; word runs finish inside typeChar.
    void tick(TimePoint now) {
        if (!started_ || finished_ || !timed_) return;
        if (now - startTime_ >= timedDuration_) {
            finished_ = true;
            // Pin the finish time to the exact deadline so reported time and
            // WPM do not depend on how coarsely the loop polled.
            finishTime_ = startTime_ + timedDuration_;
        }
    }

    // Resets transient state for a retry while keeping the same picker so a
    // seeded run continues down its deterministic word stream. Start and finish
    // times are cleared so elapsed stays zero until the next first key.
    void restart() {
        typed_.clear();
        keys_ = 0;
        mistakes_ = 0;
        started_ = false;
        finished_ = false;
        startTime_ = TimePoint{};
        finishTime_ = TimePoint{};
        buildText();
    }

    // Read-only accessors keep rendering and input dispatch from mutating
    // state directly; all transitions stay inside the methods above.
    bool finished() const { return finished_; }
    bool started() const { return started_; }
    bool timed() const { return timed_; }
    int wordCount() const { return wordCount_; }
    double durationSeconds() const { return durationSeconds_; }
    const std::string& text() const { return text_; }
    const std::vector<std::string>& typed() const { return typed_; }
    int keys() const { return keys_; }
    int mistakes() const { return mistakes_; }
    int correctChars() const { return stats::countCorrect(text_, typed_); }
    double accuracy() const { return stats::computeAccuracy(keys_, mistakes_); }

    // Finished runs use the stored finish time instead of now so the results
    // screen stays stable while waiting for retry. While running, the value is
    // clamped to the timed duration so a late poll never renders a negative
    // countdown or past-deadline elapsed time.
    double elapsedSeconds(TimePoint now) const {
        if (!started_) return 0.0;
        if (finished_) {
            return std::chrono::duration<double>(finishTime_ - startTime_).count();
        }
        double elapsed =
            std::chrono::duration<double>(now - startTime_).count();
        if (elapsed < 0.0) return 0.0;
        // Clamp while running too so a delayed tick cannot briefly show a
        // negative countdown.
        if (timed_ && elapsed > durationSeconds_) return durationSeconds_;
        return elapsed;
    }

    // Countdown is only meaningful in timed mode; word runs use elapsedSeconds
    // directly in the HUD instead of a remaining value.
    double remainingSeconds(TimePoint now) const {
        if (!timed_) return 0.0;
        // max clamps floating-point drift at the deadline to exactly zero.
        return std::max(0.0, durationSeconds_ - elapsedSeconds(now));
    }

    // Live WPM recomputes from the correct prefix so backspacing a wrong glyph
    // changes the number immediately rather than waiting for the final score.
    double wpm(TimePoint now) const {
        return stats::computeWpm(correctChars(), elapsedSeconds(now));
    }

private:
    // Timed mode needs a buffer ahead of the cursor so the text never runs
    // out mid-test. Topping up only when the remaining buffer gets short keeps
    // the generated text identical for a given seed regardless of duration.
    static constexpr int TIMED_START_WORDS = 60;
    static constexpr size_t TIMED_LOOKAHEAD_CHARS = 200;

    WordPicker picker_;
    bool timed_ = false;
    int wordCount_ = 25;
    double durationSeconds_ = 0.0;
    Clock::duration timedDuration_{};

    std::string text_;
    std::vector<std::string> typed_;
    int keys_ = 0;
    int mistakes_ = 0;
    bool started_ = false;
    bool finished_ = false;
    TimePoint startTime_{};
    TimePoint finishTime_{};

    // Timed runs start with a larger block than word runs because the target
    // is time, not word count. Extension handles long durations on demand
    // without precomputing a giant text for short runs.
    void buildText() {
        text_ = picker_.makeText(timed_ ? TIMED_START_WORDS : wordCount_);
    }

    // Keeps enough untyped text ahead of the cursor in timed mode. Both sizes
    // count characters rather than bytes because each typed entry holds one
    // complete UTF-8 glyph, so the subtraction stays aligned with ASCII words.
    void appendWordsIfNeeded() {
        while (text_.size() - typed_.size() < TIMED_LOOKAHEAD_CHARS) {
            // A space is appended before every new token to match makeText's
            // single-space separation. nextToken keeps punctuation, capitals,
            // and numbers flowing into timed extensions consistently.
            text_ += ' ';
            text_ += picker_.nextToken();
        }
    }
};
