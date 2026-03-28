#include "GameState.h"

GameState::GameState() : status(GameStatus::ONGOING), lastCapturedPiece(nullptr) {
    board.setupStartingPosition();
}

GameState::~GameState() {
    if (lastCapturedPiece) {
        delete lastCapturedPiece;
    }
}

void GameState::startNewGame() {
    board.setupStartingPosition();
    status = GameStatus::ONGOING;
    if (lastCapturedPiece) {
        delete lastCapturedPiece;
        lastCapturedPiece = nullptr;
    }
}

bool GameState::makeMove(const Move& move) {
    if (status != GameStatus::ONGOING) {
        return false;  // Game is over
    }
    
    // Check if this move captures the king
    Piece* targetPiece = board.getPiece(move.to);
    bool capturesKing = (targetPiece && targetPiece->getType() == PieceType::KING);
    
    // Make the move
    if (!board.makeMove(move)) {
        return false;
    }
    
    // Update game status
    status = checkGameStatus();
    
    return true;
}

bool GameState::makeMove(const std::string& from, const std::string& to) {
    Position fromPos(from);
    Position toPos(to);
    
    if (!fromPos.isValid() || !toPos.isValid()) {
        return false;
    }
    
    // Check if this is a promotion move (pawn reaching last rank)
    Piece* piece = board.getPiece(fromPos);
    if (piece && piece->getType() == PieceType::PAWN) {
        int promotionRank = (piece->getColor() == Color::WHITE) ? 7 : 0;
        if (toPos.row == promotionRank) {
            // Default to queen promotion (GUI will handle piece selection)
            return makeMove(Move(fromPos, toPos, PieceType::QUEEN));
        }
    }
    
    return makeMove(Move(fromPos, toPos));
}

GameStatus GameState::checkGameStatus() {
    // Check if a king has been captured
    bool whiteKingExists = board.hasKing(Color::WHITE);
    bool blackKingExists = board.hasKing(Color::BLACK);
    
    if (!whiteKingExists) {
        return GameStatus::BLACK_WINS;
    }
    if (!blackKingExists) {
        return GameStatus::WHITE_WINS;
    }
    
    // Check for draw conditions
    
    // 1. Fifty-move rule (no capture or pawn move in 50 moves)
    if (board.getHalfMoveClock() >= 100) {  // 100 half-moves = 50 full moves
        return GameStatus::DRAW;
    }
    
    // 2. Threefold repetition
    if (board.hasPositionRepeatedThreeTimes()) {
        return GameStatus::DRAW;
    }
    
    // Note: No stalemate in this variant! King can always move somewhere.
    
    return GameStatus::ONGOING;
}

Color GameState::getWinner() const {
    if (status == GameStatus::WHITE_WINS) {
        return Color::WHITE;
    } else if (status == GameStatus::BLACK_WINS) {
        return Color::BLACK;
    }
    return Color::NONE;
}

std::vector<Move> GameState::getLegalMoves() const {
    return board.getAllLegalMoves(board.getCurrentTurn());
}
