
#include "Player.h"
#include "Text.h"

/// Создаёт игрока с указанным именем.
Player::Player() = default;

/// Создаёт игрока с указанным именем.
Player::Player(const char* name) {
    setName(name);
}

/// Изменяет имя игрока.
/// Длинные имена обрезаются через Text::copy.
void Player::setName(const char* name) {
    Text::copy(m_name, MAX_NAME_SIZE, name);
}

/// Возвращает имя игрока.
const char* Player::getName() const {
    return m_name;
}

/// Возвращает таблицу очков только для чтения.
ScoreCard& Player::getScoreCard() {
    return m_scoreCard;
}

/// Возвращает таблицу очков только для чтения.
const ScoreCard& Player::getScoreCard() const {
    return m_scoreCard;
}
