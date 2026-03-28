#pragma once

#include "Position.h"
#include "Move.h"
#include <vector>

class Board;  // Forward declaration

class Piece {
protected:
    Color color;
    PieceType type;
    bool hasMoved;

public:
    Piece(Color color, PieceType type);
    virtual ~Piece() = default;

    Color getColor() const { return color; }
    PieceType getType() const { return type; }
    bool hasMovedBefore() const { return hasMoved; }
    void setMoved(bool moved) { hasMoved = moved; }

    // Get all legal moves for this piece from a given position
    // No check validation - king can move into check!
    virtual std::vector<Move> getLegalMoves(Board* board, const Position& pos) const = 0;
    
    // Check if a specific move is legal for this piece
    virtual bool canMoveTo(Board* board, const Position& from, const Position& to) const = 0;
    
    // Get piece symbol for display (e.g., 'P', 'N', 'B', 'R', 'Q', 'K')
    virtual char getSymbol() const = 0;
    
    // Clone this piece
    virtual Piece* clone() const = 0;
};
