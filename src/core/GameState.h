#pragma once

#include "Board.h"

enum class GameStatus {
    ONGOING,
    WHITE_WINS,
    BLACK_WINS,
    DRAW
};

class GameState {
private:
    Board board;
    GameStatus status;
    Piece* lastCapturedPiece;  // For display purposes

public:
    GameState();
    ~GameState();
    
    // Start new game
    void startNewGame();
    
    // Make a move
    bool makeMove(const Move& move);
    bool makeMove(const std::string& from, const std::string& to);  // Algebraic notation
    
    // Get game state
    const Board& getBoard() const { return board; }
    Board& getBoard() { return board; }
    GameStatus getStatus() const { return status; }
    void       setStatus(GameStatus s) { status = s; }  // used by clock timeout
    Color getCurrentTurn() const { return board.getCurrentTurn(); }
    
    // Check game status after each move
    GameStatus checkGameStatus();
    
    // Get winner (if game is over)
    Color getWinner() const;
    
    // Get all legal moves for current player
    std::vector<Move> getLegalMoves() const;
    
    // Board display
    std::string toString() const { return board.toString(); }
};
