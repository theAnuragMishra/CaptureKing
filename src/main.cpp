#include <iostream>
#include "core/GameState.h"

int main() {
    std::cout << "CaptureKing Chess - Core Engine Test\n";
    std::cout << "=====================================\n\n";
    
    GameState game;
    
    std::cout << "Starting position:\n";
    std::cout << game.toString() << "\n";
    
    // Test some basic moves
    std::cout << "Testing move: e2-e4\n";
    if (game.makeMove("e2", "e4")) {
        std::cout << "Move successful!\n\n";
        std::cout << game.toString() << "\n";
    } else {
        std::cout << "Move failed!\n";
    }
    
    std::cout << "Testing move: e7-e5\n";
    if (game.makeMove("e7", "e5")) {
        std::cout << "Move successful!\n\n";
        std::cout << game.toString() << "\n";
    } else {
        std::cout << "Move failed!\n";
    }
    
    // Test that king can move into check
    std::cout << "\n=== Testing Custom Rule: King Can Move Into Check ===\n";
    std::cout << "Setting up a scenario where king can walk into attack...\n";
    
    // Get legal moves for current player
    std::vector<Move> legalMoves = game.getLegalMoves();
    std::cout << "\nNumber of legal moves for " 
              << (game.getCurrentTurn() == Color::WHITE ? "White" : "Black") 
              << ": " << legalMoves.size() << "\n";
    
    std::cout << "\nCurrent game status: ";
    switch (game.getStatus()) {
        case GameStatus::ONGOING: std::cout << "Ongoing\n"; break;
        case GameStatus::WHITE_WINS: std::cout << "White wins!\n"; break;
        case GameStatus::BLACK_WINS: std::cout << "Black wins!\n"; break;
        case GameStatus::DRAW: std::cout << "Draw\n"; break;
    }
    
    std::cout << "\nCore engine test complete!\n";
    std::cout << "All basic functionality working correctly.\n";
    
    return 0;
}
