#include <ZombieSurvival.hpp>
#include <Level.hpp>
#include <format>

void ZombieSurvival::onStart() {
    m_wave = 0;
    m_timer = 0;
    m_state = State::WaitingForPlayers;
    if (!m_level.getPlayers().empty()) startCountdown(10);
}

void ZombieSurvival::onPlayerJoin(Player&) {
    if (m_state == State::WaitingForPlayers) startCountdown(10);
}

void ZombieSurvival::onPlayerLeave(Player&) {
    // the leaving player is still in the level during this callback.
    if (m_level.getPlayers().size() == 1) {
        m_level.clearEnemies();
        m_state = State::WaitingForPlayers;
        m_wave = m_timer = 0;
    }
}

void ZombieSurvival::onTick() {
    switch (m_state) {
        case State::WaitingForPlayers:
        case State::GameOver:
            return;
        case State::Countdown:
            if (--m_timer == 0) {
                startWave();
            } else if (m_timer % TICKS == 0) {
                m_level.broadcastMessage(std::format("Wave starts in {}", m_timer / TICKS));
            }
            return;
        case State::Fighting:
            if (m_level.countAlivePlayers() == 0) gameOver();
            else if (m_level.getEnemies().empty()) finishWave();
            return;
    }
}

void ZombieSurvival::startCountdown(uint32_t seconds) {
    m_state = State::Countdown;
    m_timer = seconds * TICKS;
}

void ZombieSurvival::startWave() {
    for (auto& [id, player] : m_level.getPlayers()) {
        if (player.isDead()) m_level.respawn(player);
    }
    m_state = State::Fighting;
    ++m_wave;
    
    for (uint32_t i = 0; i < 2 * m_wave; ++i) spawnZombie();

    m_level.broadcastMessage(std::format("Wave {} started!", m_wave));
}

void ZombieSurvival::spawnZombie() {
    auto& rng = m_level.getGen();
    std::discrete_distribution<int> weapon({70, 20, 10});
    std::uniform_real_distribution<float> speed(0.125f, 0.180f);
    const int index = weapon(rng);

    m_level.addZombie(std::make_unique<Zombie>(
        Vector2{1.f, 1.f}, ZOMBIE, m_level.getRandomSpawn(),
        static_cast<Hat>(index + 1), static_cast<WeaponType>(index), speed(rng)));
}

void ZombieSurvival::finishWave() {
    m_level.broadcastMessage(std::format("Wave {} completed!", m_wave));
    startCountdown(30);

    for (auto& [id, player] : m_level.getPlayers()) {
        if (player.isDead()) m_level.respawn(player);
    }
}

void ZombieSurvival::gameOver() {
    m_state = State::GameOver;
    m_level.broadcastMessage(std::format("Survived {} waves!", m_wave - 1));
    m_level.endRound();
}

void ZombieSurvival::onRestart() {
    m_level.clearEnemies();
    for (auto& [id, player] : m_level.getPlayers()) m_level.respawn(player);
    onStart();
}

bool ZombieSurvival::canDamage(const DamagableEntity& attacker, const DamagableEntity& victim) const {
    return &attacker == &victim || attacker.getTeam() != victim.getTeam();
}

bool ZombieSurvival::canRespawn(const Player&) const {
    return m_state == State::Countdown;
}
