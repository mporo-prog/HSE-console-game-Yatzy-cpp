#pragma once


/// Пять кубиков, их фиксация и генератор случайных чисел.
class DiceSet {
public:
    /// Количество кубиков.
    /// Количество кубиков в партии.
    static constexpr int DICE_COUNT = 5;

    /// Массив значений пяти кубиков.
    using Values = int[DICE_COUNT];
    /// Массив флагов фиксации.
    using Held = bool[DICE_COUNT];

    /// Создаёт набор и сразу бросает все кубики.
    DiceSet();

    /// Перебрасывает все незафиксированные кубики.
    void roll();

    /// Фиксирует кубик с индексом от 0 до 4.
    bool holdDice(int index);

    /// Снимает фиксацию с кубика.
    bool releaseDice(int index);

    /// Проверяет, зафиксирован ли кубик.
    bool isHeld(int index) const;

    /// Снимает фиксацию со всех кубиков.
    void resetDice();

    /// Возвращает значения всех пяти кубиков.
    const Values& getDice() const;

    /// Восстанавливает значения и фиксации кубиков из снимка.
    /// Возвращает false, если какое-то значение вне диапазона 1…6.
    bool restoreDice(const Values& values,
                    const Held& held);

private:
    /// Проверяет, что индекс находится в диапазоне 0-4.
    static bool isValidIndex(int index);

    Values m_values{};
    Held m_held{};
};