#include <Grenade.hpp>

void Grenade::onTick(const Level& level) {
    static constexpr Motion motion{0.5f, 0.02f, {0.95f, 0.99f}, 0.05f, true};
    moveBody(level, motion);
}
