#pragma once

#include <string_view>

class Level;
class Player;
class DamagableEntity;

class Gamemode {
public:
    explicit Gamemode(Level& level) : m_level(level) {}
    virtual ~Gamemode() = default;

    virtual std::string_view getName() const = 0;
    virtual void onStart() {}
    virtual void onTick() {}
    virtual void onEnd() {}
    virtual void onRestart() { onStart(); }

    virtual void onPlayerJoin(Player&) {}
    virtual void onPlayerLeave(Player&) {}
    virtual void onPlayerSpawn(Player&) {}

    virtual bool canDamage(const DamagableEntity&, const DamagableEntity&) const { return true; }
    virtual int modifyDamage(const DamagableEntity&, const DamagableEntity&, int amount) const { return amount; }
    virtual void onDamage(DamagableEntity&, DamagableEntity&, int) {}
    virtual void onKill(DamagableEntity&, DamagableEntity&) {}
    virtual bool canRespawn(const Player&) const { return true; }
    virtual bool autoRespawn() const { return false; }

protected:
    Level& m_level;
};
