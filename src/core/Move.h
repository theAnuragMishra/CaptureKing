#pragma once

#include "Position.h"

enum class PieceType {
    PAWN,
    ROOK,
    KNIGHT,
    BISHOP,
    QUEEN,
    KING,
    NONE
};

enum class Color {
    WHITE,
    BLACK,
    NONE
};

enum class MoveType {
    NORMAL,
    CASTLING_KINGSIDE,
    CASTLING_QUEENSIDE,
    EN_PASSANT,
    PROMOTION
};

class Move {
public:
    Position from;
    Position to;
    MoveType type;
    PieceType promotionPiece;  // Used for pawn promotion

    Move();
    Move(const Position& from, const Position& to, MoveType type = MoveType::NORMAL);
    Move(const Position& from, const Position& to, PieceType promotionPiece);

    std::string toAlgebraic() const;
    bool isValid() const;
    
    bool operator==(const Move& other) const;
};
