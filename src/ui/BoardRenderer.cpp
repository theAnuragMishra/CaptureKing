#include "BoardRenderer.h"

BoardRenderer::BoardRenderer(int squareSize, int offsetX, int offsetY)
    : squareSize(squareSize), boardOffsetX(offsetX), boardOffsetY(offsetY),
      flipped(false) {
    
    // Colors - nice chess board colors
    lightColor = sf::Color(240, 217, 181);  // Light tan
    darkColor = sf::Color(181, 136, 99);    // Dark brown
    highlightColor = sf::Color(255, 255, 0, 100);  // Yellow with transparency
    validMoveColor = sf::Color(0, 255, 0, 100);    // Green with transparency
    
    // Setup squares
    lightSquare.setSize(sf::Vector2f(squareSize, squareSize));
    lightSquare.setFillColor(lightColor);
    
    darkSquare.setSize(sf::Vector2f(squareSize, squareSize));
    darkSquare.setFillColor(darkColor);
    
    highlightSquare.setSize(sf::Vector2f(squareSize, squareSize));
    highlightSquare.setFillColor(highlightColor);
    
    validMoveIndicator.setSize(sf::Vector2f(squareSize * 0.3f, squareSize * 0.3f));
    validMoveIndicator.setFillColor(validMoveColor);
    validMoveIndicator.setOrigin(sf::Vector2f(squareSize * 0.15f, squareSize * 0.15f));
}

void BoardRenderer::render(sf::RenderWindow& window) {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            bool isLight = (row + col) % 2 == 0;
            sf::RectangleShape& square = isLight ? lightSquare : darkSquare;

            int dRow = displayRow(row);
            int dCol = displayCol(col);
            square.setPosition(sf::Vector2f(
                boardOffsetX + dCol * squareSize,
                boardOffsetY + dRow * squareSize
            ));
            window.draw(square);
        }
    }
}

void BoardRenderer::renderHighlight(sf::RenderWindow& window, int row, int col) {
    highlightSquare.setPosition(sf::Vector2f(
        boardOffsetX + displayCol(col) * squareSize,
        boardOffsetY + displayRow(row) * squareSize
    ));
    window.draw(highlightSquare);
}

void BoardRenderer::renderValidMoves(sf::RenderWindow& window, const std::vector<Position>& positions) {
    for (const Position& pos : positions) {
        if (!pos.isValid()) continue;

        float centerX = boardOffsetX + displayCol(pos.col) * squareSize + squareSize / 2.0f;
        float centerY = boardOffsetY + displayRow(pos.row) * squareSize + squareSize / 2.0f;

        validMoveIndicator.setPosition(sf::Vector2f(centerX, centerY));
        window.draw(validMoveIndicator);
    }
}

void BoardRenderer::setSquareSize(int size) {
    squareSize = size;
    lightSquare.setSize(sf::Vector2f(size, size));
    darkSquare.setSize(sf::Vector2f(size, size));
    highlightSquare.setSize(sf::Vector2f(size, size));
}

void BoardRenderer::setOffset(int x, int y) {
    boardOffsetX = x;
    boardOffsetY = y;
}
