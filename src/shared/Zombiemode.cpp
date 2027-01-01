#include "Zombiemode.hpp"
#include "Gamemode.hpp"
#include "LevelEvents.hpp"
#include <Level.hpp>
#include <format>

void Zombiemode::onTick(Level& lvl, LevelEvents& events) {
    if (m_ticksUntilNextWave > 0) {
        m_ticksUntilNextWave--;

        if (m_ticksUntilNextWave % TICKS == 0) {
            events.onMessage(std::format("Wave starts in {}", m_ticksUntilNextWave / TICKS));
        }
    }

    if (m_ticksUntilNextWave == 0 && !m_waveStarted) {
        m_waveStarted = true;

        const int enemyCount = m_wave * 2;

        for (int i = 0; i < enemyCount; i++) {
            // temp
            std::discrete_distribution<int> dist({
                70,
                20,
                10
            });
            
            WeaponType weaponId = (WeaponType)dist(lvl.getGen());
            std::uniform_real_distribution<float> distSpeed(0.125f, 0.180f);

            auto zombie = std::make_unique<Zombie>(Vector2{1.f, 1.f}, 
                ZOMBIE, lvl.getRandomSpawn(), (Hat)((int)weaponId + 1), 
                weaponId, distSpeed(lvl.getGen())
            );

            auto id = lvl.addZombie(std::move(zombie));
        }

        events.onMessage(std::format("Wave started! Added {} zombies", enemyCount));
        return;
    }

    // Should be in callback "onFrag" or something
    if (m_waveStarted && lvl.getEnemies().size() == 0) {
        m_waveStarted = false;
        m_ticksUntilNextWave = 30 * TICKS;
        m_wave++;
        events.onMessage(std::format("Wave {}", m_wave));
    }
}

bool Zombiemode::canHit(Level& lvl, EntityType from, EntityType to) {
    if (from == EntityType::PLAYER && to == EntityType::ZOMBIE) return true;
    if (from == EntityType::ZOMBIE && to == EntityType::PLAYER) return true;

    return false;
}