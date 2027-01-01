#include <Level.hpp>
#include <Weapons.hpp>
#include <format>
#include <fstream>
#include <cmath>
#include <cstring>
#include <zlib.h>

#define Vector2Equal(a, b) (a.x == b.x && a.y == b.y)

bool CheckCollisionEntityPoint(Vector2 point, const Entity& entity) {
    const auto pos = entity.getPos();
    return point.x >= pos.x && point.x < pos.x + 1.f && point.y >= pos.y && point.y < pos.y + 1.f;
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
    m_bullets.clear();
    m_grenades.clear();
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
        items.push_back({{x, y}, (CollectibleType) type, 0, false});
    }

    std::copy(decompressedData.begin(), decompressedData.end(), m_world.begin());
    std::copy(decompressedBg.begin(), decompressedBg.end(), m_background.begin());
    m_collectibles.swap(items);

    std::memcpy(&m_zombieMode, bytes, 1);
    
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
    std::erase_if(m_bullets, [id](const Bullet& bullet) { return bullet.getId() == id; });
}

std::optional<Vector2> Level::removeGrenade(uint32_t id) {
    const auto it = std::ranges::find(m_grenades, id, &Grenade::getId);
    if (it == m_grenades.end()) return std::nullopt;

    const auto pos = it->getPos();
    m_grenades.erase(it);
    return pos;
}

void Level::updatePrediction() {
    for (auto& bullet : m_bullets) bullet.onTick(*this);
    for (auto& grenade : m_grenades) grenade.onTick(*this);
}

bool Level::collect(uint32_t id, Player& player, CollectibleType type) {
    switch (type) {
        case MEDKIT: {
            const auto hp = player.getHp();

            if (hp >= 100) return false;

            const auto healed = std::min(100, hp + 15);

            player.setHp(healed);
            m_events->onHealthChanged(id, healed, true);

            break;
        }

        case SHOTGUN_COLLECT:
        case SNIPER_COLLECT: {
            auto weapon = type == SHOTGUN_COLLECT ? SHOTGUN : SNIPER_RIFLE;

            if (player.hasWeapon(weapon)) return false;

            player.setWeaponOwned(weapon, true);
            m_events->onWeaponAdded(id, weapon);
            break;
        }

        case GRENADE_COLLECT:
            if (player.getGrenade() != GRENADE_NONE) return false;

            player.setGrenade(GRENADE_COMMON);
            m_events->onGrenadeAdded(id, GRENADE_COMMON);

            break;

        default:
            return false;
    }

    return true;
}

void Level::restartGame() {
    for (auto& [id, player] : m_players) {
        player.setScore(0);

        auto pos = getRandomSpawn();
        player.setPos(pos);

        m_events->onPlayerMoved(id, pos);

        player.resetInventory();
        player.resetReloads();
        player.setHp(100);
        player.setCurrentWeapon(WeaponType::GUN);

        m_events->onRoundChanged(0);
    }
}

void Level::damage(uint32_t id, bool isOwnerPlayer,
    Entity& victim, uint32_t ownerId, int amount) {
    if (m_zombieMode) {
        const auto hp = victim.getHp() - amount;

        victim.setHp(hp);
        if (isOwnerPlayer) {
            m_events->onDamageDealt(ownerId, id, amount, isOwnerPlayer);
        }

        if (hp > 0) {
            m_events->onHealthChanged(id, hp, !isOwnerPlayer);
            return;
        }

        if (isOwnerPlayer) {
            removeZombie(id);
            m_events->onZombieRemove(id);

            auto owner = m_players.find(ownerId);
            if (owner == m_players.end()) return;
            m_events->onScoreChanged(ownerId, id, owner->second.getScore(), false);
        } else { // if owner isnt player then owner zombie because players cant damage themself in zombie mode
            auto* plr = dynamic_cast<Player*>(&victim);
            plr->setDead(true);
            m_events->onScoreChanged(ownerId, id, plr->getScore(), false);
        }
    } else {
        auto owner = m_players.find(ownerId);
        if (owner == m_players.end()) return;

        auto& attacker = owner->second;
        const auto hp = victim.getHp() - amount;

        victim.setHp(hp);
        m_events->onDamageDealt(ownerId, id, amount, true);

        if (hp > 0) {
            m_events->onHealthChanged(id, hp, true);
            return;
        }

        auto* plr = dynamic_cast<Player*>(&victim);
        plr->setDead(true);

        const auto& attackerName = attacker.getNickname();
        auto score = attacker.getScore();

        if (!m_roundEnd) {
            if (ownerId == id) {
                if (score > 0) attacker.setScore(--score);
                m_events->onMessage(std::format("{} killed himself with grenade", attackerName));
            } else {
                attacker.setScore(++score);
                m_events->onMessage(std::format("{} killed by {}", plr->getNickname(), attackerName));
            }

            m_events->onScoreChanged(ownerId, id, score);
        }

        if (ownerId != id && score >= m_scoreLimit) {
            m_events->onRoundChanged(ownerId);
            m_events->onMessage(std::format("{} wins!", attackerName));
            m_roundEnd = true;
            m_ticksEnd = restartDelay;
        }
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

    if (m_zombieMode) {
        if (!m_paused) {
            if (!m_waveStarted) {
                m_ticksUntilWave--;
                
                if (m_ticksUntilWave <= 0) {
                    const int enemyCount = m_wave * 2;

                    for (int i = 0; i < enemyCount; i++) {
                        auto id = nextZombieId();

                        // temp
                        std::discrete_distribution<int> dist({
                            70,
                            20,
                            10
                        });
                        
                        WeaponType weaponId = (WeaponType)dist(m_gen);
                        std::uniform_real_distribution<float> distSpeed(0.125f, 0.180f);

                        auto zombie = std::make_unique<Zombie>(Vector2{1.f, 1.f}, 
                            ZOMBIE, getRandomSpawn(), (Hat)((int)weaponId + 1), 
                            weaponId, distSpeed(m_gen)
                        );

                        addZombie(id, std::move(zombie));
                        m_events->onZombieAdd(id, *m_enemies[id]);
                    }

                    m_waveStarted = true;
                    m_events->onMessage(std::format("Wave started!"));
                } else {
                    float ticks = (float)m_ticksUntilWave / (float)TICKS;

                    if (ticks == (int)ticks) {
                        m_events->onMessage(std::format("Wave starts in {}", (int)ticks));
                    }
                }
            } else {
                if (m_enemies.size() == 0) {
                    m_waveStarted = false;
                    m_ticksUntilWave = 30 * TICKS;
                    m_wave++;
                    m_nextZombieId = 0;
                    m_events->onMessage(std::format("Wave {}", m_wave));
                } else {
                    for (auto& [id, zombie] : m_enemies) {
                        printf("%f %f %d \n", zombie->getPos().x, zombie->getPos().y, zombie->getState());
                        zombie->onTick(*this);

                        onZombieMove(zombie->getPos(), id);
                    }
                }
            }
        }
    }

    for (auto& coll : m_collectibles) {
        if (coll.respawnTime > 0) {
            coll.respawnTime -= 1.f;
            if (coll.respawnTime > 0) continue;

            m_events->onCollectibleChanged(coll.pos, coll.type);
        }

        for (auto& [id, player] : m_players) {
            if (player.isDead() || !CheckCollisionEntityPoint(coll.pos, player)) continue;
            if (!collect(id, player, coll.type)) continue;

            coll.respawnTime = 600.f;
            m_events->onCollectibleChanged(coll.pos, CollectibleType::NONE);
            break;
        }
    }

    std::erase_if(m_bullets, [&](Bullet& bullet) {
        const auto pos = bullet.getPos();
        const auto ownerId = bullet.getOwner();
        const auto bulletId = bullet.getId();
        const auto lifeTime = bullet.getLifeTime();

        if (m_zombieMode) {
            if (bullet.getIsOwnerPlayer()) {
                for (auto& [id, zombie] : m_enemies) {
                    if (CheckCollisionEntityPoint(pos, *zombie)) {
                        damage(id, true, *zombie, bullet.getOwner(), weapons.at(bullet.getWeaponId()).damage);
                        m_events->onBulletRemoved(bulletId);
                        return true;
                    }
                }
            } else {
                for (auto& [id, player] : m_players) {
                    if (!player.isDead() && CheckCollisionEntityPoint(pos, player)) {
                        damage(id, false, player, bullet.getOwner(), weapons.at(bullet.getWeaponId()).damage);
                        m_events->onBulletRemoved(bulletId);
                        return true;
                    }
                }
            }
        } else { // PVP
            for (auto& [id, player] : m_players) {
                if (ownerId != id && !player.isDead() && CheckCollisionEntityPoint(pos, player)) {
                    damage(id, true, player, ownerId, weapons.at(bullet.getWeaponId()).damage);
                    m_events->onBulletRemoved(bulletId);
                    return true;
                }
            }
        }

        if (lifeTime <= 0 || isSolid(int(pos.x), int(pos.y))) {
            m_events->onBulletRemoved(bulletId);
            return true;
        }

        bullet.onTick(*this);
        bullet.setLifeTime(lifeTime - 1.f);

        return false;
    });

    for (auto& [id, player] : m_players) {
        player.tickReloads();
    }

    std::erase_if(m_grenades, [&](Grenade& grenade) {
        const auto& stats = grenades.at(grenade.getGrenadeId() - 1);

        grenade.onTick(*this);

        const auto remaining = grenade.getLifeTime() - 1.f;
        grenade.setLifeTime(remaining);
        if (remaining > 0) return false;

        const auto pos = grenade.getPos();
        const auto ownerId = grenade.getOwner();

        const int minX = int(pos.x - stats.burstRadius);
        const int maxX = int(pos.x + stats.burstRadius);
        const int minY = int(pos.y - stats.burstRadius);
        const int maxY = int(pos.y + stats.burstRadius);

        for (auto& [id, player] : m_players) {
            if (player.isDead()) continue;

            const auto playerPos = player.getPos();
            const int x = int(playerPos.x);
            const int y = int(playerPos.y);
            if (x < minX || x >= maxX || y < minY || y >= maxY) continue;

            damage(id, true, player, ownerId, stats.damage);
        }

        m_events->onGrenadeRemoved(grenade.getId());
        return true;
    });
}

bool Level::isSolid(int x, int y) const {
    if (x < 0 || y < 0) return false;
    const auto block = GetBlock(x, y);
    return block != AIR && block != LADDER;
}

int Level::ladderColumn(Vector2 pos) const {
    int right = int(std::ceil(pos.x));
    int left = int(std::floor(pos.x));

    if (GetBlock(right, int(std::ceil(pos.y))) == LADDER) return right;
    if (GetBlock(left, int(std::floor(pos.y))) == LADDER) return left;

    return -1;
}

float Level::clipX(Rectangle box, float dx) const {
    if (dx == 0.f) return 0.f;

    const bool right = dx > 0.f;
    const float edge = right ? box.x + box.width : box.x;
    const int top = int(std::floor(box.y));
    const int bottom = int(std::ceil(box.y + box.height)) - 1;
    const int step = right ? 1 : -1;
    const int start = right ? int(std::ceil(edge)) : int(std::floor(edge));
    const int end = right ? int(std::ceil(edge + dx)) : int(std::floor(edge + dx));

    for (int line = start; line != end; line += step) {
        const int x = right ? line : line - 1;
        if (x < 0 || x >= WORLD_SIZE) break;
        if (isSolid(x, top) || (bottom != top && isSolid(x, bottom))) return line - edge;
    }

    return dx;
}

float Level::clipY(Rectangle box, float dy) const {
    if (dy == 0.f) return 0.f;

    const bool down = dy > 0.f;
    const float edge = down ? box.y + box.height : box.y;
    const int left = int(std::floor(box.x));
    const int right = int(std::ceil(box.x + box.width)) - 1;
    const int step = down ? 1 : -1;
    const int start = down ? int(std::ceil(edge)) : int(std::floor(edge));
    const int end = down ? int(std::ceil(edge + dy)) : int(std::floor(edge + dy));

    for (int line = start; line != end; line += step) {
        const int y = down ? line : line - 1;
        if (y < 0 || y >= WORLD_SIZE) break;
        if (isSolid(left, y) || (right != left && isSolid(right, y))) return line - edge;
    }

    return dy;
}

Vector2 Level::clipMovement(Rectangle box, Vector2 delta) const {
    delta.x = clipX(box, delta.x);
    const float nextX = box.x + delta.x;
    if (nextX < 0.f || nextX >= WORLD_SIZE - 1) delta.x = 0.f;

    box.x += delta.x;
    delta.y = clipY(box, delta.y);
    return delta;
}

bool Level::read(const std::string& filepath) {
    std::ifstream world(filepath, std::ios::binary | std::ios::ate);
    if (!world) return false;
    const std::streamoff fileSize = world.tellg();
    world.seekg(0);

    decltype(m_world) blocks;
    decltype(m_background) background;
    world.read(reinterpret_cast<char*>(blocks.data()), blocks.size());
    world.read(reinterpret_cast<char*>(background.data()), background.size());

    uint32_t count;
    if (!world.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    const std::streamoff start = world.tellg();

    // Older maps stored an extra float (newY) before isSent.
    uint32_t spawnCount;
    size_t stride = sizeof(Collectible);
    for (;; stride += sizeof(float)) {
        const auto offset = start + std::streamoff(count * stride);
        if (offset > fileSize || stride > sizeof(Collectible) + sizeof(float)) return false;
        world.seekg(offset);
        if (!world.read(reinterpret_cast<char*>(&spawnCount), sizeof(spawnCount))) return false;
        if (fileSize - offset == std::streamoff(sizeof(spawnCount) + spawnCount * sizeof(Vector2))) break;
    }

    std::vector<Vector2> spawns(spawnCount);
    world.read(reinterpret_cast<char*>(spawns.data()), spawns.size() * sizeof(Vector2));
    world.seekg(start);
    std::vector<Collectible> items(count);
    if (stride == sizeof(Collectible)) {
        world.read(reinterpret_cast<char*>(items.data()), items.size() * sizeof(Collectible));
    } else {
        for (auto& item : items) {
            world.read(reinterpret_cast<char*>(&item), offsetof(Collectible, isSent));
            world.ignore(sizeof(float));
            world.read(reinterpret_cast<char*>(&item.isSent), sizeof(bool));
            world.ignore(sizeof(Collectible) - offsetof(Collectible, isSent) - sizeof(bool));
        }
    }
    if (!world) return false;

    m_world = blocks;
    m_background = background;
    m_collectibles.swap(items);
    m_respawnPoints.swap(spawns);
    return true;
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
