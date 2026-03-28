#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include "../core/Board.h"
#include "../core/Position.h"

class PieceRenderer {
private:
    std::map<std::string, sf::Texture> textures;
    std::map<std::string, sf::Sprite> sprites;
    
    sf::Font unicodeFont;
    bool fontLoaded;
    
    int  squareSize;
    int  boardOffsetX;
    int  boardOffsetY;
    bool flipped;
    
    bool texturesLoaded;
    
public:
    PieceRenderer(int squareSize = 80, int offsetX = 80, int offsetY = 80);
    
    bool loadTextures(const std::string& assetPath);
    bool loadFont(const std::string& fontPath);
    void createFallbackGraphics();
    
    void renderPiece(sf::RenderWindow& window, Piece* piece, const Position& pos);
    void renderPiece(sf::RenderWindow& window, Piece* piece, float x, float y);
    void renderBoard(sf::RenderWindow& window, Board* board, const Position& draggedPiecePos = Position(-1, -1));
    
    void setSquareSize(int size);
    void setOffset(int x, int y);
    void setFlipped(bool f) { flipped = f; }
    bool isFlipped()  const { return flipped; }

private:
    std::string getPieceKey(Piece* piece) const;
    void drawFallbackPiece(sf::RenderWindow& window, Piece* piece, float x, float y);
    void drawUnicodePiece(sf::RenderWindow& window, Piece* piece, float x, float y);
    sf::String getUnicodeSymbol(Piece* piece) const;
};
