#include <Deathmatch.hpp>
#include <Level.hpp>
#include <format>

void Deathmatch::onKill(DamagableEntity& killer, DamagableEntity& victim) {
    auto* player = killer.asPlayer();
    auto* killed = victim.asPlayer();
    if (!player || !killed) return;

    player->recordKill(*killed);
    if (player == killed) {
        m_level.broadcastMessage(std::format("{} died by suicide", player->getNickname()));
        return;
    }

    m_level.broadcastMessage(std::format("{} killed by {}", killed->getNickname(), player->getNickname()));

    if (player->getScore() >= m_scoreLimit) {
        m_level.broadcastMessage(std::format("{} wins!", player->getNickname()));
        m_level.endRound(player);
    }
}

void Deathmatch::onRestart() {
    for (auto& [id, player] : m_level.getPlayers()) {
        player.setScore(0);
        m_level.respawn(player);
    }
}
