#pragma once

#include <iomanip>
#include <sstream>
#include <string>

namespace render {

// Shared number formatting so the header, telemetry rail, and results card all
// round the same way. ostringstream avoids printf buffer sizing and composes
// cleanly where the rendered values are concatenated into styled rows.
inline std::string formatFixed(double value, int precision = 1) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

}
