#pragma once

#include <DamagableEntity.hpp>

class Player : public DamagableEntity {
public:
    Team getTeam() const override { return Team::Survivors; }
    void onTick(Level& level) override;
    void applyInput(const Level& level, const std::array<bool, MovementType::COUNT>& input);

    Hat getHat() const { return m_hat; }
    void setHat(Hat value) { m_hat = value; }
    Player* asPlayer() override { return this; }
    void recordKill(const Player& victim) {
        if (&victim != this) ++m_score;
        else if (m_score > 0) --m_score;
    }
    WeaponType getCurrentWeapon() const { return m_currentWeapon; }
    void setCurrentWeapon(WeaponType value) { m_currentWeapon = value; }
    const std::string& getNickname() const { return m_nickname; }
    void setNickname(const std::string& value) { m_nickname = value; }
    bool isOnGround() const { return m_onGround; }
    void setOnGround(bool value) { m_onGround = value; }
    float getCoyoteTime() const { return m_coyoteTime; }
    void setCoyoteTime(float value) { m_coyoteTime = value; }
    int getScore() const { return m_score; }
    void setScore(int value) { m_score = value; }
    float getAngle() const { return m_angle; }
    void setAngle(float value) { m_angle = value; }
    GrenadeType getGrenade() const { return m_grenade; }
    void setGrenade(GrenadeType value) { m_grenade = value; }
    bool isOnLadder() const { return m_onLadder; }
    void setOnLadder(bool value) { m_onLadder = value; }
    Vector2 getPrevPosition() const { return m_prevPosition; }
    void setPrevPosition(Vector2 value) { m_prevPosition = value; }

    bool hasWeapon(size_t index) const { return m_inventory.at(index); }
    void setWeaponOwned(WeaponType type, bool owned) { m_inventory.at(type) = owned; }
    void resetInventory() { m_inventory = {true}; }
    float getReload(WeaponType type) const { return m_reload.at(type); }
    void setReload(WeaponType type, float ticks) { m_reload.at(type) = ticks; }
    void resetReloads() { m_reload = {}; }
    void tickReloads();

private:

    Hat m_hat = Hat::NONE_HAT;
    WeaponType m_currentWeapon = WeaponType::GUN;

    std::string m_nickname = "";

    std::array<bool, WEAPONS_COUNT> m_inventory = { true, false, false, true };

    bool m_onGround = true;
    float m_coyoteTime = 120.f;

    int m_score = 0;

    std::array<float, WEAPONS_COUNT> m_reload = { 0 };

    float m_angle = 0.f;

    GrenadeType m_grenade = GrenadeType::GRENADE_NONE;

    bool m_onLadder = false;

    Vector2 m_prevPosition{};
};
