#include <Bullet.hpp>

Bullet::Bullet(Vector2 pos, Vector2 velocity,
    uint32_t id, float angle, float lifeTime,
    uint32_t owner, uint8_t weaponId, bool isOwnerPlayer)
    : m_id(id), m_angle(angle), m_lifeTime(lifeTime),
    m_owner(owner), m_weaponId(weaponId), m_isOwnerPlayer(isOwnerPlayer) {
    m_pos = pos;
    m_velocity = velocity;
}

void Bullet::onTick(Level&) {
    translate(m_velocity);
}
