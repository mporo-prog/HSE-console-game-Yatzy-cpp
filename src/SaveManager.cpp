#include "SaveManager.h"
#include "Game.h"
#include "StorageFile.h"
#include "Text.h"

#include <charconv>
#include <fstream>

namespace {
/// Подпись версии текстового формата сохранения.
constexpr const char* VERSION = "Версия формата: 1";
/// Подпись поля количества игроков.
constexpr const char* PLAYER_COUNT = "Количество игроков: ";
/// Подпись поля индекса текущего игрока.
constexpr const char* CURRENT_PLAYER = "Индекс текущего игрока: ";
/// Подпись поля раунда.
constexpr const char* ROUND = "Раунд: ";
/// Подпись поля номера броска.
constexpr const char* ROLL = "Бросок: ";
/// Подпись массива значений кубиков.
constexpr const char* DICE = "Значения кубиков: ";
/// Подпись массива флагов фиксации.
constexpr const char* HELD = "Фиксация кубиков: ";
/// Максимальная ёмкость строки файла вместе с нулевым байтом.
constexpr std::size_t LINE_CAPACITY = 256;

/// Разбирает целое число, отклоняя лишние символы и переполнение.
bool parseInt(const char* begin, const char* end, int& number) {
    if (begin == end) return false;
    const auto result = std::from_chars(begin, end, number);
    return result.ec == std::errc{} && result.ptr == end;
}

/// Разбирает ровно N чисел, разделённых одним пробелом.
template<std::size_t N>
bool parseValues(const char* text, int (&values)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
        const char* end = text;
        while (*end && *end != ' ') ++end;
        if (!parseInt(text, end, values[i])) return false;
        if (i + 1 == N) return *end == 0;
        if (!*end) return false;
        text = end + 1;
    }
    return false;
}

/// Читает обязательную строку и проверяет её подпись.
bool readField(std::istream& file, char (&buffer)[LINE_CAPACITY],
               bool labeled, const char* prefix, const char*& value) {
    if (!StorageFile::readLine(file, buffer, sizeof buffer)) return false;
    value = buffer;
    if (!labeled) return true;
    while (*prefix) {
        if (*value != *prefix) return false;
        ++value;
        ++prefix;
    }
    return true;
}

/// В старом формате разделительных пустых строк нет.
bool readSeparator(std::istream& file, bool labeled) {
    if (!labeled) return true;
    char line[2]{};
    return StorageFile::readLine(file, line, sizeof line) && line[0] == '\0';
}

/// Читает поле и проверяет, что оно содержит одно целое число.
bool readIntField(std::istream& file, bool labeled, const char* prefix, int& value) {
    char buffer[LINE_CAPACITY]{};
    const char* text = nullptr;
    return readField(file, buffer, labeled, prefix, text) && parseInt(text, text + Text::length(text), value);
}

/// Читает поле и проверяет наличие ровно N целых чисел.
template<std::size_t N>
bool readValuesField(std::istream& file, bool labeled, const char* prefix, int (&values)[N]) {
    char buffer[LINE_CAPACITY]{};
    const char* text = nullptr;
    return readField(file, buffer, labeled, prefix, text) && parseValues(text, values);
}

/// Записывает фиксированный массив чисел в одну строку.
template<class T, std::size_t N>
void writeValues(std::ostream& file, const T (&values)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
        if (i != 0) file << ' ';
        file << values[i];
    }
    file << '\n';
}

/// Записывает имена и таблицы очков в установленном порядке.
void writePlayers(std::ostream& file, const GameState& state) {
    for (std::size_t i = 0; i < state.playerCount; ++i)
        file << state.playerNames[i] << '\n';
    file << '\n';
    for (std::size_t i = 0; i < state.playerCount; ++i)
        writeValues(file, state.playerScores[i]);
}

/// Формат с русскими подписями; версия без подписей также поддерживается при чтении.
void writeState(std::ostream& file, const GameState& state) {
    file << VERSION << '\n' << PLAYER_COUNT << state.playerCount << "\n\n";
    writePlayers(file, state);
    file << '\n' << CURRENT_PLAYER << state.currentPlayerIndex << '\n'
         << ROUND << state.roundNumber << '\n' << ROLL << state.rollNumber << '\n'
         << DICE;
    writeValues(file, state.diceValues);
    file << HELD;
    writeValues(file, state.heldFlags);
}

/// Читает количество игроков, имена и таблицы во временное состояние.
bool readPlayers(std::istream& file, bool labeled, GameState& state) {
    int count = 0;
    if (!readIntField(file, labeled, PLAYER_COUNT, count) ||
        count < static_cast<int>(Game::MIN_PLAYERS) || count > static_cast<int>(Game::MAX_PLAYERS))
        return false;
    state.playerCount = static_cast<std::size_t>(count);
    if (!readSeparator(file, labeled)) return false;
    for (std::size_t i = 0; i < state.playerCount; ++i) {
        if (!StorageFile::readLine(file, state.playerNames[i], sizeof state.playerNames[i])) return false;
    }
    if (!readSeparator(file, labeled)) return false;
    for (std::size_t i = 0; i < state.playerCount; ++i) {
        if (!readValuesField(file, false, "", state.playerScores[i])) return false;
        for (int c = 0; c < CATEGORY_COUNT; ++c)
            state.categoryFilled[i][c] = state.playerScores[i][c] != GameState::EMPTY_SCORE;
    }
    return readSeparator(file, labeled);
}

/// Читает положение хода и флаги; полную смысловую проверку выполняет Game.
bool readTurn(std::istream& file, bool labeled, GameState& state) {
    int player = 0;
    if (!readIntField(file, labeled, CURRENT_PLAYER, player) || player < 0 ||
        !readIntField(file, labeled, ROUND, state.roundNumber) ||
        !readIntField(file, labeled, ROLL, state.rollNumber) ||
        !readValuesField(file, labeled, DICE, state.diceValues)) return false;
    state.currentPlayerIndex = static_cast<std::size_t>(player);
    int flags[GameState::DICE_COUNT]{};
    if (!readValuesField(file, labeled, HELD, flags)) return false;
    for (std::size_t i = 0; i < GameState::DICE_COUNT; ++i) {
        if (flags[i] != 0 && flags[i] != 1) return false;
        state.heldFlags[i] = flags[i] == 1;
    }
    return true;
}
}

/// Сохраняет состояние партии в текстовый файл.
/// filePath — путь к файлу в UTF-8.
/// Возвращает SaveResult::Ok при успехе, иначе код ошибки.
SaveResult SaveManager::save(const GameState& state, const char* filePath) {
    if (filePath == nullptr || filePath[0] == '\0') return SaveResult::WriteFailed;
    Game validated;
    if (!validated.restoreState(state)) return SaveResult::CorruptedFile;
    return StorageFile::write(std::filesystem::u8path(filePath),
        [&state](std::ostream& file) { writeState(file, state); })
        ? SaveResult::Ok : SaveResult::WriteFailed;
}

/// Загружает состояние партии из текстового файла.
/// filePath — путь к файлу в UTF-8.
/// outState — структура, куда будут записаны данные.
/// При ошибке outState не меняется.
/// Возвращает SaveResult::Ok при успехе, иначе код ошибки.
SaveResult SaveManager::load(const char* filePath, GameState& outState) {
    if (filePath == nullptr || filePath[0] == '\0') return SaveResult::FileNotFound;
    const auto path = std::filesystem::u8path(filePath);
    std::error_code error;
    const bool exists = std::filesystem::exists(path, error);
    if (error) return SaveResult::CorruptedFile;
    if (!exists) return SaveResult::FileNotFound;
    std::ifstream file(path, std::ios::binary);
    char version[LINE_CAPACITY]{};
    if (!StorageFile::readLine(file, version, sizeof version)) return SaveResult::CorruptedFile;
    const bool labeled = Text::equals(version, VERSION);
    if (!labeled && !Text::equals(version, "1")) return SaveResult::CorruptedFile;

    GameState temporary{};
    if (!readPlayers(file, labeled, temporary) || !readTurn(file, labeled, temporary) ||
        file.peek() != std::char_traits<char>::eof() || file.bad()) return SaveResult::CorruptedFile;
    Game validated;
    if (!validated.restoreState(temporary)) return SaveResult::CorruptedFile;
    outState = temporary;
    return SaveResult::Ok;
}

/// Возвращает понятный текст сообщения для пользователя по коду результата.
/// Текст на русском, в UTF-8.
const char* SaveManager::messageFor(SaveResult result) {
    switch (result) {
        case SaveResult::Ok: return "Операция выполнена успешно";
        case SaveResult::FileNotFound: return "Файл сохранения не найден";
        case SaveResult::CorruptedFile: return "Файл сохранения повреждён или имеет неверный формат";
        case SaveResult::WriteFailed: return "Не удалось записать файл сохранения";
    }
    return "Неизвестная ошибка";
}
