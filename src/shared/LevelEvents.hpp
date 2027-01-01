#pragma once

#include <Types.hpp>
#include <Bullet.hpp>
#include <Zombie.hpp>

class LevelEvents {
public:
    virtual ~LevelEvents() = default;

    virtual void onPlayerMoved(uint32_t id, Vector2 position) = 0;
    virtual void onBulletRemoved(uint32_t bulletId) = 0;
    virtual void onWeaponAdded(uint32_t recipient, WeaponType type) = 0;
    virtual void onCollectibleChanged(Vector2 position, CollectibleType type) = 0;
    virtual void onScoreChanged(uint32_t killerId, uint32_t deadId, int score, bool isKillerPlayer = true) = 0;
    virtual void onHealthChanged(uint32_t id, int hp, bool isDamagedPlayer) = 0;
    virtual void onDamageDealt(uint32_t recipient, uint32_t damageReceiver, int damage, bool isOwnerPlayer) = 0;
    virtual void onRoundChanged(bool ended, uint32_t winner) = 0;
    virtual void onPlayerRespawned(uint32_t id, Vector2 position) = 0;
    virtual void onGrenadeAdded(uint32_t recipient, GrenadeType type) = 0;
    virtual void onGrenadeRemoved(uint32_t grenadeId) = 0;
    virtual void onMessage(std::string message) = 0;
    virtual void onBulletAdd(Bullet& bullet, float angle) = 0;
    virtual void onZombieAdd(uint32_t id, Zombie& zombie) = 0;
    virtual void onZombieRemove(uint32_t id) = 0;
    virtual void onZombieMoved(uint32_t id, Vector2 position) = 0;
};
