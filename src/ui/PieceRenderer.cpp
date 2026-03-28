#include "PieceRenderer.h"
#include <iostream>

PieceRenderer::PieceRenderer(int squareSize, int offsetX, int offsetY)
    : fontLoaded(false),
      squareSize(squareSize), boardOffsetX(offsetX), boardOffsetY(offsetY),
      flipped(false), texturesLoaded(false) {
    createFallbackGraphics();
}

bool PieceRenderer::loadTextures(const std::string& assetPath) {
    // Try to load PNG textures for pieces
    // Format: white_king.png, white_queen.png, etc.
    std::string pieces[] = {"king", "queen", "rook", "bishop", "knight", "pawn"};
    std::string colors[] = {"white", "black"};
    
    bool allLoaded = true;
    
    for (const std::string& color : colors) {
        for (const std::string& piece : pieces) {
            std::string key = color + "_" + piece;
            std::string filename = assetPath + "/" + key + ".png";
            
            if (!textures[key].loadFromFile(filename)) {
                std::cout << "Warning: Could not load " << filename << std::endl;
                allLoaded = false;
            }
        }
    }
    
    texturesLoaded = allLoaded;
    return allLoaded;
}

bool PieceRenderer::loadFont(const std::string& fontPath) {
    if (unicodeFont.openFromFile(fontPath)) {
        fontLoaded = true;
        std::cout << "Font loaded successfully: " << fontPath << std::endl;
        return true;
    }
    std::cout << "Warning: Could not load font " << fontPath << std::endl;
    fontLoaded = false;
    return false;
}

void PieceRenderer::createFallbackGraphics() {
    // Simple colored shapes will be used if textures don't load
    texturesLoaded = false;
}

void PieceRenderer::renderPiece(sf::RenderWindow& window, Piece* piece, const Position& pos) {
    if (!piece) return;
    
    int dRow = flipped ? pos.row       : 7 - pos.row;
    int dCol = flipped ? 7 - pos.col   : pos.col;
    float x = boardOffsetX + dCol * squareSize;
    float y = boardOffsetY + dRow * squareSize;
    
    renderPiece(window, piece, x, y);
}

void PieceRenderer::renderPiece(sf::RenderWindow& window, Piece* piece, float x, float y) {
    if (!piece) return;
    
    if (texturesLoaded) {
        std::string key = getPieceKey(piece);
        
        if (textures.find(key) != textures.end()) {
            sf::Sprite sprite(textures[key]);
            
            // Scale to fit square
            sf::Vector2u texSize = textures[key].getSize();
            float scaleX = (float)squareSize / texSize.x;
            float scaleY = (float)squareSize / texSize.y;
            sprite.setScale(sf::Vector2f(scaleX, scaleY));
            
            sprite.setPosition(sf::Vector2f(x, y));
            window.draw(sprite);
            return;
        }
    }
    
    // Try Unicode symbols if font is loaded
    if (fontLoaded) {
        drawUnicodePiece(window, piece, x, y);
        return;
    }
    
    // Fallback to simple graphics
    drawFallbackPiece(window, piece, x, y);
}

void PieceRenderer::renderBoard(sf::RenderWindow& window, Board* board, const Position& draggedPiecePos) {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            // Skip the piece being dragged
            if (draggedPiecePos.isValid() && 
                draggedPiecePos.row == row && 
                draggedPiecePos.col == col) {
                continue;
            }
            
            Piece* piece = board->getPiece(row, col);
            if (piece) {
                renderPiece(window, piece, Position(row, col));
            }
        }
    }
}

void PieceRenderer::setSquareSize(int size) {
    squareSize = size;
}

void PieceRenderer::setOffset(int x, int y) {
    boardOffsetX = x;
    boardOffsetY = y;
}

std::string PieceRenderer::getPieceKey(Piece* piece) const {
    std::string color = (piece->getColor() == Color::WHITE) ? "white" : "black";
    std::string type;
    
    switch (piece->getType()) {
        case PieceType::KING:   type = "king"; break;
        case PieceType::QUEEN:  type = "queen"; break;
        case PieceType::ROOK:   type = "rook"; break;
        case PieceType::BISHOP: type = "bishop"; break;
        case PieceType::KNIGHT: type = "knight"; break;
        case PieceType::PAWN:   type = "pawn"; break;
        default: type = "unknown";
    }
    
    return color + "_" + type;
}

sf::String PieceRenderer::getUnicodeSymbol(Piece* piece) const {
    // Unicode chess symbols
    // White pieces: ♔ ♕ ♖ ♗ ♘ ♙
    // Black pieces: ♚ ♛ ♜ ♝ ♞ ♟
    
    if (piece->getColor() == Color::WHITE) {
        switch (piece->getType()) {
            case PieceType::KING:   return sf::String(L"\u2654"); // ♔
            case PieceType::QUEEN:  return sf::String(L"\u2655"); // ♕
            case PieceType::ROOK:   return sf::String(L"\u2656"); // ♖
            case PieceType::BISHOP: return sf::String(L"\u2657"); // ♗
            case PieceType::KNIGHT: return sf::String(L"\u2658"); // ♘
            case PieceType::PAWN:   return sf::String(L"\u2659"); // ♙
            default: return sf::String("?");
        }
    } else {
        switch (piece->getType()) {
            case PieceType::KING:   return sf::String(L"\u265A"); // ♚
            case PieceType::QUEEN:  return sf::String(L"\u265B"); // ♛
            case PieceType::ROOK:   return sf::String(L"\u265C"); // ♜
            case PieceType::BISHOP: return sf::String(L"\u265D"); // ♝
            case PieceType::KNIGHT: return sf::String(L"\u265E"); // ♞
            case PieceType::PAWN:   return sf::String(L"\u265F"); // ♟
            default: return sf::String("?");
        }
    }
}

void PieceRenderer::drawUnicodePiece(sf::RenderWindow& window, Piece* piece, float x, float y) {
    sf::String symbol = getUnicodeSymbol(piece);
    
    unsigned int fontSize = static_cast<unsigned int>(squareSize * 0.8f);
    sf::Text text(unicodeFont, symbol, fontSize);
    
    // Set color with outline for visibility on any background
    if (piece->getColor() == Color::WHITE) {
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color::Black);
    } else {
        text.setFillColor(sf::Color::Black);
        text.setOutlineColor(sf::Color::White);
    }
    text.setOutlineThickness(2.0f);
    
    // Center the text in the square
    sf::FloatRect textBounds = text.getLocalBounds();
    float textX = x + (squareSize - textBounds.size.x) / 2.0f - textBounds.position.x;
    float textY = y + (squareSize - textBounds.size.y) / 2.0f - textBounds.position.y - squareSize * 0.05f;
    
    text.setPosition(sf::Vector2f(textX, textY));
    window.draw(text);
}

void PieceRenderer::drawFallbackPiece(sf::RenderWindow& window, Piece* piece, float x, float y) {
    // Draw simple colored circles with text
    sf::CircleShape circle(squareSize * 0.35f);
    circle.setPosition(sf::Vector2f(x + squareSize * 0.15f, y + squareSize * 0.15f));
    
    // Color based on piece color
    if (piece->getColor() == Color::WHITE) {
        circle.setFillColor(sf::Color::White);
        circle.setOutlineColor(sf::Color::Black);
        circle.setOutlineThickness(2);
    } else {
        circle.setFillColor(sf::Color(50, 50, 50));
        circle.setOutlineColor(sf::Color::White);
        circle.setOutlineThickness(2);
    }
    
    window.draw(circle);
    
    // Draw piece symbol in the center
    // Note: For a complete fallback, we'd need a font file
    // For now, just draw different sized circles for different pieces
    float innerRadius = squareSize * 0.15f;
    
    switch (piece->getType()) {
        case PieceType::KING:   innerRadius = squareSize * 0.25f; break;
        case PieceType::QUEEN:  innerRadius = squareSize * 0.22f; break;
        case PieceType::ROOK:   innerRadius = squareSize * 0.18f; break;
        case PieceType::BISHOP: innerRadius = squareSize * 0.16f; break;
        case PieceType::KNIGHT: innerRadius = squareSize * 0.14f; break;
        case PieceType::PAWN:   innerRadius = squareSize * 0.10f; break;
        default: break;
    }
    
    sf::CircleShape inner(innerRadius);
    inner.setPosition(sf::Vector2f(x + squareSize * 0.5f - innerRadius, y + squareSize * 0.5f - innerRadius));
    
    if (piece->getColor() == Color::WHITE) {
        inner.setFillColor(sf::Color::Black);
    } else {
        inner.setFillColor(sf::Color::White);
    }
    
    window.draw(inner);
}
