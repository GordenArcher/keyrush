#pragma once

#include <string>

// Shared by --help output and the error hint. Plain ASCII keeps it readable in
// any shell or copy-paste context without depending on terminal width.
constexpr const char* USAGE_TEXT =
    "keyrush - terminal typing test\n"
    "\n"
    "usage:\n"
    "  keyrush [words]           word test, 1-200 words (default 25)\n"
    "  keyrush -t <seconds>      timed test, 1-300 seconds (e.g. -t 20s)\n"
    "  keyrush [options] <words>\n"
    "\n"
    "options:\n"
    "  -t <seconds>              timed mode with a live countdown\n"
    "  -p, --punctuation         add punctuation and sentence capitals\n"
    "  -n, --numbers             mix numbers into the text\n"
    "  --halo, --no-halo         show or hide amber active-word halo (default on)\n"
    "  --seed <number>           reproducible word sequence\n"
    "  -h, --help                show this help\n"
    "\n"
    "keys:\n"
    "  type                      type the highlighted text\n"
    "  backspace                 fix a mistake (still costs accuracy)\n"
    "  `                         toggle amber halo mid-test\n"
    "  r / tab                   retry after finishing\n"
    "  esc / ctrl+c              quit\n";
