#include "Server.hpp"
#include "Level.hpp"
#include "Types.hpp"
#include <enet.h>
#include <fstream>
#include <iostream>
#include <random>

int Server::init() {
    // std::signal(SIGINT, signalHandler);

    if (enet_initialize() != 0) {
        std::cout << "An error occurred while initializing ENet.\n" << std::endl;
        return 1;
    }

    ENetAddress address = {0};

    address.host = ENET_HOST_ANY; /* Bind the server to the default localhost.     */
    address.port = 6890;          /* Bind the server to port 7777. */

    /* create a server */
    m_server = enet_host_create(&address, MAX_CLIENTS, 2, 0, 0);

    if (m_server == NULL) {
        std::cout << "An error occurred while trying to create an ENet server host. Maybe port already listening?" << std::endl;
        return 1;
    }

    std::cout << "Starting server on port " << address.port << "..." << std::endl;    
    if (!m_level.read()) {
        std::cerr << "Failed to load world.dat" << std::endl;
        return 1;
    }

    return update();
}

void Server::sendServerMessage(std::string msg) {
    MessagePacket broadcastMessage {};

    std::copy(msg.begin(), msg.end(), broadcastMessage.message);
            
    broadcast((char*)&broadcastMessage, sizeof(broadcastMessage));
    std::cout << msg << std::endl;
}

void Server::broadcast(char* data, int size, bool reliable) {
    uint32_t flag = (reliable ? ENET_PACKET_FLAG_RELIABLE : ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT);
    auto enetPacket = enet_packet_create(data, size, flag);

    enet_host_broadcast(m_server, static_cast<uint8_t>(0), enetPacket);
}

// private
int Server::update() {
    while (true) {
        m_timer.advanceTime();
        
        const auto ticks = m_timer.getTicks();
        for (uint32_t i = 0; i < ticks; i++) {
            m_level.update();
        }
        
        ENetEvent event;

        while (enet_host_service(m_server, &event, 20) > 0) {
            auto id = event.peer->connectID;

            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT: {
                    if (!m_clients.contains(id)) {
                        event.peer->data = (void*)((uintptr_t)id);

                        m_clients.emplace(id, Client(event.peer));
                    }

                    break;
                }

                case ENET_EVENT_TYPE_DISCONNECT:
                case ENET_EVENT_TYPE_DISCONNECT_TIMEOUT: {
                    auto disconnected = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(event.peer->data));
                    m_clients.erase(disconnected);
                    
                    const auto* player = m_level.findPlayer(disconnected);
                    
                    if (!player) break;

                    const bool timeout = event.type == ENET_EVENT_TYPE_DISCONNECT_TIMEOUT;
                    
                    sendServerMessage(std::format("{} disconnected from the server{}", player->getNickname(), timeout ? " due to timeout" : ""));
                    
                    m_level.removePlayer(disconnected);

                    RemovePlayerPacket packet{ .id = disconnected };
                    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
                    
                    break;
                }

                case ENET_EVENT_TYPE_RECEIVE: {
                    if (m_clients.contains(id)) {
                        m_clients[id].packetReceived(event.packet);
                    }
                    
                    enet_packet_destroy(event.packet);
                }

                default: break;
            }
        }
    }

    std::cout << "Stopping server..." << std::endl;

    enet_host_destroy(m_server);
    enet_deinitialize();

    return 0;
}

void Server::broadcastWithExclude(char* data, int size, uint32_t excludePeer) {
    for (auto& [id, client] : m_clients) {
        if (id != excludePeer) {
            client.sendPacketTo(data, size);
        }
    }
}

void Server::disconnectPeer(ENetPeer* peer) {
    ENetEvent event;
    
    enet_peer_disconnect(peer, 0);

    while (enet_host_service(m_server, &event, 3000) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_RECEIVE:
                enet_packet_destroy (event.packet);
                break;
        
            case ENET_EVENT_TYPE_DISCONNECT:
                puts ("Disconnection succeeded.");
                return;
        }
    }
    enet_peer_reset (peer);
}

void Server::onPlayerMoved(uint32_t id, Vector2 position) {
    MovePacket packet{ .id = id, .position = position };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onBulletRemoved(uint32_t bulletId) {
    RemoveBulletPacket packet{ .bulletId = bulletId };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onWeaponAdded(uint32_t recipient, WeaponType type) {
    AddWeaponPacket packet{ .type = type };
    m_clients.at(recipient).sendPacketTo(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onCollectibleChanged(Vector2 position, CollectibleType type) {
    UpdateCollectiblePacket packet{ .position = position, .type = type };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onScoreChanged(uint32_t killerId, uint32_t deadId, int score) {
    ScorePacket packet{ .killerId = killerId, .deadId = deadId, .score = score };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onHealthChanged(uint32_t id, int hp) {
    SetHpPacket packet{ .id = id, .hp = hp };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onDamageDealt(uint32_t recipient, uint32_t damageReceiver, int damage) {
    DamagePacket packet{ .damageReceiver = damageReceiver, .damage = damage };
    m_clients.at(recipient).sendPacketTo(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onRoundChanged(uint32_t winner) {
    RoundEndPacket packet{ .winner = winner };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onGrenadeAdded(uint32_t recipient, GrenadeType type) {
    AddGrenadeInventoryPacket packet{ .type = type };
    m_clients.at(recipient).sendPacketTo(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onGrenadeRemoved(uint32_t grenadeId) {
    RemoveGrenadePacket packet{ .grenadeId = grenadeId };
    broadcast(reinterpret_cast<char*>(&packet), sizeof(packet));
}

void Server::onMessage(std::string message) {
    sendServerMessage(message);
}
