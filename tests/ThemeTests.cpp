#include "Theme.h"
#include "TemporaryDirectory.h"
#include <fstream>
#include <iostream>

int main() {
    TemporaryDirectory directory;
    if (!Theme::load() || Theme::get(ColorRole::HeldDice) != ConsoleColor::Green) return 1;
    for (std::size_t i = 0; i < Theme::ROLE_COUNT; ++i) {
        const auto color = static_cast<ConsoleColor>(i % static_cast<std::size_t>(Theme::COLOR_COUNT));
        if (!Theme::set(static_cast<ColorRole>(i), color)) return 1;
    }
    if (!Theme::save()) return 1;
    Theme::reset();
    if (!Theme::load()) return 1;
    for (std::size_t i = 0; i < Theme::ROLE_COUNT; ++i) {
        if (Theme::get(static_cast<ColorRole>(i)) !=
            static_cast<ConsoleColor>(i % static_cast<std::size_t>(Theme::COLOR_COUNT))) return 1;
    }
    if (Theme::set(ColorRole::Count, ConsoleColor::Red) ||
        Theme::set(ColorRole::First, static_cast<ConsoleColor>(99))) return 1;
    { std::ofstream file("yatzy_colors.txt"); file << "broken\n"; }
    const auto before = Theme::get(ColorRole::First);
    if (Theme::load() || Theme::get(ColorRole::First) != before) return 1;
    Theme::reset();
    if (!Theme::save() || !Theme::load() || Theme::get(ColorRole::HeldDice) != ConsoleColor::Green) return 1;
    if (Theme::ROLE_COUNT != 15 || Theme::get(ColorRole::First) != ConsoleColor::Green ||
        Theme::get(ColorRole::Second) != ConsoleColor::Yellow ||
        Theme::get(ColorRole::Error) != ConsoleColor::Red ||
        Theme::set(ColorRole::Error, ConsoleColor::Blue)) return 1;
    {
        std::ofstream file("yatzy_colors.txt");
        file << "YATZY_COLORS 1\n";
        for (int i = 0; i < 27; ++i) file << i % Theme::COLOR_COUNT << '\n';
    }
    if (!Theme::load() || Theme::get(ColorRole::MainMenu) != ConsoleColor::Default ||
        Theme::get(ColorRole::GameActions) != ConsoleColor::Default ||
        Theme::get(ColorRole::Turn) != static_cast<ConsoleColor>(15 % Theme::COLOR_COUNT) ||
        Theme::get(ColorRole::Other) != static_cast<ConsoleColor>(25 % Theme::COLOR_COUNT)) return 1;
    std::cout << "ThemeTests: OK\n";
    return 0;
}
