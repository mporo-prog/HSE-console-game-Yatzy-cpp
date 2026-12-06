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
    std::cout.rdbuf(previous);
    if (!ok) {
        std::cerr << "ConsoleRenderer test failed\n";
    }
    return ok ? 0 : 1;
}
