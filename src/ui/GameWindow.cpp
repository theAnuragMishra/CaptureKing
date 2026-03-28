#include "GameWindow.h"
#include <iostream>
#include <optional>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

// Time-control options: seconds per side  (-1 = unlimited)
static const float TIME_CONTROLS[]  = { 60.f, 180.f, 300.f, 600.f, -1.f };
static const char* TIME_CTRL_LABELS[] = { "1 min", "3 min", "5 min", "10 min", "Unlim" };
static const int   NUM_TIME_CONTROLS  = 5;

// ──────────────────────────────────────────────────────────────────────────────
// Construction / Destruction
// ──────────────────────────────────────────────────────────────────────────────

GameWindow::GameWindow()
    : window(sf::VideoMode(sf::Vector2u(WINDOW_WIDTH, WINDOW_HEIGHT)), "CaptureKing Chess"),
      boardRenderer(SQUARE_SIZE, BOARD_OFFSET_X, BOARD_OFFSET_Y),
      pieceRenderer(SQUARE_SIZE, BOARD_OFFSET_X, BOARD_OFFSET_Y),
      moveHistory(SIDEBAR_X, BOARD_OFFSET_Y + 160, SIDEBAR_WIDTH, 250),
      uiFontLoaded(false),
      pieceSelected(false),
      isDragging(false),
      mouseMoved(false),
      promotionState(PromotionState::NONE),
      moveNumber(1),
      overlayState(OverlayState::COLOR_PICKER),
      humanColor(Color::WHITE),
      difficulty(AIDifficulty::MEDIUM),
      timeControlIdx(3),          // default: 10 minutes
      boardFlipped(false),
      isOnlineGame(false),
      onlineColor(Color::WHITE),
      lobbyServerIp("127.0.0.1"),
      lobbyIpFocused(false),
      lobbyCodeFocused(false),
      clockWhite(600.0f),
      clockBlack(600.0f),
      clockInitialSecs(600.0f),
      clockRunning(false)
{
    window.setFramerateLimit(60);
    selectedPiece   = Position(-1, -1);
    draggedPiecePos = Position(-1, -1);
    promotionFrom   = Position(-1, -1);
    promotionTo     = Position(-1, -1);

    const std::string fontPath = "assets/fonts/DejaVuSans.ttf";
    if (uiFont.openFromFile(fontPath)) uiFontLoaded = true;

    if (!pieceRenderer.loadFont(fontPath))
        pieceRenderer.loadTextures("assets/pieces");

    moveHistory.loadFont(fontPath);

    sidebarMenu.loadFont(fontPath);
    const float btnX = SIDEBAR_X + (SIDEBAR_WIDTH - 150) / 2.0f;
    sidebarMenu.createInGameMenu(
        btnX, BOARD_OFFSET_Y + 510,
        [this]() { startNewGame(); },
        [this]() { window.close(); }
    );

    // Construct SoundManager here — after the window is open — so macOS does
    // not kill the process for taking too long before showing a window.
    soundManager = std::make_unique<SoundManager>();
}

GameWindow::~GameWindow() {
    if (ai) ai->abort = true;
    if (aiThread.joinable()) aiThread.join();
}

// ──────────────────────────────────────────────────────────────────────────────
// Main loop
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::run() {
    while (window.isOpen()) {
        handleEvents();
        update();
        render();
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Events
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::handleEvents() {
    while (const std::optional event = window.pollEvent()) {
        if (const auto* e = event->getIf<sf::Event::Closed>()) {
            (void)e; window.close();
        }
        else if (const auto* te = event->getIf<sf::Event::TextEntered>()) {
            handleTextInput(te->unicode);
        }
        else if (const auto* mm = event->getIf<sf::Event::MouseMoved>()) {
            handleMouseMove(mm->position.x, mm->position.y);
        }
        else if (const auto* p = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (p->button == sf::Mouse::Button::Left)
                handleMousePress(p->position.x, p->position.y);
        }
        else if (const auto* r = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (r->button == sf::Mouse::Button::Left)
                handleMouseRelease(r->position.x, r->position.y);
        }
        else if (const auto* w = event->getIf<sf::Event::MouseWheelScrolled>()) {
            // Scroll move history when cursor is over the sidebar
            if (w->position.x >= SIDEBAR_X) {
                if (w->delta > 0) moveHistory.scrollUp();
                else              moveHistory.scrollDown();
            }
        }
    }
}

void GameWindow::handleMouseMove(int x, int y) {
    if (isDragging) mouseMoved = true;
    sidebarMenu.handleMouseMove(x, y);
}

void GameWindow::handleTextInput(uint32_t unicode) {
    // Only process printable ASCII in online lobby overlay
    if (overlayState != OverlayState::ONLINE_LOBBY) return;

    if (unicode == 8) {  // Backspace
        if (lobbyIpFocused   && !lobbyServerIp.empty())  lobbyServerIp.pop_back();
        if (lobbyCodeFocused && !lobbyRoomCode.empty())   lobbyRoomCode.pop_back();
        return;
    }
    if (unicode < 32 || unicode > 126) return;  // ignore non-printable

    char c = static_cast<char>(unicode);
    if (lobbyIpFocused   && lobbyServerIp.size()  < 64) lobbyServerIp  += c;
    if (lobbyCodeFocused && lobbyRoomCode.size()  < 8)
        lobbyRoomCode += static_cast<char>(toupper(c));
}

void GameWindow::handleMousePress(int x, int y) {
    // Overlays consume all presses
    if (overlayState != OverlayState::NONE) return;
    if (promotionState == PromotionState::WAITING) return;
    if (!isHumanTurn()) return;
    if (x >= SIDEBAR_X) return;
    if (!isValidBoardPosition(x, y)) return;

    Position clickPos = screenToBoard(x, y);
    Piece* piece = gameState.getBoard().getPiece(clickPos);
    if (piece && piece->getColor() == gameState.getCurrentTurn()) {
        isDragging = true;
        mouseMoved = false;
        draggedPiecePos = clickPos;
        selectedPiece   = clickPos;
        pieceSelected   = true;
        validMoves.clear();
        validMoves = piece->getLegalMoves(&gameState.getBoard(), clickPos);
    }
}

void GameWindow::handleMouseRelease(int x, int y) {
    // ── Color picker overlay ──────────────────────────────────────────────────
    if (overlayState == OverlayState::COLOR_PICKER) {
        handleColorPickerClick(x, y);
        return;
    }

    // ── Online lobby overlay ──────────────────────────────────────────────────
    if (overlayState == OverlayState::ONLINE_LOBBY) {
        handleOnlineLobbyClick(x, y);
        return;
    }

    // ── Promotion dialog ──────────────────────────────────────────────────────
    if (promotionState == PromotionState::WAITING) {
        handlePromotionClick(x, y);
        return;
    }

    // ── Game-over overlay ─────────────────────────────────────────────────────
    if (overlayState == OverlayState::GAME_OVER) {
        const float btnW = 160, btnH = 44, gap = 20;
        const float totalW = btnW * 2 + gap;
        const float btnY  = WINDOW_HEIGHT / 2.0f + 60;
        const float btn1X = (WINDOW_WIDTH - totalW) / 2.0f;
        const float btn2X = btn1X + btnW + gap;
        if (x >= btn1X && x < btn1X + btnW && y >= btnY && y < btnY + btnH) {
            startNewGame();
        } else if (x >= btn2X && x < btn2X + btnW && y >= btnY && y < btnY + btnH) {
            window.close();
        }
        isDragging = false;
        return;
    }

    // ── Sidebar ───────────────────────────────────────────────────────────────
    if (x >= SIDEBAR_X) {
        // Save button  (y ≈ 460)
        const int sbBtnW = 95, sbBtnH = 28;
        const int saveX = SIDEBAR_X + 10;
        const int loadX = SIDEBAR_X + 10 + sbBtnW + 6;
        const int slY   = BOARD_OFFSET_Y + 460;
        if (y >= slY && y < slY + sbBtnH) {
            if (x >= saveX && x < saveX + sbBtnW) { saveGame(); isDragging = false; return; }
            if (x >= loadX && x < loadX + sbBtnW) { loadGame(); isDragging = false; return; }
        }
        handleDifficultyClick(x, y);
        sidebarMenu.handleMouseClick(x, y);
        isDragging = false;
        return;
    }

    if (!isHumanTurn()) { isDragging = false; return; }

    // ── Drag-and-drop / click-to-move ─────────────────────────────────────────
    if (isDragging) {
        bool wasDrag = mouseMoved;
        isDragging = false;
        mouseMoved = false;
        if (!draggedPiecePos.isValid()) return;

        if (wasDrag) {
            if (isValidBoardPosition(x, y)) {
                Position dropPos = screenToBoard(x, y);
                if (dropPos != draggedPiecePos) tryMove(draggedPiecePos, dropPos, /*animate=*/false);
            }
            draggedPiecePos = Position(-1, -1);
        } else {
            // Keep selection; wait for second click
            draggedPiecePos = Position(-1, -1);
        }
    } else {
        if (promotionState != PromotionState::NONE) return;
        if (!isValidBoardPosition(x, y)) {
            pieceSelected = false; validMoves.clear();
            selectedPiece = Position(-1, -1); return;
        }
        Position clickPos = screenToBoard(x, y);
        if (pieceSelected && selectedPiece.isValid()) {
            if (clickPos == selectedPiece) {
                pieceSelected = false; validMoves.clear();
                selectedPiece = Position(-1, -1);
            } else {
                Piece* p = gameState.getBoard().getPiece(clickPos);
                if (p && p->getColor() == gameState.getCurrentTurn()) {
                    selectedPiece = clickPos; validMoves.clear();
                    validMoves = p->getLegalMoves(&gameState.getBoard(), clickPos);
                } else {
                    tryMove(selectedPiece, clickPos);
                    pieceSelected = false; validMoves.clear();
                    selectedPiece = Position(-1, -1);
                }
            }
        }
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Color picker
// ──────────────────────────────────────────────────────────────────────────────

// Layout: two buttons centred vertically on screen — "Play as White" / "Play as Black"
// plus three difficulty radio buttons below.
// See renderColorPickerOverlay() for exact coords.

static const int CP_BTN_W  = 200;
static const int CP_BTN_H  = 50;
static const int CP_GAP    = 20;
static const int CP_DIFF_W = 120;
static const int CP_DIFF_H = 36;

void GameWindow::handleColorPickerClick(int x, int y) {
    int cx = WINDOW_WIDTH  / 2;
    int cy = WINDOW_HEIGHT / 2;

    // ── Color buttons ─────────────────────────────────────────────────────────
    int whiteX = cx - CP_BTN_W - CP_GAP / 2;
    int blackX = cx + CP_GAP / 2;
    int colorY = cy - 60;

    if (y >= colorY && y < colorY + CP_BTN_H) {
        if (x >= whiteX && x < whiteX + CP_BTN_W) {
            startGameWithColor(Color::WHITE); return;
        }
        if (x >= blackX && x < blackX + CP_BTN_W) {
            startGameWithColor(Color::BLACK); return;
        }
    }

    // ── Online button ─────────────────────────────────────────────────────────
    {
        const int onlineW = 160, onlineH = 40;
        int onlineX = cx - onlineW / 2;
        int onlineY = colorY + CP_BTN_H + 10;
        if (x >= onlineX && x < onlineX + onlineW && y >= onlineY && y < onlineY + onlineH) {
            overlayState = OverlayState::ONLINE_LOBBY;
            lobbyStatusMsg = "";
            lobbyRoomCode  = "";
            lobbyIpFocused = false;
            lobbyCodeFocused = false;
            return;
        }
    }

    // ── Difficulty buttons ────────────────────────────────────────────────────
    int totalDiffW = 3 * CP_DIFF_W + 2 * 10;
    int diffStartX = cx - totalDiffW / 2;
    int diffY = colorY + CP_BTN_H + 70;

    AIDifficulty diffs[3] = { AIDifficulty::EASY, AIDifficulty::MEDIUM, AIDifficulty::HARD };
    for (int i = 0; i < 3; i++) {
        int bx = diffStartX + i * (CP_DIFF_W + 10);
        if (x >= bx && x < bx + CP_DIFF_W && y >= diffY && y < diffY + CP_DIFF_H) {
            difficulty = diffs[i];
            if (ai) ai->setDifficulty(difficulty);
            return;
        }
    }

    // ── Time-control buttons ──────────────────────────────────────────────────
    const int TC_W = 80, TC_H = 34, TC_GAP = 8;
    int totalTCW  = NUM_TIME_CONTROLS * TC_W + (NUM_TIME_CONTROLS - 1) * TC_GAP;
    int tcStartX  = cx - totalTCW / 2;
    int tcY       = diffY + CP_DIFF_H + 30;

    for (int i = 0; i < NUM_TIME_CONTROLS; i++) {
        int bx = tcStartX + i * (TC_W + TC_GAP);
        if (x >= bx && x < bx + TC_W && y >= tcY && y < tcY + TC_H) {
            timeControlIdx = i;
            return;
        }
    }
}

// Difficulty buttons in the sidebar (below move history)
void GameWindow::handleDifficultyClick(int x, int y) {
    // Three small buttons stacked in sidebar — see renderSidebar()
    const int bw = 60, bh = 26, gap = 6;
    const int startX = SIDEBAR_X + 10;
    const int startY = BOARD_OFFSET_Y + 415;
    AIDifficulty diffs[3] = { AIDifficulty::EASY, AIDifficulty::MEDIUM, AIDifficulty::HARD };
    for (int i = 0; i < 3; i++) {
        int bx = startX + i * (bw + gap);
        if (x >= bx && x < bx + bw && y >= startY && y < startY + bh) {
            difficulty = diffs[i];
            if (ai) ai->setDifficulty(difficulty);
            return;
        }
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Game lifecycle
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::startNewGame() {
    // Stop any running AI thread
    if (ai) ai->abort = true;
    if (aiThread.joinable()) aiThread.join();
    aiThinking = false;
    { std::lock_guard<std::mutex> lk(aiMoveMutex); aiPendingMove = std::nullopt; }

    // Disconnect network
    if (networkManager) networkManager->disconnect();
    networkManager.reset();
    isOnlineGame = false;

    gameState.startNewGame();
    moveHistory.clear();
    capturedByWhite.clear();
    capturedByBlack.clear();
    lastMove      = std::nullopt;
    moveNumber    = 1;
    pieceSelected = false;
    validMoves.clear();
    selectedPiece   = Position(-1, -1);
    draggedPiecePos = Position(-1, -1);
    isDragging      = false;
    promotionState  = PromotionState::NONE;
    promotionAnimate = true;
    clockRunning    = false;
    overlayState    = OverlayState::COLOR_PICKER;  // re-show color picker
}

void GameWindow::startGameWithColor(Color human) {
    humanColor   = human;
    overlayState = OverlayState::NONE;

    // Flip the board when the human plays Black
    boardFlipped = (human == Color::BLACK);
    boardRenderer.setFlipped(boardFlipped);
    pieceRenderer.setFlipped(boardFlipped);

    // Reset clocks
    clockInitialSecs = TIME_CONTROLS[timeControlIdx];
    float startSecs  = (clockInitialSecs < 0) ? 1e9f : clockInitialSecs;
    clockWhite = clockBlack = startSecs;
    clockRunning = true;
    clockTick.restart();

    Color aiColor = (human == Color::WHITE) ? Color::BLACK : Color::WHITE;
    ai = std::make_unique<AIPlayer>(aiColor, difficulty);

    std::cout << "New game: human plays "
              << (human == Color::WHITE ? "White" : "Black") << "\n";

    // If AI plays White it moves first
    if (!isHumanTurn()) triggerAI();
}

// ─────────────────────────────────────────────────────────────────────────────
// Online game start
// ─────────────────────────────────────────────────────────────────────────────

void GameWindow::startOnlineGame(Color myColor) {
    // Stop any AI
    if (ai) ai->abort = true;
    if (aiThread.joinable()) aiThread.join();
    aiThinking = false;
    { std::lock_guard<std::mutex> lk(aiMoveMutex); aiPendingMove = std::nullopt; }
    ai.reset();

    isOnlineGame = true;
    onlineColor  = myColor;
    humanColor   = myColor;
    overlayState = OverlayState::NONE;

    boardFlipped = (myColor == Color::BLACK);
    boardRenderer.setFlipped(boardFlipped);
    pieceRenderer.setFlipped(boardFlipped);

    // Clocks off for online (server side would handle timing if desired)
    clockInitialSecs = -1.0f;
    clockWhite = clockBlack = 1e9f;
    clockRunning = true;
    clockTick.restart();

    gameState.startNewGame();
    moveHistory.clear();
    capturedByWhite.clear();
    capturedByBlack.clear();
    lastMove   = std::nullopt;
    moveNumber = 1;

    std::cout << "Online game started: I play "
              << (myColor == Color::WHITE ? "White" : "Black") << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// Save / Load
// ─────────────────────────────────────────────────────────────────────────────

void GameWindow::saveGame() {
    if (gameState.getStatus() == GameStatus::ONGOING &&
        gameState.getBoard().getMoveHistory().empty()) {
        // Nothing to save
        return;
    }
    std::string path = GameSaver::openFileDialog("save");
    if (path.empty()) return;

    // Ensure .ckgame extension
    if (path.size() < 7 || path.substr(path.size() - 7) != ".ckgame")
        path += ".ckgame";

    SaveMetadata meta;
    meta.humanColorInt    = (humanColor == Color::WHITE) ? 0 : 1;
    meta.difficulty       = (difficulty == AIDifficulty::EASY)   ? 0 :
                            (difficulty == AIDifficulty::MEDIUM) ? 1 : 2;
    meta.timeControlIdx   = timeControlIdx;
    meta.clockWhite       = clockWhite;
    meta.clockBlack       = clockBlack;
    meta.clockInitialSecs = clockInitialSecs;
    meta.moveNumber       = moveNumber;

    GameSaver::save(path, gameState, meta);
}

void GameWindow::loadGame() {
    std::string path = GameSaver::openFileDialog("load");
    if (path.empty()) return;

    // Stop AI
    if (ai) ai->abort = true;
    if (aiThread.joinable()) aiThread.join();
    aiThinking = false;
    { std::lock_guard<std::mutex> lk(aiMoveMutex); aiPendingMove = std::nullopt; }

    SaveMetadata meta;
    if (!GameSaver::load(path, gameState, meta)) return;

    // Restore UI state
    humanColor     = (meta.humanColorInt == 0) ? Color::WHITE : Color::BLACK;
    difficulty     = (meta.difficulty == 0) ? AIDifficulty::EASY :
                     (meta.difficulty == 1) ? AIDifficulty::MEDIUM : AIDifficulty::HARD;
    timeControlIdx  = meta.timeControlIdx;
    clockWhite      = meta.clockWhite;
    clockBlack      = meta.clockBlack;
    clockInitialSecs = meta.clockInitialSecs;
    moveNumber      = meta.moveNumber;

    boardFlipped = (humanColor == Color::BLACK);
    boardRenderer.setFlipped(boardFlipped);
    pieceRenderer.setFlipped(boardFlipped);

    // Rebuild captured-pieces lists from move history
    capturedByWhite.clear();
    capturedByBlack.clear();
    // Quick pass over move history to reconstruct captured lists
    {
        Board replayBoard;
        replayBoard.setupStartingPosition();
        for (const Move& m : gameState.getBoard().getMoveHistory()) {
            Color mover = replayBoard.getCurrentTurn();
            if (m.type == MoveType::EN_PASSANT) {
                if (mover == Color::WHITE) capturedByWhite.push_back(PieceType::PAWN);
                else                       capturedByBlack.push_back(PieceType::PAWN);
            } else if (m.type != MoveType::CASTLING_KINGSIDE &&
                       m.type != MoveType::CASTLING_QUEENSIDE) {
                Piece* v = replayBoard.getPiece(m.to);
                if (v && v->getColor() != mover) {
                    if (mover == Color::WHITE) capturedByWhite.push_back(v->getType());
                    else                       capturedByBlack.push_back(v->getType());
                }
            }
            replayBoard.makeMove(m);
        }
    }

    // Rebuild move history sidebar
    moveHistory.clear();
    {
        int mn = 1;
        bool isW = true;
        for (const Move& m : gameState.getBoard().getMoveHistory()) {
            moveHistory.addMove(m, mn, isW);
            if (!isW) mn++;
            isW = !isW;
        }
    }

    // Set last move
    const auto& hist = gameState.getBoard().getMoveHistory();
    lastMove = hist.empty() ? std::nullopt : std::optional<Move>(hist.back());

    isOnlineGame = false;
    ai = std::make_unique<AIPlayer>(
            (humanColor == Color::WHITE) ? Color::BLACK : Color::WHITE, difficulty);

    overlayState = OverlayState::NONE;
    clockRunning = (gameState.getStatus() == GameStatus::ONGOING);
    if (clockRunning) clockTick.restart();

    // Trigger AI if it's AI's turn
    if (!isHumanTurn()) triggerAI();
}

// ──────────────────────────────────────────────────────────────────────────────
// Move execution
// ──────────────────────────────────────────────────────────────────────────────

Move GameWindow::buildMove(const Position& from, const Position& to, PieceType promotionPiece) const {
    const Board& board = gameState.getBoard();
    Piece* piece = board.getPiece(from);
    if (!piece) return Move(from, to);

    if (piece->getType() == PieceType::KING) {
        int colDiff = to.col - from.col;
        if (colDiff ==  2) return Move(from, to, MoveType::CASTLING_KINGSIDE);
        if (colDiff == -2) return Move(from, to, MoveType::CASTLING_QUEENSIDE);
    }

    if (piece->getType() == PieceType::PAWN) {
        int promotionRank = (piece->getColor() == Color::WHITE) ? 7 : 0;
        if (to.row == promotionRank) {
            PieceType promo = (promotionPiece != PieceType::NONE) ? promotionPiece : PieceType::QUEEN;
            return Move(from, to, promo);
        }
        if (from.col != to.col && board.isSquareEmpty(to))
            return Move(from, to, MoveType::EN_PASSANT);
    }

    return Move(from, to);
}

void GameWindow::tryMove(const Position& from, const Position& to, bool animate) {
    if (gameState.getStatus() != GameStatus::ONGOING) return;
    Piece* piece = gameState.getBoard().getPiece(from);
    if (!piece) return;

    // Pawn promotion → show dialog
    if (piece->getType() == PieceType::PAWN) {
        int promotionRank = (piece->getColor() == Color::WHITE) ? 7 : 0;
        if (to.row == promotionRank) {
            if (!piece->canMoveTo(const_cast<Board*>(&gameState.getBoard()), from, to)) return;
            bool valid = false;
            for (const Move& m : validMoves) if (m.to == to) { valid = true; break; }
            if (!valid) return;
            promotionFrom  = from;
            promotionTo    = to;
            promotionState = PromotionState::WAITING;
            promotionAnimate = animate;
            return;
        }
    }

    executeMove(buildMove(from, to), animate);
}

void GameWindow::executeMove(const Move& move, bool animate) {
    bool wasWhite = (gameState.getCurrentTurn() == Color::WHITE);

    // Determine sound to play before the board mutates
    bool isCapture = false;
    bool isCastle  = (move.type == MoveType::CASTLING_KINGSIDE ||
                      move.type == MoveType::CASTLING_QUEENSIDE);
    if (!isCastle) {
        if (move.type == MoveType::EN_PASSANT) {
            isCapture = true;
        } else {
            Piece* victim = gameState.getBoard().getPiece(move.to);
            isCapture = (victim != nullptr);
        }
    }

    // Identify the moving piece for animation (before makeMove)
    Piece* movingPiece = gameState.getBoard().getPiece(move.from);

    trackCapture(move);                           // record before the board mutates
    if (!gameState.makeMove(move)) return;
    lastMove = move;

    std::cout << "Move: " << move.toAlgebraic() << "\n";
    moveHistory.addMove(move, moveNumber, wasWhite);
    if (!wasWhite) moveNumber++;

    // ── Send move to opponent in online mode ──────────────────────────────────
    bool isMoverUs = (wasWhite ? onlineColor == Color::WHITE : onlineColor == Color::BLACK);
    if (isOnlineGame && networkManager && isMoverUs) {
        networkManager->sendMove(move.toAlgebraic());
    }

    // ── Play sound ────────────────────────────────────────────────────────────
    GameStatus st = gameState.getStatus();
    if (st != GameStatus::ONGOING) {
        if (soundManager) soundManager->playGameOver();
    } else if (isCastle) {
        if (soundManager) soundManager->playCastle();
    } else if (isCapture) {
        if (soundManager) soundManager->playCapture();
    } else {
        if (soundManager) soundManager->playMove();
    }

    // ── Start move animation ──────────────────────────────────────────────────
    // movingPiece pointer is still valid; after makeMove the piece lives at move.to.
    if (animate) {
        moveAnim.active   = true;
        moveAnim.from     = move.from;
        moveAnim.to       = move.to;
        moveAnim.elapsed  = 0.0f;
        moveAnim.piece    = movingPiece;
        animClock.restart();
    } else {
        moveAnim.active = false;
    }

    if (st != GameStatus::ONGOING) {
        clockRunning = false;
        overlayState = OverlayState::GAME_OVER;
        if (st == GameStatus::WHITE_WINS)      std::cout << "White wins!\n";
        else if (st == GameStatus::BLACK_WINS) std::cout << "Black wins!\n";
        else                                    std::cout << "Draw!\n";
        return;
    }

    // Trigger AI if it's now the AI's turn (not online mode)
    if (!isOnlineGame && !isHumanTurn()) triggerAI();
}

void GameWindow::handlePromotionClick(int x, int y) {
    const int dlgW = 360, dlgH = 120;
    const int dlgX = (WINDOW_WIDTH  - dlgW) / 2;
    const int dlgY = (WINDOW_HEIGHT - dlgH) / 2;
    const int btnW = 80, btnH = 80, spacing = 10;
    const int startX = dlgX + (dlgW - 4 * btnW - 3 * spacing) / 2;
    const int btnY   = dlgY + 20;

    PieceType choices[4] = { PieceType::QUEEN, PieceType::ROOK, PieceType::BISHOP, PieceType::KNIGHT };
    for (int i = 0; i < 4; i++) {
        int bx = startX + i * (btnW + spacing);
        if (x >= bx && x < bx + btnW && y >= btnY && y < btnY + btnH) {
            Move move = buildMove(promotionFrom, promotionTo, choices[i]);
            bool anim = promotionAnimate;
            promotionState   = PromotionState::NONE;
            promotionAnimate = true;
            promotionFrom  = Position(-1, -1);
            promotionTo    = Position(-1, -1);
            pieceSelected  = false;
            validMoves.clear();
            selectedPiece  = Position(-1, -1);
            executeMove(move, anim);
            return;
        }
    }
    // Click outside → cancel
    promotionState = PromotionState::NONE;
    promotionFrom  = Position(-1, -1);
    promotionTo    = Position(-1, -1);
}

// ──────────────────────────────────────────────────────────────────────────────
// AI
// ──────────────────────────────────────────────────────────────────────────────

bool GameWindow::isHumanTurn() const {
    if (!ai) return true;  // two-player mode (shouldn't happen with color picker)
    return gameState.getCurrentTurn() == humanColor;
}

void GameWindow::triggerAI() {
    if (!ai) return;
    if (aiThinking) return;
    if (gameState.getStatus() != GameStatus::ONGOING) return;

    // Join any previously finished thread before spawning a new one.
    // NOTE: do NOT join here if called from pollAIResult — the caller
    // is responsible for joining first. We assert the thread is not
    // joinable to catch accidental misuse.
    if (aiThread.joinable()) aiThread.join();

    aiThinking = true;
    ai->abort  = false;

    // Snapshot the board for the AI thread
    Board boardSnapshot = gameState.getBoard();

    aiThread = std::thread([this, boardSnapshot]() mutable {
        std::optional<Move> best = ai->getBestMove(boardSnapshot);
        {
            std::lock_guard<std::mutex> lk(aiMoveMutex);
            aiPendingMove = best;
        }
        aiThinking = false;
    });
}

void GameWindow::pollAIResult() {
    // Only act once the AI thread has finished computing.
    if (aiThinking) return;

    // Drain the pending move under the lock.
    std::optional<Move> move;
    {
        std::lock_guard<std::mutex> lk(aiMoveMutex);
        if (!aiPendingMove.has_value()) return;
        move = *aiPendingMove;
        aiPendingMove = std::nullopt;
    }

    // The AI thread set aiThinking=false and then exited; join it now so
    // the thread object is clean before executeMove() calls triggerAI()
    // which would otherwise try to join a thread from inside itself.
    if (aiThread.joinable()) aiThread.join();

    executeMove(*move);
}

// ─────────────────────────────────────────────────────────────────────────────
// Network polling
// ─────────────────────────────────────────────────────────────────────────────

void GameWindow::pollNetwork() {
    if (!networkManager) return;
    // Poll even in lobby (waiting for START after HOST)
    if (!isOnlineGame && overlayState != OverlayState::ONLINE_LOBBY) return;

    auto msg = networkManager->pollMessage();
    if (!msg.has_value()) return;

    const std::string& line = *msg;

    if (line.substr(0, 5) == "MOVE ") {
        // Opponent's move arrived
        std::string uci = line.substr(5);
        // Parse uci into a Move using the current board state
        if (uci.size() < 4) return;
        Position from(uci.substr(0, 2));
        Position to  (uci.substr(2, 2));
        Move m;
        if (uci.size() >= 5) {
            PieceType promo = PieceType::QUEEN;
            switch (uci[4]) {
                case 'r': promo = PieceType::ROOK;   break;
                case 'b': promo = PieceType::BISHOP; break;
                case 'n': promo = PieceType::KNIGHT; break;
                default:  promo = PieceType::QUEEN;  break;
            }
            m = Move(from, to, promo);
        } else {
            Piece* p = gameState.getBoard().getPiece(from);
            if (p && p->getType() == PieceType::KING) {
                int cd = to.col - from.col;
                if (cd == 2)  m = Move(from, to, MoveType::CASTLING_KINGSIDE);
                else if (cd == -2) m = Move(from, to, MoveType::CASTLING_QUEENSIDE);
                else m = Move(from, to);
            } else if (p && p->getType() == PieceType::PAWN &&
                       from.col != to.col && gameState.getBoard().isSquareEmpty(to)) {
                m = Move(from, to, MoveType::EN_PASSANT);
            } else {
                m = Move(from, to);
            }
        }
        executeMove(m, /*animate=*/true);
    }
    else if (line == "RESIGN") {
        // Opponent resigned — we win
        Color winner = (onlineColor == Color::WHITE) ? Color::WHITE : Color::BLACK;
        gameState.setStatus(winner == Color::WHITE ? GameStatus::WHITE_WINS : GameStatus::BLACK_WINS);
        clockRunning = false;
        if (soundManager) soundManager->playGameOver();
        overlayState = OverlayState::GAME_OVER;
    }
    else if (line == "DISCONNECT") {
        gameState.setStatus(onlineColor == Color::WHITE ? GameStatus::WHITE_WINS : GameStatus::BLACK_WINS);
        clockRunning = false;
        if (soundManager) soundManager->playGameOver();
        overlayState = OverlayState::GAME_OVER;
        lobbyStatusMsg = "Opponent disconnected";
    }
    else if (line.substr(0, 6) == "START ") {
        // Arrives for the hosting player once opponent joins
        // (Joining player gets this in sendJoin() blocking call)
        std::string colorStr = line.substr(6);
        Color myColor = (colorStr == "w") ? Color::WHITE : Color::BLACK;
        startOnlineGame(myColor);
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Update
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::update() {
    // Advance move animation
    if (moveAnim.active) {
        moveAnim.elapsed = animClock.getElapsedTime().asSeconds();
        if (moveAnim.elapsed >= moveAnim.duration) {
            moveAnim.active = false;
        }
    }

    // ── Tick chess clock ─────────────────────────────────────────────────────
    if (clockRunning && gameState.getStatus() == GameStatus::ONGOING) {
        float dt = clockTick.restart().asSeconds();
        // Clamp to avoid huge jumps (e.g. after window focus restore)
        dt = std::min(dt, 1.0f);

        if (gameState.getCurrentTurn() == Color::WHITE) {
            clockWhite = std::max(0.0f, clockWhite - dt);
            if (clockWhite <= 0.0f && clockInitialSecs > 0) {
                // White ran out of time → Black wins
                clockRunning = false;
                if (soundManager) soundManager->playGameOver();
                overlayState = OverlayState::GAME_OVER;
                gameState.setStatus(GameStatus::BLACK_WINS);
            }
        } else {
            clockBlack = std::max(0.0f, clockBlack - dt);
            if (clockBlack <= 0.0f && clockInitialSecs > 0) {
                clockRunning = false;
                if (soundManager) soundManager->playGameOver();
                overlayState = OverlayState::GAME_OVER;
                gameState.setStatus(GameStatus::WHITE_WINS);
            }
        }
    } else {
        // Keep clockTick drained so dt doesn't accumulate while paused
        clockTick.restart();
    }

    pollAIResult();
    pollNetwork();
}

// ──────────────────────────────────────────────────────────────────────────────
// Rendering
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::render() {
    window.clear(sf::Color(30, 30, 30));

    boardRenderer.render(window);
    renderLabels();
    renderLastMoveHighlight();

    if (pieceSelected && selectedPiece.isValid())
        boardRenderer.renderHighlight(window, selectedPiece.row, selectedPiece.col);

    if (!validMoves.empty()) {
        std::vector<Position> mp;
        for (const Move& m : validMoves) mp.push_back(m.to);
        boardRenderer.renderValidMoves(window, mp);
    }

    // When a move animation is active, suppress the piece at the destination
    // so it doesn't appear at rest while we're drawing it sliding in.
    Position animHidePos = moveAnim.active ? moveAnim.to : Position(-1, -1);

    pieceRenderer.renderBoard(window, &gameState.getBoard(),
                               isDragging ? draggedPiecePos : animHidePos);

    if (isDragging && draggedPiecePos.isValid()) {
        sf::Vector2i mp = sf::Mouse::getPosition(window);
        Piece* dp = gameState.getBoard().getPiece(draggedPiecePos);
        if (dp) pieceRenderer.renderPiece(window, dp,
                    mp.x - SQUARE_SIZE / 2.0f, mp.y - SQUARE_SIZE / 2.0f);
    }

    renderMoveAnimation();

    renderTurnIndicator();
    renderSidebar();

    // Overlays (drawn on top)
    if (overlayState == OverlayState::GAME_OVER)    renderGameOverOverlay();
    if (overlayState == OverlayState::COLOR_PICKER) renderColorPickerOverlay();
    if (overlayState == OverlayState::ONLINE_LOBBY) renderOnlineLobbyOverlay();
    if (promotionState == PromotionState::WAITING)  renderPromotionDialog();

    window.display();
}

void GameWindow::renderTurnIndicator() {
    if (overlayState != OverlayState::NONE) return;
    sf::RectangleShape ind(sf::Vector2f(20, 20));
    ind.setPosition(sf::Vector2f(10, 10));
    if (gameState.getCurrentTurn() == Color::WHITE) {
        ind.setFillColor(sf::Color::White);
        ind.setOutlineColor(sf::Color::Black);
    } else {
        ind.setFillColor(sf::Color::Black);
        ind.setOutlineColor(sf::Color::White);
    }
    ind.setOutlineThickness(2);
    window.draw(ind);
}

void GameWindow::renderMoveAnimation() {
    if (!moveAnim.active || !moveAnim.piece) return;

    // Smooth-step interpolation (ease-in-out)
    float t = moveAnim.elapsed / moveAnim.duration;
    t = std::clamp(t, 0.0f, 1.0f);
    float smooth = t * t * (3.0f - 2.0f * t);  // smoothstep

    sf::Vector2f startPx = boardToScreen(moveAnim.from);
    sf::Vector2f endPx   = boardToScreen(moveAnim.to);

    float x = startPx.x + (endPx.x - startPx.x) * smooth;
    float y = startPx.y + (endPx.y - startPx.y) * smooth;

    pieceRenderer.renderPiece(window, moveAnim.piece, x, y);
}

void GameWindow::renderLastMoveHighlight() {
    if (!lastMove.has_value()) return;

    sf::RectangleShape sq(sf::Vector2f(SQUARE_SIZE, SQUARE_SIZE));
    sq.setFillColor(sf::Color(205, 170, 0, 120));

    auto drawSq = [&](const Position& pos) {
        if (!pos.isValid()) return;
        sq.setPosition(boardToScreen(pos));
        window.draw(sq);
    };

    drawSq(lastMove->from);
    drawSq(lastMove->to);
}

void GameWindow::renderLabels() {
    if (!uiFontLoaded) return;
    // File labels (a–h) along the bottom edge
    const char files[] = "abcdefgh";
    for (int col = 0; col < 8; col++) {
        int dCol = boardFlipped ? 7 - col : col;
        sf::Text lbl(uiFont, std::string(1, files[col]), 16);
        lbl.setFillColor(sf::Color(200, 200, 200));
        lbl.setPosition(sf::Vector2f(
            BOARD_OFFSET_X + dCol * SQUARE_SIZE + SQUARE_SIZE / 2.0f - 5,
            BOARD_OFFSET_Y + BOARD_SIZE + 6));
        window.draw(lbl);
    }
    // Rank labels (1–8) along the left edge
    for (int rank = 0; rank < 8; rank++) {
        int dRow = boardFlipped ? rank : 7 - rank;
        sf::Text lbl(uiFont, std::to_string(rank + 1), 16);
        lbl.setFillColor(sf::Color(200, 200, 200));
        lbl.setPosition(sf::Vector2f(
            BOARD_OFFSET_X - 22,
            BOARD_OFFSET_Y + dRow * SQUARE_SIZE + SQUARE_SIZE / 2.0f - 10));
        window.draw(lbl);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Clock rendering
// ─────────────────────────────────────────────────────────────────────────────

static std::string formatTime(float secs) {
    if (secs >= 1e8f) return "--:--";   // unlimited
    int s = static_cast<int>(secs);
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << (s / 60)
        << ':' << std::setw(2) << (s % 60);
    return oss.str();
}

void GameWindow::renderClocks() {
    if (!uiFontLoaded) return;
    if (overlayState != OverlayState::NONE) return;

    const float cw   = SIDEBAR_WIDTH - 8.0f;   // clock panel width
    const float ch   = 26.0f;                   // clock panel height
    const float cx   = SIDEBAR_X + 4.0f;
    const float topY = BOARD_OFFSET_Y + 98.0f;  // y for Black clock (top of board = opponent)
    const float botY = topY + ch + 3.0f;        // y for White clock

    // When board is flipped (human plays Black), human's clock is on top.
    // Always: top clock = Black, bottom clock = White (matches board orientation).
    Color topColor  = Color::BLACK;
    Color botColor  = Color::WHITE;
    float topSecs   = clockBlack;
    float botSecs   = clockWhite;

    Color activeTurn = gameState.getCurrentTurn();

    auto drawClock = [&](float y, Color side, float secsLeft) {
        bool isActive  = clockRunning && (activeTurn == side);
        bool isLow     = (clockInitialSecs > 0) && (secsLeft < 30.0f);
        bool isTimeout = (secsLeft <= 0.0f) && (clockInitialSecs > 0);

        // Panel background
        sf::Color bgCol = isActive
            ? sf::Color(60, 80, 60)
            : sf::Color(45, 45, 45);
        if (isLow)     bgCol = isActive ? sf::Color(100, 50, 30) : sf::Color(70, 40, 30);
        if (isTimeout) bgCol = sf::Color(100, 20, 20);

        sf::RectangleShape panel(sf::Vector2f(cw, ch));
        panel.setPosition(sf::Vector2f(cx, y));
        panel.setFillColor(bgCol);
        sf::Color borderCol = isActive ? sf::Color(120, 200, 120) : sf::Color(80, 80, 80);
        panel.setOutlineColor(borderCol);
        panel.setOutlineThickness(1.5f);
        window.draw(panel);

        // Side label
        std::string sideLabel = (side == Color::WHITE) ? "W" : "B";
        sf::Text lbl(uiFont, sideLabel, 13);
        lbl.setFillColor(side == Color::WHITE ? sf::Color(220, 220, 220) : sf::Color(140, 140, 140));
        lbl.setPosition(sf::Vector2f(cx + 5, y + 5));
        window.draw(lbl);

        // Time display
        sf::Color timeCol = isTimeout ? sf::Color(255, 80, 80)
                          : isLow     ? sf::Color(255, 160, 60)
                          : isActive  ? sf::Color(255, 255, 255)
                          :             sf::Color(180, 180, 180);
        sf::Text timeText(uiFont, formatTime(secsLeft), 15);
        timeText.setFillColor(timeCol);
        sf::FloatRect tb = timeText.getLocalBounds();
        timeText.setPosition(sf::Vector2f(
            cx + cw - tb.size.x - tb.position.x - 8,
            y + (ch - tb.size.y) / 2.0f - tb.position.y));
        window.draw(timeText);

        // Active-side dot indicator
        if (isActive) {
            sf::CircleShape dot(4.0f);
            dot.setFillColor(sf::Color(100, 230, 100));
            dot.setPosition(sf::Vector2f(cx + 20, y + ch / 2.0f - 4));
            window.draw(dot);
        }
    };

    drawClock(topY, topColor, topSecs);
    drawClock(botY, botColor, botSecs);
}

void GameWindow::renderSidebar() {
    // Background
    sf::RectangleShape bg(sf::Vector2f(SIDEBAR_WIDTH, WINDOW_HEIGHT - BOARD_OFFSET_Y - 10));
    bg.setPosition(sf::Vector2f(SIDEBAR_X, BOARD_OFFSET_Y));
    bg.setFillColor(sf::Color(40, 40, 40));
    bg.setOutlineColor(sf::Color(80, 80, 80));
    bg.setOutlineThickness(1.0f);
    window.draw(bg);

    if (!uiFontLoaded) { moveHistory.render(window); sidebarMenu.render(window); return; }

    // Title
    sf::Text title(uiFont, "CaptureKing", 18);
    title.setFillColor(sf::Color(220, 180, 60));
    title.setPosition(sf::Vector2f(SIDEBAR_X + 10, BOARD_OFFSET_Y + 8));
    window.draw(title);

    // Turn / thinking line
    std::string statusLine;
    if (gameState.getStatus() == GameStatus::ONGOING) {
        if (aiThinking) {
            statusLine = "AI thinking...";
        } else if (isHumanTurn()) {
            statusLine = (gameState.getCurrentTurn() == Color::WHITE)
                         ? "White to move" : "Black to move";
        } else {
            statusLine = "AI to move";
        }
    }
    sf::Text stLine(uiFont, statusLine, 14);
    stLine.setFillColor(aiThinking ? sf::Color(255, 200, 60) : sf::Color(180, 180, 180));
    stLine.setPosition(sf::Vector2f(SIDEBAR_X + 10, BOARD_OFFSET_Y + 32));
    window.draw(stLine);

    // Human side indicator
    if (ai) {
        std::string sideStr = "You: " + std::string(humanColor == Color::WHITE ? "White" : "Black");
        sf::Text side(uiFont, sideStr, 13);
        side.setFillColor(sf::Color(140, 200, 140));
        side.setPosition(sf::Vector2f(SIDEBAR_X + 10, BOARD_OFFSET_Y + 50));
        window.draw(side);
    }

    // ── Captured pieces ───────────────────────────────────────────────────────
    // Two rows: white's captures (black pieces taken) and black's captures (white pieces taken).
    // Display at a fixed y just above the move history panel.
    auto renderCapturedRow = [&](const std::vector<PieceType>& caps, Color capturingColor, float rowY) {
        // Row label
        std::string label = (capturingColor == Color::WHITE) ? "W+" : "B+";
        sf::Text lbl(uiFont, label, 12);
        lbl.setFillColor(capturingColor == Color::WHITE
                         ? sf::Color(220, 220, 220) : sf::Color(140, 140, 140));
        lbl.setPosition(sf::Vector2f(SIDEBAR_X + 6, rowY));
        window.draw(lbl);

        // Sort pieces by value descending so queens/rooks come first
        auto sortedCaps = caps;
        auto pieceOrder = [](PieceType a, PieceType b) {
            auto rank = [](PieceType t) {
                switch (t) {
                    case PieceType::QUEEN:  return 0;
                    case PieceType::ROOK:   return 1;
                    case PieceType::BISHOP: return 2;
                    case PieceType::KNIGHT: return 3;
                    case PieceType::PAWN:   return 4;
                    case PieceType::KING:   return 5;
                    default: return 6;
                }
            };
            return rank(a) < rank(b);
        };
        std::sort(sortedCaps.begin(), sortedCaps.end(), pieceOrder);

        float px = SIDEBAR_X + 28;
        const float charW = 13.0f;
        const int maxShow = static_cast<int>((SIDEBAR_WIDTH - 32) / charW);

        for (int i = 0; i < static_cast<int>(sortedCaps.size()) && i < maxShow; i++) {
            sf::Text sym(uiFont, capturedPieceSymbol(sortedCaps[i]), 12);
            sym.setFillColor(capturingColor == Color::WHITE
                             ? sf::Color(255, 220, 100) : sf::Color(180, 220, 255));
            sym.setPosition(sf::Vector2f(px + i * charW, rowY));
            window.draw(sym);
        }
        if (static_cast<int>(sortedCaps.size()) > maxShow) {
            sf::Text more(uiFont, "+" + std::to_string(sortedCaps.size() - maxShow), 11);
            more.setFillColor(sf::Color(160, 160, 160));
            more.setPosition(sf::Vector2f(px + maxShow * charW, rowY));
            window.draw(more);
        }
    };

    if (!capturedByWhite.empty() || !capturedByBlack.empty()) {
        renderCapturedRow(capturedByWhite, Color::WHITE, BOARD_OFFSET_Y + 66);
        renderCapturedRow(capturedByBlack, Color::BLACK, BOARD_OFFSET_Y + 82);
    }

    // Clocks
    renderClocks();

    // Move history
    moveHistory.render(window);

    // ── Difficulty selector ───────────────────────────────────────────────────
    const int bw = 60, bh = 26, gap = 6;
    const int startX = SIDEBAR_X + 10;
    const int startY = BOARD_OFFSET_Y + 415;

    sf::Text diffLabel(uiFont, "Difficulty:", 13);
    diffLabel.setFillColor(sf::Color(160, 160, 160));
    diffLabel.setPosition(sf::Vector2f(startX, startY - 18));
    window.draw(diffLabel);

    const char* diffNames[3] = { "Easy", "Med", "Hard" };
    AIDifficulty diffs[3]    = { AIDifficulty::EASY, AIDifficulty::MEDIUM, AIDifficulty::HARD };

    for (int i = 0; i < 3; i++) {
        int bx = startX + i * (bw + gap);
        bool selected = (difficulty == diffs[i]);

        sf::RectangleShape btn(sf::Vector2f(bw, bh));
        btn.setPosition(sf::Vector2f(bx, startY));
        btn.setFillColor(selected ? sf::Color(70, 120, 70) : sf::Color(60, 60, 60));
        btn.setOutlineColor(selected ? sf::Color(120, 200, 120) : sf::Color(100, 100, 100));
        btn.setOutlineThickness(1.5f);
        window.draw(btn);

        sf::Text t(uiFont, diffNames[i], 13);
        t.setFillColor(sf::Color::White);
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition(sf::Vector2f(
            bx + (bw - tb.size.x) / 2.0f - tb.position.x,
            startY + (bh - tb.size.y) / 2.0f - tb.position.y));
        window.draw(t);
    }

    // ── Save / Load buttons ───────────────────────────────────────────────────
    {
        const int sbBtnW = 95, sbBtnH = 28;
        const int saveX  = SIDEBAR_X + 10;
        const int loadX  = saveX + sbBtnW + 6;
        const int slY    = BOARD_OFFSET_Y + 460;

        auto drawSLBtn = [&](int bx, int by, const std::string& label) {
            sf::RectangleShape btn(sf::Vector2f(sbBtnW, sbBtnH));
            btn.setPosition(sf::Vector2f(bx, by));
            btn.setFillColor(sf::Color(55, 65, 80));
            btn.setOutlineColor(sf::Color(100, 130, 160));
            btn.setOutlineThickness(1.5f);
            window.draw(btn);
            sf::Text t(uiFont, label, 13);
            t.setFillColor(sf::Color(200, 220, 240));
            sf::FloatRect tb = t.getLocalBounds();
            t.setPosition(sf::Vector2f(
                bx + (sbBtnW - tb.size.x) / 2.0f - tb.position.x,
                by + (sbBtnH - tb.size.y) / 2.0f - tb.position.y));
            window.draw(t);
        };

        if (uiFontLoaded) {
            drawSLBtn(saveX, slY, "Save");
            drawSLBtn(loadX, slY, "Load");
        }
    }

    // Menu buttons (New Game / Quit)
    sidebarMenu.render(window);
}

void GameWindow::renderColorPickerOverlay() {
    // Dim
    sf::RectangleShape dim(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    dim.setFillColor(sf::Color(0, 0, 0, 200));
    window.draw(dim);

    if (!uiFontLoaded) return;

    int cx = WINDOW_WIDTH  / 2;
    int cy = WINDOW_HEIGHT / 2;

    // ── Title ─────────────────────────────────────────────────────────────────
    sf::Text t1(uiFont, "CaptureKing Chess", 36);
    t1.setFillColor(sf::Color(220, 180, 60));
    t1.setOutlineColor(sf::Color::Black);
    t1.setOutlineThickness(2);
    sf::FloatRect b1 = t1.getLocalBounds();
    t1.setPosition(sf::Vector2f(cx - b1.size.x / 2.0f - b1.position.x, cy - 140));
    window.draw(t1);

    sf::Text t2(uiFont, "Choose your side", 20);
    t2.setFillColor(sf::Color(200, 200, 200));
    sf::FloatRect b2 = t2.getLocalBounds();
    t2.setPosition(sf::Vector2f(cx - b2.size.x / 2.0f - b2.position.x, cy - 95));
    window.draw(t2);

    // ── Color buttons ─────────────────────────────────────────────────────────
    int colorY = cy - 60;
    int whiteX = cx - CP_BTN_W - CP_GAP / 2;
    int blackX = cx + CP_GAP / 2;

    auto drawColorBtn = [&](int bx, int by, const std::string& label, bool isWhite) {
        sf::RectangleShape btn(sf::Vector2f(CP_BTN_W, CP_BTN_H));
        btn.setPosition(sf::Vector2f(bx, by));
        btn.setFillColor(isWhite ? sf::Color(230, 230, 230) : sf::Color(40, 40, 40));
        btn.setOutlineColor(isWhite ? sf::Color::Black : sf::Color(200, 200, 200));
        btn.setOutlineThickness(2);
        window.draw(btn);

        sf::Text t(uiFont, label, 20);
        t.setFillColor(isWhite ? sf::Color::Black : sf::Color::White);
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition(sf::Vector2f(
            bx + (CP_BTN_W - tb.size.x) / 2.0f - tb.position.x,
            by + (CP_BTN_H - tb.size.y) / 2.0f - tb.position.y));
        window.draw(t);
    };

    drawColorBtn(whiteX, colorY, "Play as White", true);
    drawColorBtn(blackX, colorY, "Play as Black", false);

    // ── Online button ─────────────────────────────────────────────────────────
    {
        const int onlineW = 160, onlineH = 40;
        int onlineX = cx - onlineW / 2;
        int onlineY = colorY + CP_BTN_H + 10;
        sf::RectangleShape btn(sf::Vector2f(onlineW, onlineH));
        btn.setPosition(sf::Vector2f(onlineX, onlineY));
        btn.setFillColor(sf::Color(40, 80, 120));
        btn.setOutlineColor(sf::Color(80, 160, 220));
        btn.setOutlineThickness(2);
        window.draw(btn);
        sf::Text ot(uiFont, "Play Online", 18);
        ot.setFillColor(sf::Color(180, 220, 255));
        sf::FloatRect otb = ot.getLocalBounds();
        ot.setPosition(sf::Vector2f(
            onlineX + (onlineW - otb.size.x) / 2.0f - otb.position.x,
            onlineY + (onlineH - otb.size.y) / 2.0f - otb.position.y));
        window.draw(ot);
    }

    // ── Difficulty buttons ────────────────────────────────────────────────────
    int totalDiffW = 3 * CP_DIFF_W + 2 * 10;
    int diffStartX = cx - totalDiffW / 2;
    int diffY = colorY + CP_BTN_H + 70;
    sf::Text dl(uiFont, "Difficulty:", 16);
    dl.setFillColor(sf::Color(180, 180, 180));
    sf::FloatRect dlb = dl.getLocalBounds();
    dl.setPosition(sf::Vector2f(cx - dlb.size.x / 2.0f - dlb.position.x, diffY - 24));
    window.draw(dl);

    const char* diffNames[3] = { "Easy", "Medium", "Hard" };
    AIDifficulty diffs[3]    = { AIDifficulty::EASY, AIDifficulty::MEDIUM, AIDifficulty::HARD };

    for (int i = 0; i < 3; i++) {
        int bx = diffStartX + i * (CP_DIFF_W + 10);
        bool sel = (difficulty == diffs[i]);

        sf::RectangleShape btn(sf::Vector2f(CP_DIFF_W, CP_DIFF_H));
        btn.setPosition(sf::Vector2f(bx, diffY));
        btn.setFillColor(sel ? sf::Color(70, 120, 70) : sf::Color(60, 60, 80));
        btn.setOutlineColor(sel ? sf::Color(120, 200, 120) : sf::Color(120, 120, 160));
        btn.setOutlineThickness(2);
        window.draw(btn);

        sf::Text dt(uiFont, diffNames[i], 16);
        dt.setFillColor(sf::Color::White);
        sf::FloatRect dtb = dt.getLocalBounds();
        dt.setPosition(sf::Vector2f(
            bx + (CP_DIFF_W - dtb.size.x) / 2.0f - dtb.position.x,
            diffY + (CP_DIFF_H - dtb.size.y) / 2.0f - dtb.position.y));
        window.draw(dt);
    }

    // ── Time-control buttons ──────────────────────────────────────────────────
    const int TC_W = 80, TC_H = 34, TC_GAP = 8;
    int totalTCW   = NUM_TIME_CONTROLS * TC_W + (NUM_TIME_CONTROLS - 1) * TC_GAP;
    int tcStartX   = cx - totalTCW / 2;
    int tcY        = diffY + CP_DIFF_H + 30;

    sf::Text tcLabel(uiFont, "Time control:", 16);
    tcLabel.setFillColor(sf::Color(180, 180, 180));
    sf::FloatRect tlb = tcLabel.getLocalBounds();
    tcLabel.setPosition(sf::Vector2f(cx - tlb.size.x / 2.0f - tlb.position.x, tcY - 24));
    window.draw(tcLabel);

    for (int i = 0; i < NUM_TIME_CONTROLS; i++) {
        int bx  = tcStartX + i * (TC_W + TC_GAP);
        bool sel = (timeControlIdx == i);

        sf::RectangleShape btn(sf::Vector2f(TC_W, TC_H));
        btn.setPosition(sf::Vector2f(bx, tcY));
        btn.setFillColor(sel ? sf::Color(70, 100, 140) : sf::Color(60, 60, 80));
        btn.setOutlineColor(sel ? sf::Color(120, 160, 220) : sf::Color(120, 120, 160));
        btn.setOutlineThickness(2);
        window.draw(btn);

        sf::Text tt(uiFont, TIME_CTRL_LABELS[i], 15);
        tt.setFillColor(sf::Color::White);
        sf::FloatRect ttb = tt.getLocalBounds();
        tt.setPosition(sf::Vector2f(
            bx + (TC_W - ttb.size.x) / 2.0f - ttb.position.x,
            tcY + (TC_H - ttb.size.y) / 2.0f - ttb.position.y));
        window.draw(tt);
    }
}

void GameWindow::renderGameOverOverlay() {
    sf::RectangleShape dim(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    window.draw(dim);
    if (!uiFontLoaded) return;

    GameStatus st = gameState.getStatus();
    std::string resultText =
        (st == GameStatus::WHITE_WINS) ? "White wins!" :
        (st == GameStatus::BLACK_WINS) ? "Black wins!" : "Draw!";

    sf::Text result(uiFont, resultText, 48);
    result.setFillColor(sf::Color::White);
    result.setOutlineColor(sf::Color::Black);
    result.setOutlineThickness(3);
    sf::FloatRect rb = result.getLocalBounds();
    result.setPosition(sf::Vector2f(
        (WINDOW_WIDTH  - rb.size.x) / 2.0f - rb.position.x,
        (WINDOW_HEIGHT - rb.size.y) / 2.0f - rb.position.y - 60));
    window.draw(result);

    std::string subMsg;
    if (st == GameStatus::DRAW) {
        subMsg = "50-move rule or threefold repetition";
    } else if (clockInitialSecs > 0 &&
               ((st == GameStatus::WHITE_WINS && clockBlack <= 0.0f) ||
                (st == GameStatus::BLACK_WINS && clockWhite <= 0.0f))) {
        subMsg = "Out of time";
    } else {
        subMsg = "King captured";
    }
    sf::Text sub(uiFont, subMsg, 22);
    sub.setFillColor(sf::Color(200, 200, 200));
    sf::FloatRect sb = sub.getLocalBounds();
    sub.setPosition(sf::Vector2f(
        (WINDOW_WIDTH  - sb.size.x) / 2.0f - sb.position.x,
        (WINDOW_HEIGHT - sb.size.y) / 2.0f - sb.position.y));
    window.draw(sub);

    const float btnW = 160, btnH = 44, gap = 20;
    const float totalW = btnW * 2 + gap;
    const float btnY  = WINDOW_HEIGHT / 2.0f + 60;
    const float btn1X = (WINDOW_WIDTH - totalW) / 2.0f;
    const float btn2X = btn1X + btnW + gap;

    auto drawBtn = [&](float bx, float by, const std::string& label) {
        sf::RectangleShape btn(sf::Vector2f(btnW, btnH));
        btn.setPosition(sf::Vector2f(bx, by));
        btn.setFillColor(sf::Color(70, 70, 120));
        btn.setOutlineColor(sf::Color(140, 140, 200));
        btn.setOutlineThickness(2);
        window.draw(btn);
        sf::Text t(uiFont, label, 18);
        t.setFillColor(sf::Color::White);
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition(sf::Vector2f(
            bx + (btnW - tb.size.x) / 2.0f - tb.position.x,
            by + (btnH - tb.size.y) / 2.0f - tb.position.y));
        window.draw(t);
    };
    drawBtn(btn1X, btnY, "New Game");
    drawBtn(btn2X, btnY, "Quit");
}

void GameWindow::renderPromotionDialog() {
    const int dlgW = 360, dlgH = 120;
    const int dlgX = (WINDOW_WIDTH  - dlgW) / 2;
    const int dlgY = (WINDOW_HEIGHT - dlgH) / 2;
    const int btnW = 80, btnH = 80, spacing = 10;
    const int startX = dlgX + (dlgW - 4 * btnW - 3 * spacing) / 2;
    const int btnY   = dlgY + 20;

    sf::RectangleShape dim(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    dim.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(dim);

    sf::RectangleShape box(sf::Vector2f(dlgW, dlgH));
    box.setPosition(sf::Vector2f(dlgX, dlgY));
    box.setFillColor(sf::Color(50, 50, 60));
    box.setOutlineColor(sf::Color(180, 180, 180));
    box.setOutlineThickness(2);
    window.draw(box);

    if (uiFontLoaded) {
        sf::Text t(uiFont, "Promote pawn to:", 16);
        t.setFillColor(sf::Color::White);
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition(sf::Vector2f(dlgX + (dlgW - tb.size.x) / 2.0f - tb.position.x, dlgY + 4));
        window.draw(t);
    }

    const char* labels[4] = { "Q", "R", "B", "N" };
    Piece* pawn = gameState.getBoard().getPiece(promotionFrom);
    Color color = pawn ? pawn->getColor() : Color::WHITE;

    for (int i = 0; i < 4; i++) {
        int bx = startX + i * (btnW + spacing);
        sf::RectangleShape btn(sf::Vector2f(btnW, btnH));
        btn.setPosition(sf::Vector2f(bx, btnY));
        btn.setFillColor(sf::Color(80, 80, 100));
        btn.setOutlineColor(sf::Color(160, 160, 200));
        btn.setOutlineThickness(2);
        window.draw(btn);

        if (uiFontLoaded) {
            sf::Text lbl(uiFont, labels[i], 36);
            lbl.setFillColor(color == Color::WHITE ? sf::Color::White : sf::Color(30, 30, 30));
            lbl.setOutlineColor(color == Color::WHITE ? sf::Color::Black : sf::Color::White);
            lbl.setOutlineThickness(2);
            sf::FloatRect lb = lbl.getLocalBounds();
            lbl.setPosition(sf::Vector2f(
                bx + (btnW - lb.size.x) / 2.0f - lb.position.x,
                btnY + (btnH - lb.size.y) / 2.0f - lb.position.y));
            window.draw(lbl);
        }
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Coordinate helpers
// ──────────────────────────────────────────────────────────────────────────────

Position GameWindow::screenToBoard(int x, int y) const {
    int dCol = (x - BOARD_OFFSET_X) / SQUARE_SIZE;
    int dRow = (y - BOARD_OFFSET_Y) / SQUARE_SIZE;
    // dRow/dCol are display indices (0 = top of screen).
    // Convert to logical indices depending on orientation.
    int row = boardFlipped ? dRow       : 7 - dRow;
    int col = boardFlipped ? 7 - dCol   : dCol;
    return Position(row, col);
}

sf::Vector2f GameWindow::boardToScreen(const Position& pos) const {
    int dRow = boardFlipped ? pos.row       : 7 - pos.row;
    int dCol = boardFlipped ? 7 - pos.col   : pos.col;
    return sf::Vector2f(BOARD_OFFSET_X + dCol * SQUARE_SIZE,
                        BOARD_OFFSET_Y + dRow * SQUARE_SIZE);
}

bool GameWindow::isValidBoardPosition(int x, int y) const {
    return x >= BOARD_OFFSET_X && x < BOARD_OFFSET_X + BOARD_SIZE &&
           y >= BOARD_OFFSET_Y && y < BOARD_OFFSET_Y + BOARD_SIZE;
}

// ──────────────────────────────────────────────────────────────────────────────
// Capture tracking
// ──────────────────────────────────────────────────────────────────────────────

void GameWindow::trackCapture(const Move& move) {
    const Board& board = gameState.getBoard();
    Color mover = board.getCurrentTurn();  // side making the move

    if (move.type == MoveType::EN_PASSANT) {
        // Always captures a pawn
        if (mover == Color::WHITE) capturedByWhite.push_back(PieceType::PAWN);
        else                       capturedByBlack.push_back(PieceType::PAWN);
        return;
    }

    Piece* victim = board.getPiece(move.to);
    if (victim && victim->getColor() != mover) {
        if (mover == Color::WHITE) capturedByWhite.push_back(victim->getType());
        else                       capturedByBlack.push_back(victim->getType());
    }
}

std::string GameWindow::capturedPieceSymbol(PieceType t) const {
    // Using standard algebraic letters; PieceRenderer uses Unicode but those
    // require multi-byte strings — plain ASCII letters are cleaner here.
    switch (t) {
        case PieceType::PAWN:   return "P";
        case PieceType::ROOK:   return "R";
        case PieceType::KNIGHT: return "N";
        case PieceType::BISHOP: return "B";
        case PieceType::QUEEN:  return "Q";
        case PieceType::KING:   return "K";
        default: return "?";
    }
}

// ──────────────────────────────────────────────────────────────────────────────
// Online Lobby Overlay
// ──────────────────────────────────────────────────────────────────────────────

// Layout (centred on screen):
//   Title "Online Multiplayer"
//   Server IP text field
//   [Host Game]  [Join Game] buttons
//   Room code text field (for Join) or display (after Host)
//   Status message
//   [Back] button

void GameWindow::renderOnlineLobbyOverlay() {
    // Dim background
    sf::RectangleShape dim(sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    dim.setFillColor(sf::Color(0, 0, 0, 210));
    window.draw(dim);
    if (!uiFontLoaded) return;

    int cx = WINDOW_WIDTH  / 2;
    int cy = WINDOW_HEIGHT / 2;

    // Title
    sf::Text title(uiFont, "Online Multiplayer", 32);
    title.setFillColor(sf::Color(100, 200, 255));
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(2);
    sf::FloatRect tb = title.getLocalBounds();
    title.setPosition(sf::Vector2f(cx - tb.size.x / 2.0f - tb.position.x, cy - 170));
    window.draw(title);

    // ── Server IP field ───────────────────────────────────────────────────────
    const int fieldW = 280, fieldH = 34;
    int fieldX = cx - fieldW / 2;
    int ipY    = cy - 110;

    sf::Text ipLabel(uiFont, "Server IP:", 14);
    ipLabel.setFillColor(sf::Color(160, 160, 160));
    ipLabel.setPosition(sf::Vector2f(fieldX, ipY - 20));
    window.draw(ipLabel);

    sf::RectangleShape ipField(sf::Vector2f(fieldW, fieldH));
    ipField.setPosition(sf::Vector2f(fieldX, ipY));
    ipField.setFillColor(sf::Color(30, 35, 45));
    ipField.setOutlineColor(lobbyIpFocused ? sf::Color(80, 160, 255) : sf::Color(80, 80, 100));
    ipField.setOutlineThickness(2);
    window.draw(ipField);

    sf::Text ipText(uiFont, lobbyServerIp + (lobbyIpFocused ? "|" : ""), 15);
    ipText.setFillColor(sf::Color::White);
    ipText.setPosition(sf::Vector2f(fieldX + 8, ipY + (fieldH - 18) / 2.0f));
    window.draw(ipText);

    // ── Host / Join buttons ───────────────────────────────────────────────────
    const int actionBtnW = 130, actionBtnH = 40, actionGap = 20;
    int hostX  = cx - actionBtnW - actionGap / 2;
    int joinX  = cx + actionGap / 2;
    int actionY = ipY + fieldH + 18;

    auto drawActionBtn = [&](int bx, int by, const std::string& label, sf::Color col) {
        sf::RectangleShape btn(sf::Vector2f(actionBtnW, actionBtnH));
        btn.setPosition(sf::Vector2f(bx, by));
        btn.setFillColor(col);
        btn.setOutlineColor(sf::Color(160, 200, 240));
        btn.setOutlineThickness(2);
        window.draw(btn);
        sf::Text t(uiFont, label, 16);
        t.setFillColor(sf::Color::White);
        sf::FloatRect ftb = t.getLocalBounds();
        t.setPosition(sf::Vector2f(
            bx + (actionBtnW - ftb.size.x) / 2.0f - ftb.position.x,
            by + (actionBtnH - ftb.size.y) / 2.0f - ftb.position.y));
        window.draw(t);
    };

    drawActionBtn(hostX, actionY, "Host Game",  sf::Color(40, 90, 50));
    drawActionBtn(joinX, actionY, "Join Game",  sf::Color(50, 60, 100));

    // ── Room code field ───────────────────────────────────────────────────────
    int codeY = actionY + actionBtnH + 18;

    sf::Text codeLabel(uiFont, "Room Code:", 14);
    codeLabel.setFillColor(sf::Color(160, 160, 160));
    codeLabel.setPosition(sf::Vector2f(fieldX, codeY - 20));
    window.draw(codeLabel);

    sf::RectangleShape codeField(sf::Vector2f(fieldW, fieldH));
    codeField.setPosition(sf::Vector2f(fieldX, codeY));
    codeField.setFillColor(sf::Color(30, 35, 45));
    codeField.setOutlineColor(lobbyCodeFocused ? sf::Color(80, 160, 255) : sf::Color(80, 80, 100));
    codeField.setOutlineThickness(2);
    window.draw(codeField);

    sf::Text codeText(uiFont, lobbyRoomCode + (lobbyCodeFocused ? "|" : ""), 18);
    codeText.setFillColor(sf::Color(220, 220, 100));
    codeText.setPosition(sf::Vector2f(fieldX + 8, codeY + (fieldH - 20) / 2.0f));
    window.draw(codeText);

    // ── Status message ────────────────────────────────────────────────────────
    if (!lobbyStatusMsg.empty()) {
        sf::Text status(uiFont, lobbyStatusMsg, 15);
        status.setFillColor(sf::Color(200, 200, 100));
        sf::FloatRect stb = status.getLocalBounds();
        status.setPosition(sf::Vector2f(cx - stb.size.x / 2.0f - stb.position.x,
                                        codeY + fieldH + 12));
        window.draw(status);
    }

    // ── Back button ───────────────────────────────────────────────────────────
    const int backW = 100, backH = 34;
    int backX = cx - backW / 2;
    int backY = codeY + fieldH + 50;

    sf::RectangleShape backBtn(sf::Vector2f(backW, backH));
    backBtn.setPosition(sf::Vector2f(backX, backY));
    backBtn.setFillColor(sf::Color(70, 40, 40));
    backBtn.setOutlineColor(sf::Color(160, 80, 80));
    backBtn.setOutlineThickness(2);
    window.draw(backBtn);

    sf::Text backTxt(uiFont, "Back", 16);
    backTxt.setFillColor(sf::Color::White);
    sf::FloatRect btb = backTxt.getLocalBounds();
    backTxt.setPosition(sf::Vector2f(
        backX + (backW - btb.size.x) / 2.0f - btb.position.x,
        backY + (backH - btb.size.y) / 2.0f - btb.position.y));
    window.draw(backTxt);
}

void GameWindow::handleOnlineLobbyClick(int x, int y) {
    int cx = WINDOW_WIDTH  / 2;
    int cy = WINDOW_HEIGHT / 2;

    const int fieldW = 280, fieldH = 34;
    int fieldX = cx - fieldW / 2;
    int ipY    = cy - 110;

    const int actionBtnW = 130, actionBtnH = 40, actionGap = 20;
    int hostX   = cx - actionBtnW - actionGap / 2;
    int joinX   = cx + actionGap / 2;
    int actionY = ipY + fieldH + 18;

    int codeY = actionY + actionBtnH + 18;

    const int backW = 100, backH = 34;
    int backX = cx - backW / 2;
    int backY = codeY + fieldH + 50;

    // Focus IP field
    if (x >= fieldX && x < fieldX + fieldW && y >= ipY && y < ipY + fieldH) {
        lobbyIpFocused   = true;
        lobbyCodeFocused = false;
        return;
    }
    // Focus code field
    if (x >= fieldX && x < fieldX + fieldW && y >= codeY && y < codeY + fieldH) {
        lobbyCodeFocused = true;
        lobbyIpFocused   = false;
        return;
    }
    // Unfocus both for any other click area
    lobbyIpFocused = lobbyCodeFocused = false;

    // Back button
    if (x >= backX && x < backX + backW && y >= backY && y < backY + backH) {
        overlayState = OverlayState::COLOR_PICKER;
        if (networkManager) { networkManager->disconnect(); networkManager.reset(); }
        return;
    }

    // Host Game
    if (x >= hostX && x < hostX + actionBtnW && y >= actionY && y < actionY + actionBtnH) {
        lobbyStatusMsg = "Connecting...";
        networkManager = std::make_unique<NetworkManager>();
        if (!networkManager->connect(lobbyServerIp)) {
            lobbyStatusMsg = "Connection failed";
            networkManager.reset();
            return;
        }
        std::string code = networkManager->sendHost();
        if (code.empty()) {
            lobbyStatusMsg = "Server error";
            networkManager.reset();
            return;
        }
        lobbyRoomCode  = code;
        lobbyStatusMsg = "Waiting for opponent...";
        // The START message will arrive via pollNetwork(), handled there
        return;
    }

    // Join Game
    if (x >= joinX && x < joinX + actionBtnW && y >= actionY && y < actionY + actionBtnH) {
        if (lobbyRoomCode.empty()) {
            lobbyStatusMsg = "Enter a room code first";
            return;
        }
        lobbyStatusMsg = "Connecting...";
        networkManager = std::make_unique<NetworkManager>();
        if (!networkManager->connect(lobbyServerIp)) {
            lobbyStatusMsg = "Connection failed";
            networkManager.reset();
            return;
        }
        std::string color;
        if (!networkManager->sendJoin(lobbyRoomCode, color)) {
            lobbyStatusMsg = "Join failed";
            networkManager.reset();
            return;
        }
        Color myColor = (color == "w") ? Color::WHITE : Color::BLACK;
        startOnlineGame(myColor);
        return;
    }
}

