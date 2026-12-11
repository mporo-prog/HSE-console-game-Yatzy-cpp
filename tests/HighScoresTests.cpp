#include "HighScores.h"
#include "TemporaryDirectory.h"
#include "StorageFile.h"
#include <fstream>
#include <iostream>
#include <string>
#include <iterator>

namespace {
constexpr const char* PATH = "yatzy_highscores.txt";
int failures = 0;
void check(bool value, const char* message) {
    if (!value) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
void put(const std::string& data) {
    std::ofstream file(PATH, std::ios::binary);
    file << data;
}
std::string bytes() {
    std::ifstream file(PATH, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
}
int main() {
    TemporaryDirectory directory;
    HighScores scores;
    check(scores.load() && scores.getCount() == 0, "missing");
    check(scores.addScore("Ноль", 0), "zero");
    check(!scores.addScore("negative", -1), "negative");
    check(!scores.addScore("", 1) && !scores.addScore("   ", 1) &&
          !scores.addScore(nullptr, 1) && !scores.addScore("bad\nname", 1) &&
          !scores.addScore("bad\rname", 1), "invalid names");
    const std::string longName(64, 'x');
    check(!scores.addScore(longName.c_str(), 2), "long name");
    check(scores.addScore("Первый", 100) && scores.addScore("Второй", 100), "equal scores");
    for (int i = 1; i <= 8; ++i) check(scores.addScore(("Player" + std::to_string(i)).c_str(), i), "insert");
    check(scores.getCount() == 10 && scores.getTopScores()[9].score == 1, "top ten");
    check(scores.addScore("Outside", 0) && scores.getTopScores()[9].score == 1, "outside top ten");
    check(std::string(scores.getTopScores()[0].name) == "Первый" &&
          std::string(scores.getTopScores()[1].name) == "Второй", "stable ties");
    check(scores.save(), "save");
    const auto valid = bytes();
    check(scores.save() && bytes() == valid, "repeat save no duplicates");
    HighScores restarted;
    check(restarted.load() && restarted.getCount() == 10, "restart");
    std::string crlf;
    for (char ch : valid) {
        if (ch == '\n') crlf += '\r';
        crlf += ch;
    }
    put(crlf);
    check(restarted.load() && restarted.getCount() == 10, "CRLF");
    for (const auto& corrupt : {std::string("wrong\n"), std::string("YATZY_HIGHSCORES\n11\n"), valid + "extra\n", std::string("YATZY_HIGHSCORES\n1\n-1\nName\n")}) {
        put(corrupt);
        check(!restarted.load() && restarted.getCount() == 10 &&
              std::string(restarted.getTopScores()[0].name) == "Первый", "corrupt file unchanged");
    }
    // Старые файлы с дублями также сводятся к одному максимуму.
    put("YATZY_HIGHSCORES\n4\n250\nВалера\n190\nПолина\n280\nВалера\n200\nПолина\n");
    check(restarted.load() && restarted.getCount() == 2 &&
          restarted.getTopScores()[0].score == 280 &&
          restarted.getTopScores()[1].score == 200, "legacy duplicates merged");
    check(restarted.addScore("Валера", 210) && restarted.getTopScores()[0].score == 280, "lower ignored");
    check(restarted.addScore("Полина", 300) && restarted.getCount() == 2 &&
          std::string(restarted.getTopScores()[0].name) == "Полина" &&
          restarted.getTopScores()[0].score == 300, "higher replaces and reorders");
    check(restarted.addScore("Полина", 300) && restarted.getCount() == 2 &&
          restarted.save() && restarted.load() && restarted.getCount() == 2, "equal and restart");
    check(restarted.addScore(restarted.getTopScores()[1].name, 310) &&
          restarted.getCount() == 2 &&
          std::string(restarted.getTopScores()[0].name) == "Валера" &&
          restarted.getTopScores()[0].score == 310, "aliased name survives reordering");
    put(valid);
    check(!StorageFile::write(PATH, [](std::ostream& out) {
        out << "partial";
        out.setstate(std::ios::badbit);
    }) && bytes() == valid, "failed write preserves old file");
    std::filesystem::remove(PATH);
    std::filesystem::create_directory(PATH);
    check(!scores.save() && std::filesystem::is_directory(PATH), "write failure");
    return failures == 0 ? 0 : 1;
}
