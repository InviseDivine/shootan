#include "Gamemode.hpp"

class Deathmatch : public Gamemode {
public:
    void onTick(Level& lvl, LevelEvents& events) override {}
    bool canHit(DamagableEntity& from, DamagableEntity& to) const override;
};