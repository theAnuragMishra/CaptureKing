#pragma once

#include "../core/Piece.h"

class Queen : public Piece {
public:
    Queen(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'Q'; }
    Piece* clone() const override { return new Queen(*this); }
};
