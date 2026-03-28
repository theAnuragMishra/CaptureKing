#include "MoveHistory.h"

MoveHistory::MoveHistory(float x, float y, float w, float h)
    : fontLoaded(false), scrollOffset(0), maxVisibleMoves(0),
      posX(x), posY(y), width(w), height(h), lineHeight(18.0f) {
    maxVisibleMoves = static_cast<int>((height - 28) / lineHeight);
    
    background.setSize(sf::Vector2f(width, height));
    background.setPosition(sf::Vector2f(posX, posY));
    background.setFillColor(sf::Color(40, 40, 40, 230));
    background.setOutlineColor(sf::Color(100, 100, 100));
    background.setOutlineThickness(2.0f);
}

bool MoveHistory::loadFont(const std::string& fontPath) {
    if (font.openFromFile(fontPath)) {
        fontLoaded = true;
        return true;
    }
    fontLoaded = false;
    return false;
}

void MoveHistory::addMove(const Move& move, int moveNumber, bool isWhite) {
    std::string moveStr;
    
    if (isWhite) {
        moveStr = std::to_string(moveNumber) + ". " + move.toAlgebraic();
    } else {
        // Append to the last entry if it was white's move
        if (!moveStrings.empty() && moveStrings.back().find("...") == std::string::npos) {
            moveStrings.back() += "  " + move.toAlgebraic();
            return;
        }
        moveStr = std::to_string(moveNumber) + "... " + move.toAlgebraic();
    }
    
    moveStrings.push_back(moveStr);
    
    // Auto-scroll to show latest move
    if (moveStrings.size() > static_cast<size_t>(maxVisibleMoves)) {
        scrollOffset = moveStrings.size() - maxVisibleMoves;
    }
}

void MoveHistory::clear() {
    moveStrings.clear();
    scrollOffset = 0;
}

void MoveHistory::scrollUp() {
    if (scrollOffset > 0) {
        scrollOffset--;
    }
}

void MoveHistory::scrollDown() {
    if (scrollOffset < static_cast<int>(moveStrings.size()) - maxVisibleMoves) {
        scrollOffset++;
    }
}

void MoveHistory::render(sf::RenderWindow& window) {
    // Draw background
    window.draw(background);
    
    if (!fontLoaded) {
        sf::RectangleShape placeholder(sf::Vector2f(width - 20, 20));
        placeholder.setPosition(sf::Vector2f(posX + 10, posY + 10));
        placeholder.setFillColor(sf::Color(60, 60, 60));
        window.draw(placeholder);
        return;
    }
    
    // Draw title (always visible, outside the scroll clip)
    sf::Text title(font, "Move History", 14);
    title.setFillColor(sf::Color(180, 180, 180));
    title.setPosition(sf::Vector2f(posX + 8, posY + 5));
    window.draw(title);

    // ── Scroll arrows (outside clip region so they're always visible) ─────────
    bool canScrollUp   = scrollOffset > 0;
    bool canScrollDown = scrollOffset < static_cast<int>(moveStrings.size()) - maxVisibleMoves;

    if (canScrollUp) {
        sf::Text upArrow(font, "^", 13);
        upArrow.setFillColor(sf::Color::Yellow);
        upArrow.setPosition(sf::Vector2f(posX + width - 18, posY + 4));
        window.draw(upArrow);
    }
    if (canScrollDown) {
        sf::Text downArrow(font, "v", 13);
        downArrow.setFillColor(sf::Color::Yellow);
        downArrow.setPosition(sf::Vector2f(posX + width - 18, posY + height - 18));
        window.draw(downArrow);
    }

    // ── Clip the move list to the panel interior using a viewport ────────────
    // Save current view, install a pixel-perfect scissor view, draw moves, restore.
    const sf::View savedView = window.getView();
    const sf::Vector2u winSize = window.getSize();

    const float clipX  = posX + 2;
    const float clipY  = posY + 24;          // below title
    const float clipW  = width - 4;
    const float clipH  = height - 28;        // leave room for title + bottom border

    // sf::View viewport is in [0,1] normalised coords
    sf::View clipView(sf::FloatRect(
        sf::Vector2f(clipX, clipY),
        sf::Vector2f(clipW, clipH)));
    clipView.setViewport(sf::FloatRect(
        sf::Vector2f(clipX  / winSize.x, clipY  / winSize.y),
        sf::Vector2f(clipW  / winSize.x, clipH  / winSize.y)));
    window.setView(clipView);

    // Draw moves inside the clipped region
    float startY = clipY;
    for (int i = 0; i < maxVisibleMoves; ++i) {
        size_t idx = static_cast<size_t>(scrollOffset + i);
        if (idx >= moveStrings.size()) break;

        // Alternate row background
        if (i % 2 == 0) {
            sf::RectangleShape row(sf::Vector2f(clipW, lineHeight));
            row.setPosition(sf::Vector2f(clipX, startY + i * lineHeight));
            row.setFillColor(sf::Color(50, 50, 50, 120));
            window.draw(row);
        }

        sf::Text moveText(font, moveStrings[idx], 13);
        moveText.setFillColor(sf::Color(220, 220, 220));
        moveText.setPosition(sf::Vector2f(clipX + 6, startY + i * lineHeight + 1));
        window.draw(moveText);
    }

    window.setView(savedView);
}

void MoveHistory::setPosition(float x, float y) {
    posX = x;
    posY = y;
    background.setPosition(sf::Vector2f(posX, posY));
}

void MoveHistory::setSize(float w, float h) {
    width = w;
    height = h;
    background.setSize(sf::Vector2f(width, height));
    // Clipped content area is (height - 28); each row is lineHeight px.
    maxVisibleMoves = static_cast<int>((height - 28) / lineHeight);
}
