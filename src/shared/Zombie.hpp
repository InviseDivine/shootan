#pragma once

#include "Types.hpp"
#include <DamagableEntity.hpp>

enum EnemyState {
    SEARCH = 0,
    FOLLOW,
    ATTACK,
    RUN
};

class Zombie : public DamagableEntity {
public:
    Zombie(Vector2 size, EnemyType type = EnemyType::ZOMBIE, 
        Vector2 pos = { 0 }, Hat hat = Hat::NONE_HAT, WeaponType weapon = WeaponType::GUN, float speedX = 0.03f)
        : m_weapon(weapon), m_hat(hat),
          m_size(size), m_type(type), m_speedX(speedX) {
            m_pos = pos;
          }
    Team getTeam() const override { return Team::Infected; }
    void onTick(Level& level) override;

    virtual void findTarget(Level& level);
    virtual void attack(Level& level);
    virtual void follow(Level& level);
    virtual void run(Level& level);

    WeaponType getWeapon() const { return m_weapon; }
    Hat getHat() const { return m_hat; }
    EnemyType getType() const { return m_type; }
    EnemyState getState() const { return m_state; }
protected:
    EnemyState m_state = EnemyState::SEARCH;
    uint32_t m_followId = 0;
    WeaponType m_weapon;
    Hat m_hat;
    Vector2 m_size;
    bool m_onGround;
    bool m_onLadder;
    int m_attackTicks = 0;
    EnemyType m_type;
    float m_speedX;
};
