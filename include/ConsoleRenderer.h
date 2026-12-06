#pragma once

#include "Game.h"

/// Отображает состояние игры, не изменяя его.
class ConsoleRenderer {
public:
    /// Показывает пять кубиков и их фиксацию.
    void showDice(const Game& game) const;

    /// Показывает таблицу текущего игрока и возможные очки.
    void showScoreCard(const Game& game) const;

    /// Показывает итоговые очки и всех победителей завершённой партии.
    void showResults(const Game& game) const;
};
