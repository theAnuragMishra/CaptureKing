#include "Knight.h"
#include "../core/Board.h"

Knight::Knight(Color color) : Piece(color, PieceType::KNIGHT) {}

std::vector<Move> Knight::getLegalMoves(Board* board, const Position& pos) const {
    std::vector<Move> moves;
    
    // Knight moves in L-shape: 2 squares in one direction, 1 square perpendicular
    const int dx[] = {-2, -2, -1, -1,  1,  1,  2,  2};
    const int dy[] = {-1,  1, -2,  2, -2,  2, -1,  1};
    
    for (int i = 0; i < 8; i++) {
        Position newPos(pos.row + dx[i], pos.col + dy[i]);
        
        if (!newPos.isValid()) continue;
        
        Piece* targetPiece = board->getPiece(newPos);
        
        // Can move to empty square or capture enemy piece
        if (targetPiece == nullptr || targetPiece->getColor() != color) {
            moves.push_back(Move(pos, newPos));
        }
    }
    
    return moves;
}

bool Knight::canMoveTo(Board* board, const Position& from, const Position& to) const {
    int rowDiff = abs(to.row - from.row);
    int colDiff = abs(to.col - from.col);
    
    // Valid knight move: (2,1) or (1,2) in any direction
    if (!((rowDiff == 2 && colDiff == 1) || (rowDiff == 1 && colDiff == 2))) {
        return false;
    }
    
    // Can't capture own piece
    Piece* targetPiece = board->getPiece(to);
    if (targetPiece && targetPiece->getColor() == color) {
        return false;
    }
    
    return true;
}
