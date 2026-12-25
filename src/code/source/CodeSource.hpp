#pragma once

#include <fstream>
#include <sstream>
#include <string>

#include "text/format/TextFormat.hpp"

using CodeLoadResult = TextResult;

// Reads a source file, validates it as text, then normalizes it into the exact
// character stream the typing test will require. Bounds are checked after
// normalization so trailing whitespace does not trip the limit.
inline CodeLoadResult loadCodeSource(const std::string& path) {
    CodeLoadResult result;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        result.ok = false;
        result.error = "cannot open source file: " + path;
        return result;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        result.ok = false;
        result.error = "failed reading source file: " + path;
        return result;
    }
    return text_format::prepareText(buffer.str(), "source file");
}
