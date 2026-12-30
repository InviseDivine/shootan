#include <ClientLevel.hpp>
#include <cmath>
#include <Game.hpp>
#include <ResourceManager.hpp>

#define ONSCREEN(maxX, maxY, minX, minY, x, y) (y >= minY && y <= maxY && x >= minX && x <= maxX)

void ClientLevel::drawBlock(Block block, int x, int y, Color color) const {
    auto& rm = ResourceManager::get();

    rm.drawBlockWorld(block, {(float)x, (float)y}, color);
}

void ClientLevel::render() const {
    auto& game = Game::get();

    Vector2 min = GetScreenToWorld2D({0.f, 0.f}, game.getCamera());
    Vector2 max = GetScreenToWorld2D({(float)GetScreenWidth(), (float)GetScreenHeight()}, game.getCamera());
    auto& rm = ResourceManager::get();

    for (int y = min.y; y < max.y; y++) {
        for (int x = min.x; x < max.x; x++) {
            auto block = GetBackgroundBlock(x, y);

            if (block) {
                drawBlock((Block)(block - 1), x, y, GRAY);
            }  
        }
    }

    for (int y = min.y; y < max.y; y++) {
        for (int x = min.x; x < max.x; x++) {
            auto block = GetBlock(x, y);

            if (block) {
                drawBlock((Block)(block - 1), x, y);
            }  
        }
    }

    for (auto& bullet : m_bullets) {
        if (ONSCREEN(max.x, max.y, min.x, min.y, bullet.pos.x, bullet.pos.y)) {
            rm.drawSpriteFromSheet(BULLET_SPRITE, {bullet.pos.x, bullet.pos.y, 0.3f, 0.2f}, {0, 0}, bullet.angle, WHITE);
        }
    }
    
    const float offset = 0.12f * (1.f - std::cos(static_cast<float>(GetTime())));
    for (const auto& coll : m_collectibles) {
        rm.drawCollectible(coll.type, {coll.pos.x, coll.pos.y + offset}, WHITE);
    }

    for (auto& grenade : m_grenades) {
        rm.drawSpriteFromSheet(GRENADE_SPRITE, {grenade.pos.x, grenade.pos.y, 0.5f, 0.5f});
    }
    
    if (game.getEditor()) {
        for (auto& [x, y] : m_respawnPoints) {
            if (ONSCREEN(max.x, max.y, min.x, min.y, x, y)) {
                DrawRectangleLinesEx({x, y, 1.f, 1.f}, 0.2f, MAROON);
            }
        }
    }
}
