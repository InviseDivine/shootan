#pragma once

#include <Entity.hpp>

class Grenade : public Entity {
public:
    void onTick(const Level& level) override;

    uint32_t getId() const { return m_id; }
    void setId(uint32_t value) { m_id = value; }
    GrenadeType getGrenadeId() const { return m_grenadeId; }
    void setGrenadeId(GrenadeType value) { m_grenadeId = value; }
    uint32_t getOwner() const { return m_owner; }
    void setOwner(uint32_t value) { m_owner = value; }
    float getLifeTime() const { return m_lifeTime; }
    void setLifeTime(float value) { m_lifeTime = value; }

private:
    uint32_t m_id{};
    GrenadeType m_grenadeId{};
    uint32_t m_owner{};

    float m_lifeTime{};
};
