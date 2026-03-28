#pragma once

#include "../core/Piece.h"

class Knight : public Piece {
public:
    Knight(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'N'; }
    Piece* clone() const override { return new Knight(*this); }
};
