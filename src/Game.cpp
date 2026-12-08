#include "Game.h"
#include "ScoreCalculator.h"

// ============================================================================
// Вспомогательные функции
// ============================================================================

/// Сравнивает две C-строки на равенство.
/// Используется вместо запрещённого в README strcmp.
/// Безопасно обрабатывает nullptr и останавливается на первом '\0'.
static bool areStringsEqual(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return a == b;
    }
    std::size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return false;
        }
        i++;
    }
    return a[i] == b[i];
}

// ============================================================================
// Публичные методы класса Game
// ============================================================================

Game::Game() = default;

bool Game::addPlayer(const char* name) {
    // 1. Базовые проверки валидности имени
    if (name == nullptr || name[0] == '\0') {
        return false;
    }
    // 2. Нельзя добавлять игроков, если игра уже началась или лимит исчерпан
    if (m_roundNumber > 0 || m_playerCount >= MAX_PLAYERS) {
        return false;
    }
    // 3. ВАЖНО: проверка длины ДО обрезки! Два длинных имени могут стать
    // одинаковыми после Text::copy, и проверка уникальности пропустит дубликат.
    if (Text::length(name) >= Player::MAX_NAME_SIZE) {
        return false;
    }
    // 4. Проверка на уникальность имени
    if (!isNameUnique(name)) {
        return false;
    }

    // Player::setName самостоятельно обрежет имя через Text::copy,
    // как указано в интерфейсе Димы. Мы не используем strcpy.
    m_players[m_playerCount].setName(name);
    m_playerCount++;
    return true;
}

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
    // КРИТИЧНО: пересоздаём все объекты Player через конструктор по умолчанию.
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

bool Game::rollDice() {
    // Запрещаем бросок, если игра не начата, закончена, прервана или лимит исчерпан
    if (m_roundNumber == 0 || m_gameOver || m_interrupted || m_rollNumber >= MAX_ROLLS) {
        return false;
    }

    m_dice.roll();
    m_rollNumber++;
    return true;
}

bool Game::setDieHeld(std::size_t dieIndex, bool held) {
    // Защита состояния: нельзя фиксировать кубики в завершённой или прерванной партии
    if (m_gameOver || m_interrupted) {
        return false;
    }
    // Проверка границ и условие: фиксировать можно только после хотя бы одного броска
    if (!isValidDieIndex(dieIndex) || m_rollNumber == 0) {
        return false;
    }

    // static_cast предотвращает предупреждение -Wsign-conversion в CI
    if (held) {
        m_dice.holdDice(static_cast<int>(dieIndex));
    } else {
        m_dice.releaseDice(static_cast<int>(dieIndex));
    }
    return true;
}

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

bool Game::canRollAgain() const {
    return m_roundNumber > 0 && !m_gameOver && !m_interrupted && m_rollNumber < MAX_ROLLS;
}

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

    // 1. Подсчёт очков делегируем чистым функциям ScoreCalculator (роль А)
    int points = ScoreCalculator::calculate(m_dice.getDice(), category);

    // 2. Запись в таблицу с проверкой результата (декомпозиция)
    if (!writeScore(category, points)) {
        // Если setScore вернул false (например, графа уже занята в многопоточке),
        // не передаём ход и возвращаем ошибку.
        return false;
    }

    // 3. Передача хода и проверка условий победы
    advanceTurn();
    return true;
}

void Game::interruptGame() {
    m_interrupted = true;
}

bool Game::isInterrupted() const {
    return m_interrupted;
}

bool Game::isGameOver() const {
    return m_gameOver;
}

std::size_t Game::getPlayerCount() const {
    return m_playerCount;
}

std::size_t Game::getCurrentPlayerIndex() const {
    return m_currentPlayerIndex;
}

const char* Game::getPlayerName(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return nullptr;
    }
    return m_players[playerIndex].getName();
}

int Game::getRoundNumber() const {
    return m_roundNumber;
}

int Game::getRollNumber() const {
    return m_rollNumber;
}

int Game::getDieValue(std::size_t dieIndex) const {
    // ЛОВУШКА: конструктор DiceSet бросает кубики сразу при создании.
    // Чтобы интерфейс не показывал случайные числа до первого броска игрока,
    // мы обязаны проверить m_rollNumber == 0 и вернуть 0.
    if (!isValidDieIndex(dieIndex) || m_rollNumber == 0) {
        return 0;
    }
    return m_dice.getDice()[dieIndex];
}

bool Game::isDieHeld(std::size_t dieIndex) const {
    if (!isValidDieIndex(dieIndex)) {
        return false;
    }
    return m_dice.isHeld(static_cast<int>(dieIndex));
}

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

std::size_t Game::getFreeCategories(Category* outCategories, std::size_t capacity) const {
    if (m_roundNumber == 0 || outCategories == nullptr || capacity == 0) {
        return 0;
    }

    std::size_t count = 0;
    for (int i = 0; i < CATEGORY_COUNT && count < capacity; i++) {
        Category cat = static_cast<Category>(i);
        if (isCategoryFree(cat)) {
            outCategories[count] = cat;
            count++;
        }
    }
    return count;
}

int Game::previewScore(Category category) const {
    if (!isValidCategory(category) || m_roundNumber == 0 || m_rollNumber == 0) {
        return 0;
    }
    return ScoreCalculator::calculate(m_dice.getDice(), category);
}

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

int Game::getFinalScore(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getTotalScore();
}

int Game::getUpperSum(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getUpperSum();
}

int Game::getUpperBonus(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    return m_players[playerIndex].getScoreCard().getUpperBonus();
}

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

bool Game::getState(GameState& outState) const {
    // Снимок невозможен для неактивной или завершённой партии
    if (m_roundNumber == 0 || m_gameOver) {
        return false;
    }

    // Обнуляем структуру
    for (std::size_t p = 0; p < GameState::MAX_PLAYERS; ++p) {
        Text::copy(outState.playerNames[p], Player::MAX_NAME_SIZE, "");
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            outState.playerScores[p][c] = GameState::EMPTY_SCORE;
            outState.categoryFilled[p][c] = false;
        }
    }
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
        outState.diceValues[d] = 0;
        outState.heldFlags[d] = false;
    }

    // Заполняем состояние
    outState.playerCount = m_playerCount;
    outState.currentPlayerIndex = m_currentPlayerIndex;
    outState.roundNumber = m_roundNumber;
    outState.rollNumber = m_rollNumber;

    for (std::size_t p = 0; p < m_playerCount; ++p) {
        Text::copy(outState.playerNames[p], Player::MAX_NAME_SIZE, m_players[p].getName());
        const ScoreCard& card = m_players[p].getScoreCard();
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            Category cat = static_cast<Category>(c);
            outState.categoryFilled[p][c] = card.isFilled(cat);
            outState.playerScores[p][c] = card.isFilled(cat) ? card.getScore(cat) : GameState::EMPTY_SCORE;
        }
    }

    // Кубики: если броска ещё не было (rollNumber == 0), оставляем нули
    if (m_rollNumber > 0) {
        const auto& dice = m_dice.getDice();
        for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
            outState.diceValues[d] = dice[d];
            outState.heldFlags[d] = m_dice.isHeld(static_cast<int>(d));
        }
    }

    return true;
}

bool Game::restoreState(const GameState& state) {
    // ========================================================================
    // ФАЗА 1: Валидация входных данных
    // ========================================================================

    // Проверка числа игроков
    if (state.playerCount < MIN_PLAYERS || state.playerCount > MAX_PLAYERS) {
        return false;
    }

    // Проверка индекса текущего игрока
    if (state.currentPlayerIndex >= state.playerCount) {
        return false;
    }

    // Проверка номера раунда
    if (state.roundNumber < 1 || state.roundNumber > ROUND_COUNT) {
        return false;
    }

    // Проверка числа бросков
    if (state.rollNumber < 0 || state.rollNumber > MAX_ROLLS) {
        return false;
    }

    // Проверка имён: непустые, уникальные, валидная длина
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        const char* name = state.playerNames[p];
        if (name == nullptr || name[0] == '\0') {
            return false;
        }
        if (Text::length(name) >= Player::MAX_NAME_SIZE) {
            return false;
        }
        // Проверка уникальности среди предыдущих
        for (std::size_t q = 0; q < p; ++q) {
            if (areStringsEqual(name, state.playerNames[q])) {
                return false;
            }
        }
    }

    // Проверка кубиков: если бросок был, значения должны быть 1..6
    if (state.rollNumber > 0) {
        for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
            if (state.diceValues[d] < 1 || state.diceValues[d] > 6) {
                return false;
            }
        }
    } else {
        // Если броска не было, значения должны быть 0
        for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
            if (state.diceValues[d] != 0 || state.heldFlags[d]) {
                return false;
            }
        }
    }

    // ========================================================================
    // ФАЗА 2: Сборка временного состояния
    // ========================================================================

    Player tempPlayers[MAX_PLAYERS];
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        tempPlayers[p].setName(state.playerNames[p]);
        ScoreCard& card = tempPlayers[p].getScoreCard();
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            if (state.categoryFilled[p][c]) {
                int score = state.playerScores[p][c];
                Category cat = static_cast<Category>(c);
                if (!isValidScore(cat, score)) {
                    return false;
                }
                if (!card.setScore(cat, score)) {
                    return false; // setScore вернул false (например, графа уже занята)
                }
            } else {
                // Пустая графа должна иметь EMPTY_SCORE
                if (state.playerScores[p][c] != GameState::EMPTY_SCORE) {
                    return false;
                }
            }
        }
    }

    // Проверка согласованности: число заполненных граф должно соответствовать
    // числу сделанных ходов. В игре с N игроками и R раундами, если сейчас ходит
    // игрок с индексом I, то всего сделано (R-1)*N + I ходов.
    std::size_t expectedMoves = static_cast<std::size_t>(state.roundNumber - 1) * state.playerCount + state.currentPlayerIndex;
    std::size_t actualMoves = 0;
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            if (state.categoryFilled[p][c]) {
                actualMoves++;
            }
        }
    }
    if (actualMoves != expectedMoves) {
        return false;
    }

    // ========================================================================
    // ФАЗА 3: Применение состояния (только если все проверки пройдены)
    // ========================================================================

    // Копируем временных игроков в m_players
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        m_players[p] = tempPlayers[p];
    }
    // Очищаем оставшиеся слоты
    for (std::size_t p = state.playerCount; p < MAX_PLAYERS; ++p) {
        m_players[p] = Player{};
    }

    m_playerCount = state.playerCount;
    m_currentPlayerIndex = state.currentPlayerIndex;
    m_roundNumber = state.roundNumber;
    m_rollNumber = state.rollNumber;
    m_gameOver = false;
    m_interrupted = false;

    // Восстановление кубиков: используем restoreDice для точного восстановления
    if (state.rollNumber > 0) {
        std::array<int, DICE_COUNT> diceValues;
        std::array<bool, DICE_COUNT> heldFlags;
        for (std::size_t d = 0; d < DICE_COUNT; ++d) {
            diceValues[d] = state.diceValues[d];
            heldFlags[d] = state.heldFlags[d];
        }
        if (!m_dice.restoreDice(diceValues, heldFlags)) {
            // Если восстановление не удалось, откатываем всё
            reset();
            return false;
        }
    } else {
        resetDiceForNewTurn();
    }

    return true;
}

// ============================================================================
// Приватные методы
// ============================================================================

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

void Game::resetDiceForNewTurn() {
    m_rollNumber = 0;
    m_dice.resetDice();
}

bool Game::writeScore(Category category, int points) {
    if (!isValidPlayerIndex(m_currentPlayerIndex)) {
        return false;
    }
    return m_players[m_currentPlayerIndex].getScoreCard().setScore(category, points);
}

bool Game::isAllCardsComplete() const {
    for (std::size_t i = 0; i < m_playerCount; i++) {
        if (!m_players[i].getScoreCard().isComplete()) {
            return false;
        }
    }
    return true;
}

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

bool Game::isValidPlayerIndex(std::size_t playerIndex) const {
    return playerIndex < m_playerCount;
}

bool Game::isValidDieIndex(std::size_t dieIndex) {
    return dieIndex < DICE_COUNT;
}

bool Game::isValidCategory(Category category) {
    int value = static_cast<int>(category);
    return value >= 0 && value < CATEGORY_COUNT;
}

bool Game::isValidScore(Category category, int score) {
    if (score < 0 || !isValidCategory(category)) {
        return false;
    }

    switch (category) {
        case Category::Ones:          return score <= 5;
        case Category::Twos:          return score <= 10 && score % 2 == 0;
        case Category::Threes:        return score <= 15 && score % 3 == 0;
        case Category::Fours:         return score <= 20 && score % 4 == 0;
        case Category::Fives:         return score <= 25 && score % 5 == 0;
        case Category::Sixes:         return score <= 30 && score % 6 == 0;
        case Category::ThreeOfAKind:
        case Category::FourOfAKind:
        case Category::Chance:        return score == 0 || (score >= 5 && score <= 30);
        case Category::FullHouse:     return score == 0 || score == 25;
        case Category::SmallStraight: return score == 0 || score == 30;
        case Category::LargeStraight: return score == 0 || score == 40;
        case Category::Yatzy:         return score == 0 || score == 50;
    }
    return false;
}

void Game::applyState(const GameState& /*state*/) {
    // Этот метод зарезервирован для будущей оптимизации restoreState.
    // Сейчас вся логика применения состояния уже встроена в restoreState
    // после успешной валидации.
}
