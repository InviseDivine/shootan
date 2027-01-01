#include "Types.hpp"
#include <Zombie.hpp>
#include <Level.hpp>
#include <raymath.h>
#include "Weapons.hpp"
#include <cstdint>

constexpr int shootRange = 10;

void Zombie::onTick(Level &level) {
    static const Motion walking {
        .size = m_size,
        .gravity = 0.02f,
        .drag = {0.89f, 0.98f},
        .stopSpeed = 0.01f,
        .bounceX = false
    };

    switch(m_state) {
        case SEARCH: {
            findTarget(level);
            break;
        }

        case ATTACK: {
            if (m_attackTicks <= 0) {
                attack(level);
                m_attackTicks = weapons.at(m_weapon).reloadTime * 2;
            }
            break;
        }

        case FOLLOW: {
            follow(level);
            break;
        }

        case RUN: {
            run(level);
            break;
        }

        default:
            break;
    }

    if (m_attackTicks > 0) {
        m_attackTicks--;
    }

    m_onGround = moveBody(level, walking);
}

void Zombie::follow(Level &level) {
    auto player = level.findPlayer(m_followId);

    if (player != nullptr && !player->isDead()) {
        const auto pos = player->getPos();
        const auto enemyPos = getPos();
        const int direction = pos.x > enemyPos.x ? 1 : -1;

        if (direction == -1) m_velocity.x = std::max(-m_speedX, m_velocity.x - 0.03f);
        if  (direction == 1) m_velocity.x = std::min( m_speedX, m_velocity.x + 0.03f);

        if (level.GetBlock(enemyPos.x + 1 * direction, enemyPos.y) && m_onGround) {
            m_onLadder = false;
            m_velocity.y = -0.3f;
        }

        if (Vector2Distance(pos, enemyPos) < shootRange) {
            m_state = EnemyState::ATTACK;
        }
    } else {
        m_followId = 0;
        m_state = EnemyState::SEARCH;
    }
}

void Zombie::findTarget(Level &level) {
    auto it = level.findNearestPlayer(getPos());

    if (it != level.getPlayers().end() && !it->second.isDead()) {
        m_followId = it->first;
        m_state = EnemyState::FOLLOW;
    }
}

void Zombie::run(Level &level) {
    // TODO: Implement
}

// NOTE: Repeat code
void Zombie::attack(Level &level) {
    const auto& player = level.findPlayer(m_followId);
    
    if (player != nullptr && !player->isDead()) {
        if (Vector2Distance(player->getPos(), getPos()) >= shootRange) {
            m_state = EnemyState::FOLLOW;
        } else {
            const auto enemyPos = getPos();

            const Vector2 gunPos = {enemyPos.x + m_size.x / 2, enemyPos.y + m_size.y / 2};
            const auto direction = Vector2Subtract({player->getPos().x + PLAYER_SIZE / 2, player->getPos().y + PLAYER_SIZE / 2}, gunPos);
            const float angle = atan2f(direction.y, direction.x);

            const auto size = weaponsSize.at(m_weapon);
            const float offsetY = (cosf(angle) < 0 ? size.y : -size.y) / muzzlesOffset.at(m_weapon);
            const auto& wpn = weapons.at(m_weapon);
            std::uniform_real_distribution<float> spread(-0.05f, 0.05f);
            std::uniform_real_distribution<float> spreadShotgun(-0.1f, 0.1f);

            const int count = m_weapon == SHOTGUN ? 3 : 1;

            for (int i = 0; i < count; ++i) {
                const float shotAngle = m_weapon == SHOTGUN ? angle + spreadShotgun(level.getGen()) : angle + spread(level.getGen());
                const float cosA = cosf(shotAngle);
                const float sinA = sinf(shotAngle);
                const Vector2 origin{
                    gunPos.x + size.x * cosA - offsetY * sinA,
                    gunPos.y + size.x * sinA + offsetY * cosA
                };

                Bullet bullet{
                    origin, {cosA * wpn.bulletSpeed, sinA * wpn.bulletSpeed},
                    level.nextBulletId(),
                    0, wpn.lifeTime, getId(), m_weapon, false
                };

                level.addBullet(bullet);
                level.onBulletAdd(bullet, angle);
            }
        }
    } else {
        m_followId = 0;
        m_state = EnemyState::SEARCH;
    }
}
