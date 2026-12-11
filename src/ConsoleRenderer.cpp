#include "ConsoleRenderer.h"
#include "Console.h"
#include "Theme.h"
#include "Text.h"

#include <iostream>

namespace {
/// Ширина столбца названий категорий в символах.
constexpr std::size_t NAME_WIDTH = 25;
/// Ширина столбца очков в символах.
constexpr std::size_t SCORE_WIDTH = 10;
/// Горизонтальный разделитель таблицы.
constexpr const char* LINE = "---------------------------------------------------------\n";

/// Выводит очки или прочерк для пустого значения с заданной шириной.
void printScore(int score, std::size_t width, ColorRole role) {
    Theme::Scope color(role);
    char text[32]{};
    if (score < 0) Text::copy(text, sizeof text, "-");
    else Text::formatInt(score, text, sizeof text);
    Console::printPadded(text, width);
}

/// Выводит одну категорию, записанные очки и возможный результат.
void showCategory(const Game& game, std::size_t player, int index) {
    const auto category = static_cast<Category>(index);
    const int score = game.getCategoryScore(player, category);
    {
        Theme::Scope color(ColorRole::Category);
        char number[8]{};
        Text::formatInt(index + 1, number, sizeof number);
        Console::printPadded(number, 4);
        Console::printPadded(getCategoryName(category), NAME_WIDTH - 4);
    }
    printScore(score, SCORE_WIDTH, ColorRole::Score);
    const int preview = score < 0 && game.getRollNumber() > 0 && !game.isGameOver()
        ? game.previewScore(category) : -1;
    printScore(preview, SCORE_WIDTH, ColorRole::Preview);
    std::cout << '\n';
}
}

/// Показывает пять кубиков и их фиксацию.
void ConsoleRenderer::showDice(const Game& game) const {
    {
        Theme::Scope color(ColorRole::Turn);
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

/// Показывает таблицу текущего игрока и возможные очки.
void ConsoleRenderer::showScoreCard(const Game& game) const {
    if (game.getPlayerCount() == 0 || game.getRoundNumber() == 0) {
        std::cout << "Партия не начата.\n";
        return;
    }
    const auto player = game.getCurrentPlayerIndex();
    {
        Theme::Scope color(ColorRole::Turn);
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

/// Показывает итоговые очки и всех победителей завершённой партии.
void ConsoleRenderer::showResults(const Game& game) const {
    if (!game.isGameOver()) {
        std::cout << "Партия ещё не завершена.\n";
        return;
    }
    std::cout << "============ Результаты партии ============\n";
    std::size_t order[Game::MAX_PLAYERS]{};
    const auto count = game.getPlayerCount();
    std::size_t winners = 0;
    for (std::size_t i = 0; i < count; ++i) {
        order[i] = i;
        if (game.isWinner(i)) ++winners;
    }
    // Сортируем индексы по убыванию очков; равные результаты не переставляем.
    for (std::size_t pass = 0; pass < count; ++pass) {
        for (std::size_t j = 0; j + 1 < count - pass; ++j) {
            if (game.getFinalScore(order[j]) < game.getFinalScore(order[j + 1])) {
                const auto temporary = order[j];
                order[j] = order[j + 1];
                order[j + 1] = temporary;
            }
        }
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto playerIndex = order[i];
        std::cout << i + 1 << ". ";
        { Theme::Scope color(ColorRole::Name); std::cout << game.getPlayerName(playerIndex); }
        { Theme::Scope color(ColorRole::Score); std::cout << " — " << game.getFinalScore(playerIndex) << " очков"; }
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
