#pragma once

#include "../core/Piece.h"

class Bishop : public Piece {
public:
    Bishop(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'B'; }
    Piece* clone() const override { return new Bishop(*this); }
};
