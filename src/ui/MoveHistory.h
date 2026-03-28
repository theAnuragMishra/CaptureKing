#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "../core/Move.h"

class MoveHistory {
private:
    sf::RectangleShape background;
    sf::Font font;
    bool fontLoaded;
    
    std::vector<std::string> moveStrings;
    int scrollOffset;
    int maxVisibleMoves;
    
    // Position and size
    float posX, posY;
    float width, height;
    float lineHeight;
    
public:
    MoveHistory(float x, float y, float w, float h);
    
    bool loadFont(const std::string& fontPath);
    
    void addMove(const Move& move, int moveNumber, bool isWhite);
    void clear();
    
    void scrollUp();
    void scrollDown();
    
    void render(sf::RenderWindow& window);
    
    // Get the move history as strings
    const std::vector<std::string>& getMoveStrings() const { return moveStrings; }
    
    void setPosition(float x, float y);
    void setSize(float w, float h);
};
