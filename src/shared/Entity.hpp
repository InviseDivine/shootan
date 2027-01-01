#pragma once

#include <Types.hpp>

class Level;

class Entity {
public:
    virtual ~Entity() = default;
    virtual void onTick(Level&) {}

    Vector2 getPos() const { return m_pos; }
    void setPos(Vector2 value) { m_pos = value; }
    Vector2 getVelocity() const { return m_velocity; }
    void setVelocity(Vector2 value) { m_velocity = value; }
protected:
    Vector2 m_pos{};
    Vector2 m_velocity{};

    struct Motion {
        Vector2 size;
        float gravity;
        Vector2 drag;
        float stopSpeed;
        bool bounceX;
    };

    // ...and its too
    int m_hp = 100;

    void translate(Vector2 delta);
    bool moveBody(const Level& level, const Motion& motion);
};
