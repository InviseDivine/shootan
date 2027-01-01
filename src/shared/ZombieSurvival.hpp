#pragma once

#include <Gamemode.hpp>
#include <cstdint>

class ZombieSurvival final : public Gamemode {
public:
    using Gamemode::Gamemode;
    
    std::string_view getName() const override { return "Zombie Survival"; }
    
    void onStart() override;
    void onTick() override;
    void onRestart() override;
    void onPlayerJoin(Player&) override;
    void onPlayerLeave(Player&) override;
    bool canDamage(const DamagableEntity& attacker, const DamagableEntity& victim) const override;
    bool canRespawn(const Player&) const override;
    bool autoRespawn() const override { return true; }

private:
    enum class State { WaitingForPlayers, Countdown, Fighting, GameOver };
    State m_state = State::WaitingForPlayers;
    uint32_t m_wave = 0;
    uint32_t m_timer = 0;

    void startCountdown(uint32_t seconds);
    void startWave();
    void spawnZombie();
    void finishWave();
    void gameOver();
};
