#pragma once

#include "../core/Piece.h"

class King : public Piece {
public:
    King(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'K'; }
    Piece* clone() const override { return new King(*this); }
};
