#include "Game.h"
#include "PlayerName.h"
#include "ScoreCalculator.h"

// ============================================================================
// Вспомогательные функции
// ============================================================================

/// Сравнивает две C-строки на равенство.
/// Не требует стандартного строкового контейнера.
/// Безопасно обрабатывает nullptr и останавливается на первом '\0'.
static bool areStringsEqual(const char* left, const char* right) {
    if (left == nullptr || right == nullptr) {
        return left == right;
    }
    std::size_t i = 0;
    while (left[i] != '\0' && right[i] != '\0') {
        if (left[i] != right[i]) {
            return false;
        }
        i++;
    }
    return left[i] == right[i];
}

// ============================================================================
// Публичные методы класса Game
// ============================================================================

/// Создаёт пустую партию: игроков нет, раунд 0, бросков 0.
Game::Game() = default;

/// Добавляет игрока до начала партии.
/// name — имя в UTF-8: не nullptr, непустое, не длиннее Player::MAX_NAME_SIZE - 1 байт, не повторяется.
/// Возвращает false при неверном имени, если партия уже идёт или игроков MAX_PLAYERS.
bool Game::addPlayer(const char* name) {
    // Проверяем допустимость имени.
    if (!isValidPlayerName(name)) {
        return false;
    }
    // Нельзя добавлять игроков, если игра уже началась или лимит исчерпан.
    if (m_roundNumber > 0 || m_playerCount >= MAX_PLAYERS) {
        return false;
    }
    // Проверяем уникальность имени.
    if (!isNameUnique(name)) {
        return false;
    }

    // Имя уже проверено; Player::setName копирует его в собственный буфер.
    m_players[m_playerCount].setName(name);
    m_playerCount++;
    return true;
}

/// Начинает партию с добавленными игроками: раунд 1, ходит первый, бросков 0.
/// Возвращает false, если игроков меньше MIN_PLAYERS или партия уже началась без reset.
bool Game::startNewGame() {
    // Запрещаем повторный запуск без reset(): если m_roundNumber != 0,
    // значит партия уже идёт, и нужно сначала вызвать reset().
    if (m_playerCount < MIN_PLAYERS || m_roundNumber != 0) {
        return false;
    }

    // Инициализация состояния активной партии
    m_roundNumber = 1;
    m_currentPlayerIndex = 0;
    m_rollNumber = 0;
    m_gameOver = false;
    m_interrupted = false;

    // Сбрасываем кубики, чтобы в первом раунде не было "призрачных" фиксаций
    resetDiceForNewTurn();
    return true;
}

/// Сбрасывает игру в начальное состояние (для возврата в главное меню).
/// Полностью очищает таблицы всех игроков, иначе новая партия получит старые очки.
void Game::reset() {
    // Пересоздаём все объекты Player через конструктор по умолчанию.
    // Это очищает и имена, и ScoreCard внутри каждого игрока.
    for (std::size_t i = 0; i < MAX_PLAYERS; ++i) {
        m_players[i] = Player{};
    }

    m_playerCount = 0;
    m_currentPlayerIndex = 0;
    m_roundNumber = 0;
    m_rollNumber = 0;
    m_gameOver = false;
    m_interrupted = false;

    // Сбрасываем кубики (снимает все фиксации)
    resetDiceForNewTurn();
}

/// Бросает неотложенные кубики и увеличивает счётчик бросков.
/// Возвращает false, если партии нет, она завершена/прервана, либо бросков уже MAX_ROLLS.
bool Game::rollDice() {
    // Запрещаем бросок, если игра не начата, закончена, прервана или лимит исчерпан
    if (m_roundNumber == 0 || m_gameOver || m_interrupted || m_rollNumber >= MAX_ROLLS) {
        return false;
    }

    m_dice.roll();
    m_rollNumber++;
    return true;
}

/// Откладывает кубик или возвращает его в игру.
/// dieIndex — номер кубика 0…DICE_COUNT-1, held — отложить или вернуть.
/// Возвращает false при неверном индексе, если броска ещё не было, или партия завершена/прервана.
bool Game::setDieHeld(std::size_t dieIndex, bool held) {
    // Защита состояния: нельзя фиксировать кубики в завершённой или прерванной партии
    if (m_gameOver || m_interrupted) {
        return false;
    }
    // Проверка границ и условие: фиксировать можно только после хотя бы одного броска
    if (!isValidDieIndex(dieIndex) || m_rollNumber == 0) {
        return false;
    }

    // Индекс уже проверен и помещается в int, который принимает DiceSet.
    if (held) {
        m_dice.holdDice(static_cast<int>(dieIndex));
    } else {
        m_dice.releaseDice(static_cast<int>(dieIndex));
    }
    return true;
}

/// Пакетная заморозка кубиков: принимает массив из DICE_COUNT флагов.
/// Все кубики фиксируются или освобождаются одновременно.
/// Возвращает false при неверном размере массива, если броска не было, или партия завершена/прервана.
bool Game::setHeldFlags(const bool* heldFlags, std::size_t count) {
    // Защита состояния
    if (m_gameOver || m_interrupted) {
        return false;
    }
    // Проверка размера массива и условия: фиксировать можно только после броска
    if (heldFlags == nullptr || count != DICE_COUNT || m_rollNumber == 0) {
        return false;
    }

    // Применяем все флаги сразу через DiceSet
    for (std::size_t i = 0; i < DICE_COUNT; ++i) {
        if (heldFlags[i]) {
            m_dice.holdDice(static_cast<int>(i));
        } else {
            m_dice.releaseDice(static_cast<int>(i));
        }
    }
    return true;
}

/// Можно ли бросать ещё: партия идёт, не прервана, бросков меньше MAX_ROLLS.
bool Game::canRollAgain() const {
    return m_roundNumber > 0 && !m_gameOver && !m_interrupted && m_rollNumber < MAX_ROLLS;
}

/// Записывает результат в свободную графу и передаёт ход следующему игроку.
/// category — выбранная графа; если комбинация не подходит, записывается 0.
/// Возвращает false, если партии нет, она завершена/прервана, броска не было, графа занята или запись не удалась.
bool Game::commitScore(Category category) {
    // Защита состояния: нельзя записывать очки в завершённой или прерванной партии
    if (m_gameOver || m_interrupted) {
        return false;
    }
    // Нельзя записать очки, если ход не сделан
    if (m_roundNumber == 0 || m_rollNumber == 0) {
        return false;
    }
    // Графа должна быть свободна (с проверкой диапазона внутри isCategoryFree)
    if (!isCategoryFree(category)) {
        return false;
    }

    // Подсчёт очков делегируем ScoreCalculator.
    int points = ScoreCalculator::calculate(m_dice.getDice(), category);

    // Записываем очки с проверкой результата.
    if (!writeScore(category, points)) {
        // При отказе записи ход остаётся у текущего игрока.
        return false;
    }

    // Передаём ход и проверяем завершение партии.
    advanceTurn();
    return true;
}

/// Отмечает, что игрок запросил «меню» или «выход». Программу не завершает.
void Game::interruptGame() {
    m_interrupted = true;
}

/// Запрошен ли выход из партии.
bool Game::isInterrupted() const {
    return m_interrupted;
}

/// Сыграны ли все ROUND_COUNT раундов.
bool Game::isGameOver() const {
    return m_gameOver;
}

/// Сколько игроков добавлено.
std::size_t Game::getPlayerCount() const {
    return m_playerCount;
}

/// Индекс игрока, который сейчас ходит.
std::size_t Game::getCurrentPlayerIndex() const {
    return m_currentPlayerIndex;
}

/// Имя игрока в UTF-8 или nullptr при неверном индексе.
/// Указатель на внутренний буфер, память не передаётся.
const char* Game::getPlayerName(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return nullptr;
    }
    return m_players[playerIndex].getName();
}

/// Номер раунда 1…ROUND_COUNT; 0 — партия не начата.
int Game::getRoundNumber() const {
    return m_roundNumber;
}

/// Сколько бросков сделано в текущем ходу, 0…MAX_ROLLS.
int Game::getRollNumber() const {
    return m_rollNumber;
}

/// Значение кубика 1…6; 0 при неверном индексе или до первого броска.
int Game::getDieValue(std::size_t dieIndex) const {
    // До первого броска возвращаем 0: внутренние значения DiceSet ещё не относятся к этому ходу.
    if (!isValidDieIndex(dieIndex) || m_rollNumber == 0) {
        return 0;
    }
    return m_dice.getDice()[dieIndex];
}

/// Отложен ли кубик; false при неверном индексе.
bool Game::isDieHeld(std::size_t dieIndex) const {
    if (!isValidDieIndex(dieIndex)) {
        return false;
    }
    return m_dice.isHeld(static_cast<int>(dieIndex));
}

/// Свободна ли графа у текущего игрока.
/// Возвращает false при невалидной категории, не начатой партии или неверном индексе игрока.
bool Game::isCategoryFree(Category category) const {
    // Проверка диапазона категории ДО обращения к ScoreCard.
    // Если категория невалидна, возвращаем false, чтобы избежать выхода за границы массива.
    if (!isValidCategory(category)) {
        return false;
    }
    if (m_roundNumber == 0 || !isValidPlayerIndex(m_currentPlayerIndex)) {
        return false;
    }
    return !m_players[m_currentPlayerIndex].getScoreCard().isFilled(category);
}

/// Записывает в outCategories свободные графы текущего игрока, не больше capacity.
/// Возвращает число записанных граф; 0, если партии нет.
std::size_t Game::getFreeCategories(Category* outCategories, std::size_t capacity) const {
    if (m_roundNumber == 0 || outCategories == nullptr || capacity == 0) {
        return 0;
    }

    std::size_t count = 0;
    for (int i = 0; i < CATEGORY_COUNT && count < capacity; i++) {
        Category category = static_cast<Category>(i);
        if (isCategoryFree(category)) {
            outCategories[count] = category;
            count++;
        }
    }
    return count;
}

/// Сколько очков даст текущий набор кубиков в графе. Таблицу не меняет.
int Game::previewScore(Category category) const {
    if (!isValidCategory(category) || m_roundNumber == 0 || m_rollNumber == 0) {
        return 0;
    }
    return ScoreCalculator::calculate(m_dice.getDice(), category);
}

/// Записанное значение графы игрока; -1, если графа пуста или параметры неверны.
int Game::getCategoryScore(std::size_t playerIndex, Category category) const {
    if (!isValidPlayerIndex(playerIndex) || !isValidCategory(category)) {
        return -1;
    }
    const ScoreCard& card = m_players[playerIndex].getScoreCard();
    if (!card.isFilled(category)) {
        return -1;
    }
    return card.getScore(category);
}

/// Итог игрока с бонусом; -1 при неверном индексе.
int Game::getFinalScore(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getTotalScore();
}

/// Сумма верхней части таблицы игрока; -1 при неверном индексе.
int Game::getUpperSum(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getUpperSum();
}

/// Бонус верхней части игрока; -1 при неверном индексе.
int Game::getUpperBonus(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getUpperBonus();
}

/// Входит ли игрок в число победителей. Несколько победителей — ничья.
/// false, если партия не завершена или индекс неверен.
bool Game::isWinner(std::size_t playerIndex) const {
    if (!m_gameOver || !isValidPlayerIndex(playerIndex)) {
        return false;
    }

    // Находим максимальный счёт среди всех игроков
    int maxScore = getFinalScore(0);
    for (std::size_t i = 1; i < m_playerCount; i++) {
        int score = getFinalScore(i);
        if (score > maxScore) {
            maxScore = score;
        }
    }

    // Согласно README: при равенстве очков — ничья.
    // Поэтому возвращаем true для ВСЕХ игроков, чей счёт равен максимуму.
    return getFinalScore(playerIndex) == maxScore;
}

/// Делает снимок текущего состояния партии в структуру GameState.
/// Все данные копируются через безопасные функции (Text::copy).
/// Возвращает false, если партия не начата или уже завершена.
bool Game::getState(GameState& outState) const {
    // Снимок невозможен для неактивной или завершённой партии
    if (m_roundNumber == 0 || m_gameOver) {
        return false;
    }

    // Обнуляем структуру
    for (std::size_t playerIndex = 0; playerIndex < GameState::MAX_PLAYERS; ++playerIndex) {
        Text::copy(outState.playerNames[playerIndex], Player::MAX_NAME_SIZE, "");
        for (int categoryIndex = 0; categoryIndex < CATEGORY_COUNT; ++categoryIndex) {
            outState.playerScores[playerIndex][categoryIndex] = GameState::EMPTY_SCORE;
            outState.categoryFilled[playerIndex][categoryIndex] = false;
        }
    }
    for (std::size_t dieIndex = 0; dieIndex < GameState::DICE_COUNT; ++dieIndex) {
        outState.diceValues[dieIndex] = 0;
        outState.heldFlags[dieIndex] = false;
    }

    // Заполняем состояние
    outState.playerCount = m_playerCount;
    outState.currentPlayerIndex = m_currentPlayerIndex;
    outState.roundNumber = m_roundNumber;
    outState.rollNumber = m_rollNumber;

    for (std::size_t playerIndex = 0; playerIndex < m_playerCount; ++playerIndex) {
        Text::copy(outState.playerNames[playerIndex], Player::MAX_NAME_SIZE, m_players[playerIndex].getName());
        const ScoreCard& card = m_players[playerIndex].getScoreCard();
        for (int categoryIndex = 0; categoryIndex < CATEGORY_COUNT; ++categoryIndex) {
            Category category = static_cast<Category>(categoryIndex);
            outState.categoryFilled[playerIndex][categoryIndex] = card.isFilled(category);
            outState.playerScores[playerIndex][categoryIndex] = card.isFilled(category) ? card.getScore(category) : GameState::EMPTY_SCORE;
        }
    }

    // Кубики: если броска ещё не было (rollNumber == 0), оставляем нули
    if (m_rollNumber > 0) {
        const auto& dice = m_dice.getDice();
        for (std::size_t dieIndex = 0; dieIndex < GameState::DICE_COUNT; ++dieIndex) {
            outState.diceValues[dieIndex] = dice[dieIndex];
            outState.heldFlags[dieIndex] = m_dice.isHeld(static_cast<int>(dieIndex));
        }
    }

    return true;
}

/// Восстанавливает партию из снимка GameState.
/// Сначала собирает временное состояние и проверяет диапазоны.
/// При ошибке исходная партия не меняется, возвращается false.
bool Game::restoreState(const GameState& state) {
    if (!isValidStateHeader(state) || !areValidDice(state)) return false;

    Player players[MAX_PLAYERS]{};
    if (!restorePlayers(state, players)) return false;

    // Подготавливаем кубики до изменения текущей игры.
    DiceSet dice = m_dice;
    if (state.rollNumber == 0) {
        dice.resetDice();
    } else {
        DiceSet::Values values{};
        DiceSet::Held held{};
        for (std::size_t i = 0; i < DICE_COUNT; ++i) {
            values[i] = state.diceValues[i];
            held[i] = state.heldFlags[i];
        }
        if (!dice.restoreDice(values, held)) return false;
    }

    applyState(state, players, dice);
    return true;
}

/// Проверяет количество игроков, индекс хода, раунд и число бросков.
bool Game::isValidStateHeader(const GameState& state) {
    return state.playerCount >= MIN_PLAYERS && state.playerCount <= MAX_PLAYERS &&
           state.currentPlayerIndex < state.playerCount &&
           state.roundNumber >= 1 && state.roundNumber <= ROUND_COUNT &&
           state.rollNumber >= 0 && state.rollNumber <= MAX_ROLLS;
}

/// Проверяет значения кубиков и фиксацию до первого броска.
bool Game::areValidDice(const GameState& state) {
    for (std::size_t i = 0; i < DICE_COUNT; ++i) {
        if (state.rollNumber == 0) {
            if (state.diceValues[i] != 0 || state.heldFlags[i]) return false;
        } else if (state.diceValues[i] < 1 || state.diceValues[i] > 6) {
            return false;
        }
    }
    return true;
}

/// Собирает временный массив игроков, проверяя имена и таблицы.
bool Game::restorePlayers(const GameState& state, Player (&players)[MAX_PLAYERS]) {
    for (std::size_t playerIndex = 0; playerIndex < state.playerCount; ++playerIndex) {
        const char* name = state.playerNames[playerIndex];
        if (!isValidPlayerName(name)) return false;
        for (std::size_t previous = 0; previous < playerIndex; ++previous) {
            if (areStringsEqual(name, state.playerNames[previous])) return false;
        }
        players[playerIndex].setName(name);
        if (!restoreCard(state, playerIndex, players[playerIndex].getScoreCard())) return false;
    }
    return true;
}

/// Проверяет и восстанавливает таблицу одного игрока.
bool Game::restoreCard(const GameState& state, std::size_t player, ScoreCard& card) {
    const int expected = state.roundNumber - 1 + (player < state.currentPlayerIndex ? 1 : 0);
    int actual = 0;
    for (int categoryIndex = 0; categoryIndex < CATEGORY_COUNT; ++categoryIndex) {
        const int score = state.playerScores[player][categoryIndex];
        if (state.categoryFilled[player][categoryIndex]) {
            if (!card.setScore(static_cast<Category>(categoryIndex), score)) return false;
            ++actual;
        } else if (score != GameState::EMPTY_SCORE) {
            return false;
        }
    }
    return actual == expected;
}

/// Применяет полностью проверенное состояние.
void Game::applyState(const GameState& state, const Player (&players)[MAX_PLAYERS], const DiceSet& dice) {
    for (std::size_t i = 0; i < MAX_PLAYERS; ++i) m_players[i] = players[i];
    m_dice = dice;
    m_playerCount = state.playerCount;
    m_currentPlayerIndex = state.currentPlayerIndex;
    m_roundNumber = state.roundNumber;
    m_rollNumber = state.rollNumber;
    m_gameOver = false;
    m_interrupted = false;
}

// ============================================================================
// Приватные методы
// ============================================================================

/// Передаёт ход следующему игроку. Если был последний — новый раунд.
void Game::advanceTurn() {
    resetDiceForNewTurn();

    m_currentPlayerIndex++;
    if (m_currentPlayerIndex >= m_playerCount) {
        m_currentPlayerIndex = 0;
        m_roundNumber++;

        if (m_roundNumber > ROUND_COUNT || isAllCardsComplete()) {
            m_gameOver = true;
        }
    }
}

/// Сбрасывает кубики и счётчик бросков для нового хода.
void Game::resetDiceForNewTurn() {
    m_rollNumber = 0;
    m_dice.resetDice();
}

/// Записывает очки в таблицу текущего игрока.
/// Возвращает false, если запись не удалась (графа уже занята).
bool Game::writeScore(Category category, int points) {
    if (!isValidPlayerIndex(m_currentPlayerIndex)) {
        return false;
    }
    return m_players[m_currentPlayerIndex].getScoreCard().setScore(category, points);
}

/// Проверяет, заполнены ли все графы у всех игроков.
bool Game::isAllCardsComplete() const {
    for (std::size_t i = 0; i < m_playerCount; i++) {
        if (!m_players[i].getScoreCard().isComplete()) {
            return false;
        }
    }
    return true;
}

/// Проверяет, не повторяется ли имя среди добавленных игроков.
bool Game::isNameUnique(const char* name) const {
    if (name == nullptr) {
        return false;
    }
    for (std::size_t i = 0; i < m_playerCount; i++) {
        if (areStringsEqual(name, m_players[i].getName())) {
            return false;
        }
    }
    return true;
}

/// Проверяет корректность индекса игрока.
bool Game::isValidPlayerIndex(std::size_t playerIndex) const {
    return playerIndex < m_playerCount;
}

/// Проверяет корректность индекса кубика.
bool Game::isValidDieIndex(std::size_t dieIndex) {
    return dieIndex < DICE_COUNT;
}

/// Проверяет, что категория находится в диапазоне Ones..Chance.
bool Game::isValidCategory(Category category) {
    int value = static_cast<int>(category);
    return value >= 0 && value < CATEGORY_COUNT;
}
