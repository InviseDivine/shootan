#include <ClientLevel.hpp>
#include <cmath>
#include <Game.hpp>
#include <ResourceManager.hpp>

#define ONSCREEN(maxX, maxY, minX, minY, x, y) (y >= minY && y <= maxY && x >= minX && x <= maxX)

void ClientLevel::drawBlock(Block block, int x, int y, Color color) const {
    auto& rm = ResourceManager::get();

    rm.drawBlockWorld(block, {(float)x, (float)y}, color);
}

void ClientLevel::drawPlayer(const Player& player, Vector2 pos, float angle, bool showWeapon) const {
    auto& rm = ResourceManager::get();
    const bool flip = angle < -90.f || angle >= 90.f;

    rm.drawSpriteFromSheet(PLAYER_SPRITE, {pos.x, pos.y, 1.f, 1.f}, {0, 0}, 0, WHITE, flip);

    const auto hat = player.getHat();

    if (hat != NONE_HAT) {
        const auto sprite = rm.getHatSprite(hat);
        const auto offset = rm.getHatPos(hat);
        const auto size = rm.getSpriteSize(sprite);

        rm.drawSpriteFromSheet(sprite, {
            pos.x + offset.x / 8, pos.y + offset.y / 8, size.x / 8, size.y / 8
        }, {0, 0}, 0, WHITE, flip);
    }

    if (showWeapon) rm.drawWeaponPlayer(player.getCurrentWeapon(), angle, pos, WHITE, flip);
}

void ClientLevel::showExplosion(Vector2 pos) {
    m_explosions.emplace_back(pos, GetTime());
}

void ClientLevel::render() {
    auto& game = Game::get();

    const auto& camera = game.getCamera();
    Vector2 min = GetScreenToWorld2D({0.f, 0.f}, camera);
    Vector2 max = GetScreenToWorld2D({(float)GetScreenWidth(), (float)GetScreenHeight()}, camera);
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

    const float offset = 0.12f * (1.f - std::cos(static_cast<float>(GetTime())));

    for (const auto& coll : m_collectibles) {
        rm.drawCollectible(coll.type, {coll.pos.x, coll.pos.y + offset}, WHITE);
    }
    

    for (const auto& entity : m_entities) {
        const auto pos = entity->getPos();

        if (!ONSCREEN(max.x, max.y, min.x, min.y, pos.x, pos.y)) {
            continue;
        }

        const auto* bullet = dynamic_cast<const Bullet*>(entity.get());
        if (bullet) {
            rm.drawSpriteFromSheet(BULLET_SPRITE, {pos.x, pos.y, 0.3f, 0.2f}, {0, 0}, bullet->getAngle(), WHITE);
        } else if (const auto* grenade = dynamic_cast<const Grenade*>(entity.get())) {
            rm.drawSpriteFromSheet(GRENADE_SPRITE, {pos.x, pos.y, 0.5f, 0.5f});
        }
    }
    
    const double now = GetTime();
    constexpr double frameTime = 3.0 / TICKS;
    constexpr float size = 64.f * zoom;

    std::erase_if(m_explosions, [now](const auto& effect) {
        return now - effect.second >= 5 * frameTime;
    });

    const auto texture = rm.getGrenadeEffect();

    for (const auto& [pos, start] : m_explosions) {
        const int frame = static_cast<int>((now - start) / frameTime);
        DrawTexturePro(texture, {32.f * frame, 0, 32, 32}, {pos.x, pos.y, size, size}, {size / 2, size / 2}, 0.f, WHITE);
    }

    if (game.getEditor()) {
        for (const auto& coll : m_collectibles) {
            const auto pos = coll.pos;

            if (ONSCREEN(max.x, max.y, min.x, min.y, pos.x, pos.y)) {
                DrawRectangleLinesEx({pos.x, pos.y, 1.f, 1.f}, 0.2f, MAROON);
            }
        }

        for (auto& [x, y] : m_respawnPoints) {
            if (ONSCREEN(max.x, max.y, min.x, min.y, x, y)) {
                DrawRectangleLinesEx({x, y, 1.f, 1.f}, 0.2f, MAROON);
            }
        }
    }
}
