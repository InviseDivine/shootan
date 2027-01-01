#pragma once

#include <Gamemode.hpp>

class Deathmatch : public Gamemode {
public:
    using Gamemode::Gamemode;
    
    std::string_view getName() const override { return "Deathmatch"; }
    void onKill(DamagableEntity& killer, DamagableEntity& victim) override;
    void onRestart() override;

private:
    int m_scoreLimit = 10;
};
