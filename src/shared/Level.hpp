#pragma once

#include <Bullet.hpp>
#include <Grenade.hpp>
#include <LevelEvents.hpp>
#include <Player.hpp>
#include <memory>
#include <unordered_map>
#include <random>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>
#include <array>
#include <algorithm>

class Level {
public:
    Level();
    explicit Level(LevelEvents& events);

    auto& getPlayers() { return m_players; }
    Player* findPlayer(uint32_t id) {
        auto it = m_players.find(id);
        return it == m_players.end() ? nullptr : &it->second;
    }
    Player& getPlayer(uint32_t id) { return m_players.at(id); }
    Player& addPlayer(uint32_t id, Player player = {}) {
        return m_players.try_emplace(id, std::move(player)).first->second;
    }
    void removePlayer(uint32_t id) { m_players.erase(id); }
    
    void update();

    void updatePrediction();
    void clearLevel();

    Vector2 clipMovement(Rectangle box, Vector2 delta) const;
    int ladderColumn(Vector2 pos) const;
    uint8_t GetBlock(int x, int y) const;
    uint8_t GetBackgroundBlock(int x, int y) const;
    void setBlock(Block block, int x, int y);
    void setBackgroundBlock(Block block, int x, int y);
    bool loadFromPacket(const uint8_t* bytes, size_t length);

    CollectibleType getCollectible(Vector2 pos) const;
    bool containsCollectible(Vector2 pos) const;
    void addCollectible(Collectible coll);
    void editCollectible(Vector2 pos, CollectibleType type);
    void removeCollectible(Vector2 pos);

    bool containsSpawnpoint(Vector2 pos) const;
    void removeSpawnpoint(Vector2 pos);
    void removeBullet(uint32_t id);
    std::optional<Vector2> removeGrenade(uint32_t id);

    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE>& getWorld() { return m_world; }
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE>& getBackground() { return m_background; }

    std::vector<Collectible>& getCollectibles() { return m_collectibles; }
    void addBullet(Bullet bullet) { m_entities.push_back(std::make_unique<Bullet>(std::move(bullet))); }
    void addGrenade(Grenade grenade) { m_entities.push_back(std::make_unique<Grenade>(std::move(grenade))); }
    
    void setSpawnpoint(Vector2 pos) { m_respawnPoints.push_back(pos); }

    std::vector<Vector2>& getSpawnpoints() { return m_respawnPoints; }

    Vector2& getRandomSpawn() { 
        std::uniform_int_distribution<int> distrib(0, m_respawnPoints.size() - 1);

        return m_respawnPoints.at(distrib(m_gen)); 
    }

    uint32_t nextBulletId() { return m_nextBulletId++; }
    uint32_t nextGrenadeId() { return m_nextGrenadeId++; }

    bool read(const std::string& filepath = "world.dat");
    bool write(const std::string& filepath = "world.dat") const;

    std::mt19937& getGen() { return m_gen; }

protected:
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_world{};
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_background{};

    std::vector<std::unique_ptr<Entity>> m_entities;
    std::vector<Collectible> m_collectibles;
    std::vector<Vector2> m_respawnPoints;

private:
    LevelEvents* m_events = nullptr;

    void restartGame();
    bool collect(uint32_t id, Player& player, CollectibleType type);
    void damage(uint32_t id, Player& victim, uint32_t ownerId, int amount, float restartDelay);
    bool isSolid(int x, int y) const;
    float clipX(Rectangle box, float dx) const;
    float clipY(Rectangle box, float dy) const;

    std::unordered_map<uint32_t, Player> m_players;
    uint32_t m_nextBulletId{};
    uint32_t m_nextGrenadeId{};
    std::mt19937 m_gen;
    uint32_t m_scoreLimit;
    bool m_roundEnd{};
    float m_ticksEnd{};
};
