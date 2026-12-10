#include "ConsoleRenderer.h"
#include "Console.h"
#include <iostream>
#include <sstream>
#include <string>

int main() {
    Console::setColorEnabled(false);
    Game game;
    ConsoleRenderer renderer;
    std::ostringstream output;
    auto* previous = std::cout.rdbuf(output.rdbuf());
    renderer.showDice(game);
    bool ok = output.str().find("5: [-]") != std::string::npos;
    ok = game.addPlayer("Anna") && game.addPlayer("Boris") && game.startNewGame() && ok;
    renderer.showScoreCard(game);
    ok = output.str().find("Ones") != std::string::npos && ok;
    ok = game.rollDice() && game.setDieHeld(0, true) && ok;
    renderer.showDice(game);
    renderer.showScoreCard(game);
    ok = output.str().find("фиксирован") != std::string::npos && ok;
    renderer.showResults(game);
    ok = output.str().find("ещё не завершена") != std::string::npos && ok;
    // Детерминированная ничья: одинаковые итоговые таблицы, последний ход.
    Game tie;
    ok = tie.addPlayer("Анна") && tie.addPlayer("Борис") && tie.startNewGame() && ok;
    GameState state{};
    ok = tie.getState(state) && ok;
    state.roundNumber = Game::ROUND_COUNT;
    state.currentPlayerIndex = 1;
    state.rollNumber = 1;
    for (std::size_t p = 0; p < 2; ++p) {
        for (int c = 0; c < CATEGORY_COUNT - 1; ++c) {
            state.categoryFilled[p][c] = true;
            state.playerScores[p][c] = 0;
        }
    }
    state.categoryFilled[0][static_cast<int>(Category::Chance)] = true;
    state.playerScores[0][static_cast<int>(Category::Chance)] = 5;
    for (std::size_t d = 0; d < Game::DICE_COUNT; ++d) state.diceValues[d] = 1;
    ok = tie.restoreState(state) && tie.commitScore(Category::Chance) && ok;
    output.str("");
    output.clear();
    renderer.showResults(tie);
    ok = output.str().find("Ничья!") != std::string::npos &&
         output.str().find("Анна — 5") != std::string::npos &&
         output.str().find("Борис — 5") != std::string::npos && ok;
    output.str("");
    output.clear();
    Console::printPadded("Яцзы", 6);
    ok = output.str() == "Яцзы  " && ok;
    std::cout.rdbuf(previous);
    if (!ok) {
        std::cerr << "ConsoleRenderer test failed\n";
    }
    return ok ? 0 : 1;
}
