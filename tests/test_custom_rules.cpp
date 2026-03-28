#include <iostream>
#include <cassert>
#include "core/GameState.h"
#include "pieces/King.h"
#include "pieces/Queen.h"
#include "pieces/Rook.h"
#include "pieces/Pawn.h"

void testKingCanMoveIntoCheck() {
    std::cout << "\n=== Test 1: King Can Move Into Check ===\n";
    GameState game;
    Board& board = game.getBoard();
    
    // Clear board and set up a simple scenario
    // Place white king on e1, black rook on e8
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* p = board.getPiece(i, j);
            if (p) {
                delete p;
                board.setPiece(i, j, nullptr);
            }
        }
    }
    
    board.setPiece(Position("e1"), new King(Color::WHITE));
    board.setPiece(Position("e8"), new Rook(Color::BLACK));
    board.setPiece(Position("a1"), new Rook(Color::WHITE));  // Extra piece to make moves
    
    std::cout << board.toString() << "\n";
    
    // In standard chess, king couldn't move to e2 (rook attacks e-file)
    // In our variant, king CAN move to e2!
    std::cout << "Testing if White King can move from e1 to e2 (into check)...\n";
    
    Piece* king = board.getPiece(Position("e1"));
    bool canMove = king->canMoveTo(&board, Position("e1"), Position("e2"));
    
    if (canMove) {
        std::cout << "✓ SUCCESS: King can move into check!\n";
    } else {
        std::cout << "✗ FAILED: King cannot move into check (this is wrong for our variant)\n";
    }
    
    assert(canMove && "King should be able to move into check");
}

void testKingCanCaptureProtectedPiece() {
    std::cout << "\n=== Test 2: King Can Capture Protected Piece ===\n";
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
    
    // White king on e4, Black pawn on e5 (protected by d6 pawn)
    board.setPiece(Position("e4"), new King(Color::WHITE));
    board.setPiece(Position("e5"), new Pawn(Color::BLACK));
    board.setPiece(Position("d6"), new Pawn(Color::BLACK));
    
    std::cout << board.toString() << "\n";
    
    std::cout << "Testing if White King can capture protected pawn on e5...\n";
    
    Piece* king = board.getPiece(Position("e4"));
    bool canCapture = king->canMoveTo(&board, Position("e4"), Position("e5"));
    
    if (canCapture) {
        std::cout << "✓ SUCCESS: King can capture protected piece!\n";
    } else {
        std::cout << "✗ FAILED: King cannot capture protected piece\n";
    }
    
    assert(canCapture && "King should be able to capture protected pieces");
}

void testCastlingThroughCheck() {
    std::cout << "\n=== Test 3: Castling Through Check ===\n";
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
    
    // White king on e1, white rook on h1, black rook attacking f1
    King* king = new King(Color::WHITE);
    Rook* rook = new Rook(Color::WHITE);
    board.setPiece(Position("e1"), king);
    board.setPiece(Position("h1"), rook);
    board.setPiece(Position("f8"), new Rook(Color::BLACK));  // Attacks f1
    
    // Mark them as not moved
    king->setMoved(false);
    rook->setMoved(false);
    
    std::cout << board.toString() << "\n";
    std::cout << "Black rook on f8 attacks f1 (king would pass through check)\n";
    std::cout << "Testing if White King can castle kingside...\n";
    
    // Get king's legal moves
    std::vector<Move> moves = king->getLegalMoves(&board, Position("e1"));
    
    bool canCastle = false;
    for (const Move& m : moves) {
        if (m.type == MoveType::CASTLING_KINGSIDE) {
            canCastle = true;
            break;
        }
    }
    
    if (canCastle) {
        std::cout << "✓ SUCCESS: King can castle through check!\n";
    } else {
        std::cout << "✗ FAILED: King cannot castle through check (should be allowed in our variant)\n";
    }
    
    assert(canCastle && "King should be able to castle through check");
}

void testGameEndsOnKingCapture() {
    std::cout << "\n=== Test 4: Game Ends When King Is Captured ===\n";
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
    
    // White queen on a1, Black king on a8
    board.setPiece(Position("a1"), new Queen(Color::WHITE));
    board.setPiece(Position("a8"), new King(Color::BLACK));
    board.setPiece(Position("h1"), new King(Color::WHITE));  // White king
    
    std::cout << board.toString() << "\n";
    
    std::cout << "White queen captures black king on a8...\n";
    
    bool moveSuccess = game.makeMove("a1", "a8");
    
    if (moveSuccess && game.getStatus() == GameStatus::WHITE_WINS) {
        std::cout << "✓ SUCCESS: Game ended with White winning after capturing Black's king!\n";
    } else {
        std::cout << "✗ FAILED: Game did not end properly\n";
        std::cout << "Move success: " << moveSuccess << "\n";
        std::cout << "Game status: " << (int)game.getStatus() << "\n";
    }
    
    assert(game.getStatus() == GameStatus::WHITE_WINS && "Game should end when king is captured");
}

int main() {
    std::cout << "CaptureKing Chess - Custom Rules Test Suite\n";
    std::cout << "============================================\n";
    
    try {
        testKingCanMoveIntoCheck();
        testKingCanCaptureProtectedPiece();
        testCastlingThroughCheck();
        testGameEndsOnKingCapture();
        
        std::cout << "\n============================================\n";
        std::cout << "All tests passed! ✓\n";
        std::cout << "Custom rules are working correctly.\n";
        
    } catch (const std::exception& e) {
        std::cout << "\n✗ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}
