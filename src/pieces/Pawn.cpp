#include "Pawn.h"
#include "../core/Board.h"

Pawn::Pawn(Color color) : Piece(color, PieceType::PAWN) {}

int Pawn::getDirection() const {
    return (color == Color::WHITE) ? 1 : -1;  // White moves up, black moves down
}

int Pawn::getStartingRank() const {
    return (color == Color::WHITE) ? 1 : 6;
}

int Pawn::getPromotionRank() const {
    return (color == Color::WHITE) ? 7 : 0;
}

std::vector<Move> Pawn::getLegalMoves(Board* board, const Position& pos) const {
    std::vector<Move> moves;
    int dir = getDirection();
    
    // Forward one square
    Position forward(pos.row + dir, pos.col);
    if (forward.isValid() && board->isSquareEmpty(forward)) {
        if (forward.row == getPromotionRank()) {
            // Promotion moves
            moves.push_back(Move(pos, forward, PieceType::QUEEN));
            moves.push_back(Move(pos, forward, PieceType::ROOK));
            moves.push_back(Move(pos, forward, PieceType::BISHOP));
            moves.push_back(Move(pos, forward, PieceType::KNIGHT));
        } else {
            moves.push_back(Move(pos, forward));
        }
        
        // Forward two squares from starting position
        if (pos.row == getStartingRank()) {
            Position forwardTwo(pos.row + dir * 2, pos.col);
            if (forwardTwo.isValid() && board->isSquareEmpty(forwardTwo)) {
                moves.push_back(Move(pos, forwardTwo));
            }
        }
    }
    
    // Diagonal captures
    Position captureLeft(pos.row + dir, pos.col - 1);
    Position captureRight(pos.row + dir, pos.col + 1);
    
    // Left capture
    if (captureLeft.isValid()) {
        Piece* target = board->getPiece(captureLeft);
        if (target && target->getColor() != color) {
            if (captureLeft.row == getPromotionRank()) {
                // Promotion with capture
                moves.push_back(Move(pos, captureLeft, PieceType::QUEEN));
                moves.push_back(Move(pos, captureLeft, PieceType::ROOK));
                moves.push_back(Move(pos, captureLeft, PieceType::BISHOP));
                moves.push_back(Move(pos, captureLeft, PieceType::KNIGHT));
            } else {
                moves.push_back(Move(pos, captureLeft));
            }
        }
        // En passant left
        else if (captureLeft == board->getEnPassantTarget()) {
            moves.push_back(Move(pos, captureLeft, MoveType::EN_PASSANT));
        }
    }
    
    // Right capture
    if (captureRight.isValid()) {
        Piece* target = board->getPiece(captureRight);
        if (target && target->getColor() != color) {
            if (captureRight.row == getPromotionRank()) {
                // Promotion with capture
                moves.push_back(Move(pos, captureRight, PieceType::QUEEN));
                moves.push_back(Move(pos, captureRight, PieceType::ROOK));
                moves.push_back(Move(pos, captureRight, PieceType::BISHOP));
                moves.push_back(Move(pos, captureRight, PieceType::KNIGHT));
            } else {
                moves.push_back(Move(pos, captureRight));
            }
        }
        // En passant right
        else if (captureRight == board->getEnPassantTarget()) {
            moves.push_back(Move(pos, captureRight, MoveType::EN_PASSANT));
        }
    }
    
    return moves;
}

bool Pawn::canMoveTo(Board* board, const Position& from, const Position& to) const {
    int dir = getDirection();
    int rowDiff = to.row - from.row;
    int colDiff = abs(to.col - from.col);
    
    // Forward move
    if (colDiff == 0 && rowDiff == dir) {
        return board->isSquareEmpty(to);
    }
    
    // Forward two squares from starting position
    if (colDiff == 0 && rowDiff == dir * 2 && from.row == getStartingRank()) {
        Position intermediate(from.row + dir, from.col);
        return board->isSquareEmpty(intermediate) && board->isSquareEmpty(to);
    }
    
    // Diagonal capture
    if (colDiff == 1 && rowDiff == dir) {
        // Normal capture
        Piece* target = board->getPiece(to);
        if (target && target->getColor() != color) {
            return true;
        }
        // En passant
        if (to == board->getEnPassantTarget()) {
            return true;
        }
    }
    
    return false;
}
