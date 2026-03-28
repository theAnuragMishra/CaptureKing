#pragma once

#include <string>
#include "../core/GameState.h"
#include "../core/Move.h"

// Metadata that lives outside GameState (UI / session state).
struct SaveMetadata {
    int   humanColorInt;   // 0 = WHITE, 1 = BLACK
    int   difficulty;      // 0/1/2 = EASY/MEDIUM/HARD
    int   timeControlIdx;
    float clockWhite;
    float clockBlack;
    float clockInitialSecs;
    int   moveNumber;
};

class GameSaver {
public:
    // Save game to path.  Returns true on success.
    static bool save(const std::string& path,
                     const GameState&   gameState,
                     const SaveMetadata& meta);

    // Load game from path.  On success: gameState is reset and all moves
    // replayed, meta is filled, returns true.
    static bool load(const std::string& path,
                     GameState&         gameState,
                     SaveMetadata&      meta);

    // macOS native file dialog (uses osascript).
    // mode: "save" or "load"
    // Returns empty string on cancel.
    static std::string openFileDialog(const std::string& mode);

private:
    // Parse a UCI algebraic string into a Move using the current board state.
    static Move parseMove(const std::string& uci, const Board& board);
};
