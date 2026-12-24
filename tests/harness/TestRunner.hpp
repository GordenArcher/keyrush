#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

struct TestCase {
    std::string name;
    std::function<void()> body;
};

// Tiny hand-rolled runner instead of pulling a dependency. The project has no
// package manager and the tests only need pass/fail with a useful message.
class TestRunner {
public:
    // Registration order is preserved so failures read in the order suites
    // were listed rather than in hash or link order.
    void add(const std::string& name, std::function<void()> body) {
        cases_.push_back(TestCase{name, std::move(body)});
    }

    // Catches per test and keeps going so one broken area does not hide
    // failures later in the run. Returns a process exit code for make.
    int run() const {
        int failed = 0;
        for (const TestCase& test : cases_) {
            try {
                test.body();
                std::cout << "PASS " << test.name << "\n";
            } catch (const std::exception& error) {
                ++failed;
                std::cout << "FAIL " << test.name << ": " << error.what() << "\n";
            }
        }
        std::cout << "\n" << (cases_.size() - failed) << "/" << cases_.size()
                  << " tests passed\n";
        return failed == 0 ? 0 : 1;
    }

private:
    std::vector<TestCase> cases_;
};

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            std::ostringstream message;                                        \
            message << "CHECK failed at " << __FILE__ << ":" << __LINE__       \
                    << ": " << #condition;                                     \
            throw std::runtime_error(message.str());                           \
        }                                                                      \
    } while (false)

#define CHECK_EQ(actual, expected)                                             \
    do {                                                                       \
        const auto actualValue = (actual);                                     \
        const auto expectedValue = (expected);                                 \
        if (!(actualValue == expectedValue)) {                                 \
            std::ostringstream message;                                        \
            message << "CHECK_EQ failed at " << __FILE__ << ":" << __LINE__    \
                    << ": " << #actual << " = " << actualValue                 \
                    << ", expected " << expectedValue;                         \
            throw std::runtime_error(message.str());                           \
        }                                                                      \
    } while (false)
