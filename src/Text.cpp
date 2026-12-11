// Text.cpp — работа со строками UTF-8.
#include "Text.h"
#include <charconv>

namespace
{
    /// Возвращает true, если байт — продолжение буквы UTF-8 (вид 10xxxxxx).
    /// Первый байт буквы и обычные латинские символы так не выглядят.
    bool isContinuationByte(char byte)
    {
        return (static_cast<unsigned char>(byte) & 0xC0u) == 0x80u;
    }
}

namespace Text
{
    /// Сравнивает строки до первого несовпадения или конца.
    bool equals(const char* left, const char* right) {
        if (!left || !right) return left == right;
        while (*left && *left == *right) { ++left; ++right; }
        return *left == *right;
    }

    /// Записывает десятичное представление без динамической памяти.
    bool formatInt(int value, char* buffer, std::size_t capacity) {
        if (!buffer || capacity == 0) return false;
        const auto result = std::to_chars(buffer, buffer + capacity - 1, value);
        if (result.ec != std::errc{}) { buffer[0] = 0; return false; }
        *result.ptr = 0;
        return true;
    }

    /// Возвращает длину строки в байтах без завершающего '\0'.
    /// Для nullptr возвращает 0.
    std::size_t length(const char* text)
    {
        if (text == nullptr)
        {
            return 0;
        }
        std::size_t count = 0;
        while (text[count] != '\0')
        {
            ++count;
        }
        return count;
    }

    /// Копирует src в dest — массив на destSize байт. Строка в dest всегда завершается '\0'.
    /// Слишком длинная корректная строка UTF-8 обрезается по границе кодовой точки.
    /// Корректность кодировки не проверяется.
    /// src == nullptr считается пустой строкой.
    /// Возвращает true, если строка скопирована целиком, и false, если её пришлось обрезать
    /// или dest == nullptr, destSize == 0.
    bool copy(char* dest, std::size_t destSize, const char* src)
    {
        if (dest == nullptr || destSize == 0)
        {
            return false;
        }
        if (src == nullptr)
        {
            dest[0] = '\0';
            return true;
        }

        std::size_t count = 0;
        while (count + 1 < destSize && src[count] != '\0')
        {
            dest[count] = src[count];
            ++count;
        }

        const bool truncated = src[count] != '\0';
        if (truncated)
        {
            // Если обрезали посреди буквы, следующий байт в src — её продолжение.
            // Откатываемся назад, пока не уберём все уже скопированные байты этой буквы.
            while (count > 0 && isContinuationByte(src[count]))
            {
                --count;
            }
        }
        dest[count] = '\0';
        return !truncated;
    }
}
