#pragma once
#include <array>
#include <cstdint>
#include <Types.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <raylib.h>
#include <raymath.h>
#include <algorithm>

#define PACK_INDEX(x, y, width) y * width + x

class Level {
public:
    void update();
    void render();

    void clearLevel();
    
    // TODO: move code to .cpp
    inline uint8_t GetBlock(int x, int y) {
        int convX = std::max(0, x);
        int convY = std::max(0, y);

        if ((convX < WORLD_SIZE && convY < WORLD_SIZE)) {
            return m_world.at(PACK_INDEX(convX, convY, WORLD_SIZE));
        } else {
            return AIR;
        }
    }

    inline uint8_t GetBackground(int x, int y) {
        int convX = std::max(0, x);
        int convY = std::max(0, y);

        if ((convX < WORLD_SIZE && convY < WORLD_SIZE)) {
            return m_background.at(PACK_INDEX(convX, convY, WORLD_SIZE));
        } else {
            return AIR;
        }
    }

    inline uint8_t GetBackgroundBlock(int x, int y) {
        int convX = std::max(0, x);
        int convY = std::max(0, y);

        if ((convX < WORLD_SIZE && convY < WORLD_SIZE)) {
            return m_background.at(PACK_INDEX(convX, convY, WORLD_SIZE));
        } else {
            return AIR;
        }
    }

    inline void setBackgroundBlock(Block block, int x, int y) {
        if (x >= 0 && x < WORLD_SIZE && y >= 0 && y < WORLD_SIZE) {
            m_background.at(PACK_INDEX(x, y, WORLD_SIZE)) = block; 
        } 
    }

    inline void setBlock(Block block, int x, int y) { 
        printf("set block");
        if (x >= 0 && x < WORLD_SIZE && y >= 0 && y < WORLD_SIZE) {
            m_world.at(PACK_INDEX(x, y, WORLD_SIZE)) = block;
        } 
    } 
    CollectibleType getCollectible(Vector2 pos) {
        for (int i = 0; i < m_collectiblies.size(); i++) {
            auto& col = m_collectiblies.at(i);

            if (Vector2Equals(pos, col.pos)) {
                return col.type;
            }
        }

        return CollectibleType::NONE;
    }

    void addCollectible(Collectible coll) { m_collectiblies.push_back(coll); }
    void editCollectible(Vector2 pos, CollectibleType type) {        
        for (int i = 0; i < m_collectiblies.size(); i++) {
            auto& coll = m_collectiblies.at(i);
            auto& pss = coll.pos;      

            if (pss.x == pos.x && pss.y == pos.y) {
                coll.type = type;
                break;
            }
        }
    }
    void removeCollectible(Vector2 pos) {   
        std::erase_if(m_collectiblies, [&pos](Collectible coll) { 
            return coll.pos.x == pos.x && coll.pos.y == pos.y;
        });     
    }

    bool containsCollectible(Vector2 pos) {
        for (int i = 0; i < m_collectiblies.size(); i++) {
            if (m_collectiblies.at(i).pos.x == pos.x && m_collectiblies.at(i).pos.y == pos.y) {
                return true;
            }
        }

        return false;
    }

    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE>& getWorld() { return m_world; }
    void setWorld(std::vector<uint8_t> data) { std::copy(data.begin(), data.end(), m_world.begin()); }
    void setBackground(std::vector<uint8_t> data) { std::copy(data.begin(), data.end(), m_background.begin()); }

    void addBullet(Bullet bullet) { m_bullets.push_back(bullet); }
    void removeBullet(uint32_t index) {
        std::erase_if(m_bullets, [&index](Bullet blt) { 
            return blt.id == index;
        });
    }

    bool containsSpawnpoint(Vector2 pos) {   
        for (int i = 0; i < m_respawnPoints.size(); i++) {
            if (m_respawnPoints.at(i).x == pos.x && m_respawnPoints.at(i).y == pos.y) {
                return true;
            }
        }

        return false;
    }

    void setSpawnpoint(Vector2 pos) {
        m_respawnPoints.push_back(pos);
    }

    void removeSpawnpoint(Vector2 pos) {
        std::erase_if(m_respawnPoints, [&pos](Vector2 spawn) { 
            return Vector2Equals(pos, spawn);
        });
    }

    std::vector<Vector2>& getSpawnpoints() { return m_respawnPoints; }
    void drawBlock(Block block, int x, int y, Color color = WHITE);
    
    void read();
    void write();

    void addGrenade(Grenade grenade) { m_grenades.push_back(grenade); }
    void removeGrenade(uint32_t id) {
        auto grenade = std::find_if(m_grenades.begin(), m_grenades.end(), [id](Grenade it) {
            return it.id == id;
        });

        if (grenade != m_grenades.end()) {
            m_grenadesEffect.push_back({grenade->pos, 0});
            m_grenades.erase(grenade);
        }
    }

    std::vector<Vector2> getBlocksAround(Vector2 pos, int radius);
private:
    struct GrenadeEffect {
        Vector2 pos      = { 0 };
        int animationPos = 0;
    };

    std::vector<GrenadeEffect> m_grenadesEffect;

    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_world;
    std::array<uint8_t, WORLD_SIZE * WORLD_SIZE> m_background;

    std::vector<Vector2> m_respawnPoints;
    std::vector<Bullet> m_bullets;
    std::vector<Collectible> m_collectiblies;
    std::vector<Grenade> m_grenades;
};