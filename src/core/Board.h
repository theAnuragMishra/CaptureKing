#pragma once

#include "Position.h"
#include "Move.h"
#include "Piece.h"
#include <vector>
#include <map>
#include <string>
#include <memory>

class Board {
private:
    Piece* grid[8][8];
    Color currentTurn;
    std::vector<Move> moveHistory;
    Position enPassantTarget;  // Valid target square for en passant capture
    int halfMoveClock;  // For 50-move rule
    std::map<std::string, int> positionHistory;  // For threefold repetition
    
public:
    Board();
    Board(const Board& other);             // Deep-copy (used by AI search)
    Board& operator=(const Board& other);  // Copy-assignment
    ~Board();
    
    // Initialize board to starting position
    void setupStartingPosition();
    
    // Board access
    Piece* getPiece(const Position& pos) const;
    Piece* getPiece(int row, int col) const;
    void setPiece(const Position& pos, Piece* piece);
    void setPiece(int row, int col, Piece* piece);
    
    // Move execution
    bool makeMove(const Move& move);
    void undoLastMove();  // For AI move exploration
    
    // Game state
    Color getCurrentTurn() const { return currentTurn; }
    void switchTurn();
    const std::vector<Move>& getMoveHistory() const { return moveHistory; }
    Position getEnPassantTarget() const { return enPassantTarget; }
    int getHalfMoveClock() const { return halfMoveClock; }
    
    // King tracking
    bool hasKing(Color color) const;
    Position findKing(Color color) const;
    
    // Move validation helpers
    bool isSquareEmpty(const Position& pos) const;
    bool isSquareOccupiedByColor(const Position& pos, Color color) const;
    bool isPathClear(const Position& from, const Position& to) const;  // For sliding pieces
    
    // Check if a square is under attack (for castling validation)
    bool isSquareUnderAttack(const Position& pos, Color byColor) const;
    
    // Draw conditions
    bool hasPositionRepeatedThreeTimes() const;
    
    // Get all legal moves for a color
    std::vector<Move> getAllLegalMoves(Color color) const;
    
    // Board representation for debugging
    std::string toString() const;
    std::string toFEN() const;  // FEN-like notation
    
private:
    void clearBoard();
    std::string getPositionHash() const;  // For repetition detection
    void updatePositionHistory();
};
