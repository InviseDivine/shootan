#include "Gamemode.hpp"
#include <Types.hpp>

class Zombiemode : public Gamemode {
public:
    void onTick(Level& lvl, LevelEvents& events) override;
    bool canHit(Level& lvl, EntityType from, EntityType to) override;

protected:
    int m_wave = 1;
    int m_ticksUntilNextWave = TICKS * 10;
    bool m_waveStarted = false;
};