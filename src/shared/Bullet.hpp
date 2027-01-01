#pragma once

#include <Entity.hpp>

class Bullet : public Entity {
public:
    void onTick(Level&) override;

    Bullet() = default;
    Bullet(Vector2 pos, Vector2 velocity, uint32_t id,
        float angle, float lifeTime = 0.f,
        uint32_t owner = 0, uint8_t weaponId = 0, bool isOwnerPlayer = true);

    uint32_t getId() const { return m_id; }
    void setId(uint32_t value) { m_id = value; }
    float getAngle() const { return m_angle; }
    void setAngle(float value) { m_angle = value; }
    float getLifeTime() const { return m_lifeTime; }
    void setLifeTime(float value) { m_lifeTime = value; }
    uint32_t getOwner() const { return m_owner; }
    void setOwner(uint32_t value) { m_owner = value; }
    uint8_t getWeaponId() const { return m_weaponId; }
    void setWeaponId(uint8_t value) { m_weaponId = value; }
    bool getIsOwnerPlayer() { return m_isOwnerPlayer; }
private:
    uint32_t m_id{};

    float m_angle{};

    float m_lifeTime{};

    uint32_t m_owner{};

    bool m_isOwnerPlayer{};
    uint8_t m_weaponId{};
};
