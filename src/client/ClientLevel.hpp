#pragma once
#include <Level.hpp>
#include <raylib.h>

class ClientLevel : public Level {
public:
    void render() const;
    void drawBlock(Block block, int x, int y, Color color = WHITE) const;
};
