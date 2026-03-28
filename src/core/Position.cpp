#include "Position.h"

Position::Position() : row(-1), col(-1) {}

Position::Position(int row, int col) : row(row), col(col) {}

Position::Position(const std::string& algebraic) {
    if (algebraic.length() != 2) {
        row = -1;
        col = -1;
        return;
    }
    
    col = algebraic[0] - 'a';  // 'a' = 0, 'b' = 1, etc.
    row = algebraic[1] - '1';  // '1' = 0, '2' = 1, etc.
    
    if (!isValid()) {
        row = -1;
        col = -1;
    }
}

bool Position::isValid() const {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

std::string Position::toAlgebraic() const {
    if (!isValid()) {
        return "??";
    }
    
    std::string result;
    result += static_cast<char>('a' + col);
    result += static_cast<char>('1' + row);
    return result;
}

bool Position::operator==(const Position& other) const {
    return row == other.row && col == other.col;
}

bool Position::operator!=(const Position& other) const {
    return !(*this == other);
}
