#include "SaveManager.h"
#include "Game.h"
#include "StorageFile.h"
#include "TemporaryDirectory.h"
#include <fstream>
#include <iostream>
#include <string>
#include <iterator>
#include <sstream>

namespace {
int failures = 0;
void check(bool value, const char* message) {
    if (!value) {
        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }
}
bool equal(const GameState& a, const GameState& b) {
    if (a.playerCount != b.playerCount || a.currentPlayerIndex != b.currentPlayerIndex ||
        a.roundNumber != b.roundNumber || a.rollNumber != b.rollNumber) return false;
    for (std::size_t p = 0; p < a.playerCount; ++p) {
        if (std::string(a.playerNames[p]) != b.playerNames[p]) return false;
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            if (a.playerScores[p][c] != b.playerScores[p][c] ||
                a.categoryFilled[p][c] != b.categoryFilled[p][c]) return false;
        }
    }
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d)
        if (a.diceValues[d] != b.diceValues[d] || a.heldFlags[d] != b.heldFlags[d]) return false;
    return true;
}
void put(const char* path, const std::string& data) {
    std::ofstream file(path, std::ios::binary);
    file << data;
}
std::string bytes(const char* path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
}

int main() {
    TemporaryDirectory directory;
    Game game;
    check(game.addPlayer("Анна") && game.addPlayer("Борис") && game.startNewGame(), "start");
    check(game.rollDice() && game.commitScore(Category::Ones), "first turn");
    GameState expected{}, loaded{};
    for (int rolls = 0; rolls <= Game::MAX_ROLLS; ++rolls) {
        if (rolls > 0) check(game.rollDice() && game.setDieHeld(0, true), "roll and hold");
        check(game.getState(expected), "snapshot");
        check(SaveManager::save(expected, "save.txt") == SaveResult::Ok, "save");
        check(SaveManager::load("save.txt", loaded) == SaveResult::Ok && equal(expected, loaded), "round trip");
        Game restored;
        GameState actual{};
        check(restored.restoreState(loaded) && restored.getState(actual) && equal(expected, actual), "restore");
    }
    const auto valid = bytes("save.txt");
    check(valid.find("Версия формата: 1\nКоличество игроков: 2\n\n") == 0 &&
          valid.find("Индекс текущего игрока: 1") != std::string::npos &&
          valid.find("Бросок: 3") != std::string::npos &&
          valid.find("Значения кубиков: ") != std::string::npos &&
          valid.find("Фиксация кубиков: ") != std::string::npos, "labeled format");
    // Старый формат остаётся читаемым.
    std::istringstream lines(valid);
    std::string line, legacy;
    while (std::getline(lines, line)) {
        if (line.empty()) continue;
        const auto separator = line.find(": ");
        if (separator != std::string::npos) line = line.substr(separator + 2);
        legacy += line + "\n";
    }
    put("legacy.txt", legacy);
    check(SaveManager::load("legacy.txt", loaded) == SaveResult::Ok &&
          equal(expected, loaded), "legacy format");
    std::string crlf;
    for (char ch : valid) {
        if (ch == '\n') crlf += '\r';
        crlf += ch;
    }
    put("crlf.txt", crlf);
    check(SaveManager::load("crlf.txt", loaded) == SaveResult::Ok && equal(expected, loaded), "CRLF");
    check(SaveManager::load("missing.txt", loaded) == SaveResult::FileNotFound && equal(expected, loaded), "missing");
    for (const auto& corrupt : {std::string("2\n"), valid.substr(0, valid.size()/2), valid + "extra\n", std::string("1\n7\n")}) {
        put("bad.txt", corrupt);
        check(SaveManager::load("bad.txt", loaded) == SaveResult::CorruptedFile && equal(expected, loaded), "bad file unchanged");
    }
    auto duplicate = valid;
    const auto nameStart = duplicate.find("Борис");
    if (nameStart != std::string::npos) {
        duplicate.replace(nameStart, std::string("Борис").size(), "Анна");
        put("duplicate.txt", duplicate);
        check(SaveManager::load("duplicate.txt", loaded) == SaveResult::CorruptedFile &&
              equal(expected, loaded), "duplicate names rejected");
    } else {
        check(false, "second name in file");
    }
    auto invalid = expected;
    invalid.playerCount = 100;
    check(SaveManager::save(invalid, "save.txt") == SaveResult::CorruptedFile && bytes("save.txt") == valid, "invalid save preserves former file");
    invalid = expected;
    invalid.playerScores[0][0] = 100;
    check(!game.restoreState(invalid), "invalid restoration");
    GameState after{};
    check(game.getState(after) && equal(expected, after), "game unchanged");
    check(SaveManager::save(expected, "missing-directory/save.txt") == SaveResult::WriteFailed, "missing directory");
    std::filesystem::create_directory("blocked");
    check(SaveManager::save(expected, "blocked") == SaveResult::WriteFailed && std::filesystem::is_directory("blocked"), "target directory");
    check(!StorageFile::write("save.txt", [](std::ostream& out) {
        out << "partial";
        out.setstate(std::ios::badbit);
    }) && bytes("save.txt") == valid, "write failure preserves previous file");
    return failures == 0 ? 0 : 1;
}
