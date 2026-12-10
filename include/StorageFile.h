#pragma once
#include <filesystem>
#include <fstream>
#include <chrono>
#include <string>

namespace StorageFile {
/// Writes to a unique sibling directory, then atomically replaces the target.
/// Existing files remain intact if opening, writing or renaming fails.
template<class Writer>
bool write(const std::filesystem::path& target, Writer writer) {
    namespace fs = std::filesystem;
    std::error_code error;
    if (target.empty() || target.filename().empty()) return false;
    auto parent = target.parent_path();
    if (parent.empty()) parent = ".";
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    fs::path directory;
    bool created = false;
    for (int attempt = 0; attempt < 100; ++attempt) {
        directory = parent / (".yatzy-tmp-" + std::to_string(stamp) + "-" + std::to_string(attempt));
        if (fs::create_directory(directory, error)) {
            created = true;
            break;
        }
        if (error) return false;
    }
    if (!created) return false;
    const auto temporary = directory / "data";
    std::ofstream file(temporary, std::ios::binary);
    bool ok = file.is_open();
    if (ok) {
        writer(file);
        file.flush();
        ok = file.good();
        file.close();
        ok = ok && !file.fail();
    }
    if (ok) {
        fs::rename(temporary, target, error);
        ok = !error;
    }
    std::error_code cleanup;
    fs::remove(temporary, cleanup);
    fs::remove(directory, cleanup);
    return ok;
}

/// Reads a bounded line, accepting LF and CRLF, rejecting embedded NUL.
inline bool readLine(std::istream& file, char* buffer, std::size_t capacity) {
    if (capacity == 0) return false;
    std::size_t length = 0;
    char ch = 0;
    while (file.get(ch)) {
        if (ch == '\n') {
            if (length > 0 && buffer[length - 1] == '\r') --length;
            buffer[length] = '\0';
            return true;
        }
        if (ch == '\0') return false;
        if (length == capacity - 1) {
            if (ch == '\r' && file.get(ch) && ch == '\n') {
                buffer[length] = '\0';
                return true;
            }
            return false;
        }
        buffer[length++] = ch;
    }
    return false;
}
}
