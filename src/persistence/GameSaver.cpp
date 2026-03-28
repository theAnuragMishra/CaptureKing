#include "GameSaver.h"
#include "../core/Board.h"
#include "../core/Piece.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdio>   // popen / pclose
#include <array>

// ─────────────────────────────────────────────────────────────────────────────
// Save
// ─────────────────────────────────────────────────────────────────────────────

bool GameSaver::save(const std::string& path,
                     const GameState&   gameState,
                     const SaveMetadata& meta)
{
    std::ofstream f(path);
    if (!f.is_open()) {
        std::cerr << "[GameSaver] Cannot open file for writing: " << path << "\n";
        return false;
    }

    f << "[CaptureKing]\n";
    f << "Version 1\n";
    f << "HumanColor " << meta.humanColorInt    << "\n";
    f << "Difficulty "  << meta.difficulty       << "\n";
    f << "TimeControlIdx " << meta.timeControlIdx  << "\n";
    f << "ClockWhite "  << meta.clockWhite       << "\n";
    f << "ClockBlack "  << meta.clockBlack       << "\n";
    f << "ClockInitial " << meta.clockInitialSecs << "\n";
    f << "MoveNumber "  << meta.moveNumber       << "\n";
    f << "[Moves]\n";

    const auto& hist = gameState.getBoard().getMoveHistory();
    for (const Move& m : hist) {
        f << m.toAlgebraic() << "\n";
    }

    f.flush();
    std::cout << "[GameSaver] Saved " << hist.size() << " moves to " << path << "\n";
    return f.good();
}

// ─────────────────────────────────────────────────────────────────────────────
// Parse a UCI string into a Move given the current board
// ─────────────────────────────────────────────────────────────────────────────

Move GameSaver::parseMove(const std::string& uci, const Board& board)
{
    // uci format: "e2e4" or "e7e8q"
    if (uci.size() < 4) return Move();

    Position from(uci.substr(0, 2));
    Position to  (uci.substr(2, 2));

    // Promotion?
    if (uci.size() >= 5) {
        PieceType promo = PieceType::QUEEN;
        switch (uci[4]) {
            case 'r': promo = PieceType::ROOK;   break;
            case 'b': promo = PieceType::BISHOP; break;
            case 'n': promo = PieceType::KNIGHT; break;
            default:  promo = PieceType::QUEEN;  break;
        }
        return Move(from, to, promo);
    }

    // Castling? King moves two columns.
    Piece* p = board.getPiece(from);
    if (p && p->getType() == PieceType::KING) {
        int colDiff = to.col - from.col;
        if (colDiff ==  2) return Move(from, to, MoveType::CASTLING_KINGSIDE);
        if (colDiff == -2) return Move(from, to, MoveType::CASTLING_QUEENSIDE);
    }

    // En passant? Pawn captures diagonally to an empty square.
    if (p && p->getType() == PieceType::PAWN) {
        if (from.col != to.col && board.isSquareEmpty(to))
            return Move(from, to, MoveType::EN_PASSANT);
    }

    return Move(from, to);
}

// ─────────────────────────────────────────────────────────────────────────────
// Load
// ─────────────────────────────────────────────────────────────────────────────

bool GameSaver::load(const std::string& path,
                     GameState&         gameState,
                     SaveMetadata&      meta)
{
    std::ifstream f(path);
    if (!f.is_open()) {
        std::cerr << "[GameSaver] Cannot open file for reading: " << path << "\n";
        return false;
    }

    // Defaults
    meta = SaveMetadata{};
    meta.humanColorInt    = 0;
    meta.difficulty       = 1;
    meta.timeControlIdx   = 3;
    meta.clockWhite       = 600.0f;
    meta.clockBlack       = 600.0f;
    meta.clockInitialSecs = 600.0f;
    meta.moveNumber       = 1;

    std::string line;
    bool inMoves = false;

    // Reset game first
    gameState.startNewGame();

    std::vector<std::string> moveStrings;

    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;

        if (line == "[CaptureKing]") continue;
        if (line == "[Moves]") { inMoves = true; continue; }

        if (inMoves) {
            if (!line.empty()) moveStrings.push_back(line);
            continue;
        }

        // Parse header key-value
        std::istringstream ss(line);
        std::string key;
        ss >> key;

        if      (key == "HumanColor")    ss >> meta.humanColorInt;
        else if (key == "Difficulty")    ss >> meta.difficulty;
        else if (key == "TimeControlIdx") ss >> meta.timeControlIdx;
        else if (key == "ClockWhite")    ss >> meta.clockWhite;
        else if (key == "ClockBlack")    ss >> meta.clockBlack;
        else if (key == "ClockInitial")  ss >> meta.clockInitialSecs;
        else if (key == "MoveNumber")    ss >> meta.moveNumber;
    }

    // Replay all moves
    int replayed = 0;
    for (const std::string& uci : moveStrings) {
        Move m = parseMove(uci, gameState.getBoard());
        if (!m.isValid()) {
            std::cerr << "[GameSaver] Invalid move token: " << uci << "\n";
            return false;
        }
        if (!gameState.makeMove(m)) {
            std::cerr << "[GameSaver] Move replay failed at: " << uci << "\n";
            return false;
        }
        replayed++;
    }

    std::cout << "[GameSaver] Loaded and replayed " << replayed << " moves from " << path << "\n";
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// macOS file dialog via osascript
// ─────────────────────────────────────────────────────────────────────────────

std::string GameSaver::openFileDialog(const std::string& mode)
{
    std::string script;
    if (mode == "save") {
        script = "osascript -e 'tell application \"System Events\" to set f to POSIX path of (choose file name with prompt \"Save game as:\" default name \"game.ckgame\")' 2>/dev/null";
    } else {
        script = "osascript -e 'tell application \"System Events\" to set f to POSIX path of (choose file with prompt \"Open game:\" of type {\"ckgame\"})' 2>/dev/null";
    }

    FILE* pipe = popen(script.c_str(), "r");
    if (!pipe) return "";

    std::array<char, 512> buf;
    std::string result;
    while (fgets(buf.data(), buf.size(), pipe)) result += buf.data();
    pclose(pipe);

    // Trim trailing newline/whitespace
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r' || result.back() == ' '))
        result.pop_back();

    return result;
}
