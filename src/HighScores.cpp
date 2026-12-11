
#include "HighScores.h"
#include "Text.h"
#include "PlayerName.h"
#include "StorageFile.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <string>

namespace {

constexpr const char* FILE_NAME = "yatzy_highscores.txt";
constexpr const char* FILE_HEADER = "YATZY_HIGHSCORES";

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
    if (!isValidPlayerName(name) || score < 0) {
        return false;
    }

    // Один рекорд на точное имя: худший или равный результат ничего не меняет.
    const std::string playerName(name);
    for (std::size_t i = 0; i < m_count; ++i) {
        if (playerName != m_scores[i].name) continue;
        if (score <= m_scores[i].score) return true;
        // Удаляем старую запись перед повторной вставкой в порядке очков.
        for (std::size_t j = i + 1; j < m_count; ++j) {
            m_scores[j - 1] = m_scores[j];
        }
        --m_count;
        m_scores[m_count] = {};
        break;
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
        playerName.c_str()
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
    return StorageFile::write(FILE_NAME, [this](std::ostream& file) {
        file << FILE_HEADER << '\n' << m_count << '\n';
        for (std::size_t i = 0; i < m_count; ++i) {
            file << m_scores[i].score << '\n' << m_scores[i].name << '\n';
        }
    });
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

    std::ifstream file(FILE_NAME, std::ios::binary);

    if (!file.is_open()) {
        return false;
    }

    char header[64]{};

    if (!StorageFile::readLine(file, header, sizeof(header))) {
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

    if (!StorageFile::readLine(file, numberLine, sizeof(numberLine)) ||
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

        if (!StorageFile::readLine(file, scoreLine, sizeof(scoreLine)) ||
            !parseNumber(scoreLine, score) ||
            !StorageFile::readLine(file, name, sizeof(name)) ||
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
