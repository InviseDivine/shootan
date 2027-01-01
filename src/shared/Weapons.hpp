#pragma once

#include <Types.hpp>
#include <array>

// struct GrenadeStats {
//     int burstRadius;
//     int damage;
//     float speed;
//     float lifeTime;
// };

// struct Weapon {
//     float lifeTime;
//     int maxBullets;
//     int damage;    
//     int bulletsCount;
//     float bulletSpeed;
//     float reloadTime;
// };

inline std::array<Weapon, WEAPONS_COUNT> weapons {{
    {175.f, 10, 20, 0.6f, 15.f}, // GUN
    {75.f, 15, 12, 0.7f, 80.f},  // SHOTGUN
    {225.f, 50, 4, 0.8f, 105.f},   // SNIPER_RIFLE
    {0.f, 90, 0, 0.f, 40.f},    // KNIFE
}};

inline std::array<GrenadeStats, GRENADES_COUNT - 1> grenades {{
    {3, 50, 0.7f, 125.f}, // COMMON
}};