#pragma once

#include <cstddef>

#include "Category.h"
#include "Player.h"

// Вперёд объявление, чтобы избежать циклических зависимостей
class Game;

/// Полный снимок состояния партии для сохранения и восстановления.
/// Все массивы фиксированного размера.
/// Очки в пустых графах хранятся как -1 (согласно контракту ScoreCard).
struct GameState {
    /// Маркер незаполненной категории в сохранении.
    static constexpr int EMPTY_SCORE = -1;

    /// Константы ёмкости (дублируют Game::, но без циклической зависимости)
    /// Максимальное число участников.
    static constexpr std::size_t MAX_PLAYERS = 6;
    /// Количество кубиков в партии.
    static constexpr std::size_t DICE_COUNT = 5;

    char playerNames[MAX_PLAYERS][Player::MAX_NAME_SIZE] = {};
    int playerScores[MAX_PLAYERS][CATEGORY_COUNT] = {};
    bool categoryFilled[MAX_PLAYERS][CATEGORY_COUNT] = {};
    std::size_t playerCount = 0;
    std::size_t currentPlayerIndex = 0;
    int roundNumber = 0;
    int rollNumber = 0;
    int diceValues[DICE_COUNT] = {};
    bool heldFlags[DICE_COUNT] = {};
};