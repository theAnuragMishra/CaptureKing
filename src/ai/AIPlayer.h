#pragma once

#include "../core/Board.h"
#include "../core/Move.h"
#include <atomic>
#include <optional>

// Difficulty levels map to search depth
enum class AIDifficulty {
    EASY   = 2,
    MEDIUM = 4,
    HARD   = 6
};

class AIPlayer {
public:
    AIPlayer(Color color, AIDifficulty difficulty = AIDifficulty::MEDIUM);

    // Returns the best move for the AI's color given the board state.
    // This is a blocking call — run it on a background thread.
    std::optional<Move> getBestMove(const Board& board);

    Color getColor() const { return aiColor; }

    void setDifficulty(AIDifficulty d) { difficulty = d; }
    AIDifficulty getDifficulty() const { return difficulty; }

    // Set to true to abort a search in progress (thread-safe)
    std::atomic<bool> abort { false };

private:
    Color aiColor;
    Color humanColor;
    AIDifficulty difficulty;

    // Minimax with alpha-beta pruning.
    // Returns a score from the perspective of the maximising player (aiColor).
    int minimax(Board& board, int depth, int alpha, int beta, bool maximising);

    // Static evaluation of a board position (positive = good for aiColor)
    int evaluate(const Board& board) const;

    // Material values
    static int pieceValue(PieceType t);

    // Piece-square bonus tables (from white's perspective; flipped for black)
    static int pawnTable  [8][8];
    static int knightTable[8][8];
    static int bishopTable[8][8];
    static int rookTable  [8][8];
    static int queenTable [8][8];
    static int kingTable  [8][8];

    int pieceSquareBonus(PieceType t, Color c, int row, int col) const;

    // Move ordering: score a move for ordering (higher = try first)
    int moveScore(const Board& board, const Move& m) const;
};
