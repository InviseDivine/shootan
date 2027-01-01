#pragma once

#include <Entity.hpp>
#include <algorithm>
#include <cstdint>

class Player;

enum class Team { Survivors, Infected };

class DamagableEntity : public Entity {
public:
    uint32_t getId() const { return m_id; }
    int getHp() const { return m_hp; }
    void setHp(int hp) { m_hp = std::max(0, hp); }
    bool isDead() const { return m_hp == 0; }

    virtual int damage(int amount) {
        const int lost = std::clamp(amount, 0, m_hp);
        m_hp -= lost;
        return lost;
    }

    virtual Team getTeam() const = 0;
    virtual Player* asPlayer() { return nullptr; }

private:
    // level is friend of damagable entity so it can access entity id
    friend class Level;

    uint32_t m_id{};
    int m_hp = 100;
};
