#include "Menu.h"
#include <iostream>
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
}

int main() {
    Game game;
    std::string output;
    std::string input = "1\n2\nПолина\nПолина\nДима\n1\n1\n2\n2\n1\n";
    for (int i = 1; i < 2 * Game::ROUND_COUNT; ++i) input += "3\n1\n";
    input += "2\n";
    if (!runScenario(input, game, output) || !game.isGameOver() ||
        output.find("Результаты партии") == std::string::npos ||
        output.find("уже занято") == std::string::npos) return 1;
    Game interrupted;
    if (!runScenario("1\n2\nА\nБ\n1\nменю\n2\n", interrupted, output) ||
        !interrupted.isInterrupted()) return 1;
    Game eof;
    if (!runScenario("1\n2\nА\n", eof, output)) return 1;
    // Полная партия на шесть игроков, затем ещё одна партия на том же объекте.
    std::string six = "1\n6\nА\nБ\nВ\nГ\nД\nЕ\n";
    for (int i = 0; i < 6 * Game::ROUND_COUNT; ++i) six += "3\n1\n";
    std::string two = "1\n2\nНовый А\nНовый Б\n";
    for (int i = 0; i < 2 * Game::ROUND_COUNT; ++i) two += "3\n1\n";
    if (!runScenario(six + two + "2\n", game, output) || !game.isGameOver() ||
        game.getPlayerCount() != 2 || output.find("Новый А") == std::string::npos) return 1;
    const auto first = output.find("Результаты партии");
    if (first == std::string::npos ||
        output.find("Результаты партии", first + 1) == std::string::npos) return 1;
    // Отказ от выбора категории возвращает к ходу, не записывая очки.
    Game back;
    if (!runScenario("1\n2\nА\nБ\n3\n0\nменю\n2\n", back, output) ||
        back.getCategoryScore(0, Category::Ones) != -1) return 1;
    for (const char* scenario : {"", "1\n", "1\n2\nА\nБ\n", "1\n2\nА\nБ\n3\n", "1\n2\nА\nБ\n1\n"}) {
        Game closed;
        if (!runScenario(scenario, closed, output)) return 1;
    }
    Game longName;
    const std::string longInput = "1\n2\n" + std::string(200, 'x') + "\nА\nБ\nменю\n2\n";
    if (!runScenario(longInput, longName, output) ||
        output.find("Слишком длинная строка") == std::string::npos ||
        longName.getPlayerCount() != 2) return 1;
    return 0;
}
