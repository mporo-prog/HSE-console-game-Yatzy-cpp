#pragma once
#include "Console.h"
#include <cstddef>

/// Отдельные роли оформления, сохраняемые между запусками.
enum class ColorRole {
    MainMenu, GameActions, Commands, First, Second, Third, OtherRecords,
    Category, Score, Preview, Turn, Name, FreeDice, HeldDice, Other,
    Count, Error
};
namespace Theme {
    /// Количество настраиваемых ролей оформления.
    constexpr std::size_t ROLE_COUNT = static_cast<std::size_t>(ColorRole::Count);
    /// Количество доступных вариантов цвета.
    constexpr int COLOR_COUNT = 9;
    /// Возвращает цвет роли или стандартный цвет.
    ConsoleColor get(ColorRole role);
    /// Устанавливает допустимый цвет роли; false при неверном значении.
    bool set(ColorRole role, ConsoleColor color);
    /// Возвращает название настраиваемой роли.
    const char* label(ColorRole role);
    /// Возвращает название цвета палитры.
    const char* colorLabel(int index);
    /// Восстанавливает стандартное оформление.
    void reset();
    /// Загружает настройки; при повреждении оставляет прежние.
    bool load();
    /// Сохраняет текущую палитру безопасной записью.
    bool save();
    /// Цвет для последовательности вывода; после неё возвращает основной цвет.
    class Scope {
    public:
        /// Устанавливает цвет указанной роли на время жизни объекта.
        explicit Scope(ColorRole role);
        /// Возвращает основной цвет при выходе из области видимости.
        ~Scope();
        /// Копирование запрещено, чтобы не создавать лишние сбросы цвета.
        Scope(const Scope&) = delete;
        /// Присваивание также запрещено.
        Scope& operator=(const Scope&) = delete;
    };
}
