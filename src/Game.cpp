#include "../include/Game.h"

#include "ScoreCalculator.h"
#include "Text.h"

// ============================================================================
// Вспомогательные функции
// ============================================================================

/// Сравнивает две C-строки на равенство.
/// Используется вместо запрещённого в README strcmp.
/// Безопасно обрабатывает nullptr и останавливается на первом '\0'.
static bool areStringsEqual(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return a == b; // Оба nullptr -> true, один nullptr -> false
    }
    std::size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return false;
        }
        i++;
    }
    // Строки равны, если мы дошли до конца обеих одновременно
    return a[i] == b[i];
}

// ============================================================================
// Публичные методы класса Game
// ============================================================================

/// Конструктор по умолчанию.
/// Все поля инициализируются значениями по умолчанию, указанными в Game.h.
Game::Game() = default;

bool Game::addPlayer(const char* name) {
    // 1. Базовые проверки валидности имени
    if (name == nullptr || name[0] == '\0' ||
        Text::length(name) >= NAME_BUFFER_SIZE) {
        return false;
    }
    // 2. Нельзя добавлять игроков, если игра уже началась или лимит исчерпан
    if (m_roundNumber > 0 || m_playerCount >= MAX_PLAYERS) {
        return false;
    }
    // 3. Проверка на уникальность имени
    if (!isNameUnique(name)) {
        return false;
    }

    // Длина проверена: имя будет скопировано без обрезки.
    m_players[m_playerCount].setName(name);
    m_playerCount++;
    return true;
}

bool Game::startNewGame() {
    // Игра не может начаться с менее чем 2 игроками
    if (m_playerCount < MIN_PLAYERS) {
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
/// Сами объекты Player остаются в памяти, но m_playerCount = 0 скрывает их.
void Game::reset() {
    m_playerCount = 0;
    m_currentPlayerIndex = 0;
    m_roundNumber = 0;
    m_rollNumber = 0;
    m_gameOver = false;
    m_interrupted = false;
}

bool Game::rollDice() {
    // Запрещаем бросок, если игра не начата, закончена, прервана или лимит исчерпан
    if (m_roundNumber == 0 || m_gameOver || m_interrupted || m_rollNumber >= MAX_ROLLS) {
        return false;
    }

    m_dice.roll(); // Бросает только те кубики, которые не зафиксированы (held == false)
    m_rollNumber++;
    return true;
}

bool Game::setDieHeld(std::size_t dieIndex, bool held) {
    // Проверка границ и условие: фиксировать можно только после хотя бы одного броска
    if (!isValidDieIndex(dieIndex) || m_rollNumber == 0) {
        return false;
    }

    // ВАЖНО: static_cast предотвращает предупреждение -Wsign-conversion в CI,
    // так как методы DiceSet принимают int, а у нас std::size_t.
    if (held) {
        m_dice.holdDice(static_cast<int>(dieIndex));
    } else {
        m_dice.releaseDice(static_cast<int>(dieIndex));
    }
    return true;
}

bool Game::canRollAgain() const {
    return m_roundNumber > 0 && !m_gameOver && !m_interrupted && m_rollNumber < MAX_ROLLS;
}

bool Game::commitScore(Category category) {
    // Нельзя записать очки, если ход не сделан или графа уже занята
    if (m_roundNumber == 0 || m_rollNumber == 0 || !isCategoryFree(category)) {
        return false;
    }

    // 1. Подсчёт очков делегируем чистым функциям ScoreCalculator (роль А)
    int points = ScoreCalculator::calculate(m_dice.getDice(), category);

    // 2. Запись в таблицу текущего игрока (ScoreCard сам обработает логику бонусов)
    m_players[m_currentPlayerIndex].getScoreCard().setScore(category, points);

    // 3. Передача хода и проверка условий победы (декомпозиция для соблюдения правила ~30 строк)
    advanceTurn();

    return true;
}

/// Отмечает прерывание, но НЕ вызывает exit(). Состояние игры сохраняется.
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
    if (m_roundNumber == 0 || !isValidPlayerIndex(m_currentPlayerIndex)) {
        return false;
    }
    // Инвертируем результат, так как ScoreCard хранит признак "заполнено"
    return !m_players[m_currentPlayerIndex].getScoreCard().isFilled(category);
}

std::size_t Game::getFreeCategories(Category* outCategories, std::size_t capacity) const {
    // Защита от переполнения буфера вызывающей стороны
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
    // Предпросмотр не должен менять состояние игры или таблицы очков
    if (m_roundNumber == 0 || m_rollNumber == 0) {
        return 0;
    }
    return ScoreCalculator::calculate(m_dice.getDice(), category);
}

int Game::getCategoryScore(std::size_t playerIndex, Category category) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    const ScoreCard& card = m_players[playerIndex].getScoreCard();
    // Возвращаем -1, если графа ещё не заполнена (согласно контракту интерфейса)
    if (!card.isFilled(category)) {
        return -1;
    }
    return card.getScore(category);
}

int Game::getFinalScore(std::size_t playerIndex) const {
    if (!isValidPlayerIndex(playerIndex)) {
        return -1;
    }
    // getTotalScore уже включает в себя бонус верхней части, если он положен
    return m_players[playerIndex].getScoreCard().getTotalScore();
}

bool Game::isWinner(std::size_t playerIndex) const {
    // Победителей можно определять только после окончания игры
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

// ============================================================================
// Приватные методы (Декомпозиция)
// ============================================================================

/// Передаёт ход следующему игроку. Если это был последний игрок, начинает новый раунд.
/// Проверяет условие окончания игры.
void Game::advanceTurn() {
    resetDiceForNewTurn();

    m_currentPlayerIndex++;
    if (m_currentPlayerIndex >= m_playerCount) {
        m_currentPlayerIndex = 0;
        m_roundNumber++;

        // Игра заканчивается, если сыграно 13 раундов ИЛИ все таблицы заполнены
        if (m_roundNumber > ROUND_COUNT || isAllCardsComplete()) {
            m_gameOver = true;
        }
    }
}

/// Сбрасывает счётчик бросков и снимает все фиксации кубиков.
/// КРИТИЧНО: если этого не сделать, зафиксированные кубики перейдут к следующему игроку.
void Game::resetDiceForNewTurn() {
    m_rollNumber = 0;
    m_dice.resetDice();
}

/// Проверяет, заполнены ли все 13 категорий у каждого игрока.
bool Game::isAllCardsComplete() const {
    for (std::size_t i = 0; i < m_playerCount; i++) {
        if (!m_players[i].getScoreCard().isComplete()) {
            return false;
        }
    }
    return true;
}

/// Проверяет, не встречалось ли уже такое имя среди добавленных игроков.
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
