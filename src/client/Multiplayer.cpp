#include "fix_win32_compatibility.h"
#include "Types.hpp"
#include <Multiplayer.hpp>
#include <algorithm>
#include <Game.hpp>
#include <enet.h>
#include <iostream>
#include "ErrorScene.hpp"


void Multiplayer::disconnect() {
    if (m_peer) enet_peer_disconnect_now(m_peer, 0);

    if (m_client) {
        enet_host_destroy(m_client);
        enet_deinitialize();
    }

    m_peer = nullptr;
    m_client = nullptr;
    m_state = State::Idle;
}

void Multiplayer::fail(DisconnectReason reason) {
    disconnect();
    m_reason = reason;
    m_state = State::Failed;
}

std::string Multiplayer::getStringReason() {
    switch (m_reason) {
        case DisconnectReason::WrongHeader: return "Wrong header";
        case DisconnectReason::NicknameTooLong: return "Nickname too long";
        case DisconnectReason::ConnectionFailed: return "Connection failed";
        case DisconnectReason::Timeout: return "Timeout";
        
        // Дорогая, в чем проблема?
        // Я не знаю((
        default: return "Unknown reason";
    }
}

void Multiplayer::init(const std::string& ip, uint16_t port) {
    disconnect();
    if (enet_initialize() != 0) return fail(DisconnectReason::ConnectionFailed);

    m_client = enet_host_create(nullptr, 1, 2, 0, 0);
    
    if (!m_client) {
        enet_deinitialize();
        return fail(DisconnectReason::ConnectionFailed);
    }

    ENetAddress address{};
    if (enet_address_set_host(&address, ip.c_str()) != 0) return fail(DisconnectReason::ConnectionFailed);
    address.port = port;

    m_peer = enet_host_connect(m_client, &address, 2, 0);
    
    if (!m_peer) return fail(DisconnectReason::ConnectionFailed);

    // А нам и не нужен ваш GetTime, у нас и enet_time_get есть. Мы независимы от вашего raylib.
    m_connectStarted = enet_time_get();
    m_state = State::Connecting;
}

void Multiplayer::update() {
    if (m_state == State::Failed) {
        m_state = State::Idle;
        Game::get().pushScene(std::make_shared<ErrorScene>());
        return;
    }

    if (!m_client) return;

    ENetEvent event;
    int result;

    while ((result = enet_host_service(m_client, &event, 0)) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT: {
                m_state = State::Connected;

                const auto& player = Game::get().getPlayer();
                
                LoginPacket login{};
                std::copy_n(player.nickname.data(), std::min(player.nickname.size(), sizeof(login.username) - 1), login.username);
                login.hat = player.hat;
                
                sendPacket(reinterpret_cast<char*>(&login), sizeof(login), true);
                break;
            }

            case ENET_EVENT_TYPE_RECEIVE:
                handlePacket(event.packet);
                enet_packet_destroy(event.packet);
                break;

            case ENET_EVENT_TYPE_DISCONNECT:
                m_peer = nullptr;
                return fail(static_cast<DisconnectReason>(event.data));
            
            case ENET_EVENT_TYPE_DISCONNECT_TIMEOUT:
                m_peer = nullptr;
                return fail(DisconnectReason::Timeout);
            
            case ENET_EVENT_TYPE_NONE:
                break;
        }
    }

    if (result < 0) return fail(DisconnectReason::ConnectionFailed);

    if (m_state == State::Connecting && enet_time_get() - m_connectStarted >= 10000) {
        fail(DisconnectReason::Timeout);
    }
}

void Multiplayer::handlePacket(ENetPacket* packet) {
    if (packet->dataLength < HEADER_SIZE) return;
    auto bytes = packet->data;

    Header header = static_cast<Header>(packet->data[0]);

    // printf("Handling new packet with header %d... \n", header);

    auto& game = Game::get();

    // NOTE: Because ENet has big fucking scructure of packet, maybe better if we merge some headers
    switch(header) {
        // NOTE: Server is using AddPlayerPacket for adding old players
        // so this packet here for compatibility
        case Header::ADDALLPLAYERS: {
            bytes++;

            auto num = *bytes;
            bytes++;

            for (int i = 0; i < num; i++) {
                // playerId
                auto id = *(uint32_t*)bytes;
                bytes += 4;

                // Position
                auto x = *(float*)bytes;
                bytes += 4;
                auto y = *(float*)bytes;
                bytes += 4;

                // Nickname
                auto nameLen = *(uint16_t*)bytes;
                bytes += 2;

                auto name = new char[nameLen + 1];
                name[nameLen] = 0;
                memcpy(name, bytes, nameLen);

                bytes += nameLen;

                // Hp
                auto hp = *(uint8_t*)bytes;
                bytes++;

                // Weapon
                auto weapon = *(WeaponType*)bytes;
                bytes++;

                // Hat
                auto hat = *(Hat*)bytes;
                bytes++;

                // Is dead
                auto isDead = *(uint8_t*)bytes;
                bytes++;

                auto p = Player {
                    .x = x,
                    .y = y,
                    .hp = hp,
                    .hat = hat,
                    .nickname = name,
                };

                p.isDied = isDead;

                game.getLevel().addPlayer(id, p);
            }

            break;
        }

        case Header::ADDPLAYER: {
            AddPlayerPacket* pack = reinterpret_cast<AddPlayerPacket*>(packet->data);

            if (pack->nickname == game.getPlayer().nickname) {
                game.setMyId(pack->peerId);

                game.getPlayer().x = pack->position.x;
                game.getPlayer().y = pack->position.y;
            } else {
                auto p = Player {
                    .x = pack->position.x,
                    .y = pack->position.y,
                    .hp = pack->hp,
                    .hat = pack->hat,
                    .isDied = pack->isDied,
                    .currentWeapon = pack->currentWeapon,
                    .nickname = pack->nickname
                };

                game.getLevel().addPlayer(pack->peerId, p);
            }

            break;
        }

        case Header::MOVE: {
            MovePacket* pack = reinterpret_cast<MovePacket*>(packet->data);
            game.updatePlayerPos(pack->id, pack->position.x, pack->position.y);
            break;
        }

        case Header::REMOVEPLAYER: {
            RemovePlayerPacket* pack = reinterpret_cast<RemovePlayerPacket*>(packet->data);

            if (pack->id != game.getMyId()) game.getLevel().removePlayer(pack->id);

            break;
        }

        case Header::ADDBULLET: {
            AddBulletPacket* pack = reinterpret_cast<AddBulletPacket*>(packet->data);

            game.getLevel().addBullet({
                pack->position,
                pack->velocity,
                pack->id,
                pack->angle * RAD2DEG
            });

            break;
        }

        case Header::REMOVEBULLET: {
            RemoveBulletPacket* pack = reinterpret_cast<RemoveBulletPacket*>(packet->data);
            game.getLevel().removeBullet(pack->bulletId);
            break;
        }

        case Header::UPDATEWEAPON: {
            UpdateWeaponPacket* pack = reinterpret_cast<UpdateWeaponPacket*>(packet->data);

            if (game.getLevel().getPlayers().contains(pack->id)) {
                game.getLevel().getPlayer(pack->id).currentWeapon = pack->index;
            }

            break;
        }

        case Header::ADDWEAPON: {
            AddWeaponPacket* pack = reinterpret_cast<AddWeaponPacket*>(packet->data);
            game.addWeapon(pack->type);
            break;
        }

        // TODO: Replace with struct or smth better :P
        case Header::LEVEL: {
            if (game.getLevel().loadFromPacket(packet->data, packet->dataLength)) {
                game.setLoaded(true);
            }
            break;
        }

        case Header::UPDATECOLLECTIBLE: {
            // NOTE: Maybe we can send just index?
            UpdateCollectiblePacket* pack = reinterpret_cast<UpdateCollectiblePacket*>(packet->data);
            game.getLevel().editCollectible(pack->position, pack->type);
            break;
        };

        case Header::SETSCORE: {
            ScorePacket* pack = reinterpret_cast<ScorePacket*>(packet->data);
            if (pack->deadId == game.getMyId()) {
                game.setMyDied(true);
            } else {
                game.setDied(pack->deadId, true);
            }

            if (pack->killerId == game.getMyId()) {
                game.addNotification(pack->score);
            } else {
                game.setScore(pack->killerId, pack->score);
            }
            break;
        }

        case Header::SETHP: {
            SetHpPacket* pack = reinterpret_cast<SetHpPacket*>(packet->data);
            game.setHp(pack->id, pack->hp);
            break;
        }

        case Header::UPDATEANGLE: {
            UpdateAnglePacket* pack = reinterpret_cast<UpdateAnglePacket*>(packet->data);

            if (pack->id != game.getMyId()) {
                game.setAngle(pack->id, pack->angle);
            }

            break;
        }

        case Header::MESSAGE: {
            MessagePacket* pack = reinterpret_cast<MessagePacket*>(packet->data);
            game.addMessage(pack->message);
            break;
        }

        case Header::DAMAGE: {
            DamagePacket* pack = reinterpret_cast<DamagePacket*>(packet->data);
            game.addNotification(pack->damageReceiver, pack->damage);
            break;
        }

        case Header::ROUNDEND: {
            RoundEndPacket* pack = reinterpret_cast<RoundEndPacket*>(packet->data);
            game.setEnd(pack->winner != 0, pack->winner);
            break;
        }

        case Header::ADDGRENADE: {
            AddGrenadePacket* pack = reinterpret_cast<AddGrenadePacket*>(packet->data);
            Grenade grenade = {
                .velocity = pack->velocity,
                .pos = pack->position,
                .id = pack->id,
            };

            game.getLevel().addGrenade(grenade);

            break;
        }

        case Header::ADDGRENADEINVENTORY: {
            AddGrenadeInventoryPacket* pack = reinterpret_cast<AddGrenadeInventoryPacket*>(packet->data);
            game.getPlayer().grenade = pack->type;
            break;
        }

        case Header::REMOVEGRENADE: {
            RemoveGrenadePacket* pack = reinterpret_cast<RemoveGrenadePacket*>(packet->data);
            game.getLevel().removeGrenade(pack->grenadeId);
            break;
        }

        case Header::REVIVE: {
            RevivePacket* pack = reinterpret_cast<RevivePacket*>(packet->data);

            if (pack->id != game.getMyId()) {
                game.setHp(pack->id, 100);
                game.setDied(pack->id, false);
                game.updatePlayerPos(pack->id, pack->position.x, pack->position.y);
            } else {
                game.getPlayer().x = pack->position.x;
                game.getPlayer().y = pack->position.y;
                game.getPlayer().hp = 100;
                game.setMyDied(false);
            }

            break;
        }
        default: break;
    }
}

void Multiplayer::sendPacket(char* data, int size, bool reliable) {
    if (m_state == State::Connected) {
        ENetPacket* packet = enet_packet_create(data, size, ENET_PACKET_FLAG_RELIABLE);

        enet_peer_send(m_peer, 0, packet);
    }
}

void Multiplayer::sendWeaponPacket(WeaponType type) {
    UpdateWeaponPacket updatePacket { .index = type };
    sendPacket((char*)&updatePacket, sizeof(updatePacket), true);
}
