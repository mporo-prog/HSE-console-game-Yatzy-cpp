#pragma once

#include "Category.h"
#include <cstddef>
#include "DiceSet.h"

/// Вычисляет очки по кубикам, не изменяя состояние партии.
class ScoreCalculator {
public:
    /// Возвращает очки категории или 0 при недопустимой комбинации.
    static int calculate(
        const DiceSet::Values& dice,
        Category category
    );

private:
    /// Размер массива частот: значения 1–6, индекс 0 не используется.
    static constexpr int FACE_COUNT = 7;
    /// Количество выпадений каждого значения кубика.
    using Counts = int[FACE_COUNT];

    /// Проверяет значения кубиков от 1 до 6.
    static bool isValidDice(const DiceSet::Values& dice);

    /// Увеличивает частоты значений кубиков в предварительно обнулённом массиве counts.
    static void countValues(const DiceSet::Values& dice, Counts& counts);

    /// Возвращает сумму всех кубиков.
    static int sumAll(const DiceSet::Values& dice);

    /// Проверяет наличие minCount одинаковых кубиков.
    static bool hasSameValues(
        const Counts& counts,
        int minCount
    );

    /// Проверяет комбинацию из трёх одинаковых и пары.
    static bool isFullHouse(const Counts& counts);

    /// Проверяет последовательность заданной длины.
    static bool hasStraight(
        const Counts& counts,
        int length
    );
};
