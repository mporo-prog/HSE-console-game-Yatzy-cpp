#pragma once

#include <cstddef>

#include "Category.h"
#include "DiceSet.h"
#include "Player.h"

/// Игровой процесс: игроки, раунды, ход из трёх бросков, запись очков.
/// Ввод и вывод не делает — это InputReader и ConsoleRenderer.
class Game {
public:
    /// Размеры и лимиты партии. Открыты, чтобы интерфейс брал отсюда размеры буферов.
    static constexpr std::size_t DICE_COUNT = DiceSet::DICE_COUNT;
    static constexpr std::size_t MIN_PLAYERS = 2;
    static constexpr std::size_t MAX_PLAYERS = 6;
    static constexpr std::size_t NAME_BUFFER_SIZE = Player::MAX_NAME_SIZE;
    static constexpr int ROUND_COUNT = CATEGORY_COUNT;
    static constexpr int MAX_ROLLS = 3;

    Game();
    bool addPlayer(const char* name);
    bool startNewGame();
    void reset();
    bool rollDice();
    bool setDieHeld(std::size_t dieIndex, bool held);
    bool canRollAgain() const;
    bool commitScore(Category category);
    void interruptGame();
    bool isInterrupted() const;
    bool isGameOver() const;
    std::size_t getPlayerCount() const;
    std::size_t getCurrentPlayerIndex() const;
    const char* getPlayerName(std::size_t playerIndex) const;
    int getRoundNumber() const;
    int getRollNumber() const;
    int getDieValue(std::size_t dieIndex) const;
    bool isDieHeld(std::size_t dieIndex) const;
    bool isCategoryFree(Category category) const;
    std::size_t getFreeCategories(Category* outCategories, std::size_t capacity) const;
    int previewScore(Category category) const;
    int getCategoryScore(std::size_t playerIndex, Category category) const;
    /// Возвращает сумму верхней секции или -1 для неверного индекса.
    int getUpperSum(std::size_t playerIndex) const;
    /// Возвращает бонус верхней секции или -1 для неверного индекса.
    int getUpperBonus(std::size_t playerIndex) const;
    int getFinalScore(std::size_t playerIndex) const;
    bool isWinner(std::size_t playerIndex) const;

private:
    /// Передаёт ход следующему игроку. Если был последний — новый раунд.
    void advanceTurn();

    /// Сбрасывает кубики и счётчик бросков для нового хода.
    void resetDiceForNewTurn();

    /// Проверяет, заполнены ли все графы у всех игроков.
    bool isAllCardsComplete() const;

    /// Проверяет, не повторяется ли имя среди добавленных игроков.
    bool isNameUnique(const char* name) const;

    /// Проверяет корректность индекса игрока.
    bool isValidPlayerIndex(std::size_t playerIndex) const;

    /// Проверяет корректность индекса кубика. (Сделан static по совету Clang-Tidy)
    static bool isValidDieIndex(std::size_t dieIndex);

    Player m_players[MAX_PLAYERS];
    std::size_t m_playerCount = 0;
    std::size_t m_currentPlayerIndex = 0;
    int m_roundNumber = 0;
    int m_rollNumber = 0;
    DiceSet m_dice;
    bool m_gameOver = false;
    bool m_interrupted = false;
};