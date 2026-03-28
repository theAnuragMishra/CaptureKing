#pragma once

#include <SFML/Network.hpp>
#include <string>
#include <optional>
#include "../core/Move.h"

enum class NetworkState {
    DISCONNECTED,
    CONNECTING,
    WAITING_FOR_OPPONENT,
    IN_GAME
};

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    // Connect to the relay server.  Returns true on success.
    bool connect(const std::string& host, unsigned short port = 54321);

    // Send HOST command; blocks until CODE reply arrives or timeout.
    // Returns room code on success, empty string on failure.
    std::string sendHost();

    // Send JOIN command; blocks until OK/ERR.
    // On success fills outColor ("w" or "b") when START arrives.
    bool sendJoin(const std::string& code, std::string& outColor);

    // Send a move string (UCI, e.g. "e2e4").
    void sendMove(const std::string& uci);

    // Send RESIGN.
    void sendResign();

    // Non-blocking poll — returns the next complete message line, or nullopt.
    std::optional<std::string> pollMessage();

    void disconnect();

    NetworkState getState() const { return state; }
    bool isConnected() const { return state != NetworkState::DISCONNECTED; }

private:
    sf::TcpSocket socket;
    NetworkState  state;
    std::string   recvBuf;   // partial receive buffer

    // Read a single newline-terminated line.  Blocks up to `timeoutMs`.
    // Returns empty string on timeout/error.
    std::string readLineBlocking(int timeoutMs = 3000);

    void sendRaw(const std::string& msg);
};
