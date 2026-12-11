#include "Theme.h"
#include "StorageFile.h"
#include "Text.h"
#include <charconv>
#include <fstream>

namespace {
/// Имя файла настроек цвета.
constexpr const char* PATH = "yatzy_colors.txt";
using Colors = ConsoleColor[Theme::ROLE_COUNT];
/// Исходная палитра в порядке ColorRole.
constexpr Colors DEFAULT_COLORS = {
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Green, ConsoleColor::Yellow, ConsoleColor::Red,
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Default, ConsoleColor::Green, ConsoleColor::Default
};
Colors colors = {
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Green, ConsoleColor::Yellow, ConsoleColor::Red,
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Default, ConsoleColor::Default, ConsoleColor::Default,
    ConsoleColor::Default, ConsoleColor::Green, ConsoleColor::Default
};
/// Названия ролей оформления в порядке ColorRole.
constexpr const char* LABELS[] = {
    "Главное меню", "Игровые действия", "Команды",
    "Первое место", "Второе место", "Третье место", "Остальные рекорды",
    "Категории", "Очки", "Возможные очки", "Ход игры (раунд и бросок)",
    "Имена игроков", "Свободные кубики", "Зафиксированные кубики", "Основной текст"
};
/// Названия цветов в порядке ConsoleColor.
constexpr const char* COLOR_LABELS[] = {
    "Цвет терминала", "Красный", "Зелёный", "Жёлтый", "Синий",
    "Фиолетовый", "Голубой", "Серый", "Белый"
};
}
namespace Theme {
/// Возвращает цвет роли или стандартный цвет.
ConsoleColor get(ColorRole role) {
    if (role == ColorRole::Error) return ConsoleColor::Red;
    const auto index = static_cast<std::size_t>(role);
    return index < ROLE_COUNT ? colors[index] : ConsoleColor::Default;
}
/// Устанавливает допустимый цвет роли; false при неверном значении.
bool set(ColorRole role, ConsoleColor color) {
    const auto index = static_cast<std::size_t>(role);
    const int value = static_cast<int>(color);
    if (index >= ROLE_COUNT || value < 0 || value >= COLOR_COUNT) return false;
    colors[index] = color;
    Console::setBaseColor(get(ColorRole::Other));
    return true;
}
/// Возвращает название настраиваемой роли.
const char* label(ColorRole role) {
    const auto index = static_cast<std::size_t>(role);
    return index < ROLE_COUNT ? LABELS[index] : "";
}
/// Возвращает название цвета палитры.
const char* colorLabel(int index) {
    return index >= 0 && index < COLOR_COUNT ? COLOR_LABELS[index] : "";
}
/// Восстанавливает стандартное оформление.
void reset() {
    for (std::size_t i = 0; i < ROLE_COUNT; ++i) colors[i] = DEFAULT_COLORS[i];
    Console::setBaseColor(get(ColorRole::Other));
}
/// Загружает настройки; при повреждении оставляет прежние.
bool load() {
    namespace fs = std::filesystem;
    std::error_code error;
    if (!fs::exists(PATH, error)) {
        if (error) return false;
        reset();
        return true;
    }
    std::ifstream file(PATH, std::ios::binary);
    char line[64]{};
    if (!StorageFile::readLine(file, line, sizeof line)) return false;
    const bool legacy = Text::equals(line, "YATZY_COLORS 1");
    if (!legacy && !Text::equals(line, "YATZY_COLORS 2")) return false;
    // Для старых настроек берём цвет первого элемента каждой объединённой группы.
    /// Соответствие ролей нового формата индексам старого.
    constexpr std::size_t legacyIndexes[] = {0, 18, 7, 8, 9, 10, 11, 12, 13, 14, 15, 17, 22, 23, 25};
    /// Количество ролей старого формата.
    constexpr std::size_t legacyCount = 27;
    ConsoleColor loaded[legacyCount]{};
    const std::size_t count = legacy ? legacyCount : ROLE_COUNT;
    for (std::size_t i = 0; i < count; ++i) {
        if (legacy && i == legacyCount - 1 && file.peek() == std::char_traits<char>::eof() && !file.bad()) break;
        if (!StorageFile::readLine(file, line, sizeof line)) return false;
        int number = -1;
        const auto result = std::from_chars(line, line + Text::length(line), number);
        if (result.ec != std::errc{} || result.ptr != line + Text::length(line) ||
            number < 0 || number >= COLOR_COUNT) return false;
        loaded[i] = static_cast<ConsoleColor>(number);
    }
    if (file.peek() != std::char_traits<char>::eof() || file.bad()) return false;
    for (std::size_t i = 0; i < ROLE_COUNT; ++i)
        colors[i] = loaded[legacy ? legacyIndexes[i] : i];
    Console::setBaseColor(get(ColorRole::Other));
    return true;
}
/// Сохраняет текущую палитру безопасной записью.
bool save() {
    return StorageFile::write(PATH, [](std::ostream& out) {
        out << "YATZY_COLORS 2\n";
        for (const auto color : colors) out << static_cast<int>(color) << '\n';
    });
}
}

/// Устанавливает цвет выбранной роли на время жизни объекта.
Theme::Scope::Scope(ColorRole role) { Console::setColor(get(role)); }
/// Возвращает основной цвет при выходе из области видимости.
Theme::Scope::~Scope() { Console::resetColor(); }
