#include "Board.h"
#include "../pieces/Pawn.h"
#include "../pieces/Rook.h"
#include "../pieces/Knight.h"
#include "../pieces/Bishop.h"
#include "../pieces/Queen.h"
#include "../pieces/King.h"
#include <sstream>
#include <cmath>

Board::Board() : currentTurn(Color::WHITE), halfMoveClock(0) {
    // Initialize empty board
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            grid[i][j] = nullptr;
        }
    }
    enPassantTarget = Position(-1, -1);
}

Board::Board(const Board& other)
    : currentTurn(other.currentTurn),
      moveHistory(other.moveHistory),
      enPassantTarget(other.enPassantTarget),
      halfMoveClock(other.halfMoveClock),
      positionHistory(other.positionHistory)
{
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            grid[i][j] = other.grid[i][j] ? other.grid[i][j]->clone() : nullptr;
}

Board& Board::operator=(const Board& other) {
    if (this == &other) return *this;
    clearBoard();
    currentTurn     = other.currentTurn;
    moveHistory     = other.moveHistory;
    enPassantTarget = other.enPassantTarget;
    halfMoveClock   = other.halfMoveClock;
    positionHistory = other.positionHistory;
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            grid[i][j] = other.grid[i][j] ? other.grid[i][j]->clone() : nullptr;
    return *this;
}

Board::~Board() {
    clearBoard();
}

void Board::clearBoard() {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (grid[i][j] != nullptr) {
                delete grid[i][j];
                grid[i][j] = nullptr;
            }
        }
    }
}

void Board::setupStartingPosition() {
    clearBoard();
    
    // Pawns
    for (int col = 0; col < 8; col++) {
        grid[1][col] = new Pawn(Color::WHITE);
        grid[6][col] = new Pawn(Color::BLACK);
    }
    
    // Rooks
    grid[0][0] = new Rook(Color::WHITE);
    grid[0][7] = new Rook(Color::WHITE);
    grid[7][0] = new Rook(Color::BLACK);
    grid[7][7] = new Rook(Color::BLACK);
    
    // Knights
    grid[0][1] = new Knight(Color::WHITE);
    grid[0][6] = new Knight(Color::WHITE);
    grid[7][1] = new Knight(Color::BLACK);
    grid[7][6] = new Knight(Color::BLACK);
    
    // Bishops
    grid[0][2] = new Bishop(Color::WHITE);
    grid[0][5] = new Bishop(Color::WHITE);
    grid[7][2] = new Bishop(Color::BLACK);
    grid[7][5] = new Bishop(Color::BLACK);
    
    // Queens
    grid[0][3] = new Queen(Color::WHITE);
    grid[7][3] = new Queen(Color::BLACK);
    
    // Kings
    grid[0][4] = new King(Color::WHITE);
    grid[7][4] = new King(Color::BLACK);
    
    currentTurn = Color::WHITE;
    halfMoveClock = 0;
    enPassantTarget = Position(-1, -1);
    moveHistory.clear();
    positionHistory.clear();
    updatePositionHistory();
}

Piece* Board::getPiece(const Position& pos) const {
    if (!pos.isValid()) return nullptr;
    return grid[pos.row][pos.col];
}

Piece* Board::getPiece(int row, int col) const {
    if (row < 0 || row >= 8 || col < 0 || col >= 8) return nullptr;
    return grid[row][col];
}

void Board::setPiece(const Position& pos, Piece* piece) {
    if (!pos.isValid()) return;
    grid[pos.row][pos.col] = piece;
}

void Board::setPiece(int row, int col, Piece* piece) {
    if (row < 0 || row >= 8 || col < 0 || col >= 8) return;
    grid[row][col] = piece;
}

bool Board::makeMove(const Move& move) {
    if (!move.isValid()) return false;
    
    Piece* piece = getPiece(move.from);
    if (!piece || piece->getColor() != currentTurn) return false;
    
    // Validate the move
    if (!piece->canMoveTo(this, move.from, move.to)) return false;
    
    Piece* capturedPiece = getPiece(move.to);
    bool isPawnMove = (piece->getType() == PieceType::PAWN);
    bool isCapture = (capturedPiece != nullptr);
    
    // Handle special moves
    if (move.type == MoveType::CASTLING_KINGSIDE) {
        // Move king
        setPiece(move.to, piece);
        setPiece(move.from, nullptr);
        piece->setMoved(true);
        
        // Move rook
        Piece* rook = getPiece(Position(move.from.row, 7));
        setPiece(Position(move.from.row, 5), rook);  // Rook goes to f-file
        setPiece(Position(move.from.row, 7), nullptr);
        rook->setMoved(true);
    }
    else if (move.type == MoveType::CASTLING_QUEENSIDE) {
        // Move king
        setPiece(move.to, piece);
        setPiece(move.from, nullptr);
        piece->setMoved(true);
        
        // Move rook
        Piece* rook = getPiece(Position(move.from.row, 0));
        setPiece(Position(move.from.row, 3), rook);  // Rook goes to d-file
        setPiece(Position(move.from.row, 0), nullptr);
        rook->setMoved(true);
    }
    else if (move.type == MoveType::EN_PASSANT) {
        // Move pawn
        setPiece(move.to, piece);
        setPiece(move.from, nullptr);
        piece->setMoved(true);
        
        // Remove captured pawn (one row back from destination)
        int capturedPawnRow = (currentTurn == Color::WHITE) ? move.to.row - 1 : move.to.row + 1;
        Piece* capturedPawn = getPiece(Position(capturedPawnRow, move.to.col));
        delete capturedPawn;
        setPiece(Position(capturedPawnRow, move.to.col), nullptr);
        
        isCapture = true;
    }
    else if (move.type == MoveType::PROMOTION) {
        // Remove old pawn
        delete piece;
        
        // Create promoted piece
        Piece* promotedPiece = nullptr;
        switch (move.promotionPiece) {
            case PieceType::QUEEN:  promotedPiece = new Queen(currentTurn); break;
            case PieceType::ROOK:   promotedPiece = new Rook(currentTurn); break;
            case PieceType::BISHOP: promotedPiece = new Bishop(currentTurn); break;
            case PieceType::KNIGHT: promotedPiece = new Knight(currentTurn); break;
            default: return false;
        }
        
        promotedPiece->setMoved(true);
        if (capturedPiece) delete capturedPiece;
        setPiece(move.to, promotedPiece);
        setPiece(move.from, nullptr);
    }
    else {
        // Normal move
        if (capturedPiece) delete capturedPiece;
        setPiece(move.to, piece);
        setPiece(move.from, nullptr);
        piece->setMoved(true);
    }
    
    // Update en passant target
    enPassantTarget = Position(-1, -1);
    if (isPawnMove && abs(move.to.row - move.from.row) == 2) {
        // Pawn moved two squares - set en passant target
        int targetRow = (move.from.row + move.to.row) / 2;
        enPassantTarget = Position(targetRow, move.from.col);
    }
    
    // Update half-move clock (for 50-move rule)
    if (isPawnMove || isCapture) {
        halfMoveClock = 0;
    } else {
        halfMoveClock++;
    }
    
    // Add to move history
    moveHistory.push_back(move);
    
    // Switch turn
    switchTurn();
    
    // Update position history (for threefold repetition)
    updatePositionHistory();
    
    return true;
}

void Board::switchTurn() {
    currentTurn = (currentTurn == Color::WHITE) ? Color::BLACK : Color::WHITE;
}

bool Board::hasKing(Color color) const {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* piece = grid[i][j];
            if (piece && piece->getType() == PieceType::KING && piece->getColor() == color) {
                return true;
            }
        }
    }
    return false;
}

Position Board::findKing(Color color) const {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* piece = grid[i][j];
            if (piece && piece->getType() == PieceType::KING && piece->getColor() == color) {
                return Position(i, j);
            }
        }
    }
    return Position(-1, -1);
}

bool Board::isSquareEmpty(const Position& pos) const {
    return getPiece(pos) == nullptr;
}

bool Board::isSquareOccupiedByColor(const Position& pos, Color color) const {
    Piece* piece = getPiece(pos);
    return piece && piece->getColor() == color;
}

bool Board::isPathClear(const Position& from, const Position& to) const {
    int rowStep = 0, colStep = 0;
    
    if (to.row > from.row) rowStep = 1;
    else if (to.row < from.row) rowStep = -1;
    
    if (to.col > from.col) colStep = 1;
    else if (to.col < from.col) colStep = -1;
    
    Position current = from;
    current.row += rowStep;
    current.col += colStep;
    
    while (current != to) {
        if (!isSquareEmpty(current)) {
            return false;
        }
        current.row += rowStep;
        current.col += colStep;
    }
    
    return true;
}

bool Board::isSquareUnderAttack(const Position& pos, Color byColor) const {
    // Check if any piece of the given color can attack this square
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* piece = grid[i][j];
            if (piece && piece->getColor() == byColor) {
                if (piece->canMoveTo(const_cast<Board*>(this), Position(i, j), pos)) {
                    return true;
                }
            }
        }
    }
    return false;
}

std::vector<Move> Board::getAllLegalMoves(Color color) const {
    std::vector<Move> allMoves;
    
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* piece = grid[i][j];
            if (piece && piece->getColor() == color) {
                std::vector<Move> pieceMoves = piece->getLegalMoves(const_cast<Board*>(this), Position(i, j));
                allMoves.insert(allMoves.end(), pieceMoves.begin(), pieceMoves.end());
            }
        }
    }
    
    return allMoves;
}

std::string Board::getPositionHash() const {
    std::stringstream ss;
    
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* piece = grid[i][j];
            if (piece) {
                char symbol = piece->getSymbol();
                if (piece->getColor() == Color::BLACK) {
                    symbol = tolower(symbol);
                }
                ss << symbol;
            } else {
                ss << '.';
            }
        }
    }
    
    ss << (currentTurn == Color::WHITE ? 'w' : 'b');
    ss << enPassantTarget.toAlgebraic();
    
    return ss.str();
}

void Board::updatePositionHistory() {
    std::string hash = getPositionHash();
    positionHistory[hash]++;
}

bool Board::hasPositionRepeatedThreeTimes() const {
    std::string currentHash = getPositionHash();
    auto it = positionHistory.find(currentHash);
    return it != positionHistory.end() && it->second >= 3;
}

std::string Board::toString() const {
    std::stringstream ss;
    
    for (int row = 7; row >= 0; row--) {
        ss << (row + 1) << " ";
        for (int col = 0; col < 8; col++) {
            Piece* piece = grid[row][col];
            if (piece) {
                char symbol = piece->getSymbol();
                if (piece->getColor() == Color::BLACK) {
                    symbol = tolower(symbol);
                }
                ss << symbol << " ";
            } else {
                ss << ". ";
            }
        }
        ss << "\n";
    }
    ss << "  a b c d e f g h\n";
    
    return ss.str();
}

std::string Board::toFEN() const {
    // Simplified FEN-like notation
    std::stringstream ss;
    
    for (int row = 7; row >= 0; row--) {
        int emptyCount = 0;
        for (int col = 0; col < 8; col++) {
            Piece* piece = grid[row][col];
            if (piece) {
                if (emptyCount > 0) {
                    ss << emptyCount;
                    emptyCount = 0;
                }
                char symbol = piece->getSymbol();
                if (piece->getColor() == Color::BLACK) {
                    symbol = tolower(symbol);
                }
                ss << symbol;
            } else {
                emptyCount++;
            }
        }
        if (emptyCount > 0) ss << emptyCount;
        if (row > 0) ss << "/";
    }
    
    ss << " " << (currentTurn == Color::WHITE ? "w" : "b");
    
    return ss.str();
}
