#include "Queen.h"
#include "../core/Board.h"

Queen::Queen(Color color) : Piece(color, PieceType::QUEEN) {}

std::vector<Move> Queen::getLegalMoves(Board* board, const Position& pos) const {
    std::vector<Move> moves;
    
    // Queen moves like rook + bishop (8 directions)
    const int dx[] = {-1, -1, -1,  0,  0,  1,  1,  1};
    const int dy[] = {-1,  0,  1, -1,  1, -1,  0,  1};
    
    for (int dir = 0; dir < 8; dir++) {
        for (int dist = 1; dist < 8; dist++) {
            Position newPos(pos.row + dx[dir] * dist, pos.col + dy[dir] * dist);
            
            if (!newPos.isValid()) break;
            
            Piece* targetPiece = board->getPiece(newPos);
            
            if (targetPiece == nullptr) {
                // Empty square - can move here
                moves.push_back(Move(pos, newPos));
            } else if (targetPiece->getColor() != color) {
                // Enemy piece - can capture
                moves.push_back(Move(pos, newPos));
                break;  // Can't move past this piece
            } else {
                // Own piece - blocked
                break;
            }
        }
    }
    
    return moves;
}

bool Queen::canMoveTo(Board* board, const Position& from, const Position& to) const {
    int rowDiff = abs(to.row - from.row);
    int colDiff = abs(to.col - from.col);
    
    // Must move like rook (straight) or bishop (diagonal)
    bool isRookMove = (from.row == to.row || from.col == to.col);
    bool isBishopMove = (rowDiff == colDiff);
    
    if (!isRookMove && !isBishopMove) {
        return false;
    }
    
    // Check if path is clear
    if (!board->isPathClear(from, to)) {
        return false;
    }
    
    // Can't capture own piece
    Piece* targetPiece = board->getPiece(to);
    if (targetPiece && targetPiece->getColor() == color) {
        return false;
    }
    
    return true;
}
