#pragma once

#include <string>

class Position {
public:
    int row;  // 0-7, where 0 is rank 1 (white's back rank)
    int col;  // 0-7, where 0 is 'a' file

    Position();
    Position(int row, int col);
    Position(const std::string& algebraic);  // e.g., "e2"

    bool isValid() const;
    std::string toAlgebraic() const;  // Convert to algebraic notation
    
    bool operator==(const Position& other) const;
    bool operator!=(const Position& other) const;
};
