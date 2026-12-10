#include "ConsoleRenderer.h"
#include "Console.h"
#include "Theme.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <string>

namespace {
constexpr std::size_t NAME_WIDTH = 25;
constexpr std::size_t SCORE_WIDTH = 10;
constexpr const char* LINE = "---------------------------------------------------------\n";

void printScore(int score, std::size_t width, ColorRole role) {
    Theme::Scope color(role);
    const auto text = score < 0 ? std::string("-") : std::to_string(score);
    Console::printPadded(text.c_str(), width);
}

void showCategory(const Game& game, std::size_t player, int index) {
    const auto category = static_cast<Category>(index);
    const int score = game.getCategoryScore(player, category);
    {
        Theme::Scope color(ColorRole::Category);
        auto number = std::to_string(index + 1);
        while (number.size() < 4) number += ' ';
        const auto name = number + getCategoryName(category);
        Console::printPadded(name.c_str(), NAME_WIDTH);
    }
    printScore(score, SCORE_WIDTH, ColorRole::Score);
    const int preview = score < 0 && game.getRollNumber() > 0 && !game.isGameOver()
        ? game.previewScore(category) : -1;
    printScore(preview, SCORE_WIDTH, ColorRole::Preview);
    std::cout << '\n';
}
}

void ConsoleRenderer::showDice(const Game& game) const {
    {
        Theme::Scope color(ColorRole::Roll);
        std::cout << "Бросок: " << game.getRollNumber() << '/' << Game::MAX_ROLLS << '\n';
    }
    for (std::size_t i = 0; i < Game::DICE_COUNT; ++i) {
        const bool held = game.isDieHeld(i);
        Theme::Scope color(held ? ColorRole::HeldDice : ColorRole::FreeDice);
        std::cout << i + 1 << ": ";
        if (game.getRollNumber() == 0) std::cout << "[-]\n";
        else std::cout << '[' << game.getDieValue(i) << ']' << (held ? " (фиксирован)" : " (свободен)") << '\n';
    }
}

void ConsoleRenderer::showScoreCard(const Game& game) const {
    if (game.getPlayerCount() == 0 || game.getRoundNumber() == 0) {
        std::cout << "Партия не начата.\n";
        return;
    }
    const auto player = game.getCurrentPlayerIndex();
    {
        Theme::Scope color(ColorRole::Round);
        std::cout << "Раунд " << game.getRoundNumber() << '/' << Game::ROUND_COUNT << '\n';
    }
    {
        Theme::Scope color(ColorRole::Name);
        std::cout << "Игрок: " << game.getPlayerName(player) << '\n';
    }
    std::cout << LINE;
    { Theme::Scope color(ColorRole::Category); Console::printPadded("Категория", NAME_WIDTH); }
    { Theme::Scope color(ColorRole::Score); Console::printPadded("Очки", SCORE_WIDTH); }
    { Theme::Scope color(ColorRole::Preview); std::cout << "Возможные очки\n"; }
    for (int i = 0; i < UPPER_CATEGORY_COUNT; ++i) showCategory(game, player, i);
    {
        Theme::Scope color(ColorRole::Score);
        std::cout << "Верхняя сумма: " << game.getUpperSum(player) << '\n'
                  << "Бонус: " << game.getUpperBonus(player) << '\n';
    }
    for (int i = UPPER_CATEGORY_COUNT; i < CATEGORY_COUNT; ++i) showCategory(game, player, i);
    { Theme::Scope color(ColorRole::Score); std::cout << "Итого: " << game.getFinalScore(player) << '\n'; }
    std::cout << LINE;
}

void ConsoleRenderer::showResults(const Game& game) const {
    if (!game.isGameOver()) {
        std::cout << "Партия ещё не завершена.\n";
        return;
    }
    std::cout << "============ Результаты партии ============\n";
    std::array<std::size_t, Game::MAX_PLAYERS> order{};
    const auto count = game.getPlayerCount();
    std::size_t winners = 0;
    for (std::size_t i = 0; i < count; ++i) {
        order[i] = i;
        if (game.isWinner(i)) ++winners;
    }
    std::stable_sort(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(count),
        [&game](std::size_t a, std::size_t b) { return game.getFinalScore(a) > game.getFinalScore(b); });
    for (std::size_t i = 0; i < count; ++i) {
        const auto p = order[i];
        std::cout << i + 1 << ". ";
        { Theme::Scope color(ColorRole::Name); std::cout << game.getPlayerName(p); }
        { Theme::Scope color(ColorRole::Score); std::cout << " — " << game.getFinalScore(p) << " очков"; }
        std::cout << '\n';
    }
    std::cout << (winners > 1 ? "Ничья! Победители: " : "Победитель: ");
    bool first = true;
    for (std::size_t i = 0; i < count; ++i) {
        if (!game.isWinner(i)) continue;
        if (!first) std::cout << ", ";
        { Theme::Scope color(ColorRole::Name); std::cout << game.getPlayerName(i); }
        first = false;
    }
    std::cout << '\n';
}
