#include "Gamemode.hpp"

class Deathmatch : public Gamemode {
public:
    void onTick(Level& lvl, LevelEvents& events) override {}
    bool canHit(Level& lvl, EntityType from, EntityType to) override;
};