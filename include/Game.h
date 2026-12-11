#pragma once

#include <cstddef>
#include "Category.h"
#include "DiceSet.h"
#include "Player.h"
#include "Text.h"
#include "GameState.h"

/// Игровой процесс: игроки, раунды, ход из трёх бросков, запись очков.
/// Ввод и вывод не делает — это InputReader и ConsoleRenderer.
class Game {
public:
    /// Размеры и лимиты партии. Открыты, чтобы интерфейс брал отсюда размеры буферов.
    /// Количество кубиков в партии.
    static constexpr std::size_t DICE_COUNT = DiceSet::DICE_COUNT;
    /// Минимальное число участников.
    static constexpr std::size_t MIN_PLAYERS = 2;
    /// Максимальное число участников.
    static constexpr std::size_t MAX_PLAYERS = 6;
    /// Ёмкость буфера имени игрока.
    static constexpr std::size_t NAME_BUFFER_SIZE = Player::MAX_NAME_SIZE;
    /// Количество раундов партии.
    static constexpr int ROUND_COUNT = CATEGORY_COUNT;
    /// Максимальное число бросков за ход.
    static constexpr int MAX_ROLLS = 3;

    /// Создаёт пустую партию: игроков нет, раунд 0, бросков 0.
    Game();

    /// Добавляет игрока до начала партии.
    /// name — имя в UTF-8: не nullptr, непустое, не длиннее Player::MAX_NAME_SIZE - 1 байт, не повторяется.
    /// Возвращает false при неверном имени, если партия уже идёт или игроков MAX_PLAYERS.
    bool addPlayer(const char* name);

    /// Начинает партию с добавленными игроками: раунд 1, ходит первый, бросков 0.
    /// Возвращает false, если игроков меньше MIN_PLAYERS или партия уже началась без reset.
    bool startNewGame();

    /// Сбрасывает партию и таблицы всех игроков к состоянию после конструктора.
    void reset();

    /// Бросает неотложенные кубики и увеличивает счётчик бросков.
    /// Возвращает false, если партии нет, она завершена/прервана, либо бросков уже MAX_ROLLS.
    bool rollDice();

    /// Откладывает кубик или возвращает его в игру.
    /// dieIndex — номер кубика 0…DICE_COUNT-1, held — отложить или вернуть.
    /// Возвращает false при неверном индексе, если броска ещё не было, или партия завершена/прервана.
    bool setDieHeld(std::size_t dieIndex, bool held);

    /// Пакетная заморозка кубиков: принимает массив из DICE_COUNT флагов.
    /// Все кубики фиксируются или освобождаются одновременно.
    /// Возвращает false при неверном размере массива, если броска не было, или партия завершена/прервана.
    bool setHeldFlags(const bool* heldFlags, std::size_t count);

    /// Можно ли бросать ещё: партия идёт, не прервана, бросков меньше MAX_ROLLS.
    bool canRollAgain() const;

    /// Записывает результат в свободную графу и передаёт ход следующему игроку.
    /// category — выбранная графа; если комбинация не подходит, записывается 0.
    /// Возвращает false, если партии нет, она завершена/прервана, броска не было, графа занята или запись не удалась.
    bool commitScore(Category category);

    /// Отмечает, что игрок запросил «меню» или «выход». Программу не завершает.
    void interruptGame();

    /// Запрошен ли выход из партии.
    bool isInterrupted() const;

    /// Сыграны ли все ROUND_COUNT раундов.
    bool isGameOver() const;

    /// Сколько игроков добавлено.
    std::size_t getPlayerCount() const;

    /// Индекс игрока, который сейчас ходит.
    std::size_t getCurrentPlayerIndex() const;

    /// Имя игрока в UTF-8 или nullptr при неверном индексе.
    /// Указатель на внутренний буфер, память не передаётся.
    const char* getPlayerName(std::size_t playerIndex) const;

    /// Номер раунда 1…ROUND_COUNT; 0 — партия не начата.
    int getRoundNumber() const;

    /// Сколько бросков сделано в текущем ходу, 0…MAX_ROLLS.
    int getRollNumber() const;

    /// Значение кубика 1…6; 0 при неверном индексе или до первого броска.
    int getDieValue(std::size_t dieIndex) const;

    /// Отложен ли кубик; false при неверном индексе.
    bool isDieHeld(std::size_t dieIndex) const;

    /// Свободна ли графа у текущего игрока.
    /// Возвращает false при невалидной категории, не начатой партии или неверном индексе игрока.
    bool isCategoryFree(Category category) const;

    /// Записывает в outCategories свободные графы текущего игрока, не больше capacity.
    /// Возвращает число записанных граф; 0, если партии нет.
    std::size_t getFreeCategories(Category* outCategories, std::size_t capacity) const;

    /// Сколько очков даст текущий набор кубиков в графе. Таблицу не меняет.
    int previewScore(Category category) const;

    /// Записанное значение графы игрока; -1, если графа пуста или параметры неверны.
    int getCategoryScore(std::size_t playerIndex, Category category) const;

    /// Итог игрока с бонусом; -1 при неверном индексе.
    int getFinalScore(std::size_t playerIndex) const;

    /// Сумма верхней части таблицы игрока; -1 при неверном индексе.
    int getUpperSum(std::size_t playerIndex) const;

    /// Бонус верхней части игрока; -1 при неверном индексе.
    int getUpperBonus(std::size_t playerIndex) const;

    /// Входит ли игрок в число победителей. Несколько победителей — ничья.
    /// false, если партия не завершена или индекс неверен.
    bool isWinner(std::size_t playerIndex) const;

    /// Делает снимок текущего состояния партии в структуру GameState.
    /// Все данные копируются через безопасные функции (Text::copy).
    /// Возвращает false, если партия не начата или уже завершена.
    bool getState(GameState& outState) const;

    /// Восстанавливает партию из снимка GameState.
    /// Сначала собирает временное состояние и проверяет диапазоны.
    /// При ошибке исходная партия не меняется, возвращается false.
    bool restoreState(const GameState& state);

private:
    /// Передаёт ход следующему игроку. Если был последний — новый раунд.
    void advanceTurn();

    /// Сбрасывает кубики и счётчик бросков для нового хода.
    void resetDiceForNewTurn();

    /// Записывает очки в таблицу текущего игрока.
    /// Возвращает false, если запись не удалась (графа уже занята).
    bool writeScore(Category category, int points);

    /// Проверяет, заполнены ли все графы у всех игроков.
    bool isAllCardsComplete() const;

    /// Проверяет, не повторяется ли имя среди добавленных игроков.
    bool isNameUnique(const char* name) const;

    /// Проверяет корректность индекса игрока.
    bool isValidPlayerIndex(std::size_t playerIndex) const;

    /// Проверяет корректность индекса кубика.
    static bool isValidDieIndex(std::size_t dieIndex);

    /// Проверяет, что категория находится в диапазоне Ones..Chance.
    static bool isValidCategory(Category category);

    /// Проверяет количество игроков, индекс хода, раунд и число бросков.
    static bool isValidStateHeader(const GameState& state);
    /// Проверяет значения кубиков и фиксацию до первого броска.
    static bool areValidDice(const GameState& state);
    /// Собирает временный массив игроков, проверяя имена и таблицы.
    static bool restorePlayers(const GameState& state, Player (&players)[MAX_PLAYERS]);
    /// Проверяет и восстанавливает таблицу одного игрока.
    static bool restoreCard(const GameState& state, std::size_t player, ScoreCard& card);
    /// Применяет полностью проверенное состояние.
    void applyState(const GameState& state, const Player (&players)[MAX_PLAYERS], const DiceSet& dice);

    Player m_players[MAX_PLAYERS];
    std::size_t m_playerCount = 0;
    std::size_t m_currentPlayerIndex = 0;
    int m_roundNumber = 0;
    int m_rollNumber = 0;
    DiceSet m_dice;
    bool m_gameOver = false;
    bool m_interrupted = false;
};
