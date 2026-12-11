#include "DiceSet.h"

#include <cstdlib>
#include <ctime>

namespace {
/// Инициализирует общий генератор один раз за запуск программы.
void seedRandom() {
    static bool initialized = false;
    if (!initialized) {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        initialized = true;
    }
}
}

/// Создаёт набор и сразу бросает все кубики.
DiceSet::DiceSet() {
    seedRandom();
    roll();
}

/// Перебрасывает все незафиксированные кубики.
void DiceSet::roll() {
    for (std::size_t i = 0; i < DICE_COUNT; ++i) {
        if (!m_held[i]) {
            m_values[i] = std::rand() % 6 + 1;
        }
    }
}

/// Фиксирует кубик с индексом от 0 до 4.
bool DiceSet::holdDice(int index) {
    if (!isValidIndex(index)) {
        return false;
    }

    m_held[static_cast<std::size_t>(index)] = true;
    return true;
}

/// Снимает фиксацию с кубика.
bool DiceSet::releaseDice(int index) {
    if (!isValidIndex(index)) {
        return false;
    }

    m_held[static_cast<std::size_t>(index)] = false;
    return true;
}

/// Проверяет, зафиксирован ли кубик.
bool DiceSet::isHeld(int index) const {
    return isValidIndex(index) &&
           m_held[static_cast<std::size_t>(index)];
}

/// Снимает фиксацию со всех кубиков.
void DiceSet::resetDice() {
    for (bool& held : m_held) held = false;
}

/// Возвращает значения всех пяти кубиков.
const DiceSet::Values&
DiceSet::getDice() const {
    return m_values;
}

/// Восстанавливает значения и фиксации кубиков из снимка.
/// Возвращает false, если какое-то значение вне диапазона 1…6.
bool DiceSet::restoreDice(const Values& values,
                          const Held& held) {
    // Валидация: все значения должны быть в диапазоне 1…6
    for (std::size_t i = 0; i < DICE_COUNT; ++i) {
        if (values[i] < 1 || values[i] > 6) {
            return false;
        }
    }

    // Применяем значения и фиксации
    for (int i = 0; i < DICE_COUNT; ++i) {
        m_values[i] = values[i];
        m_held[i] = held[i];
    }
    return true;
}

/// Проверяет, что индекс находится в диапазоне 0-4.
bool DiceSet::isValidIndex(int index) {
    return index >= 0 && index < DICE_COUNT;
}