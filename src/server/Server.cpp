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

    if (m_level.getSpawnpoints().empty()) {
        std::cerr << "The map needs at least one spawn point." << std::endl;
        return 1;
    }
    
    return update();
}

void Server::sendServerMessage(std::string msg) {
    MessagePacket broadcastMessage {};

    std::copy(msg.begin(), msg.end(), broadcastMessage.message);

    broadcast(broadcastMessage);
    std::cout << msg << std::endl;
}

void Server::broadcastBytes(const void* data, size_t size, bool reliable) {
    auto enetPacket = enet_packet_create(data, size, reliable ? ENET_PACKET_FLAG_RELIABLE : 0);

    if (enetPacket) enet_host_broadcast(m_server, reliable ? 0 : 1, enetPacket);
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
        const auto timeout = m_timer.getTimeUntilNextTick();
        const int result = enet_host_service(m_server, &event, timeout);
        if (result < 0) break;
        if (result > 0) handleEvent(event);
    }

    std::cerr << "ENet service failed, stopping server." << std::endl;
    enet_host_destroy(m_server);
    enet_deinitialize();
    return 1;
}

void Server::handleEvent(const ENetEvent& event) {
    const auto id = event.peer->connectID;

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
            broadcast(packet);

            break;
        }

        case ENET_EVENT_TYPE_RECEIVE: {
            if (m_clients.contains(id)) {
                m_clients[id].packetReceived(event.packet);
            }

            enet_packet_destroy(event.packet);
            break;
        }

        default: break;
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
    broadcast(MovePacket{ .id = id, .position = position,  .player = true}, false);
}

void Server::onZombieMoved(uint32_t id, Vector2 position) {
    broadcast(MovePacket{ .id = id, .position = position, .player = false }, false);
}

void Server::onBulletRemoved(uint32_t bulletId) {
    broadcast(RemoveBulletPacket{ .bulletId = bulletId });
}

void Server::onWeaponAdded(uint32_t recipient, WeaponType type) {
    m_clients.at(recipient).sendPacketTo(AddWeaponPacket{ .type = type });
}

void Server::onCollectibleChanged(Vector2 position, CollectibleType type) {
    broadcast(UpdateCollectiblePacket{ .position = position, .type = type });
}

void Server::onScoreChanged(uint32_t killerId, uint32_t deadId, int score, bool isKillerPlayer) {
    broadcast(ScorePacket{ .killerId = killerId, .deadId = deadId, .score = score, .isKillerPlayer = isKillerPlayer});
}

void Server::onHealthChanged(uint32_t id, int hp, bool isDamagedPlayer) {
    broadcast(SetHpPacket{ .id = id, .hp = hp, .isDamagedPlayer = isDamagedPlayer});
}

void Server::onDamageDealt(uint32_t recipient, uint32_t damageReceiver, int damage, bool isOwnerPlayer) {
    m_clients.at(recipient).sendPacketTo(DamagePacket{ .damageReceiver = damageReceiver, .damage = damage, .isOwnerPlayer = isOwnerPlayer });
}

void Server::onPlayerRespawned(uint32_t id, Vector2 position) {
    broadcast(RevivePacket{ .id = id, .position = position });
}

void Server::onRoundChanged(bool ended, uint32_t winner) {
    broadcast(RoundEndPacket{ .winner = winner, .ended = ended });
}

void Server::onGrenadeAdded(uint32_t recipient, GrenadeType type) {
    m_clients.at(recipient).sendPacketTo(AddGrenadeInventoryPacket{ .type = type });
}

void Server::onGrenadeRemoved(uint32_t grenadeId) {
    broadcast(RemoveGrenadePacket{ .grenadeId = grenadeId });
}

void Server::onMessage(std::string message) {
    sendServerMessage(message);
}

void Server::onBulletAdd(Bullet& bullet, float angle) {
    AddBulletPacket packet {
        .angle = angle,
        .id = bullet.getId(),
        .position = bullet.getPos(),
        .velocity = bullet.getVelocity(),
    };

    auto& srv = Server::get();

    srv.broadcast(packet);
}

void Server::onZombieAdd(uint32_t id, Zombie& zombie) {
    AddZombiePacket packet {
        .id   = id,
        .type = zombie.getType(),
        .pos  = zombie.getPos(),
        .hat = zombie.getHat(),
        .weapon = zombie.getWeapon()
    };

    auto& srv = Server::get();

    srv.broadcast(packet);
};
void Server::onZombieRemove(uint32_t id) {
    RemoveZombiePacket packet {
        .id = id
    };

    auto& srv = Server::get();

    srv.broadcast(packet); 
};