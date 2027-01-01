#pragma once

class Level;
class LevelEvents;

enum class EntityType { PLAYER, ZOMBIE };

class Gamemode {
public:
    virtual ~Gamemode() = default;
    
    virtual void onTick(Level& lvl, LevelEvents& events) = 0;
    virtual bool canHit(Level& lvl, EntityType from, EntityType to) = 0;
};