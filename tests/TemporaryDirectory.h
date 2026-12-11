#pragma once
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <string>

/// Каждый тест хранения данных работает в отдельной временной директории.
class TemporaryDirectory {
public:
    TemporaryDirectory() : m_original(std::filesystem::current_path()) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int attempt = 0; attempt < 100; ++attempt) {
            m_path = std::filesystem::temp_directory_path() /
                ("yatzy-test-" + std::to_string(stamp) + "-" + std::to_string(attempt));
            if (std::filesystem::create_directory(m_path)) {
                std::filesystem::current_path(m_path);
                return;
            }
        }
        throw std::runtime_error("Cannot create test directory");
    }
    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::current_path(m_original, error);
        std::filesystem::remove_all(m_path, error);
    }
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
private:
    std::filesystem::path m_original;
    std::filesystem::path m_path;
};
