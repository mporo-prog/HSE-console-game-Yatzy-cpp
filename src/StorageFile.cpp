#include "StorageFile.h"
#include <fstream>
#include "Text.h"

namespace StorageFile {
/// Записывает данные во временную соседнюю директорию, затем атомарно заменяет файл.
/// При ошибке открытия, записи или переименования прежний файл не меняется.
bool write(const std::filesystem::path& target, const std::function<void(std::ostream&)>& writer) {
    namespace fs = std::filesystem;
    std::error_code error;
    if (target.empty() || target.filename().empty()) return false;
    auto parent = target.parent_path();
    if (parent.empty()) parent = ".";
    fs::path directory;
    bool created = false;
    // Создаём отдельную директорию только если её ещё нет.
    // При параллельной записи выбираем следующий свободный номер.
    /// Максимальное число попыток выбрать свободное имя временной директории.
    constexpr int MAX_ATTEMPTS = 100;
    for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt) {
        char name[32] = ".yatzy-tmp-";
        Text::formatInt(attempt, name + Text::length(name), sizeof name - Text::length(name));
        directory = parent / name;
        if (fs::create_directory(directory, error)) {
            created = true;
            break;
        }
        if (error) return false;
    }
    if (!created) return false;
    const auto temporary = directory / "data";
    std::ofstream file(temporary, std::ios::binary);
    bool ok = file.is_open();
    if (ok) {
        writer(file);
        file.flush();
        ok = file.good();
        file.close();
        ok = ok && !file.fail();
    }
    if (ok) {
        fs::rename(temporary, target, error);
        ok = !error;
    }
    std::error_code cleanup;
    fs::remove(temporary, cleanup);
    fs::remove(directory, cleanup);
    return ok;
}

/// Читает строку ограниченной длины, поддерживает LF и CRLF, отклоняет нулевые байты.
bool readLine(std::istream& file, char* buffer, std::size_t capacity) {
    if (capacity == 0) return false;
    std::size_t length = 0;
    char ch = 0;
    while (file.get(ch)) {
        if (ch == '\n') {
            if (length > 0 && buffer[length - 1] == '\r') --length;
            buffer[length] = '\0';
            return true;
        }
        if (ch == '\0') return false;
        if (length == capacity - 1) {
            if (ch == '\r' && file.get(ch) && ch == '\n') {
                buffer[length] = '\0';
                return true;
            }
            return false;
        }
        buffer[length++] = ch;
    }
    return false;
}
}
