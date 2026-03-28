#pragma once

#include "../core/Piece.h"

class Pawn : public Piece {
public:
    Pawn(Color color);
    
    std::vector<Move> getLegalMoves(Board* board, const Position& pos) const override;
    bool canMoveTo(Board* board, const Position& from, const Position& to) const override;
    char getSymbol() const override { return 'P'; }
    Piece* clone() const override { return new Pawn(*this); }
    
private:
    int getDirection() const;  // 1 for white (moving up), -1 for black
    int getStartingRank() const;  // 1 for white, 6 for black
    int getPromotionRank() const;  // 7 for white, 0 for black
};
