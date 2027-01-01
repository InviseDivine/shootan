#include <Player.hpp>
#include <Level.hpp>
#include <algorithm>
#include <cmath>

void Player::onTick(Level& level) {
    // TODO: redo with .
    static constexpr Motion walking{{PLAYER_SIZE, PLAYER_SIZE}, 0.02f, {0.89f, 0.98f}, 0.01f, false};
    static constexpr Motion climbing{{PLAYER_SIZE, PLAYER_SIZE}, 0.f, {0.f, 0.f}, 0.f, false};

    m_onGround = moveBody(level, m_onLadder ? climbing : walking);
    m_coyoteTime = m_onGround ? 60.f : std::max(0.f, m_coyoteTime - 10.f);
}

void Player::applyInput(const Level& level, const std::array<bool, MovementType::COUNT>& input) {
    if (!m_onLadder) {  
        if (input[LEFT]) m_velocity.x = std::max(-0.175f, m_velocity.x - 0.03f);
        if (input[RIGHT]) m_velocity.x = std::min(0.175f, m_velocity.x + 0.03f);

        if (input[UP] || input[DOWN]) {
            const int column = level.ladderColumn(m_pos);

            if (column >= 0) {
                m_onLadder = true;
                m_pos.x = static_cast<float>(column);
                m_velocity = {};
            }
        }
    } else {
        if (input[UP] && level.GetBlock(int(m_pos.x), int(std::ceil(m_pos.y - 1))) == LADDER)
            m_velocity.y = -0.2f;

        if (input[DOWN] && level.GetBlock(int(m_pos.x), int(std::floor(m_pos.y + 1))) == LADDER)
            m_velocity.y = 0.2f;
    }

    if (input[JUMP] && (m_coyoteTime > 0.f || m_onLadder)) {
        m_onLadder = false;
        m_coyoteTime = 0.f;
        m_velocity.y = -0.3f;
    }
}

void Player::tickReloads() {
    for (auto& ticks : m_reload) {
        if (ticks > 0) ticks -= 1.f;
    }
}
