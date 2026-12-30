#pragma once

#include "Types.hpp"
#include <enet.h>

class Client {
public:
    Client(ENetPeer* peer) : m_peer(peer), m_loggedIn(false) {}
    Client() : Client(nullptr) {}

    void packetReceived(ENetPacket* packet);

    template<typename T>
    int sendPacketTo(const T& packet, bool reliable = true) {
        return sendBytes(&packet, sizeof(packet), reliable);
    }

    uint32_t getID() { return m_peer->connectID; }

private:
    int sendBytes(const void* data, size_t size, bool reliable);

    ENetPeer* m_peer;
    bool m_loggedIn;
};
