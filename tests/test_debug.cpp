#include <iostream>
#include "core/GameState.h"
#include "pieces/King.h"
#include "pieces/Queen.h"

int main() {
    GameState game;
    Board& board = game.getBoard();
    
    // Clear board
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* p = board.getPiece(i, j);
            if (p) {
                delete p;
                board.setPiece(i, j, nullptr);
            }
        }
    }
    
    // Simple setup
    Queen* queen = new Queen(Color::WHITE);
    board.setPiece(Position(0, 3), queen);  // d1
    board.setPiece(Position(0, 4), new King(Color::WHITE));  // e1
    board.setPiece(Position(7, 4), new King(Color::BLACK));  // e8
    
    std::cout << "Board:\n" << board.toString() << "\n";
    
    Position from(0, 3);  // d1
    Position to(7, 4);    // e8
    
    std::cout << "Testing queen move from " << from.toAlgebraic() 
              << " to " << to.toAlgebraic() << "\n";
    
    std::cout << "From position valid: " << from.isValid() << "\n";
    std::cout << "To position valid: " << to.isValid() << "\n";
    
    int rowDiff = abs(to.row - from.row);  // 7
    int colDiff = abs(to.col - from.col);  // 1
    std::cout << "Row diff: " << rowDiff << ", Col diff: " << colDiff << "\n";
    std::cout << "Is diagonal: " << (rowDiff == colDiff) << "\n";
    std::cout << "Is straight: " << (from.row == to.row || from.col == to.col) << "\n";
    
    bool pathClear = board.isPathClear(from, to);
    std::cout << "Path clear: " << pathClear << "\n";
    
    bool canMove = queen->canMoveTo(&board, from, to);
    std::cout << "Can move: " << canMove << "\n";
    
    return 0;
}
