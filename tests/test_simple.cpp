#include <iostream>
#include <cassert>
#include "core/GameState.h"
#include "pieces/King.h"
#include "pieces/Queen.h"
#include "pieces/Rook.h"
#include "pieces/Pawn.h"

void simpleKingCaptureTest() {
    std::cout << "\n=== Simple King Capture Test ===\n";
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
    
    // Simple setup: White queen and king, Black king
    board.setPiece(Position("a1"), new Queen(Color::WHITE));
    board.setPiece(Position("e1"), new King(Color::WHITE));
    board.setPiece(Position("a8"), new King(Color::BLACK));
    
    std::cout << "Setup:\n" << board.toString() << "\n";
    std::cout << "White has king: " << board.hasKing(Color::WHITE) << "\n";
    std::cout << "Black has king: " << board.hasKing(Color::BLACK) << "\n";
    std::cout << "Current turn: " << (game.getCurrentTurn() == Color::WHITE ? "White" : "Black") << "\n";
    
    std::cout << "\nWhite Queen captures Black King (a1-a8)...\n";
    bool success = game.makeMove("a1", "a8");
    
    std::cout << "Move success: " << success << "\n";
    std::cout << "After move:\n" << board.toString() << "\n";
    std::cout << "White has king: " << board.hasKing(Color::WHITE) << "\n";
    std::cout << "Black has king: " << board.hasKing(Color::BLACK) << "\n";
    std::cout << "Game status: " << (int)game.getStatus() << " (1=WHITE_WINS, 2=BLACK_WINS)\n";
    
    if (game.getStatus() == GameStatus::WHITE_WINS) {
        std::cout << "✓ SUCCESS!\n";
    } else {
        std::cout << "✗ FAILED\n";
    }
}

int main() {
    simpleKingCaptureTest();
    return 0;
}
