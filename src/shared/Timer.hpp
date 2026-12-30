#pragma once
#include <chrono>
#include <cstdint>

class Timer {
private:
    uint32_t m_ticks;
    int64_t m_lastTime;
    float m_ticksPerSecond;
    float m_passedTime;
    float m_timeScale;

    static int64_t getNanos();

public:
    Timer(float ticksPerSecond);
    void advanceTime();
    uint32_t getTicks();
    uint32_t getTimeUntilNextTick() const;
    float getPassedTime() const;
};
