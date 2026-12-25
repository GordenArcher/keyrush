#pragma once

namespace render {

// Truecolor ink/ember palette shared with the web UI so both surfaces read as
// the same product. Modern terminals support 24-bit SGR; older ones degrade
// gracefully by ignoring the color part.
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_DIM = "\033[38;2;91;95;106m";
constexpr const char* COLOR_GHOST = "\033[38;2;102;106;116m";
constexpr const char* COLOR_MID = "\033[38;2;155;157;163m";
constexpr const char* COLOR_ACCENT = "\033[38;2;245;196;81m";
constexpr const char* COLOR_ACCENT_BOLD = "\033[1;38;2;245;196;81m";
constexpr const char* COLOR_CURSOR = "\033[1;4;38;2;245;196;81m";
constexpr const char* COLOR_TEXT = "\033[38;2;236;233;223m";
constexpr const char* COLOR_TEXT_BOLD = "\033[1;38;2;236;233;223m";
constexpr const char* COLOR_SUCCESS = "\033[38;2;109;213;140m";
constexpr const char* COLOR_SUCCESS_BOLD = "\033[1;38;2;109;213;140m";
constexpr const char* COLOR_ERROR_BOLD = "\033[1;38;2;255;92;114m";
constexpr const char* COLOR_DONE_PIP = "\033[38;2;140;116;48m";

}
