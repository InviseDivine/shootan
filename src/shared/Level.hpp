#pragma once

#include "Entity.hpp"
#include "Types.hpp"
#include "Zombie.hpp"
#include <Bullet.hpp>
#include <Grenade.hpp>
#include <LevelEvents.hpp>
#include <Player.hpp>
#include <cstdint>
#include <utility>
#include <unordered_map>
#include <random>
#include <optional>
#include <cstddef>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <memory>
#include <raymath.h>
#include <ranges>
#include <Gamemode.hpp>
#include <Types.hpp>

// TODO: Server properties
constexpr int restartDelay = 10 * TICKS;

class Level {
public:
    Level();
    explicit Level(LevelEvents& events);
    Level(Level&&) = delete;
    Level& operator=(Level&&) = delete;
    const Gamemode& getGamemode() const { return *m_gamemode; }
    
    bool autoRespawn() const { return m_events ? m_gamemode->autoRespawn() : m_autoRespawn; }
    bool roundEnded() const { return m_roundEnd; }
    void endRound(const Player* winner = nullptr);
    void broadcastMessage(std::string message);
    void clearEnemies();
    size_t countAlivePlayers() const;
    bool requestRespawn(Player& player);
    void respawn(Player& player);
    void clearProjectiles() { m_bullets.clear(); m_grenades.clear(); }

    auto& getPlayers() { return m_players; }
    Player* findPlayer(uint32_t id) {
        auto it = m_players.find(id);
        return it == m_players.end() ? nullptr : &it->second;
    }
    Zombie* findZombie(uint32_t id) {
        auto it = m_enemies.find(id);
        return it == m_enemies.end() ? nullptr : &*it->second;
    }
    
    Player& getPlayer(uint32_t id) { return m_players.at(id); }
    Player& addPlayer(uint32_t id, Player player = {});
    void removePlayer(uint32_t id);
    void rekeyPlayer(uint32_t oldId, uint32_t newId) {
        auto node = m_players.extract(oldId);
        node.key() = newId;
        node.mapped().m_id = newId;
        m_players.insert(std::move(node));
    }
    bool damage(DamagableEntity& attacker, DamagableEntity& victim, int amount);

    template<class Visitor>
    bool visitTargets(Visitor visit) {
        for (auto& [id, player] : m_players)
            if (!player.isDead() && visit(player)) return true;

        for (auto& [id, zombie] : m_enemies)
            if (!zombie->isDead() && visit(*zombie)) return true;

        return false;
    }

    void update();

    void updatePrediction();
    void clearLevel();

    // Returns new zombie id
    uint32_t addZombie(std::unique_ptr<Zombie> zombie) {
        auto id = nextZombieId();

        addZombie(id, std::move(zombie));
        if (m_events) m_events->onZombieAdd(id, *m_enemies[id]);

        return id;
    }

    void addZombie(uint32_t id, std::unique_ptr<Zombie> zombie) {
        zombie->m_id = id;
        m_enemies.emplace(id, std::move(zombie));
    }

    void removeZombie(uint32_t id) { m_enemies.erase(id); }

    std::unordered_map<uint32_t, std::unique_ptr<Zombie>>& getEnemies() {
        return m_enemies;
    }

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
    void addBullet(Bullet bullet) {
        m_bullets.push_back(std::move(bullet));
    }

    void onBulletAdd(Bullet& bullet, float angle) {
        m_events->onBulletAdd(bullet, angle);
    }

    std::unordered_map<uint32_t, Player>::iterator findNearestPlayer(Vector2 pos) {
        auto nearest = m_players.end();
        float best = 0.f;

        for (auto it = m_players.begin(); it != m_players.end(); ++it) {
            if (it->second.isDead()) continue;

            const auto distance = Vector2DistanceSqr(pos, it->second.getPos());
            
            if (nearest == m_players.end() || distance < best) {
                nearest = it;
                best = distance;
            }
        }
        
        return nearest;
    }
    void addGrenade(Grenade grenade) { m_grenades.push_back(std::move(grenade)); }

    void setSpawnpoint(Vector2 pos) { m_respawnPoints.push_back(pos); }

    std::vector<Vector2>& getSpawnpoints() { return m_respawnPoints; }

    Vector2& getRandomSpawn() {
        std::uniform_int_distribution<int> distrib(0, m_respawnPoints.size() - 1);

        return m_respawnPoints.at(distrib(m_gen));
    }

    uint32_t nextBulletId() { return m_nextBulletId++; }
    uint32_t nextGrenadeId() { return m_nextGrenadeId++; }
    uint32_t nextZombieId() { return m_nextZombieId++; }

    bool read(const std::string& filepath = "world.dat");
    bool write(const std::string& filepath = "world.dat") const;

    std::mt19937& getGen() { return m_gen; }

    void addEnemy(EnemyType type) {};
    void spawnEnemies() {};

    bool getMode() { return m_zombieMode; }
protected:
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_world{};
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_background{};

    std::vector<Bullet> m_bullets;
    std::vector<Grenade> m_grenades;
    std::vector<Collectible> m_collectibles;
    std::vector<Vector2> m_respawnPoints;

private:
    LevelEvents* m_events = nullptr;

    void onZombieMove(Vector2 pos, uint32_t id) {
        m_events->onZombieMoved(id, pos);
    }

    void restartRound();
    void updateEnemies();
    void updateCollectibles();
    void updateBullets();
    void updateGrenades();
    void removeDeadEnemies();
    bool collect(uint32_t id, Player& player, CollectibleType type);
    bool isSolid(int x, int y) const;
    float clipX(Rectangle box, float dx) const;
    float clipY(Rectangle box, float dy) const;

    std::unordered_map<uint32_t, Player> m_players;
    uint32_t m_nextBulletId{};
    uint32_t m_nextGrenadeId{};
    std::mt19937 m_gen;
    bool m_autoRespawn{};
    bool m_roundEnd{};
    uint32_t m_ticksEnd{};

    std::unordered_map<uint32_t, std::unique_ptr<Zombie>> m_enemies;
    uint32_t m_nextZombieId = 0;

    std::unique_ptr<Gamemode> m_gamemode;
};
