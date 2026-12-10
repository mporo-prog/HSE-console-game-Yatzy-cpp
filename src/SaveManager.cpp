#include "SaveManager.h"
#include "Game.h"
#include "StorageFile.h"

#include <fstream>
#include <string_view>
#include <algorithm>

// ============================================================================
// Вспомогательные функции для парсинга
// ============================================================================

/// Парсит целое число из строки. Возвращает false при ошибке.
static bool parseInt(const char* str, int& outValue) {
    if (str == nullptr || str[0] == '\0') {
        return false;
    }

    bool negative = false;
    std::size_t i = 0;
    if (str[0] == '-') {
        negative = true;
        i = 1;
    }
    if (str[i] == '\0') {
        return false;
    }

    int value = 0;
    for (; str[i] != '\0'; ++i) {
        if (str[i] < '0' || str[i] > '9') {
            return false;
        }

        const int digit = str[i] - '0';
        if (negative) {
            if (value < -214748364 ||
                (value == -214748364 && digit > 8)) {
                return false;
            }
            value = value * 10 - digit;
        } else {
            if (value > 214748364 ||
                (value == 214748364 && digit > 7)) {
                return false;
            }
            value = value * 10 + digit;
        }
    }

    outValue = value;
    return true;
}

/// Парсит строку с точным числом целых значений, разделённых пробелами.
static bool parseValues(char* line, int* values, std::size_t count) {
    if (line == nullptr || values == nullptr || count == 0) {
        return false;
    }

    char* token = line;
    for (std::size_t i = 0; i < count; ++i) {
        char* space = token;
        while (*space != ' ' && *space != '\0') {
            ++space;
        }

        const char saved = *space;
        *space = '\0';
        const bool parsed = parseInt(token, values[i]);
        *space = saved;
        if (!parsed) {
            return false;
        }

        if (i + 1 == count) {
            return saved == '\0';
        }
        if (saved != ' ') {
            return false;
        }
        token = space + 1;
    }

    return false;
}

/// Читает строку с ожидаемой подписью; старый формат не содержит подписей.
static bool readField(std::istream& file, char* buffer, std::size_t capacity,
                      bool labeled, std::string_view prefix) {
    if (!StorageFile::readLine(file, buffer, capacity)) return false;
    if (!labeled) return true;
    const std::string_view line(buffer);
    if (line.substr(0, prefix.size()) != prefix) return false;
    const auto value = line.substr(prefix.size());
    std::copy(value.begin(), value.end(), buffer);
    buffer[value.size()] = '\0';
    return true;
}
static bool readSeparator(std::istream& file, bool labeled) {
    if (!labeled) return true;
    char line[2]{};
    return StorageFile::readLine(file, line, sizeof line) && line[0] == '\0';
}

// ============================================================================
// Реализация SaveManager
// ============================================================================

SaveResult SaveManager::save(const GameState& state, const char* filePath) {
    if (filePath == nullptr || filePath[0] == '\0') {
        return SaveResult::WriteFailed;
    }

    Game validated;
    if (!validated.restoreState(state)) return SaveResult::CorruptedFile;
    const bool saved = StorageFile::write(std::filesystem::u8path(filePath),
        [&state](std::ostream& file) {
    // Версия формата
    file << "Версия формата: 1\n";

    // Число игроков
    file << "Количество игроков: " << state.playerCount << "\n\n";

    // Имена игроков
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        file << state.playerNames[p] << "\n";
    }

    file << '\n';
    // Таблицы очков: 13 граф для каждого игрока
    for (std::size_t p = 0; p < state.playerCount; ++p) {
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            file << state.playerScores[p][c];
            if (c < CATEGORY_COUNT - 1) {
                file << " ";
            }
        }
        file << "\n";
    }

    // Текущий игрок, раунд, номер броска
    file << "\nИндекс текущего игрока: " << state.currentPlayerIndex << "\n";
    file << "Раунд: " << state.roundNumber << "\n";
    file << "Бросок: " << state.rollNumber << "\n";

    // Значения кубиков
    file << "Значения кубиков: ";
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
        file << state.diceValues[d];
        if (d < GameState::DICE_COUNT - 1) {
            file << " ";
        }
    }
    file << "\n";

    // Флаги фиксации
    file << "Фиксация кубиков: ";
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
        file << (state.heldFlags[d] ? "1" : "0");
        if (d < GameState::DICE_COUNT - 1) {
            file << " ";
        }
    }
    file << "\n";

        });
    return saved ? SaveResult::Ok : SaveResult::WriteFailed;
}

SaveResult SaveManager::load(const char* filePath, GameState& outState) {
    if (filePath == nullptr || filePath[0] == '\0') {
        return SaveResult::FileNotFound;
    }

    std::ifstream file(std::filesystem::u8path(filePath), std::ios::binary);
    if (!file.is_open()) {
        return SaveResult::FileNotFound;
    }

    // Временное состояние для безопасного парсинга
    GameState tempState{};
    char lineBuffer[256];

    // Версия формата
    if (!StorageFile::readLine(file, lineBuffer, sizeof(lineBuffer))) {
        return SaveResult::CorruptedFile;
    }
    const bool labeled = std::string_view(lineBuffer) == "Версия формата: 1";
    int version = 0;
    if (!labeled && (!parseInt(lineBuffer, version) || version != 1)) {
        return SaveResult::CorruptedFile;
    }

    // Число игроков
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Количество игроков: ")) {
        return SaveResult::CorruptedFile;
    }
    int playerCount = 0;
    if (!parseInt(lineBuffer, playerCount) || playerCount < 2 || playerCount > 6) {
        return SaveResult::CorruptedFile;
    }
    tempState.playerCount = static_cast<std::size_t>(playerCount);

    if (!readSeparator(file, labeled)) return SaveResult::CorruptedFile;

    // Имена игроков
    for (std::size_t p = 0; p < tempState.playerCount; ++p) {
        if (!StorageFile::readLine(file, tempState.playerNames[p], Player::MAX_NAME_SIZE)) {
            return SaveResult::CorruptedFile;
        }
        if (tempState.playerNames[p][0] == '\0') {
            return SaveResult::CorruptedFile;
        }
    }

    if (!readSeparator(file, labeled)) return SaveResult::CorruptedFile;

    // Таблицы очков
    for (std::size_t p = 0; p < tempState.playerCount; ++p) {
        if (!StorageFile::readLine(file, lineBuffer, sizeof(lineBuffer))) {
            return SaveResult::CorruptedFile;
        }

        if (!parseValues(lineBuffer, tempState.playerScores[p], CATEGORY_COUNT)) {
            return SaveResult::CorruptedFile;
        }
        for (int c = 0; c < CATEGORY_COUNT; ++c) {
            tempState.categoryFilled[p][c] =
                tempState.playerScores[p][c] != GameState::EMPTY_SCORE;
        }
    }

    if (!readSeparator(file, labeled)) return SaveResult::CorruptedFile;

    // Текущий игрок
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Индекс текущего игрока: ")) {
        return SaveResult::CorruptedFile;
    }
    int currentPlayerIndex = 0;
    if (!parseInt(lineBuffer, currentPlayerIndex) ||
        currentPlayerIndex < 0 ||
        static_cast<std::size_t>(currentPlayerIndex) >= tempState.playerCount) {
        return SaveResult::CorruptedFile;
    }
    tempState.currentPlayerIndex = static_cast<std::size_t>(currentPlayerIndex);

    // Раунд
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Раунд: ")) {
        return SaveResult::CorruptedFile;
    }
    int roundNumber = 0;
    if (!parseInt(lineBuffer, roundNumber) || roundNumber < 1 || roundNumber > 13) {
        return SaveResult::CorruptedFile;
    }
    tempState.roundNumber = roundNumber;

    // Номер броска
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Бросок: ")) {
        return SaveResult::CorruptedFile;
    }
    int rollNumber = 0;
    if (!parseInt(lineBuffer, rollNumber) || rollNumber < 0 || rollNumber > 3) {
        return SaveResult::CorruptedFile;
    }
    tempState.rollNumber = rollNumber;

    // Значения кубиков
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Значения кубиков: ")) {
        return SaveResult::CorruptedFile;
    }
    if (!parseValues(lineBuffer, tempState.diceValues, GameState::DICE_COUNT)) {
        return SaveResult::CorruptedFile;
    }
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
        const int value = tempState.diceValues[d];

        // Валидация: если бросок был, значения 1..6; если не было — 0
        if (rollNumber > 0) {
            if (value < 1 || value > 6) {
                return SaveResult::CorruptedFile;
            }
        } else {
            if (value != 0) {
                return SaveResult::CorruptedFile;
            }
        }
    }

    // Флаги фиксации
    if (!readField(file, lineBuffer, sizeof(lineBuffer), labeled, "Фиксация кубиков: ")) {
        return SaveResult::CorruptedFile;
    }
    int flags[GameState::DICE_COUNT]{};
    if (!parseValues(lineBuffer, flags, GameState::DICE_COUNT)) {
        return SaveResult::CorruptedFile;
    }
    for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
        const int flag = flags[d];
        if (flag != 0 && flag != 1) {
            return SaveResult::CorruptedFile;
        }
        tempState.heldFlags[d] = (flag == 1);
    }

    if (tempState.rollNumber == 0) {
        for (std::size_t d = 0; d < GameState::DICE_COUNT; ++d) {
            if (tempState.heldFlags[d]) {
                return SaveResult::CorruptedFile;
            }
        }
    }

    char extra = '\0';
    if (file.get(extra) || file.bad()) {
        return SaveResult::CorruptedFile;
    }

    // Все проверки пройдены — копируем в outState
    Game validated;
    if (!validated.restoreState(tempState)) return SaveResult::CorruptedFile;
    outState = tempState;
    return SaveResult::Ok;
}

const char* SaveManager::messageFor(SaveResult result) {
    switch (result) {
        case SaveResult::Ok:
            return "Операция выполнена успешно";
        case SaveResult::FileNotFound:
            return "Файл сохранения не найден";
        case SaveResult::CorruptedFile:
            return "Файл сохранения повреждён или имеет неверный формат";
        case SaveResult::WriteFailed:
            return "Не удалось записать файл сохранения";
        case SaveResult::NotImplemented:
            return "Сохранение ещё не реализовано";
    }
    return "Неизвестная ошибка";
}
