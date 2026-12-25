#pragma once

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

struct CodeProgress {
    bool found = false;
    size_t cursor = 0;
};

namespace code_progress {

// FNV-1a is small, dependency-free, and stable across runs/machines, unlike
// std::hash which is only guaranteed within one process. Used both for the
// filename key of a source path and to detect when the file content changed.
inline uint64_t fnv1a(const std::string& text) {
    uint64_t hash = 1469598103934665603ULL;
    for (const char raw : text) {
        hash ^= static_cast<unsigned char>(raw);
        hash *= 1099511628211ULL;
    }
    return hash;
}

inline std::string pathKey(const std::string& sourcePath) {
    std::error_code ec;
    const std::filesystem::path path(sourcePath);
    const std::filesystem::path canonical =
        std::filesystem::weakly_canonical(path, ec);
    if (!ec) return canonical.string();
    const std::filesystem::path absolute =
        std::filesystem::absolute(path, ec);
    return ec ? sourcePath : absolute.lexically_normal().string();
}

// State lives with other XDG state by default. KEYRUSH_STATE_DIR overrides it
// for tests or users who keep dotfiles/config elsewhere.
inline std::filesystem::path stateDir() {
    if (const char* overrideDir = std::getenv("KEYRUSH_STATE_DIR");
        overrideDir != nullptr && *overrideDir != '\0') {
        return std::filesystem::path(overrideDir);
    }
    if (const char* xdg = std::getenv("XDG_STATE_HOME");
        xdg != nullptr && *xdg != '\0') {
        return std::filesystem::path(xdg) / "keyrush";
    }
    if (const char* home = std::getenv("HOME");
        home != nullptr && *home != '\0') {
        return std::filesystem::path(home) / ".local" / "state" / "keyrush";
    }
    return std::filesystem::path("/tmp") / "keyrush-state";
}

inline std::filesystem::path progressFile(const std::string& sourcePath) {
    std::ostringstream name;
    name << "code-" << std::hex << fnv1a(pathKey(sourcePath)) << ".pos";
    return stateDir() / name.str();
}

// Stores a single versioned line: content hash plus cursor character index.
// Saving is best-effort; a read-only home directory must never break typing.
inline bool saveCodeProgress(const std::string& sourcePath,
                             const std::string& sourceText, size_t cursor) {
    std::error_code ec;
    const std::filesystem::path dir = stateDir();
    std::filesystem::create_directories(dir, ec);
    if (ec) return false;
    std::ofstream file(progressFile(sourcePath), std::ios::trunc);
    if (!file) return false;
    file << "v1 " << std::hex << fnv1a(sourceText) << " " << std::dec
         << cursor << "\n";
    return static_cast<bool>(file);
}

// A hash mismatch means the source file changed since the save, so the old
// cursor is discarded rather than dropping the player somewhere invalid.
inline CodeProgress loadCodeProgress(const std::string& sourcePath,
                                     const std::string& sourceText) {
    std::ifstream file(progressFile(sourcePath));
    if (!file) return {};
    std::string version;
    std::string savedHash;
    size_t cursor = 0;
    if (!(file >> version >> savedHash >> cursor)) return {};
    if (version != "v1") return {};
    std::ostringstream currentHash;
    currentHash << std::hex << fnv1a(sourceText);
    if (savedHash != currentHash.str()) return {};
    return CodeProgress{true, cursor};
}

inline void clearCodeProgress(const std::string& sourcePath) {
    std::error_code ec;
    std::filesystem::remove(progressFile(sourcePath), ec);
}

}  // namespace code_progress
