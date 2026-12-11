#pragma once
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <cstddef>

namespace StorageFile {
/// Записывает данные во временную соседнюю директорию, затем атомарно заменяет файл.
/// При ошибке открытия, записи или переименования прежний файл не меняется.
bool write(const std::filesystem::path& target, const std::function<void(std::ostream&)>& writer);

/// Читает строку ограниченной длины, поддерживает LF и CRLF, отклоняет нулевые байты.
bool readLine(std::istream& file, char* buffer, std::size_t capacity);
}
