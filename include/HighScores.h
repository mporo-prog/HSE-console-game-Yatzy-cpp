#pragma once

#include <cstddef>

/// Одна запись рекорда: имя и лучший результат.
struct HighScoreEntry {
    char name[64]{};
    int score = 0;
};

/// Хранит до десяти лучших результатов уникальных имён.
class HighScores {
    public:
        /// Максимальное количество записей в таблице рекордов.
        static constexpr std::size_t MAX_SCORES = 10;
        /// Массив записей таблицы рекордов.
        using Entries = HighScoreEntry[MAX_SCORES];
        /// Загружает рекорд из файла
        bool load();
        /// Сохраняет рекорд в файл
        bool save() const;
        /// Хранит лучший результат каждого точного имени; false при неверных данных
        bool addScore(const char* name, int score);
        /// Возвращает сохраненные рекорды
        const Entries& getTopScores() const;
        /// Возвращает количество рекордов
        std::size_t getCount() const;
    private:
        Entries m_scores{};
        std::size_t m_count = 0;
};