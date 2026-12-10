#pragma once
#include "Player.h"

/// Common name contract for Game and HighScores: 1–63 bytes, no line breaks,
/// no leading/trailing spaces or tabs, and no ASCII control characters.
inline bool isValidPlayerName(const char* name) {
    if (name == nullptr || name[0] == '\0' || name[0] == ' ' || name[0] == '\t') return false;
    for (std::size_t i = 0; i < Player::MAX_NAME_SIZE; ++i) {
        const auto ch = static_cast<unsigned char>(name[i]);
        if (ch == 0) return name[i - 1] != ' ' && name[i - 1] != '\t';
        if (ch < 32 || ch == 127) return false;
    }
    return false;
}
