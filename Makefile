CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I./src -I/opt/homebrew/include
LDFLAGS = -L/opt/homebrew/lib -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -lsfml-network -Wl,-rpath,/opt/homebrew/lib

BUILD_DIR = build

# Source files
CORE_SOURCES = src/core/Position.cpp src/core/Move.cpp src/core/Piece.cpp \
               src/core/Board.cpp src/core/GameState.cpp

PIECE_SOURCES = src/pieces/Pawn.cpp src/pieces/Rook.cpp src/pieces/Knight.cpp \
                src/pieces/Bishop.cpp src/pieces/Queen.cpp src/pieces/King.cpp

UI_SOURCES = src/ui/GameWindow.cpp src/ui/BoardRenderer.cpp src/ui/PieceRenderer.cpp \
             src/ui/MoveHistory.cpp src/ui/Menu.cpp src/ui/SoundManager.cpp

AI_SOURCES = src/ai/AIPlayer.cpp

PERSIST_SOURCES = src/persistence/GameSaver.cpp

NETWORK_SOURCES = src/network/NetworkManager.cpp

ALL_SOURCES = $(CORE_SOURCES) $(PIECE_SOURCES) $(UI_SOURCES) $(AI_SOURCES) \
              $(PERSIST_SOURCES) $(NETWORK_SOURCES) src/main_gui.cpp


OBJECTS = $(ALL_SOURCES:src/%.cpp=$(BUILD_DIR)/%.o)

# Core-only object files (no UI)
CORE_OBJECTS = $(CORE_SOURCES:src/%.cpp=$(BUILD_DIR)/%.o) $(PIECE_SOURCES:src/%.cpp=$(BUILD_DIR)/%.o)

# Executable name 
TARGET = $(BUILD_DIR)/capture_king

# Server binary 
SERVER_TARGET    = $(BUILD_DIR)/server
SERVER_SRC    = src/server/RelayServer.cpp
SERVER_LDFLAGS = -L/opt/homebrew/lib -lsfml-network -lsfml-system -Wl,-rpath,/opt/homebrew/lib

# Test executables 
TEST_CUSTOM = $(BUILD_DIR)/test_custom_rules
TEST_SIMPLE = $(BUILD_DIR)/test_simple

# Build rules
all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $(TARGET))
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

$(SERVER_TARGET): $(SERVER_SRC)
	@mkdir -p $(dir $(SERVER_TARGET))
	$(CXX) $(CXXFLAGS) $(SERVER_SRC) -o $(SERVER_TARGET) $(SERVER_LDFLAGS)

server: $(SERVER_TARGET)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build tests (no SFML needed)
$(TEST_CUSTOM): $(CORE_OBJECTS) tests/test_custom_rules.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CORE_OBJECTS) tests/test_custom_rules.cpp -o $@

$(TEST_SIMPLE): $(CORE_OBJECTS) tests/test_simple.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CORE_OBJECTS) tests/test_simple.cpp -o $@

# Run tests
test: $(TEST_CUSTOM) $(TEST_SIMPLE)
	$(TEST_CUSTOM)
	$(TEST_SIMPLE)

# Clean build artifacts
clean:
	rm -rf $(BUILD_DIR)

# Create assets directory if needed
assets:
	mkdir -p assets/pieces

.PHONY: all clean test assets server
