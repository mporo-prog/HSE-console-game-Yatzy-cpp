#pragma once

#include "GameState.h"

/// Результат операции сохранения/загрузки.
enum class SaveResult {
    Ok,              ///< Операция успешна
    FileNotFound,    ///< Файл не существует (только для load)
    CorruptedFile,   ///< Файл повреждён или неверного формата
    WriteFailed,     ///< Ошибка записи (нет прав, диск заполнен)
    NotImplemented   ///< Временный код для заглушки
};

/// Модуль сохранения и загрузки состояния партии в текстовый файл.
/// Все методы статические, объект создавать не нужно.
class SaveManager {
public:
    /// Сохраняет состояние партии в текстовый файл.
    /// filePath — путь к файлу в UTF-8.
    /// Возвращает SaveResult::Ok при успехе, иначе код ошибки.
    static SaveResult save(const GameState& state, const char* filePath);

    /// Загружает состояние партии из текстового файла.
    /// filePath — путь к файлу в UTF-8.
    /// outState — структура, куда будут записаны данные.
    /// При ошибке outState не меняется.
    /// Возвращает SaveResult::Ok при успехе, иначе код ошибки.
    static SaveResult load(const char* filePath, GameState& outState);

    /// Возвращает понятный текст сообщения для пользователя по коду результата.
    /// Текст на русском, в UTF-8.
    static const char* messageFor(SaveResult result);
};