// Text.h — работа с C-строками UTF-8 и числовым форматированием.
// Ответственный: Новикова Полина (Интерфейс).
// Модуль входит в yatzy_core: его используют Player и Game.
#pragma once

#include <cstddef>

namespace Text
{
    /// Сравнивает две строки побайтно.
    bool equals(const char* left, const char* right);
    /// Преобразует целое число в строку в заданном буфере.
    bool formatInt(int value, char* buffer, std::size_t capacity);
    /// Возвращает длину строки в байтах без завершающего '\0'.
    /// Для nullptr возвращает 0.
    std::size_t length(const char* text);

    /// Копирует src в dest — массив на destSize байт. Строка в dest всегда завершается '\0'.
    /// Слишком длинная корректная строка UTF-8 обрезается по границе кодовой точки.
    /// Корректность кодировки не проверяется.
    /// src == nullptr считается пустой строкой.
    /// Возвращает true, если строка скопирована целиком, и false, если её пришлось обрезать
    /// или dest == nullptr, destSize == 0.
    bool copy(char* dest, std::size_t destSize, const char* src);
}
