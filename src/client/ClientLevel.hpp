#pragma once
#include <Level.hpp>
#include <raylib.h>

class ClientLevel : public Level {
public:
    void render();
    void showExplosion(Vector2 pos);
    void drawBlock(Block block, int x, int y, Color color = WHITE) const;
    
private:
    std::vector<std::pair<Vector2, double>> m_explosions;
};
