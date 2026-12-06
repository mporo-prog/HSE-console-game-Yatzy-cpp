
#include "HighScores.h"
#include "Text.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace {

constexpr const char* FILE_NAME = "highscores.txt";
constexpr const char* FILE_HEADER = "YATZY_HIGHSCORES";

bool isValidName(const char* name) {
    if (name == nullptr || name[0] == '\0') {
        return false;
    }

    for (std::size_t i = 0; i < 64; ++i) {
        if (name[i] == '\0') {
            return true;
        }

        if (name[i] == '\n' || name[i] == '\r') {
            return false;
        }
    }

    return false;
}

bool parseNumber(const char* text, int& number) {
    const char* end = text;

    while (*end != '\0') {
        ++end;
    }

    const auto result = std::from_chars(text, end, number);

    return result.ec == std::errc{} &&
           result.ptr == end;
}

}

bool HighScores::addScore(const char* name, int score) {
    if (!isValidName(name) || score < 0) {
        return false;
    }

    std::size_t position = 0;

    while (position < m_count &&
           m_scores[position].score >= score) {
        ++position;
    }

    if (position >= MAX_SCORES) {
        return true;
    }

    const std::size_t newCount =
        m_count < MAX_SCORES ? m_count + 1 : m_count;

    for (std::size_t i = newCount - 1; i > position; --i) {
        m_scores[i] = m_scores[i - 1];
    }

    Text::copy(
        m_scores[position].name,
        sizeof(m_scores[position].name),
        name
    );

    m_scores[position].score = score;
    m_count = newCount;

    return true;
}

const std::array<HighScoreEntry, HighScores::MAX_SCORES>& HighScores::getTopScores() const {
    return m_scores;
}

std::size_t HighScores::getCount() const {
    return m_count;
}

bool HighScores::save() const {
    std::ofstream file(FILE_NAME);

    if (!file.is_open()) {
        return false;
    }

    file << FILE_HEADER << '\n';
    file << m_count << '\n';

    for (std::size_t i = 0; i < m_count; ++i) {
        file << m_scores[i].score << '\n';
        file << m_scores[i].name << '\n';
    }

    file.flush();
    return file.good();
}

bool HighScores::load() {
    std::error_code error;
    const bool exists = std::filesystem::exists(FILE_NAME, error);

    if (error) {
        return false;
    }

    if (!exists) {
        m_scores = {};
        m_count = 0;
        return true;
    }

    std::ifstream file(FILE_NAME);

    if (!file.is_open()) {
        return false;
    }

    char header[64]{};

    if (!file.getline(header, sizeof(header))) {
        return false;
    }

    const char* expected = FILE_HEADER;
    const char* actual = header;

    while (*expected != '\0' && *actual == *expected) {
        ++expected;
        ++actual;
    }

    if (*expected != '\0' || *actual != '\0') {
        return false;
    }

    char numberLine[32]{};
    int count = 0;

    if (!file.getline(numberLine, sizeof(numberLine)) ||
        !parseNumber(numberLine, count) ||
        count < 0 ||
        count > static_cast<int>(MAX_SCORES)) {
        return false;
    }

    HighScores temporary;

    for (int i = 0; i < count; ++i) {
        char scoreLine[32]{};
        char name[64]{};
        int score = 0;

        if (!file.getline(scoreLine, sizeof(scoreLine)) ||
            !parseNumber(scoreLine, score) ||
            !file.getline(name, sizeof(name)) ||
            !temporary.addScore(name, score)) {
            return false;
        }
    }

    if (file.peek() != std::char_traits<char>::eof()) {
        return false;
    }

    if (file.bad()) {
        return false;
    }

    m_scores = temporary.m_scores;
    m_count = temporary.m_count;

    return true;
}
