#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "../core/Position.h"

class BoardRenderer {
private:
    sf::RectangleShape lightSquare;
    sf::RectangleShape darkSquare;
    sf::RectangleShape highlightSquare;
    sf::RectangleShape validMoveIndicator;
    
    sf::Color lightColor;
    sf::Color darkColor;
    sf::Color highlightColor;
    sf::Color validMoveColor;
    
    int  squareSize;
    int  boardOffsetX;
    int  boardOffsetY;
    bool flipped;   // true when viewing from Black's side

public:
    BoardRenderer(int squareSize = 80, int offsetX = 80, int offsetY = 80);
    
    void render(sf::RenderWindow& window);
    void renderHighlight(sf::RenderWindow& window, int row, int col);
    void renderValidMoves(sf::RenderWindow& window, const std::vector<Position>& positions);
    
    void setSquareSize(int size);
    void setOffset(int x, int y);
    void setFlipped(bool f) { flipped = f; }
    bool isFlipped()  const { return flipped; }

    // Convert logical (row,col) → display row/col considering flip
    int displayRow(int row) const { return flipped ? row       : 7 - row; }
    int displayCol(int col) const { return flipped ? 7 - col   : col;     }
};
