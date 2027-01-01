#include <Entity.hpp>
#include <Level.hpp>
#include <cmath>

void Entity::translate(Vector2 delta) {
    m_pos.x += delta.x;
    m_pos.y += delta.y;
}

bool Entity::moveBody(const Level& level, const Motion& motion) {
    m_velocity.y += motion.gravity;
    
    const auto delta = level.clipMovement(Rectangle{m_pos.x, m_pos.y, motion.size.x, motion.size.y}, m_velocity);
    translate(delta);

    const bool onGround = m_velocity.y > 0.f && delta.y != m_velocity.y;

    if (delta.x != m_velocity.x) m_velocity.x = motion.bounceX ? -m_velocity.x : 0.f;
    if (delta.y != m_velocity.y) m_velocity.y = 0.f;
    
    if (std::abs(m_velocity.x) < motion.stopSpeed) m_velocity.x = 0.f;
    
    m_velocity.x *= motion.drag.x;
    m_velocity.y *= motion.drag.y;
    
    return onGround;
}
