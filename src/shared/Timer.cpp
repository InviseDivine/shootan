#include <Timer.hpp>
#include <algorithm>
#include <cmath>

Timer::Timer(float ticksPerSecond) : m_ticks(0), m_lastTime(getNanos()), m_ticksPerSecond(ticksPerSecond), m_passedTime(0.f), m_timeScale(1.f) {}

void Timer::advanceTime() {
    auto now = getNanos();
    long long passedNS = now - m_lastTime;
    m_lastTime = now;

    passedNS = std::clamp(passedNS, 0LL, 1000000000LL);

    m_passedTime += passedNS * m_timeScale * m_ticksPerSecond / 1.0e9f;
    m_ticks = std::min(100, static_cast<int>(m_passedTime));
    m_passedTime -= static_cast<float>(m_ticks);
}

int64_t Timer::getNanos() {
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count();
}

uint32_t Timer::getTicks() {
    return m_ticks;
}

uint32_t Timer::getTimeUntilNextTick() const {
    const double tickMs = 1000.0 / (m_ticksPerSecond * m_timeScale);
    const double elapsedMs = (getNanos() - m_lastTime) / 1e6;
    const double remainingMs = (1.0 - m_passedTime) * tickMs - elapsedMs;
    
    return static_cast<uint32_t>(std::ceil(std::max(0.0, remainingMs)));
}

float Timer::getPassedTime() const {
    return std::clamp(m_passedTime, 0.0f, 1.0f);
}
