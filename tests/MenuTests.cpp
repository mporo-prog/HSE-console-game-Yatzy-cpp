#include "Menu.h"
#include "TemporaryDirectory.h"
#include "SaveManager.h"
#include "HighScores.h"
#include "Theme.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

namespace {
bool runScenario(const std::string& input, Game& game, std::string& output) {
    std::istringstream in(input);
    std::ostringstream out;
    auto* oldIn = std::cin.rdbuf(in.rdbuf());
    auto* oldOut = std::cout.rdbuf(out.rdbuf());
    bool exited = false;
    try {
        Menu menu(game);
        menu.run();
    } catch (const ExitRequested&) {
        exited = true;
    }
    std::cin.rdbuf(oldIn);
    std::cin.clear();
    std::cout.rdbuf(oldOut);
    output = out.str();
    return exited;
}
std::string turns(int players, int firstCategory = 1) {
    std::string result;
    for (int c = firstCategory; c <= CATEGORY_COUNT; ++c)
        for (int p = 0; p < players; ++p) result += "3\n" + std::to_string(c) + "\n";
    return result;
}
bool check(bool value, const char* message) {
    if (!value) std::cerr << "FAIL: " << message << '\n';
    return value;
}
}
int main() {
    TemporaryDirectory directory;
    Game game;
    std::string output;
    const std::string first = "1\n1\n2\nПолина\nПолина\nДима\n1\n1 3\n2\n2\n3\n1\n3\n1\n";
    if (!check(runScenario(first + turns(2, 2) + "3\n", game, output) &&
        game.isGameOver() && output.find("Результаты партии") != std::string::npos &&
        output.find("уже занято") != std::string::npos, "full game / duplicate name")) return 1;
    Game interrupted;
    if (!check(runScenario("1\n1\n2\nА\nБ\n1\nменю\n8\n", interrupted, output) &&
        interrupted.isInterrupted(), "interrupt")) return 1;
    Game eof;
    if (!runScenario("1\n1\n2\nА\n", eof, output)) return 1;
    // Две партии подряд с постоянными номерами категорий.
    const std::string six = "1\n1\n6\nА\nБ\nВ\nГ\nД\nЕ\n" + turns(6);
    const std::string two = "1\n1\n2\nНовый А\nНовый Б\n" + turns(2);
    if (!check(runScenario(six + two + "3\n", game, output) && game.isGameOver() &&
        game.getPlayerCount() == 2 && output.find("Новый А") != std::string::npos, "two games")) return 1;
    const auto firstResult = output.find("Результаты партии");
    if (firstResult == std::string::npos ||
        output.find("Результаты партии", firstResult + 1) == std::string::npos) return 1;
    Game back;
    if (!runScenario("1\n1\n2\nА\nБ\n3\n0\nменю\n8\n", back, output) ||
        back.getCategoryScore(0, Category::Ones) != -1) return 1;
    for (const char* scenario : {"", "1\n", "1\n1\n2\nА\nБ\n", "1\n1\n2\nА\nБ\n3\n", "1\n1\n2\nА\nБ\n1\n"}) {
        Game closed;
        if (!runScenario(scenario, closed, output)) return 1;
    }
    Game longName;
    const std::string longInput = "1\n1\n2\n" + std::string(200, 'x') + "\nА\nБ\nменю\n8\n";
    if (!runScenario(longInput, longName, output) ||
        output.find("Слишком длинная строка") == std::string::npos ||
        longName.getPlayerCount() != 2) return 1;
    // Фиксация нескольких кубиков, неверный ввод не меняет флаги.
    Game saved;
    if (!runScenario("1\n1\n2\nА\nБ\n1\n1 3\n1\n1 6\n1\n1 1\n4\n2\n4\nменю\n8\n", saved, output)) return 1;
    GameState snapshot{};
    if (!check(SaveManager::load("yatzy_save.txt", snapshot) == SaveResult::Ok &&
        snapshot.rollNumber == 2 && snapshot.heldFlags[0] && snapshot.heldFlags[2] &&
        !snapshot.heldFlags[1] && output.find("Некорректный номер кубика") != std::string::npos,
        "multiple hold and save")) return 1;
    // Старые фиксации сохраняются после переброса и выбора новых кубиков.
    Game cumulative;
    if (!runScenario("1\n1\n2\nА\nБ\n1\n1 3\n2\n1\n2 5\nменю\n8\n", cumulative, output) ||
        !cumulative.isDieHeld(0) || !cumulative.isDieHeld(1) ||
        !cumulative.isDieHeld(2) || cumulative.isDieHeld(3) ||
        !cumulative.isDieHeld(4)) return 1;
    // Повторное указание снимает фиксацию только выбранных старых кубиков;
    // неверный ввод не изменяет предыдущее состояние.
    Game toggled;
    if (!runScenario("1\n1\n2\nА\nБ\n1\n1 3\n2\n1\n2 5\n1\n1 5 4\n1\n2 6\n1\n3 3\nменю\n8\n", toggled, output) ||
        toggled.isDieHeld(0) || !toggled.isDieHeld(1) ||
        !toggled.isDieHeld(2) || !toggled.isDieHeld(3) ||
        toggled.isDieHeld(4)) return 1;
    HighScores scores;
    if (!scores.load()) return 1;
    const auto beforeCount = scores.getCount();
    Game resumed;
    if (!runScenario("2\nменю\n3\n0\n8\n", resumed, output) ||
        resumed.getRollNumber() != snapshot.rollNumber ||
        resumed.getDieValue(0) != snapshot.diceValues[0] || !resumed.isDieHeld(0) ||
        output.find("Таблица рекордов") == std::string::npos) return 1;
    if (!scores.load() || scores.getCount() != beforeCount) return 1;
    Game clear;
    if (!runScenario("2\n1\n0\nменю\n8\n", clear, output) || clear.isDieHeld(0) || clear.isDieHeld(2)) return 1;
    // Постоянный номер занятой категории не перенумеровывается.
    Game fixed;
    if (!runScenario("1\n1\n2\nА\nБ\n3\n5\n3\n5\n3\n5\n3\n6\nменю\n8\n", fixed, output) ||
        fixed.getCategoryScore(0, Category::Fives) < 0 ||
        fixed.getCategoryScore(0, Category::Sixes) < 0 ||
        output.find("Категория уже занята.") == std::string::npos) return 1;
    std::filesystem::remove("yatzy_highscores.txt");
    // Повреждённая таблица рекордов не должна уничтожать сохранение партии.
    { std::ofstream corrupt("yatzy_highscores.txt"); corrupt << "broken\n"; }
    Game failedRecords;
    if (!runScenario("2\n" + turns(2) + "3\n", failedRecords, output) ||
        !failedRecords.isGameOver() || !std::filesystem::exists("yatzy_save.txt")) return 1;
    std::filesystem::remove("yatzy_highscores.txt");
    Game finished;
    if (!runScenario("2\n" + turns(2) + "2\n3\n0\n3\n0\n2\n8\n", finished, output) ||
        !finished.isGameOver() || std::filesystem::exists("yatzy_save.txt") ||
        !scores.load() || scores.getCount() != 2) return 1;
    Game rules;
    if (!runScenario("4\n0\n5\n0\n1\n0\n8\n", rules, output) ||
        rules.getPlayerCount() != 0 || output.find("ПРАВИЛА ИГРЫ") == std::string::npos ||
        output.find("ПРАВИЛА СОХРАНЕНИЯ") == std::string::npos) return 1;
    Game settings;
    if (!runScenario("6\n1\n3\n0\n8\n", settings, output) ||
        Theme::get(ColorRole::MainMenu) != ConsoleColor::Green ||
        !Theme::load() || Theme::get(ColorRole::MainMenu) != ConsoleColor::Green) return 1;
    Game deleting;
    if (!runScenario("1\n1\n2\nА\nБ\n4\nменю\n7\n0\n8\n", deleting, output) ||
        !std::filesystem::exists("yatzy_save.txt")) return 1;
    if (!runScenario("7\n1\n8\n", deleting, output) ||
        std::filesystem::exists("yatzy_save.txt") ||
        output.find("Сохранённая партия удалена.") == std::string::npos) return 1;
    if (!runScenario("7\n8\n", deleting, output) ||
        output.find("Нет сохранённой партии.") == std::string::npos) return 1;
    return 0;
}
