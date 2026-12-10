#pragma once
#include "Console.h"
#include <array>
#include <cstddef>

/// Отдельные роли оформления, сохраняемые между запусками.
enum class ColorRole {
    NewGame, LoadGame, Records, Rules, SaveRules, Settings, Exit,
    Commands, First, Second, Third, OtherRecords, Category, Score, Preview,
    Roll, Round, Name, Hold, Reroll, Commit, Save, FreeDice, HeldDice, Error, Other,
    DeleteSave, Count
};
namespace Theme {
    constexpr std::size_t ROLE_COUNT = static_cast<std::size_t>(ColorRole::Count);
    constexpr int COLOR_COUNT = 9;
    ConsoleColor get(ColorRole role);
    bool set(ColorRole role, ConsoleColor color);
    const char* label(ColorRole role);
    const char* colorLabel(int index);
    void reset();
    bool load();
    bool save();
    /// Цвет для последовательности вывода; после неё возвращает основной цвет.
    class Scope {
    public:
        explicit Scope(ColorRole role) { Console::setColor(get(role)); }
        ~Scope() { Console::resetColor(); }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };
}
