#pragma once

#include "../core/Piece.h"

class Rook : public Piece {
public:
    Rook(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'R'; }
    Piece* clone() const override { return new Rook(*this); }
};
