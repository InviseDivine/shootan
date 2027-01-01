#pragma once

class Level;
class LevelEvents;

class DamagableEntity;

class Gamemode {
public:
    virtual ~Gamemode() = default;
    
    virtual void onTick(Level& lvl, LevelEvents& events) = 0;
    virtual bool canHit(DamagableEntity& from, DamagableEntity& to) const = 0;
    virtual bool isZombieMode() const { return false; }
};