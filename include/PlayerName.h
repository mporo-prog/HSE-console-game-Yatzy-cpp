#pragma once

/// Общие требования к имени для Game и HighScores: от 1 до 63 байт,
/// без переводов строк, пробелов и табуляций по краям и управляющих символов ASCII.
bool isValidPlayerName(const char* name);
