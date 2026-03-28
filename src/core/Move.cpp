#include "Move.h"

Move::Move() 
    : from(), to(), type(MoveType::NORMAL), promotionPiece(PieceType::NONE) {}

Move::Move(const Position& from, const Position& to, MoveType type)
    : from(from), to(to), type(type), promotionPiece(PieceType::NONE) {}

Move::Move(const Position& from, const Position& to, PieceType promotionPiece)
    : from(from), to(to), type(MoveType::PROMOTION), promotionPiece(promotionPiece) {}

std::string Move::toAlgebraic() const {
    std::string result = from.toAlgebraic() + to.toAlgebraic();
    
    // Add promotion piece notation
    if (type == MoveType::PROMOTION) {
        switch (promotionPiece) {
            case PieceType::QUEEN:  result += "q"; break;
            case PieceType::ROOK:   result += "r"; break;
            case PieceType::BISHOP: result += "b"; break;
            case PieceType::KNIGHT: result += "n"; break;
            default: break;
        }
    }
    
    return result;
}

bool Move::isValid() const {
    return from.isValid() && to.isValid() && from != to;
}

bool Move::operator==(const Move& other) const {
    return from == other.from && to == other.to && 
           type == other.type && promotionPiece == other.promotionPiece;
}
