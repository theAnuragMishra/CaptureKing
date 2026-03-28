#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <functional>

struct MenuButton {
    sf::RectangleShape shape;
    std::string label;
    std::function<void()> onClick;
    bool isHovered;
    bool isEnabled;
    
    MenuButton() : isHovered(false), isEnabled(true) {}
};

class Menu {
private:
    std::vector<MenuButton> buttons;
    sf::Font font;
    bool fontLoaded;
    
    // Styling
    sf::Color normalColor;
    sf::Color hoverColor;
    sf::Color disabledColor;
    sf::Color textColor;
    
    float buttonWidth;
    float buttonHeight;
    float buttonSpacing;
    
public:
    Menu();
    
    bool loadFont(const std::string& fontPath);
    
    void addButton(const std::string& label, float x, float y, std::function<void()> callback);
    void clearButtons();
    
    void setButtonEnabled(size_t index, bool enabled);
    
    // Handle mouse events
    void handleMouseMove(int x, int y);
    bool handleMouseClick(int x, int y);  // Returns true if a button was clicked
    
    void render(sf::RenderWindow& window);
    
    // Create common menu layouts
    void createGameOverMenu(float centerX, float centerY, 
                           std::function<void()> onNewGame,
                           std::function<void()> onQuit);
    
    void createInGameMenu(float x, float y,
                         std::function<void()> onNewGame,
                         std::function<void()> onQuit);
};
