#include "Theme.h"
#include "StorageFile.h"
#include <charconv>
#include <fstream>
#include <string_view>

namespace {
constexpr const char* PATH = "yatzy_colors.txt";
using Colors = std::array<ConsoleColor, Theme::ROLE_COUNT>;
Colors defaults() {
    Colors values{};
    values.fill(ConsoleColor::Default);
    values[static_cast<std::size_t>(ColorRole::First)] = ConsoleColor::Yellow;
    values[static_cast<std::size_t>(ColorRole::Second)] = ConsoleColor::Gray;
    values[static_cast<std::size_t>(ColorRole::Third)] = ConsoleColor::Red;
    values[static_cast<std::size_t>(ColorRole::HeldDice)] = ConsoleColor::Green;
    values[static_cast<std::size_t>(ColorRole::Error)] = ConsoleColor::Red;
    return values;
}
Colors colors = defaults();
constexpr const char* LABELS[] = {
    "Новая игра", "Загрузить игру", "Таблица рекордов", "Правила игры",
    "Правила сохранения", "Настройка цветов", "Выход", "Команды",
    "Первое место", "Второе место", "Третье место", "Остальные рекорды",
    "Категории", "Очки", "Возможные очки", "Бросок", "Раунд", "Имена игроков",
    "Фиксация кубиков", "Переброс", "Записать очки", "Сохранить игру",
    "Свободные кубики", "Зафиксированные кубики", "Ошибки", "Остальной текст",
    "Удалить сохранение"
};
constexpr const char* COLOR_LABELS[] = {
    "Цвет терминала", "Красный", "Зелёный", "Жёлтый", "Синий",
    "Фиолетовый", "Голубой", "Серый", "Белый"
};
}
namespace Theme {
ConsoleColor get(ColorRole role) {
    const auto index = static_cast<std::size_t>(role);
    return index < ROLE_COUNT ? colors[index] : ConsoleColor::Default;
}
bool set(ColorRole role, ConsoleColor color) {
    const auto index = static_cast<std::size_t>(role);
    const int value = static_cast<int>(color);
    if (index >= ROLE_COUNT || value < 0 || value >= COLOR_COUNT) return false;
    colors[index] = color;
    Console::setBaseColor(get(ColorRole::Other));
    return true;
}
const char* label(ColorRole role) {
    const auto index = static_cast<std::size_t>(role);
    return index < ROLE_COUNT ? LABELS[index] : "";
}
const char* colorLabel(int index) {
    return index >= 0 && index < COLOR_COUNT ? COLOR_LABELS[index] : "";
}
void reset() {
    colors = defaults();
    Console::setBaseColor(get(ColorRole::Other));
}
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
    if (!StorageFile::readLine(file, line, sizeof line) ||
        std::string_view(line) != "YATZY_COLORS 1") return false;
    Colors temporary = defaults();
    for (std::size_t i = 0; i < ROLE_COUNT; ++i) {
        // В старых настройках отсутствует только последняя роль.
        if (i == ROLE_COUNT - 1 && file.peek() == std::char_traits<char>::eof() && !file.bad()) break;
        auto& color = temporary[i];
        if (!StorageFile::readLine(file, line, sizeof line)) return false;
        const std::string_view value(line);
        int number = -1;
        const auto result = std::from_chars(value.data(), value.data()+value.size(), number);
        if (result.ec != std::errc{} || result.ptr != value.data()+value.size() ||
            number < 0 || number >= COLOR_COUNT) return false;
        color = static_cast<ConsoleColor>(number);
    }
    if (file.peek() != std::char_traits<char>::eof() || file.bad()) return false;
    colors = temporary;
    Console::setBaseColor(get(ColorRole::Other));
    return true;
}
bool save() {
    return StorageFile::write(PATH, [](std::ostream& out) {
        out << "YATZY_COLORS 1\n";
        for (const auto color : colors) out << static_cast<int>(color) << '\n';
    });
}
}
