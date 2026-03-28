#include "King.h"
#include "../core/Board.h"

King::King(Color color) : Piece(color, PieceType::KING) {}

std::vector<Move> King::getLegalMoves(Board* board, const Position& pos) const {
    std::vector<Move> moves;
    
    // King can move one square in any direction (8 possible moves)
    // NO CHECK VALIDATION - King can move into attacked squares!
    const int dx[] = {-1, -1, -1,  0,  0,  1,  1,  1};
    const int dy[] = {-1,  0,  1, -1,  1, -1,  0,  1};
    
    for (int i = 0; i < 8; i++) {
        Position newPos(pos.row + dx[i], pos.col + dy[i]);
        
        if (!newPos.isValid()) continue;
        
        Piece* targetPiece = board->getPiece(newPos);
        
        // Can move to empty square or capture enemy piece (even if protected!)
        if (targetPiece == nullptr || targetPiece->getColor() != color) {
            moves.push_back(Move(pos, newPos));
        }
    }
    
    // Castling - simplified rules (no check validation)
    if (!hasMoved) {
        // Kingside castling
        Position kingsideRook(pos.row, 7);
        Piece* rook = board->getPiece(kingsideRook);
        if (rook && rook->getType() == PieceType::ROOK && !rook->hasMovedBefore()) {
            // Check if path is clear (f and g files)
            if (board->isSquareEmpty(Position(pos.row, 5)) && 
                board->isSquareEmpty(Position(pos.row, 6))) {
                moves.push_back(Move(pos, Position(pos.row, 6), MoveType::CASTLING_KINGSIDE));
            }
        }
        
        // Queenside castling
        Position queensideRook(pos.row, 0);
        rook = board->getPiece(queensideRook);
        if (rook && rook->getType() == PieceType::ROOK && !rook->hasMovedBefore()) {
            // Check if path is clear (b, c, d files)
            if (board->isSquareEmpty(Position(pos.row, 1)) && 
                board->isSquareEmpty(Position(pos.row, 2)) && 
                board->isSquareEmpty(Position(pos.row, 3))) {
                moves.push_back(Move(pos, Position(pos.row, 2), MoveType::CASTLING_QUEENSIDE));
            }
        }
    }
    
    return moves;
}

bool King::canMoveTo(Board* board, const Position& from, const Position& to) const {
    // Check if it's within king's movement range (1 square in any direction)
    int rowDiff = abs(to.row - from.row);
    int colDiff = abs(to.col - from.col);
    
    if (rowDiff > 1 || colDiff > 1) {
        // Could be castling
        if (rowDiff == 0 && colDiff == 2 && !hasMoved) {
            // Validate castling
            Position rookPos;
            if (to.col > from.col) {  // Kingside
                rookPos = Position(from.row, 7);
            } else {  // Queenside
                rookPos = Position(from.row, 0);
            }
            
            Piece* rook = board->getPiece(rookPos);
            if (!rook || rook->getType() != PieceType::ROOK || rook->hasMovedBefore()) {
                return false;
            }
            
            return board->isPathClear(from, rookPos);
        }
        return false;
    }
    
    // Normal move - can't capture own piece
    Piece* targetPiece = board->getPiece(to);
    if (targetPiece && targetPiece->getColor() == color) {
        return false;
    }
    
    return true;
}
