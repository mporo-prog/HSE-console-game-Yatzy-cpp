#include "SaveManager.h"

SaveResult SaveManager::save(const GameState& /*state*/, const char* /*filePath*/) {
    return SaveResult::NotImplemented;
}

SaveResult SaveManager::load(const char* /*filePath*/, GameState& /*outState*/) {
    return SaveResult::NotImplemented;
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