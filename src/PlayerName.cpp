#include "Player.h"
#include "PlayerName.h"

/// Общие требования к имени для Game и HighScores: от 1 до 63 байт,
/// без переводов строк, пробелов и табуляций по краям и управляющих символов ASCII.
bool isValidPlayerName(const char* name) {
    if (name == nullptr || name[0] == '\0' || name[0] == ' ' || name[0] == '\t') return false;
    for (std::size_t i = 0; i < Player::MAX_NAME_SIZE; ++i) {
        const auto ch = static_cast<unsigned char>(name[i]);
        if (ch == 0) return name[i - 1] != ' ' && name[i - 1] != '\t';
        if (ch < 32 || ch == 127) return false;
    }
    return false;
}
