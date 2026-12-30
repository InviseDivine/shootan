#include <Level.hpp>
#include <Weapons.hpp>
#include <Collisions.hpp>
#include <format>
#include <fstream>
#include <cmath>
#include <cstring>
#include <zlib.h>

#define Vector2Equal(a, b) (a.x == b.x && a.y == b.y)

bool CheckCollisionPlayerPoint(Vector2 point, const Player& player) {
    return point.x >= player.x && point.x < player.x + 1.f && point.y >= player.y && point.y < player.y + 1.f;
}

Level::Level() : m_gen(std::random_device{}()), m_scoreLimit(10) {}

Level::Level(LevelEvents& events) : Level() {
    m_events = &events;
}

bool VectorsNear(Vector2 a, Vector2 b) {
    bool nearX = std::abs(a.x - b.x) <= 1e-6f * std::max({1.f, std::abs(a.x), std::abs(b.x)});
    bool nearY = std::abs(a.y - b.y) <= 1e-6f * std::max({1.f, std::abs(a.y), std::abs(b.y)});


    return nearX && nearY;
}


void Level::clearLevel() {
    m_world.fill(AIR);
    m_background.fill(AIR);
    m_collectibles.clear();
    m_respawnPoints.clear();
    m_grenades.clear();
    m_bullets.clear();
}

// Жалкая попытка убрать повторяющийся код
// ------
using Layer = std::array<uint8_t, WORLD_SIZE * WORLD_SIZE>;

uint8_t readBlock(const Layer& layer, int x, int y) {
    if (x >= WORLD_SIZE || y >= WORLD_SIZE) return AIR;
    return layer[std::max(0, y) * WORLD_SIZE + std::max(0, x)];
}

void writeBlock(Layer& layer, Block block, int x, int y) {
    if (x >= 0 && x < WORLD_SIZE && y >= 0 && y < WORLD_SIZE) {
        layer[y * WORLD_SIZE + x] = block;
    }
}


uint8_t Level::GetBlock(int x, int y) const {
    return readBlock(m_world, x, y);
}

uint8_t Level::GetBackgroundBlock(int x, int y) const {
    return readBlock(m_background, x, y);
}

void Level::setBlock(Block block, int x, int y) {
    writeBlock(m_world, block, x, y);
}

void Level::setBackgroundBlock(Block block, int x, int y) {
    writeBlock(m_background, block, x, y);
}

// ------

bool Level::loadFromPacket(const uint8_t* bytes, size_t length) {
    if (!bytes || length < HEADER_SIZE + 4 || *bytes != Header::LEVEL) return false;
    const auto* end = bytes + length;
    bytes++;

    uint32_t size;
    std::memcpy(&size, bytes, 4);
    bytes += 4;
    if (size > end - bytes) return false;

    std::vector<Bytef> decompressedData(WORLD_SIZE * WORLD_SIZE);
    std::vector<Bytef> compressedData;
    compressedData.insert(compressedData.begin(), bytes, bytes + size);

    uLongf uncomp = WORLD_SIZE * WORLD_SIZE;
    int res = uncompress(decompressedData.data(), &uncomp, compressedData.data(), size);
    if (res != Z_OK || uncomp != decompressedData.size()) return false;
    bytes += size;

    if (end - bytes < 4) return false;
    uint32_t bgSize;
    std::memcpy(&bgSize, bytes, 4);
    bytes += 4;
    if (bgSize > end - bytes) return false;

    std::vector<Bytef> decompressedBg(WORLD_SIZE * WORLD_SIZE);
    std::vector<Bytef> compressedBg;
    compressedBg.insert(compressedBg.begin(), bytes, bytes + bgSize);

    uLongf uncompBg = WORLD_SIZE * WORLD_SIZE;
    int resBg = uncompress(decompressedBg.data(), &uncompBg, compressedBg.data(), bgSize);
    if (resBg != Z_OK || uncompBg != decompressedBg.size()) return false;
    bytes += bgSize;

    if (end - bytes < 4) return false;
    uint32_t collectiblesSize;
    std::memcpy(&collectiblesSize, bytes, 4);
    bytes += 4;

    if (collectiblesSize > (end - bytes) / (2 * sizeof(float) + 1)) return false;
    std::vector<Collectible> items;
    items.reserve(collectiblesSize);
    for (uint32_t i = 0; i < collectiblesSize; i++) {
        float x, y;
        std::memcpy(&x, bytes, 4);
        bytes += 4;
        std::memcpy(&y, bytes, 4);
        bytes += 4;

        auto type = *bytes;
        bytes++;
        if (!std::isfinite(x) || !std::isfinite(y) || type >= COLLECTIBLIES_COUNT) return false;
        items.push_back({{x, y}, (CollectibleType) type, 0, y});
    }

    std::copy(decompressedData.begin(), decompressedData.end(), m_world.begin());
    std::copy(decompressedBg.begin(), decompressedBg.end(), m_background.begin());
    m_collectibles.swap(items);
    return true;
}

CollectibleType Level::getCollectible(Vector2 pos) const {
    for (const auto& item : m_collectibles) {
        if (VectorsNear(pos, item.pos)) return item.type;
    }

    return CollectibleType::NONE;
}

bool Level::containsCollectible(Vector2 pos) const {
    return std::ranges::any_of(m_collectibles, [pos](const auto& item) {
        return Vector2Equal(pos, item.pos);
    });
}

void Level::addCollectible(Collectible coll) {
    coll.newY = coll.pos.y;
    m_collectibles.push_back(coll);
}

void Level::editCollectible(Vector2 pos, CollectibleType type) {
    for (auto& item : m_collectibles) {
        if (Vector2Equal(pos, item.pos)) {
            item.type = type;
            return;
        }
    }
}

void Level::removeCollectible(Vector2 pos) {
    std::erase_if(m_collectibles, [pos](const auto& item) { return Vector2Equal(pos, item.pos); });
}

bool Level::containsSpawnpoint(Vector2 pos) const {
    return std::ranges::any_of(m_respawnPoints, [pos](Vector2 point) { return Vector2Equal(pos, point); });
}

void Level::removeSpawnpoint(Vector2 pos) {
    std::erase_if(m_respawnPoints, [pos](Vector2 point) { return VectorsNear(pos, point); });
}

void Level::removeBullet(uint32_t id) {
    std::erase_if(m_bullets, [id](const Bullet& bullet) { return bullet.id == id; });
}

void Level::removeGrenade(uint32_t id) {
    std::erase_if(m_grenades, [id](const Grenade& grenade) { return grenade.id == id; });
}

void Level::updatePrediction() {
    for (auto& bullet : m_bullets) {
        bullet.pos.x += bullet.velocity.x;
        bullet.pos.y += bullet.velocity.y;
    }

    for (auto& grenade : m_grenades) {
        const auto type = grenade.grenadeId == GRENADE_NONE ? GRENADE_COMMON : grenade.grenadeId;
        moveGrenade(grenade, grenades.at(type - 1).burstRadius, 25);
    }
}

bool Level::collect(uint32_t id, Player& player, CollectibleType type) {
    switch (type) {
        case MEDKIT:
            if (player.hp >= 100) return false;
            player.hp = std::min(100, player.hp + 15);
            m_events->onHealthChanged(id, player.hp);
            break;

        case SHOTGUN_COLLECT:
        case SNIPER_COLLECT: {
            auto weapon = type == SHOTGUN_COLLECT ? SHOTGUN : SNIPER_RIFLE;
            if (player.inventory.at(weapon)) return false;
            player.inventory.at(weapon) = true;
            m_events->onWeaponAdded(id, weapon);
            break;
        }

        case GRENADE_COLLECT:
            if (player.grenade != GRENADE_NONE) return false;
            player.grenade = GRENADE_COMMON;
            m_events->onGrenadeAdded(id, player.grenade);
            break;

        default:
            return false;
    }

    return true;
}

void Level::restartGame() {
    for (auto& [id, player] : m_players) {
        player.score = 0;

        auto pos = getRandomSpawn();
        player.x = pos.x;
        player.y = pos.y;
        
        m_events->onPlayerMoved(id, pos);
        
        player.inventory = {true};
        player.reload = {};
        player.hp = 100;
        player.currentWeapon = WeaponType::GUN;
        
        m_events->onRoundChanged(0);
    }
}

void Level::damage(uint32_t id, Player& victim, uint32_t ownerId, int amount, float restartDelay) {
    auto owner = m_players.find(ownerId);
    if (owner == m_players.end()) return;

    auto& attacker = owner->second;
    victim.hp -= amount;
    m_events->onDamageDealt(ownerId, id, amount);

    if (victim.hp > 0) {
        m_events->onHealthChanged(id, victim.hp);
        return;
    }

    victim.isDied = true;
    
    if (!m_roundEnd) {
        if (ownerId == id) {
            if (attacker.score > 0) --attacker.score;
            m_events->onMessage(std::format("{} killed himself with grenade", attacker.nickname));
        } else {
            ++attacker.score;
            m_events->onMessage(std::format("{} killed by {}", victim.nickname, attacker.nickname));
        }

        m_events->onScoreChanged(ownerId, id, attacker.score);
    }

    if (ownerId != id && attacker.score >= m_scoreLimit) {
        m_events->onRoundChanged(ownerId);
        m_events->onMessage(std::format("{} wins!", attacker.nickname));
        m_roundEnd = true;
        m_ticksEnd = restartDelay;
    }
}

void Level::update() {
    if (!m_events) return;

    if (m_ticksEnd > 0) {
        m_ticksEnd -= 1.f;
    } else if (m_roundEnd) {
        restartGame();
        m_roundEnd = false;
    }

    for (auto& coll : m_collectibles) {
        for (auto& [id, player] : m_players) {
            if (coll.respawnTime > 0) {
                if (coll.isSent) {
                    m_events->onCollectibleChanged(coll.pos, CollectibleType::NONE);
                    coll.isSent = false;
                }

                coll.respawnTime -= 1.f;
                continue;
            }

            if (!player.isDied && CheckCollisionPlayerPoint(coll.pos, player)) {
                if (!collect(id, player, coll.type)) continue;
                coll.respawnTime = 600.f;
            }

            if (!coll.isSent) {
                m_events->onCollectibleChanged(coll.pos, coll.type);
                coll.isSent = true;
            }
        }
    }

    std::erase_if(m_bullets, [&](Bullet& bullet) {
        for (auto& [id, player] : m_players) {
            if (bullet.owner != id && !player.isDied && CheckCollisionPlayerPoint(bullet.pos, player)) {
                damage(id, player, bullet.owner, weapons.at(bullet.weaponId).damage, 10 * TICKS);
                m_events->onBulletRemoved(bullet.id);
                return true;
            }

            auto block = GetBlock(bullet.pos.x, bullet.pos.y);
            
            if (bullet.lifeTime <= 0 || (block && block != LADDER)) {
                m_events->onBulletRemoved(bullet.id);
                return true;
            }
        }

        bullet.pos.x += bullet.velocity.x;
        bullet.pos.y += bullet.velocity.y;
        bullet.lifeTime -= 1.f;
        
        return false;
    });

    for (auto& [id, player] : m_players) {
        for (auto& reload : player.reload) {
            if (reload > 0) reload -= 1.f;
        }
    }

    std::erase_if(m_grenades, [&](Grenade& grenade) {
        const auto& stats = grenades.at(grenade.grenadeId - 1);

        moveGrenade(grenade, stats.burstRadius, 10);
        
        grenade.lifeTime -= 1.f;
        if (grenade.lifeTime > 0) return false;

        int minY = grenade.pos.y - stats.burstRadius;
        int minX = grenade.pos.x - stats.burstRadius;
        int maxY = grenade.pos.y + stats.burstRadius;
        int maxX = grenade.pos.x + stats.burstRadius;
        
        for (int y = minY; y < maxY; ++y) {
            for (int x = minX; x < maxX; ++x) {
                for (auto& [id, player] : m_players) {
                    if (!player.isDied && int(player.x) == x && int(player.y) == y) {
                        damage(id, player, grenade.owner, stats.damage, 500.f);
                    }
                }
            }
        }
        
        m_events->onGrenadeRemoved(grenade.id);
        return true;
    });
}

void Level::moveGrenade(Grenade& grenade, int radius, size_t maxBlocks) {
    grenade.velocity.y += 0.02f;

    auto blocks = getBlocksAround(grenade.pos, radius, maxBlocks);
    Rectangle box{grenade.pos.x, grenade.pos.y, 0.5f, 0.5f};

    float x = grenade.velocity.x;
    for (auto block : blocks) {
        x = ClipX({block.x, block.y, 1.f, 1.f}, box, x);
    }

    float nextX = grenade.pos.x + x;
    if (nextX >= 0 && nextX < WORLD_SIZE - 1) {
        box.x = grenade.pos.x = nextX;
    }

    float y = grenade.velocity.y;
    for (auto block : blocks) {
        y = ClipY({block.x, block.y, 1.f, 1.f}, box, y);
    }

    grenade.pos.y += y;
    
    if (grenade.velocity.x != x) grenade.velocity.x *= -1;
    if (grenade.velocity.x > -0.05f && grenade.velocity.x < 0.05f) grenade.velocity.x = 0;
    
    grenade.velocity.x *= 0.95f;
    grenade.velocity.y *= 0.99f;
}

bool Level::read(const std::string& filepath) {
    std::ifstream world(filepath, std::ios::binary);

    if (world) {
        world.read(reinterpret_cast<char*>(m_world.data()), WORLD_SIZE * WORLD_SIZE);
        world.read(reinterpret_cast<char*>(m_background.data()), WORLD_SIZE * WORLD_SIZE); 

        uint32_t collSize = 0;

        world.read(reinterpret_cast<char*>(&collSize), sizeof(collSize));

        m_collectibles.resize(collSize);

        world.read(reinterpret_cast<char*>(m_collectibles.data()), collSize * sizeof(Collectible));

        uint32_t spawnpointSize = 0;

        world.read(reinterpret_cast<char*>(&spawnpointSize), sizeof(spawnpointSize));

        m_respawnPoints.resize(spawnpointSize);

        world.read(reinterpret_cast<char*>(m_respawnPoints.data()), spawnpointSize * sizeof(Vector2));
        world.close();

        for (auto& coll : m_collectibles) {
            coll.newY = coll.pos.y;
        }
    }

    return world.good();
}

bool Level::write(const std::string& filepath) const {
    std::ofstream world(filepath, std::ios::binary);

    if (world) {
        uint32_t collSize = (uint32_t)m_collectibles.size();
        uint32_t spawnSize = (uint32_t)m_respawnPoints.size();

        world.write(reinterpret_cast<const char*>(m_world.data()), WORLD_SIZE * WORLD_SIZE);
        world.write(reinterpret_cast<const char*>(m_background.data()), WORLD_SIZE * WORLD_SIZE);
        world.write(reinterpret_cast<const char*>(&collSize), sizeof(collSize));
        world.write(reinterpret_cast<const char*>(m_collectibles.data()), m_collectibles.size() * sizeof(Collectible));
        world.write(reinterpret_cast<const char*>(&spawnSize), sizeof(spawnSize));
        world.write(reinterpret_cast<const char*>(m_respawnPoints.data()), m_respawnPoints.size() * sizeof(Vector2));
        
        world.close();
    }
    
    return world.good();
}

std::vector<Vector2> Level::getBlocksAround(Vector2 pos, int radius, size_t maxBlocks) {
    std::vector<Vector2> blocksAround;

    for (int yy = (int)pos.y - radius; yy <= (int)(pos.y + radius); yy++) {
        for (int xx = (int)pos.x - radius; xx <= (int)(pos.x + radius); xx++) {
            if (GetBlock(xx, yy)) {
                if (GetBlock(xx, yy) == LADDER) {
                    continue;
                }
                
                if (blocksAround.size() >= maxBlocks) {
                    break;
                } 

                blocksAround.push_back(Vector2 {(float)xx, (float)yy});
            }
        }
    }

    return blocksAround;
}
