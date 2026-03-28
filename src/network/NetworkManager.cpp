#include "NetworkManager.h"
#include <iostream>
#include <chrono>
#include <thread>

NetworkManager::NetworkManager() : state(NetworkState::DISCONNECTED) {
    socket.setBlocking(false);
}

NetworkManager::~NetworkManager() {
    disconnect();
}

// ─────────────────────────────────────────────────────────────────────────────

void NetworkManager::sendRaw(const std::string& msg) {
    std::string m = msg + "\n";
    (void)socket.send(m.c_str(), m.size());
}

// Blocking read of a single newline-terminated line (up to timeoutMs ms).
std::string NetworkManager::readLineBlocking(int timeoutMs) {
    auto deadline = std::chrono::steady_clock::now()
                  + std::chrono::milliseconds(timeoutMs);

    while (std::chrono::steady_clock::now() < deadline) {
        char buf[256];
        std::size_t received = 0;
        auto st = socket.receive(buf, sizeof(buf), received);
        if (st == sf::Socket::Status::Done && received > 0)
            recvBuf.append(buf, received);
        else if (st == sf::Socket::Status::Error || st == sf::Socket::Status::Disconnected) {
            state = NetworkState::DISCONNECTED;
            return "";
        }

        auto pos = recvBuf.find('\n');
        if (pos != std::string::npos) {
            std::string line = recvBuf.substr(0, pos);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            recvBuf = recvBuf.substr(pos + 1);
            return line;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return "";  // timeout
}

// ─────────────────────────────────────────────────────────────────────────────

bool NetworkManager::connect(const std::string& host, unsigned short port) {
    auto resolved = sf::IpAddress::resolve(host);
    if (!resolved) {
        std::cerr << "[Network] Failed to resolve host: " << host << "\n";
        return false;
    }
    socket.setBlocking(true);
    auto st = socket.connect(*resolved, port, sf::seconds(5));
    socket.setBlocking(false);
    if (st != sf::Socket::Status::Done) {
        std::cerr << "[Network] Failed to connect to " << host << ":" << port << "\n";
        return false;
    }
    state = NetworkState::CONNECTING;
    std::cout << "[Network] Connected to " << host << ":" << port << "\n";
    return true;
}

std::string NetworkManager::sendHost() {
    sendRaw("HOST");
    std::string reply = readLineBlocking(5000);
    // Expect: "CODE xxxxxx"
    if (reply.substr(0, 5) == "CODE ") {
        state = NetworkState::WAITING_FOR_OPPONENT;
        return reply.substr(5);
    }
    std::cerr << "[Network] Unexpected HOST reply: " << reply << "\n";
    return "";
}

bool NetworkManager::sendJoin(const std::string& code, std::string& outColor) {
    sendRaw("JOIN " + code);
    std::string reply = readLineBlocking(5000);
    if (reply != "OK") {
        std::cerr << "[Network] JOIN failed: " << reply << "\n";
        return false;
    }
    // Wait for START w / START b
    std::string start = readLineBlocking(30000);
    if (start.substr(0, 6) == "START ") {
        outColor = start.substr(6);
        state    = NetworkState::IN_GAME;
        return true;
    }
    std::cerr << "[Network] Unexpected START reply: " << start << "\n";
    return false;
}

void NetworkManager::sendMove(const std::string& uci) {
    sendRaw("MOVE " + uci);
}

void NetworkManager::sendResign() {
    sendRaw("RESIGN");
}

// Non-blocking poll — called every frame.
std::optional<std::string> NetworkManager::pollMessage() {
    if (state == NetworkState::DISCONNECTED) return std::nullopt;

    char buf[512];
    std::size_t received = 0;
    auto st = socket.receive(buf, sizeof(buf), received);
    if (st == sf::Socket::Status::Done && received > 0)
        recvBuf.append(buf, received);
    else if (st == sf::Socket::Status::Error || st == sf::Socket::Status::Disconnected) {
        std::cerr << "[Network] Socket error / disconnect\n";
        state = NetworkState::DISCONNECTED;
        return "DISCONNECT";
    }

    auto pos = recvBuf.find('\n');
    if (pos == std::string::npos) return std::nullopt;

    std::string line = recvBuf.substr(0, pos);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    recvBuf = recvBuf.substr(pos + 1);

    // Advance state on START message
    if (line.substr(0, 6) == "START ") state = NetworkState::IN_GAME;

    return line;
}

void NetworkManager::disconnect() {
    if (state != NetworkState::DISCONNECTED) {
        socket.disconnect();
        state = NetworkState::DISCONNECTED;
        recvBuf.clear();
    }
}
