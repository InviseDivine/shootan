#include "Client.hpp"
#include <Types.hpp>
#include <algorithm>
#include <cmath>
#include "Level.hpp"
#include "Server.hpp"
#include <Weapons.hpp>
#include <zlib.h>
#include <cmath>
#include <iostream>
#include <raymath.h>
   
#define MAX_NAME_LEN 30

constexpr std::array<int8_t, WEAPONS_COUNT> muzzlesOffset {
    4,
    4,
    8,
};

void sendBullet(Bullet& bullet, float angle) {
    AddBulletPacket packet {
        .angle = angle,
        .id = bullet.getId(),
        .position = bullet.getPos(),
        .velocity = bullet.getVelocity(),
    };

    auto& srv = Server::get();

    srv.broadcast(packet);
}

void Client::packetReceived(ENetPacket* packet) {
    Header header = static_cast<Header>(packet->data[0]);

    auto& srv = Server::get();
    auto& level = srv.getLevel();
    const auto playerId = getID();

    if (!m_loggedIn) {
        if (header != AUTH) {
            // enet_peer_disconnect(m_peer, 0);
            return;
        }

        LoginPacket* pack = reinterpret_cast<LoginPacket*>(packet->data);

        const auto& players = level.getPlayers();
        
        auto hat = pack->hat;

        auto plrNick = pack->username;

        auto contains = std::find_if(players.begin(), players.end(), [plrNick](const auto& pair) {
            return pair.second.getNickname() == plrNick;
        });

        if (contains != players.end()) {
            return; 
        }

        auto& collectibles = level.getCollectibles();

        uLongf ogLvlSize = WORLD_SIZE * WORLD_SIZE;
        
        uLongf compressedBgSize = compressBound(ogLvlSize);
        uLongf compressed = compressBound(ogLvlSize);
        
        std::vector<Bytef> compressedData(compressed);
        std::vector<Bytef> compressedBg(compressedBgSize);

        int res = compress(compressedData.data(), &compressed, 
                        (const Bytef*)level.getWorld().data(), ogLvlSize);

        int resBg = compress(compressedBg.data(), &compressedBgSize, 
                        (const Bytef*)level.getBackground().data(), ogLvlSize);
        
        compressedBg.resize(compressedBgSize);
        compressedData.resize(compressed);

        // TODO: Replace with struct or smth better :P
        auto lvlSize = 
            HEADER_SIZE +
            sizeof(uint32_t) +
            compressed + 
            sizeof(uint32_t) +
            compressedBgSize +
            sizeof(uint32_t) +
            collectibles.size() * (sizeof(float) * 2 + sizeof(CollectibleType));

        auto levelPacket = new char[lvlSize];
        
        levelPacket[0] = Header::LEVEL; 

        *(uint32_t*)(levelPacket + 1) = compressed;
        char* dst = levelPacket + 5;

        memcpy(dst, compressedData.data(), compressed);

        *(uint32_t*)(levelPacket + 5 + compressed) = compressedBgSize;
        char* dstBg = levelPacket + 5 + compressed + 4;

        memcpy(dstBg, compressedBg.data(), compressedBgSize);

        auto i = HEADER_SIZE + sizeof(uint32_t) + compressed + sizeof(uint32_t) + compressedBgSize;

        *(uint32_t*)(levelPacket + i) = collectibles.size();
        i += 4;

        for (const auto& coll : collectibles) {
            *(float*)(levelPacket + i) = coll.pos.x;
            i += 4;
            
            *(float*)(levelPacket + i) = coll.pos.y;
            i += 4;

            *(CollectibleType*)(levelPacket + i) = coll.respawnTime > 0 ? CollectibleType::NONE : coll.type;
            i++;
        }

        sendBytes(levelPacket, lvlSize, true);
        
        auto& pos = level.getRandomSpawn();

        auto& player = level.addPlayer(playerId);
        player.setHat(hat);
        player.setNickname(pack->username);

        player.setPos(pos);

        AddPlayerPacket newPlayerPacket {
            .peerId = playerId,
            .position = pos,
            .hat = hat,
        };
        
        const auto& nickname = player.getNickname();
        std::copy(nickname.begin(), nickname.end(), newPlayerPacket.nickname);
        
        srv.broadcast(newPlayerPacket);

        for (const auto& [id, other] : players) {
            if (id != playerId) {
                AddPlayerPacket playerPacket {
                    .peerId = id,
                    .position = other.getPos(),
                    .hat =  other.getHat(),
                    .isDied = other.isDead(),
                    .hp = other.getHp(),
                    .currentWeapon = other.getCurrentWeapon(),
                };
                
                const auto& otherName = other.getNickname();
                std::copy(otherName.begin(), otherName.end(), playerPacket.nickname);
                
                sendPacketTo(playerPacket);
            } 
        }

        m_loggedIn = true;

        srv.sendServerMessage(std::format("{} joined the server", pack->username));

        delete[] levelPacket;
    } else {
        auto& player = level.getPlayer(playerId);
        switch (header) {
            case Header::MOVE: {
                if (!player.isDead()) {
                    bool shouldExclude = true;

                    MovePacket* pack = reinterpret_cast<MovePacket*>(packet->data);
                    auto x = pack->position.x;
                    auto y = pack->position.y;
                    
                    if (x < 0 || x >= WORLD_SIZE || y >= WORLD_SIZE || y < 0) {
                        auto& pos = level.getRandomSpawn();

                        player.setPos(pos);

                        shouldExclude = false;
                    } else {
                        player.setPos({x, y});
                    }
                    
                    MovePacket movePacket {
                        .id = playerId,
                        .position = player.getPos()
                    };

                    if (shouldExclude) {
                        srv.broadcastWithExclude(movePacket, playerId);
                    } else {
                        srv.broadcast(movePacket, false);
                    }
                }

                break;
            }

            case Header::SHOOT: {
                if (!player.isDead()) {
                    const auto weapon = player.getCurrentWeapon();
                    if (player.getReload(weapon) <= 0) {
                        ShootPacket* pack = reinterpret_cast<ShootPacket*>(packet->data);

                        const auto angle = pack->angle;
                        const auto pos = player.getPos();
                        const Vector2 center{pos.x + PLAYER_SIZE / 2, pos.y + PLAYER_SIZE / 2};
                        const auto size = weaponsSize.at(weapon);
                        const float offsetY = (cosf(angle) < 0 ? size.y : -size.y) / muzzlesOffset.at(weapon);
                        const auto& wpn = weapons.at(weapon);
                        std::uniform_real_distribution<float> spread(-0.1f, 0.1f);
                        const int count = weapon == SHOTGUN ? 3 : 1;
                        
                        if (weapons.at(weapon).bulletsCount == 0) { // knife
                            auto& lvl = srv.getLevel();

                            for (auto& [id, pl] : lvl.getPlayers()) {
                                if (id == getID() || pl.isDead()) continue;

                                auto playerPos = pl.getPos();

                                bool playerLookingAtPl{
                                    (std::cos(angle) >= 0 && playerPos.x >= pos.x) ||
                                    (std::cos(angle) < 0  && playerPos.x <= pos.x)
                                };

                                if (Vector2Distance(playerPos, pos) <= 2.f && playerLookingAtPl) {
                                    lvl.damage(id, pl, getID(), weapons.at(weapon).damage);
                                }
                            }
                        } else { // gun
                            for (int i = 0; i < count; ++i) {
                                const float shotAngle = weapon == SHOTGUN ? angle + spread(level.getGen()) : angle;
                                const float cosA = cosf(shotAngle);
                                const float sinA = sinf(shotAngle);
                                const Vector2 origin{
                                    center.x + size.x * cosA - offsetY * sinA,
                                    center.y + size.x * sinA + offsetY * cosA
                                };
                                Bullet bullet{
                                    origin, {cosA * wpn.bulletSpeed, sinA * wpn.bulletSpeed},
                                    level.nextBulletId(),
                                    0, wpn.lifeTime, playerId, weapon
                                };
                                level.addBullet(bullet);
                                sendBullet(bullet, shotAngle);
                            }
                        }
                        player.setReload(weapon, wpn.reloadTime);
                    }
                }

                break;
            }
            case Header::UPDATEWEAPON: {
                if (!player.isDead()) {
                    UpdateWeaponPacket* pack = reinterpret_cast<UpdateWeaponPacket*>(packet->data);

                    auto index = pack->index;

                    if (index >= WEAPONS_COUNT || player.getCurrentWeapon() == index) {
                        return;
                    }

                    if (player.hasWeapon(index) == false) {
                        for (int i = index; i < WEAPONS_COUNT; i++) {
                            if (player.hasWeapon(i)) {
                                index = (WeaponType) i;
                                break;
                            }   
                        }
                    }
                    
                    if (player.hasWeapon(index) == false) {
                        return;
                    }
                    auto weaponSize = HEADER_SIZE + sizeof(uint8_t) + sizeof(playerId);

                    player.setCurrentWeapon(index);
                    
                    UpdateWeaponPacket updateWeapon {
                        .id = playerId,
                        .index = index,
                    };

                    srv.broadcast(updateWeapon);
                }

                break;
            }

            case Header::UPDATEANGLE: {
                UpdateAnglePacket* pack = reinterpret_cast<UpdateAnglePacket*>(packet->data);

                UpdateAnglePacket anglePacket {
                    .id = playerId,
                    .angle = pack->angle
                };
                
                srv.broadcast(anglePacket, false);

                break;
            }
            
            case Header::MESSAGE: {
                MessagePacket* pack = reinterpret_cast<MessagePacket*>(packet->data);
                srv.sendServerMessage(std::format("<{}> {}", player.getNickname(), pack->message));

                break;
            }

            case Header::THROWGRENADE: {
                const auto grenadeType = player.getGrenade();
                if (!player.isDead() && grenadeType != GRENADE_NONE) {
                    ThrowGrenadePacket* pack = reinterpret_cast<ThrowGrenadePacket*>(packet->data);
                    float angle = pack->angle;


                    auto& stats = grenades.at(grenadeType - 1);
                    
                    Grenade grenade{};
                    std::uniform_real_distribution<float> distr(-0.1f, 0.1f); 

                    angle += distr(level.getGen());
                    
                    const auto pos = player.getPos();
                    grenade.setPos({pos.x + 0.5f, pos.y + 0.5f});
                    grenade.setVelocity({stats.speed * cosf(angle), stats.speed * sinf(angle)});
                    grenade.setId(level.nextGrenadeId());
                    grenade.setGrenadeId(grenadeType);
                    grenade.setLifeTime(stats.lifeTime);
                    grenade.setOwner(playerId);
                    
                    level.addGrenade(grenade);

                    player.setGrenade(GRENADE_NONE);
                    
                    AddGrenadePacket grenadePacket {
                        .angle = angle,
                        .id = grenade.getId(),
                        .position = grenade.getPos(),
                        .velocity = grenade.getVelocity()
                    };


                    srv.broadcast(grenadePacket);
                }
                
                break;
            }

            case Header::REVIVE: {
                if (!player.isDead()) break;

                const auto pos = level.getRandomSpawn();
                player.setPos(pos);
                player.setHp(100);
                player.setDead(false);

                RevivePacket revivePacket {
                    .id = playerId,
                    .position = pos
                };

                srv.broadcast(revivePacket);

                break;
            }

            default:
                break;
        }
    }
}

int Client::sendBytes(const void* data, size_t size, bool reliable) {
    auto enetPacket = enet_packet_create(data, size, reliable ? ENET_PACKET_FLAG_RELIABLE : 0);

    if (!enetPacket) return 0;
    if (enet_peer_send(m_peer, reliable ? 0 : 1, enetPacket) == 0) return 1;

    enet_packet_destroy(enetPacket);
    return 0;
}
