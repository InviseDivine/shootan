#pragma once
#include <cstdint>
#include <string>
#include <Types.hpp>

// fkcn windows...
struct _ENetPacket;
struct _ENetHost;
struct _ENetPeer;

typedef struct _ENetPacket ENetPacket;
typedef struct _ENetHost ENetHost;
typedef struct _ENetPeer ENetPeer;

class Multiplayer {
public:
    static inline Multiplayer& get() {
        static Multiplayer inst;
        return inst;
    }

    void init(const std::string& ip, uint16_t port);

    void update();

    template<typename T>
    void sendPacket(const T& packet, bool reliable = true) {
        sendBytes(&packet, sizeof(packet), reliable);
    }

    std::string getStringReason();

    void disconnect();

    void sendWeaponPacket(WeaponType type);

private:
    void sendBytes(const void* data, size_t size, bool reliable);

    enum class State { Idle, Connecting, Connected, Failed };
    State m_state = State::Idle;
    ENetHost* m_client = nullptr;
    ENetPeer* m_peer = nullptr;
    uint32_t m_connectStarted = 0;
    DisconnectReason m_reason;

    void fail(DisconnectReason reason);
    void handlePacket(ENetPacket* packet);
};
