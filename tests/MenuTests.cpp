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
    return 0;
}
