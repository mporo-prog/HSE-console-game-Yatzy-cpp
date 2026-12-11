#include "ScoreCard.h"

namespace {

    /// Минимальная сумма верхней части для начисления бонуса.
    constexpr int UPPER_BONUS_THRESHOLD = 63;
    /// Количество бонусных очков.
    constexpr int UPPER_BONUS = 35;

}

/// Возвращает true, если категория уже заполнена.
bool ScoreCard::isFilled(Category category) const {
    const auto index = toIndex(category);
    return index < static_cast<std::size_t>(CATEGORY_COUNT) && m_filled[index];
}

/// Записывает допустимые очки в свободную категорию.
bool ScoreCard::setScore(Category category, int score) {
    const std::size_t index = toIndex(category);

    if (index >= static_cast<std::size_t>(CATEGORY_COUNT) || m_filled[index] || !isValidScore(category, score)) {
        return false;
    }

    m_filled[index] = true;
    m_scores[index] = score;

    return true;
}

/// Возвращает очки категории или -1, если она пустая.
int ScoreCard::getScore(Category category) const {
    const auto index = toIndex(category);

    if (index >= static_cast<std::size_t>(CATEGORY_COUNT)) {
        return -1;
    }

    return m_filled[index] ? m_scores[index] : -1;
}

/// Возвращает сумму первых шести категорий без бонуса.
int ScoreCard::getUpperSum() const {
    int sum = 0;

    for (std::size_t i = 0; i < UPPER_CATEGORY_COUNT; ++i) {
        sum += m_scores[i];
    }

    return sum;
}

/// Возвращает 35 при сумме верхней части от 63, иначе 0.
int ScoreCard::getUpperBonus() const {
    return getUpperSum() >= UPPER_BONUS_THRESHOLD
        ? UPPER_BONUS : 0;
}

/// Возвращает общую сумму очков с бонусом.
int ScoreCard::getTotalScore() const {
    int sum = 0;

    for (std::size_t i = 0; i < static_cast<std::size_t>(CATEGORY_COUNT); ++i) {
        sum += m_scores[i];
    }

    return sum + getUpperBonus();
}

/// Возвращает true, если все 13 категорий заполнены.
bool ScoreCard::isComplete() const {
    for (std::size_t i = 0; i < static_cast<std::size_t>(CATEGORY_COUNT); ++i) {
        if (!m_filled[i]) {
            return false;
        }
    }

    return true;
}

/// Преобразует категорию в индекс массива.
std::size_t ScoreCard::toIndex(Category category) {
    return static_cast<std::size_t>(category);
}

/// Проверяет достижимость очков в отдельной категории.
bool ScoreCard::isValidScore(Category category, int score) {
    if (score < 0) return false;
    const int index = static_cast<int>(category);
    if (index >= 0 && index < UPPER_CATEGORY_COUNT) {
        const int face = index + 1;
        return score <= 5 * face && score % face == 0;
    }
    switch (category) {
        case Category::ThreeOfAKind:
        case Category::FourOfAKind: return score == 0 || (score >= 5 && score <= 30);
        case Category::Chance: return score >= 5 && score <= 30;
        case Category::FullHouse: return score == 0 || score == 25;
        case Category::SmallStraight: return score == 0 || score == 30;
        case Category::LargeStraight: return score == 0 || score == 40;
        case Category::Yatzy: return score == 0 || score == 50;
        default: return false;
    }
}
