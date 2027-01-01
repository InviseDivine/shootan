#pragma once
#include <Level.hpp>
#include <raylib.h>
#include <utility>
#include <vector>

class ClientLevel : public Level {
public:
    void reset() { clearLevel(); m_explosions.clear(); }
    void render();
    void showExplosion(Vector2 pos);
    void drawPlayer(const Player& player, Vector2 pos, float angle, bool showWeapon = true) const;
    void drawZombie(const Zombie& zombie, Vector2 pos, bool showWeapon = true) const;
    void drawBlock(Block block, int x, int y, Color color = WHITE) const;

private:
    std::vector<std::pair<Vector2, double>> m_explosions;
};
