#include "Menu.h"

Menu::Menu()
    : fontLoaded(false),
      buttonWidth(150.0f),
      buttonHeight(40.0f),
      buttonSpacing(10.0f) {
    
    normalColor = sf::Color(70, 70, 70);
    hoverColor = sf::Color(100, 100, 100);
    disabledColor = sf::Color(50, 50, 50);
    textColor = sf::Color::White;
}

bool Menu::loadFont(const std::string& fontPath) {
    if (font.openFromFile(fontPath)) {
        fontLoaded = true;
        return true;
    }
    fontLoaded = false;
    return false;
}

void Menu::addButton(const std::string& label, float x, float y, std::function<void()> callback) {
    MenuButton button;
    button.shape.setSize(sf::Vector2f(buttonWidth, buttonHeight));
    button.shape.setPosition(sf::Vector2f(x, y));
    button.shape.setFillColor(normalColor);
    button.shape.setOutlineColor(sf::Color(150, 150, 150));
    button.shape.setOutlineThickness(2.0f);
    button.label = label;
    button.onClick = callback;
    button.isHovered = false;
    button.isEnabled = true;
    
    buttons.push_back(button);
}

void Menu::clearButtons() {
    buttons.clear();
}

void Menu::setButtonEnabled(size_t index, bool enabled) {
    if (index < buttons.size()) {
        buttons[index].isEnabled = enabled;
    }
}

void Menu::handleMouseMove(int x, int y) {
    for (auto& button : buttons) {
        sf::FloatRect bounds = button.shape.getGlobalBounds();
        button.isHovered = bounds.contains(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)));
        
        if (button.isEnabled) {
            button.shape.setFillColor(button.isHovered ? hoverColor : normalColor);
        } else {
            button.shape.setFillColor(disabledColor);
        }
    }
}

bool Menu::handleMouseClick(int x, int y) {
    for (auto& button : buttons) {
        if (!button.isEnabled) continue;
        
        sf::FloatRect bounds = button.shape.getGlobalBounds();
        if (bounds.contains(sf::Vector2f(static_cast<float>(x), static_cast<float>(y)))) {
            if (button.onClick) {
                button.onClick();
                return true;
            }
        }
    }
    return false;
}

void Menu::render(sf::RenderWindow& window) {
    for (const auto& button : buttons) {
        window.draw(button.shape);
        
        if (fontLoaded) {
            sf::Text text(font, button.label, 16);
            text.setFillColor(button.isEnabled ? textColor : sf::Color(100, 100, 100));
            
            // Center text in button
            sf::FloatRect textBounds = text.getLocalBounds();
            sf::FloatRect buttonBounds = button.shape.getGlobalBounds();
            
            float textX = buttonBounds.position.x + (buttonBounds.size.x - textBounds.size.x) / 2.0f;
            float textY = buttonBounds.position.y + (buttonBounds.size.y - textBounds.size.y) / 2.0f - 5.0f;
            
            text.setPosition(sf::Vector2f(textX, textY));
            window.draw(text);
        }
    }
}

void Menu::createGameOverMenu(float centerX, float centerY,
                              std::function<void()> onNewGame,
                              std::function<void()> onQuit) {
    clearButtons();
    
    float startY = centerY - buttonHeight - buttonSpacing / 2.0f;
    float startX = centerX - buttonWidth / 2.0f;
    
    addButton("New Game", startX, startY, onNewGame);
    addButton("Quit", startX, startY + buttonHeight + buttonSpacing, onQuit);
}

void Menu::createInGameMenu(float x, float y,
                           std::function<void()> onNewGame,
                           std::function<void()> onQuit) {
    clearButtons();
    
    addButton("New Game", x, y, onNewGame);
    addButton("Quit", x, y + buttonHeight + buttonSpacing, onQuit);
}
