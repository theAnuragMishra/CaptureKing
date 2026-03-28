#pragma once

#include <SFML/Graphics.hpp>
#include <thread>
#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include "../core/GameState.h"
#include "BoardRenderer.h"
#include "PieceRenderer.h"
#include "MoveHistory.h"
#include "Menu.h"
#include "../ai/AIPlayer.h"
#include "SoundManager.h"
#include "../network/NetworkManager.h"
#include "../persistence/GameSaver.h"

// ── Overlay / dialog states ───────────────────────────────────────────────────

enum class PromotionState { NONE, WAITING };

enum class OverlayState {
    NONE,
    COLOR_PICKER,   // Choose which side the human plays
    GAME_OVER,
    ONLINE_LOBBY    // Online multiplayer lobby
};

// ─────────────────────────────────────────────────────────────────────────────

class GameWindow {
private:
    // ── Core objects ──────────────────────────────────────────────────────────
    sf::RenderWindow window;
    GameState        gameState;
    BoardRenderer    boardRenderer;
    PieceRenderer    pieceRenderer;
    MoveHistory      moveHistory;
    Menu             sidebarMenu;
    sf::Font         uiFont;
    bool             uiFontLoaded;

    // ── Input state ───────────────────────────────────────────────────────────
    Position          selectedPiece;
    bool              pieceSelected;
    std::vector<Move> validMoves;
    bool              isDragging;
    bool              mouseMoved;
    Position          draggedPiecePos;
    sf::Vector2f      dragOffset;

    // ── Promotion ─────────────────────────────────────────────────────────────
    PromotionState promotionState;
    Position       promotionFrom;
    Position       promotionTo;
    bool           promotionAnimate;  // false when promotion was triggered by a drag

    // ── Move counter ──────────────────────────────────────────────────────────
    int moveNumber;

    // ── Captured pieces ───────────────────────────────────────────────────────
    std::vector<PieceType> capturedByWhite;  // pieces white has captured
    std::vector<PieceType> capturedByBlack;  // pieces black has captured

    // ── Last move ─────────────────────────────────────────────────────────────
    std::optional<Move> lastMove;  // highlighted on board after each move

    // ── Overlay state ─────────────────────────────────────────────────────────
    OverlayState overlayState;

    // ── AI ────────────────────────────────────────────────────────────────────
    std::unique_ptr<AIPlayer> ai;           // nullptr = two-player mode
    Color                     humanColor;   // which side the human plays
    AIDifficulty              difficulty;
    int                       timeControlIdx; // index into TIME_CONTROLS[]
    bool                      boardFlipped; // true when human plays Black

    std::thread         aiThread;
    std::atomic<bool>   aiThinking { false };
    std::mutex          aiMoveMutex;
    std::optional<Move> aiPendingMove;      // written by AI thread, read on main thread

    // ── Sound ─────────────────────────────────────────────────────────────────
    std::unique_ptr<SoundManager> soundManager;  // constructed after window is open

    // ── Online multiplayer ────────────────────────────────────────────────────
    std::unique_ptr<NetworkManager> networkManager;
    bool        isOnlineGame  = false;
    Color       onlineColor   = Color::WHITE;  // this client's color

    // ── Online lobby UI state ─────────────────────────────────────────────────
    std::string lobbyServerIp;    // editable text field
    std::string lobbyRoomCode;    // editable text field (join) or display (host)
    std::string lobbyStatusMsg;
    bool        lobbyIpFocused   = false;
    bool        lobbyCodeFocused = false;

    // ── Move animation ────────────────────────────────────────────────────────
    struct MoveAnimation {
        bool     active   = false;
        Position from     = {-1, -1};
        Position to       = {-1, -1};
        float    elapsed  = 0.0f;         // seconds since animation started
        float    duration = 0.15f;        // total animation time (seconds)
        Piece*   piece    = nullptr;      // non-owning ptr; board already moved the piece
    };
    MoveAnimation moveAnim;
    sf::Clock     animClock;              // measures frame delta

    // ── Chess clock ───────────────────────────────────────────────────────────
    float clockWhite;        // seconds remaining for White
    float clockBlack;        // seconds remaining for Black
    float clockInitialSecs;  // starting seconds (set from time-control choice)
    bool  clockRunning;      // false before game starts / after game ends
    sf::Clock clockTick;     // wall-clock delta timer

    // ── Layout constants ──────────────────────────────────────────────────────
    static const int SQUARE_SIZE    = 80;
    static const int BOARD_SIZE     = SQUARE_SIZE * 8;   // 640
    static const int BOARD_OFFSET_X = 60;
    static const int BOARD_OFFSET_Y = 40;
    static const int SIDEBAR_X      = BOARD_OFFSET_X + BOARD_SIZE + 20; // 720
    static const int SIDEBAR_WIDTH  = 220;
    static const int WINDOW_WIDTH   = SIDEBAR_X + SIDEBAR_WIDTH + 10;   // 950
    static const int WINDOW_HEIGHT  = BOARD_OFFSET_Y + BOARD_SIZE + 40; // 720

public:
    GameWindow();
    ~GameWindow();
    void run();

private:
    // ── Event handling ────────────────────────────────────────────────────────
    void handleEvents();
    void handleMousePress  (int x, int y);
    void handleMouseRelease(int x, int y);
    void handleMouseMove   (int x, int y);
    void tryMove(const Position& from, const Position& to, bool animate = true);
    void handlePromotionClick   (int x, int y);
    void handleColorPickerClick (int x, int y);
    void handleDifficultyClick  (int x, int y);
    void handleOnlineLobbyClick (int x, int y);
    void handleTextInput        (uint32_t unicode);

    // ── Game logic ────────────────────────────────────────────────────────────
    void startNewGame();                       // show color picker
    void startGameWithColor(Color human);      // actually start (vs AI)
    void startOnlineGame(Color myColor);       // start online game
    void executeMove(const Move& move, bool animate = true);
    void saveGame();
    void loadGame();

    // ── AI ────────────────────────────────────────────────────────────────────
    bool isHumanTurn() const;
    void triggerAI();
    void pollAIResult();

    // ── Network ───────────────────────────────────────────────────────────────
    void pollNetwork();

    // ── Rendering ─────────────────────────────────────────────────────────────
    void update();
    void render();
    void renderLabels();
    void renderLastMoveHighlight();
    void renderSidebar();
    void renderClocks();
    void renderGameOverOverlay();
    void renderPromotionDialog();
    void renderColorPickerOverlay();
    void renderOnlineLobbyOverlay();
    void renderTurnIndicator();
    void renderMoveAnimation();

    // ── Helpers ───────────────────────────────────────────────────────────────
    Position     screenToBoard(int x, int y) const;
    sf::Vector2f boardToScreen(const Position& pos) const;
    bool         isValidBoardPosition(int x, int y) const;
    Move         buildMove(const Position& from, const Position& to,
                           PieceType promotionPiece = PieceType::NONE) const;
    void         trackCapture(const Move& move);  // Record captured piece before move executes
    std::string  capturedPieceSymbol(PieceType t) const;  // Unicode glyph for a piece type
};
