#include "ConsoleRenderer.h"
#include "Console.h"

#include <iostream>
#include <charconv>

namespace {
constexpr std::size_t NAME_WIDTH = 25;
constexpr std::size_t SCORE_WIDTH = 10;

void printScore(int score, std::size_t width) {
    if (score < 0) {
        Console::printPadded("-", width);
        return;
    }
    // Очки игры не превышают четырёх цифр.
    char digits[16]{};
    auto result = std::to_chars(digits, digits + sizeof(digits) - 1, score);
    if (result.ec == std::errc{}) {
        Console::printPadded(digits, width);
    }
}

void showCategory(const Game& game, std::size_t player, Category category) {
    const int score = game.getCategoryScore(player, category);
    Console::printPadded(getCategoryName(category), NAME_WIDTH);
    printScore(score, SCORE_WIDTH);
    if (score < 0 && game.getRollNumber() > 0 && !game.isGameOver()) {
        printScore(game.previewScore(category), SCORE_WIDTH);
    } else {
        printScore(-1, SCORE_WIDTH);
    }
    std::cout << '\n';
}
}

void ConsoleRenderer::showDice(const Game& game) const {
    std::cout << "Бросок: " << game.getRollNumber() << '/' << Game::MAX_ROLLS << '\n';
    for (std::size_t i = 0; i < Game::DICE_COUNT; ++i) {
        std::cout << i + 1 << ": ";
        if (game.getRollNumber() == 0) {
            std::cout << "[-]\n";
            continue;
        }
        const bool held = game.isDieHeld(i);
        if (held) {
            Console::setColor(ConsoleColor::Green);
        }
        std::cout << '[' << game.getDieValue(i) << ']';
        Console::resetColor();
        std::cout << (held ? " (фиксирован)" : " (свободен)") << '\n';
    }
}

void ConsoleRenderer::showScoreCard(const Game& game) const {
    if (game.getPlayerCount() == 0 || game.getRoundNumber() == 0) {
        std::cout << "Партия не начата.\n";
        return;
    }
    const auto player = game.getCurrentPlayerIndex();
    std::cout << "Игрок: " << game.getPlayerName(player) << '\n';
    Console::printPadded("Категория", NAME_WIDTH);
    Console::printPadded("Очки", SCORE_WIDTH);
    std::cout << "Возможные очки\n";
    for (int i = 0; i < CATEGORY_COUNT; ++i) {
        showCategory(game, player, static_cast<Category>(i));
    }
    std::cout << "Верхняя сумма: " << game.getUpperSum(player) << '\n'
              << "Бонус: " << game.getUpperBonus(player) << '\n'
              << "Итого: " << game.getFinalScore(player) << '\n';
}

void ConsoleRenderer::showResults(const Game& game) const {
    if (!game.isGameOver()) {
        std::cout << "Партия ещё не завершена.\n";
        return;
    }
    std::cout << "Результаты партии:\n";
    std::size_t winners = 0;
    for (std::size_t i = 0; i < game.getPlayerCount(); ++i) {
        if (game.isWinner(i)) {
            ++winners;
        }
    }
    if (winners > 1) {
        std::cout << "Ничья!\n";
    }
    for (std::size_t i = 0; i < game.getPlayerCount(); ++i) {
        std::cout << game.getPlayerName(i) << ": " << game.getFinalScore(i);
        if (game.isWinner(i)) {
            std::cout << " — победитель";
        }
        std::cout << '\n';
    }
}
