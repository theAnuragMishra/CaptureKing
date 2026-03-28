// CapKinServer — room-code relay server for CaptureKing online multiplayer.
// Listens on TCP port 54321.
// Protocol (newline-delimited text):
//   HOST\n         → CODE xxxxxx\n
//   JOIN xxxxxx\n  → OK\n   then both players get START w\n / START b\n
//   (in-game)      → everything else is forwarded verbatim to the paired peer
//
// Build:  see Makefile target 'server'

#include <SFML/Network.hpp>
#include <iostream>
#include <map>
#include <string>
#include <memory>
#include <sstream>
#include <cstdlib>   // rand
#include <ctime>     // time

static const unsigned short PORT = 54321;

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

static std::string generateCode() {
    static const char CHARS[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::string code(6, ' ');
    for (char& c : code) c = CHARS[rand() % (sizeof(CHARS) - 1)];
    return code;
}

// Read a complete newline-terminated message from a non-blocking socket.
// Returns true if a full line was received; partial data stays in `buf`.
static bool readLine(sf::TcpSocket& sock, std::string& buf, std::string& line) {
    char tmp[256];
    std::size_t received = 0;
    sf::Socket::Status st = sock.receive(tmp, sizeof(tmp), received);
    if (st == sf::Socket::Status::Done && received > 0)
        buf.append(tmp, received);
    else if (st == sf::Socket::Status::Error || st == sf::Socket::Status::Disconnected)
        return false;

    auto pos = buf.find('\n');
    if (pos == std::string::npos) return false;
    line = buf.substr(0, pos);
    // strip optional \r
    if (!line.empty() && line.back() == '\r') line.pop_back();
    buf = buf.substr(pos + 1);
    return true;
}

static void sendLine(sf::TcpSocket& sock, const std::string& msg) {
    std::string m = msg + "\n";
    (void)sock.send(m.c_str(), m.size());
}

// ─────────────────────────────────────────────────────────────────────────────
// Client record
// ─────────────────────────────────────────────────────────────────────────────

struct Client {
    std::unique_ptr<sf::TcpSocket> sock;
    std::string recvBuf;
    std::string roomCode;   // set once the client is in a room
    bool        isHost = false;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    srand(static_cast<unsigned>(time(nullptr)));

    sf::TcpListener listener;
    if (listener.listen(PORT) != sf::Socket::Status::Done) {
        std::cerr << "[Server] Failed to bind on port " << PORT << "\n";
        return 1;
    }
    listener.setBlocking(false);
    std::cout << "[Server] Listening on port " << PORT << "\n";

    sf::SocketSelector selector;
    selector.add(listener);

    // id → Client
    std::map<int, Client> clients;
    // room code → host client id
    std::map<std::string, int> waitingHosts;
    // client id → paired peer id
    std::map<int, int> pairs;
    int nextId = 0;

    while (true) {
        if (!selector.wait(sf::milliseconds(100))) continue;

        // Accept new connections
        if (selector.isReady(listener)) {
            auto sock = std::make_unique<sf::TcpSocket>();
            if (listener.accept(*sock) == sf::Socket::Status::Done) {
                sock->setBlocking(false);
                int id = nextId++;
                selector.add(*sock);
                clients[id].sock = std::move(sock);
                std::cout << "[Server] Client " << id << " connected\n";
            }
        }

        // Service existing clients
        std::vector<int> toRemove;
        for (auto& [id, cl] : clients) {
            if (!selector.isReady(*cl.sock)) continue;

            std::string line;
            if (!readLine(*cl.sock, cl.recvBuf, line)) {
                // No full line yet or disconnect — check socket liveness
                char probe[1]; std::size_t r = 0;
                auto st = cl.sock->receive(probe, 1, r);
                if (st == sf::Socket::Status::Disconnected || st == sf::Socket::Status::Error) {
                    std::cout << "[Server] Client " << id << " disconnected\n";
                    toRemove.push_back(id);
                }
                continue;
            }

            std::cout << "[Server] Client " << id << " says: " << line << "\n";

            // ── Not yet paired ─────────────────────────────────────────────
            if (pairs.find(id) == pairs.end()) {
                if (line == "HOST") {
                    std::string code;
                    do { code = generateCode(); } while (waitingHosts.count(code));
                    cl.roomCode = code;
                    cl.isHost   = true;
                    waitingHosts[code] = id;
                    sendLine(*cl.sock, "CODE " + code);
                    std::cout << "[Server] Room " << code << " created by client " << id << "\n";
                }
                else if (line.substr(0, 5) == "JOIN ") {
                    std::string code = line.substr(5);
                    auto it = waitingHosts.find(code);
                    if (it == waitingHosts.end()) {
                        sendLine(*cl.sock, "ERR Unknown room code");
                    } else {
                        int hostId  = it->second;
                        waitingHosts.erase(it);
                        pairs[id]     = hostId;
                        pairs[hostId] = id;
                        cl.roomCode   = code;
                        sendLine(*cl.sock, "OK");
                        // Tell host it's White, joiner it's Black
                        sendLine(*clients[hostId].sock, "START w");
                        sendLine(*cl.sock,              "START b");
                        std::cout << "[Server] Room " << code
                                  << ": client " << hostId << " (White) vs client " << id << " (Black)\n";
                    }
                }
                else {
                    sendLine(*cl.sock, "ERR Send HOST or JOIN first");
                }
            }
            // ── Already paired: forward to peer ───────────────────────────
            else {
                int peerId = pairs[id];
                auto pit = clients.find(peerId);
                if (pit != clients.end()) {
                    sendLine(*pit->second.sock, line);
                }
            }
        }

        // Clean up disconnected clients
        for (int id : toRemove) {
            auto& cl = clients[id];
            selector.remove(*cl.sock);
            // Notify peer if paired
            auto pit = pairs.find(id);
            if (pit != pairs.end()) {
                int peerId = pit->second;
                auto peerIt = clients.find(peerId);
                if (peerIt != clients.end())
                    sendLine(*peerIt->second.sock, "DISCONNECT");
                pairs.erase(peerId);
                pairs.erase(id);
            }
            // Remove from waiting hosts
            if (cl.isHost && !cl.roomCode.empty())
                waitingHosts.erase(cl.roomCode);
            clients.erase(id);
        }
    }

    return 0;
}
