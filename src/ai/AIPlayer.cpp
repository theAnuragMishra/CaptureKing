#include "AIPlayer.h"
#include "../pieces/Pawn.h"
#include "../pieces/Rook.h"
#include "../pieces/Knight.h"
#include "../pieces/Bishop.h"
#include "../pieces/Queen.h"
#include "../pieces/King.h"
#include <algorithm>
#include <limits>
#include <vector>

// ──────────────────────────────────────────────────────────────────────────────
// Piece-square tables (white's perspective, row 0 = rank 1)
// Encourage pieces to reach good squares.
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::pawnTable[8][8] = {
    {  0,  0,  0,  0,  0,  0,  0,  0 },
    { 50, 50, 50, 50, 50, 50, 50, 50 },
    { 10, 10, 20, 30, 30, 20, 10, 10 },
    {  5,  5, 10, 25, 25, 10,  5,  5 },
    {  0,  0,  0, 20, 20,  0,  0,  0 },
    {  5, -5,-10,  0,  0,-10, -5,  5 },
    {  5, 10, 10,-20,-20, 10, 10,  5 },
    {  0,  0,  0,  0,  0,  0,  0,  0 }
};

int AIPlayer::knightTable[8][8] = {
    { -50,-40,-30,-30,-30,-30,-40,-50 },
    { -40,-20,  0,  0,  0,  0,-20,-40 },
    { -30,  0, 10, 15, 15, 10,  0,-30 },
    { -30,  5, 15, 20, 20, 15,  5,-30 },
    { -30,  0, 15, 20, 20, 15,  0,-30 },
    { -30,  5, 10, 15, 15, 10,  5,-30 },
    { -40,-20,  0,  5,  5,  0,-20,-40 },
    { -50,-40,-30,-30,-30,-30,-40,-50 }
};

int AIPlayer::bishopTable[8][8] = {
    { -20,-10,-10,-10,-10,-10,-10,-20 },
    { -10,  0,  0,  0,  0,  0,  0,-10 },
    { -10,  0,  5, 10, 10,  5,  0,-10 },
    { -10,  5,  5, 10, 10,  5,  5,-10 },
    { -10,  0, 10, 10, 10, 10,  0,-10 },
    { -10, 10, 10, 10, 10, 10, 10,-10 },
    { -10,  5,  0,  0,  0,  0,  5,-10 },
    { -20,-10,-10,-10,-10,-10,-10,-20 }
};

int AIPlayer::rookTable[8][8] = {
    {  0,  0,  0,  0,  0,  0,  0,  0 },
    {  5, 10, 10, 10, 10, 10, 10,  5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    { -5,  0,  0,  0,  0,  0,  0, -5 },
    {  0,  0,  0,  5,  5,  0,  0,  0 }
};

int AIPlayer::queenTable[8][8] = {
    { -20,-10,-10, -5, -5,-10,-10,-20 },
    { -10,  0,  0,  0,  0,  0,  0,-10 },
    { -10,  0,  5,  5,  5,  5,  0,-10 },
    {  -5,  0,  5,  5,  5,  5,  0, -5 },
    {   0,  0,  5,  5,  5,  5,  0, -5 },
    { -10,  5,  5,  5,  5,  5,  0,-10 },
    { -10,  0,  5,  0,  0,  0,  0,-10 },
    { -20,-10,-10, -5, -5,-10,-10,-20 }
};

// In CaptureKing the king should be AGGRESSIVE — advance toward the enemy.
// We reward central/forward positions rather than penalising them.
int AIPlayer::kingTable[8][8] = {
    { -30,-40,-40,-50,-50,-40,-40,-30 },
    { -20,-30,-30,-40,-40,-30,-30,-20 },
    { -10,-20,-20,-30,-30,-20,-20,-10 },
    {   0,-10,-10,-20,-20,-10,-10,  0 },
    {  10,  0,  0,-10,-10,  0,  0, 10 },
    {  20, 10, 10,  0,  0, 10, 10, 20 },
    {  30, 20, 20, 10, 10, 20, 20, 30 },
    {  40, 30, 30, 20, 20, 30, 30, 40 }
};

// ──────────────────────────────────────────────────────────────────────────────
// Construction
// ──────────────────────────────────────────────────────────────────────────────

AIPlayer::AIPlayer(Color color, AIDifficulty difficulty)
    : aiColor(color),
      humanColor(color == Color::WHITE ? Color::BLACK : Color::WHITE),
      difficulty(difficulty) {}

// ──────────────────────────────────────────────────────────────────────────────
// Public entry point
// ──────────────────────────────────────────────────────────────────────────────

std::optional<Move> AIPlayer::getBestMove(const Board& boardIn) {
    abort = false;

    // Work on a copy so we don't mutate the live board
    Board board = boardIn;

    int depth = static_cast<int>(difficulty);
    std::vector<Move> moves = board.getAllLegalMoves(aiColor);
    if (moves.empty()) return std::nullopt;

    // Order moves before the root search (improves alpha-beta cutoffs)
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        return moveScore(board, a) > moveScore(board, b);
    });

    Move bestMove = moves[0];
    int bestScore = std::numeric_limits<int>::min();

    int alpha = std::numeric_limits<int>::min();
    int beta  = std::numeric_limits<int>::max();

    for (const Move& m : moves) {
        if (abort) break;

        Board child = board;
        if (!child.makeMove(m)) continue;

        int score = minimax(child, depth - 1, alpha, beta, false);

        if (score > bestScore) {
            bestScore = score;
            bestMove  = m;
        }
        alpha = std::max(alpha, bestScore);
    }

    return bestMove;
}

// ──────────────────────────────────────────────────────────────────────────────
// Minimax with alpha-beta pruning
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::minimax(Board& board, int depth, int alpha, int beta, bool maximising) {
    if (abort) return 0;

    // Terminal: a king has been captured
    if (!board.hasKing(aiColor))    return -100000 - depth;  // AI king gone → very bad
    if (!board.hasKing(humanColor)) return  100000 + depth;  // Human king gone → very good

    // Draw conditions
    if (board.getHalfMoveClock() >= 100 || board.hasPositionRepeatedThreeTimes())
        return 0;

    if (depth == 0) return evaluate(board);

    Color sideToMove = maximising ? aiColor : humanColor;
    std::vector<Move> moves = board.getAllLegalMoves(sideToMove);

    if (moves.empty()) return evaluate(board);

    // Move ordering at inner nodes
    std::sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        return moveScore(board, a) > moveScore(board, b);
    });

    if (maximising) {
        int best = std::numeric_limits<int>::min();
        for (const Move& m : moves) {
            if (abort) break;
            Board child = board;
            if (!child.makeMove(m)) continue;
            best = std::max(best, minimax(child, depth - 1, alpha, beta, false));
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;  // β cutoff
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const Move& m : moves) {
            if (abort) break;
            Board child = board;
            if (!child.makeMove(m)) continue;
            best = std::min(best, minimax(child, depth - 1, alpha, beta, true));
            beta = std::min(beta, best);
            if (beta <= alpha) break;  // α cutoff
        }
        return best;
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Static evaluation
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::evaluate(const Board& board) const {
    // Terminal checks (should be caught in minimax, but guard here too)
    if (!board.hasKing(aiColor))    return -100000;
    if (!board.hasKing(humanColor)) return  100000;

    int score = 0;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* p = board.getPiece(row, col);
            if (!p) continue;

            int val = pieceValue(p->getType()) + pieceSquareBonus(p->getType(), p->getColor(), row, col);

            if (p->getColor() == aiColor)    score += val;
            else                             score -= val;
        }
    }

    return score;
}

// ──────────────────────────────────────────────────────────────────────────────
// Piece values
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::pieceValue(PieceType t) {
    switch (t) {
        case PieceType::PAWN:   return 100;
        case PieceType::KNIGHT: return 320;
        case PieceType::BISHOP: return 330;
        case PieceType::ROOK:   return 500;
        case PieceType::QUEEN:  return 900;
        case PieceType::KING:   return 20000;  // Very high — king loss = game loss
        default: return 0;
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Piece-square bonus
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::pieceSquareBonus(PieceType t, Color c, int row, int col) const {
    // Tables are from white's perspective (row 0 = rank 1, row 7 = rank 8).
    // For black pieces we mirror vertically.
    int r = (c == Color::WHITE) ? row : (7 - row);

    switch (t) {
        case PieceType::PAWN:   return pawnTable  [r][col];
        case PieceType::KNIGHT: return knightTable[r][col];
        case PieceType::BISHOP: return bishopTable[r][col];
        case PieceType::ROOK:   return rookTable  [r][col];
        case PieceType::QUEEN:  return queenTable [r][col];
        case PieceType::KING:   return kingTable  [r][col];
        default: return 0;
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Move ordering heuristic
// ──────────────────────────────────────────────────────────────────────────────

int AIPlayer::moveScore(const Board& board, const Move& m) const {
    int score = 0;

    Piece* victim = board.getPiece(m.to);
    Piece* aggressor = board.getPiece(m.from);

    // MVV-LVA: Most Valuable Victim - Least Valuable Aggressor
    if (victim) {
        score += 10 * pieceValue(victim->getType())
               - (aggressor ? pieceValue(aggressor->getType()) : 0);
    }

    // En passant is a capture
    if (m.type == MoveType::EN_PASSANT) score += 100;

    // Promotions are great
    if (m.type == MoveType::PROMOTION || m.promotionPiece != PieceType::NONE) {
        score += pieceValue(m.promotionPiece != PieceType::NONE
                            ? m.promotionPiece : PieceType::QUEEN);
    }

    return score;
}
