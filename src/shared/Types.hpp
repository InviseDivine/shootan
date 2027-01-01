#pragma once

#include <string>
#include <cstdint>
#include <array>
#include <vector>

constexpr int   HEADER_SIZE =     1;
constexpr int   WORLD_SIZE  =   128;
constexpr int   TICKS       =    60;
constexpr float PLAYER_SIZE =   1.f;
constexpr float zoom        = 0.06f;

#include <fix_win32_compatibility.h>
#if defined (SHOOTAN_CLIENT)
#include <raylib.h>
#else
#include <raymath.h>

#define RL_VECTOR2_TYPE

typedef struct Rectangle {
    float x;
    float y;
    float width;
    float height;
} Rectangle;

#define RL_RECTANGLE_TYPE
#endif

enum Header : uint8_t {
    AUTH = 0,
    ADDPLAYER,
    MOVE,
    REMOVEPLAYER,
    ADDBULLET,
    REMOVEBULLET,
    SETHP,
    ADDWEAPON,
    UPDATEWEAPON,
    LEVEL,
    UPDATECOLLECTIBLE,
    SETSCORE,
    UPDATEANGLE,
    MESSAGE,
    DAMAGE,
    ROUNDEND,
    THROWGRENADE,
    ADDGRENADE,
    REMOVEGRENADE,
    REVIVE,
    ADDALLPLAYERS,
    SHOOT,
    ADDGRENADEINVENTORY,
    ADDZOMBIE,
    REMOVEZOMBIE
};

struct Weapon {
    float lifeTime;
    int damage;    
    int bulletsCount;
    float bulletSpeed;
    float reloadTime;
};

// TODO: Replace with enum class
enum Block : uint8_t {
    AIR = 0,
    GRASS,
    DIRT,
    BRICK,
    LADDER,
    STONE_BRICK,
    GLASS,
    LEAVES,
    WOOD,
    BOX,

    BLOCKS_COUNT
};

enum GrenadeType : uint8_t {
    GRENADE_NONE = 0,
    GRENADE_COMMON,

    GRENADES_COUNT
};

struct GrenadeStats {
    int burstRadius;
    int damage;
    float speed;
    float lifeTime;
};

enum WeaponType : uint8_t {
    GUN = 0,
    SHOTGUN,
    SNIPER_RIFLE,
    KNIFE,

    WEAPONS_COUNT
};

enum CollectibleType : uint8_t {
    NONE = 0,
    SHOTGUN_COLLECT,
    SNIPER_COLLECT,
    MEDKIT,
    GRENADE_COLLECT,

    COLLECTIBLIES_COUNT
};

struct Message {
    std::string text;
    float lifeTime;
    unsigned char alpha;
    Vector2 pos;
};

struct Collectible {
    Vector2 pos;
    CollectibleType type;

    float respawnTime;

    bool isSent;
};

enum Hat : uint8_t {
    NONE_HAT = 0,
    WIZARD_HAT,
    LUFFY_HAT,
    COOL_SUNGLASSES_HAT,

    HATS_COUNT
};

enum Sprite {
    PISTOL_SPRITE = 0,
    SHOTGUN_SPRITE,
    BULLET_SPRITE,
    SNIPER_RIFLE_SPRITE,
    PLAYER_SPRITE,
    WIZARD_HAT_SPRITE,
    MEDKIT_SPRITE,
    LUFFY_HAT_SPRITE,
    COOL_SUNGLASSES_HAT_SPRITE,
    CROWN_SPRITE,
    GRENADE_SPRITE,
    CURSOR_SPRITE,
    KNIFE_SPRITE,

    SPRITES_COUNT
};

enum MovementType : uint8_t {
    LEFT = 0,
    RIGHT,
    UP,
    DOWN,
    JUMP,
    FIRE,
    THROW_GRENADE,

    COUNT
};

enum class DisconnectReason {
    WrongHeader = 0,
    NicknameTooLong,
    ConnectionFailed,
    Timeout
};

enum InputType {
    KEYBOARD = 0,
    GAMEPAD,
    TOUCH
};

constexpr std::array<Vector2, WEAPONS_COUNT> weaponsSize {{
    {1.2f, 0.72f},  // PISTOL
    {1.44f, 0.48f},  // SHOTGUN
    {1.92f, 0.48f}, // SNIPER_RIFLE
}};

constexpr std::array<int8_t, WEAPONS_COUNT> muzzlesOffset {
    4,
    4,
    8,
};

enum EnemyType {
    ZOMBIE = 0,
};

struct Packet {};

#pragma pack(push, 1)

struct LoginPacket : Packet {
    Header header = Header::AUTH;
    char username[32] = { 0 };
    Hat hat = Hat::NONE_HAT;
};

struct MovePacket : Packet {
    Header header = Header::MOVE;
    uint32_t id = 0;
    Vector2 position = { 0 };
    bool player = true;
};

struct AddBulletPacket : Packet {
    Header header = Header::ADDBULLET;

    float angle = 0.f;
    uint32_t id = 0;

    Vector2 position = { 0 };
    Vector2 velocity = { 0 };
};

struct UpdateWeaponPacket : Packet {
    Header header = Header::UPDATEWEAPON;
    uint32_t id = 0;
    WeaponType index = WeaponType::GUN;
};

struct UpdateAnglePacket : Packet {
    Header header = Header::UPDATEANGLE;
    uint32_t id = 0;
    float angle = 0.f;
};

// TODO: Collectibles
struct LevelPacket : Packet {
    Header header = Header::LEVEL;

    uint32_t levelSize = 0;
    uint8_t world[WORLD_SIZE * WORLD_SIZE] = { 0 };

    uint32_t backgroundSize = 0;
    uint8_t background[WORLD_SIZE * WORLD_SIZE] = { 0 };

    uint32_t collectiblesNumber = 0;
};

struct AddPlayerPacket : Packet {
    Header header = Header::ADDPLAYER;
    uint32_t peerId = 0;
    Vector2 position = { 0 };
    Hat hat = Hat::NONE_HAT;
    bool isDied = false;
    int hp = 100;
    WeaponType currentWeapon = WeaponType::GUN;
    char nickname[32] = { 0 };
};

// TODO: Implement all players
struct AddAllPlayersPacket : Packet {
    Header header = Header::ADDALLPLAYERS;

};

// NOTE: Idk maybe we can merge packets with same vars
struct AddGrenadePacket : Packet {
    Header header = Header::ADDGRENADE;

    float angle = 0.f;
    uint32_t id = 0;

    Vector2 position = { 0 };
    Vector2 velocity = { 0 };
};

struct RevivePacket {
    Header header = Header::REVIVE;
    uint32_t id = 0;
    Vector2 position = { 0 };
};

struct SetHpPacket {
    Header header = Header::SETHP;
    uint32_t id = 0;
    int hp = 0;
    bool isDamagedPlayer = 0;
};

struct RemoveBulletPacket {
    Header header = Header::REMOVEBULLET;
    uint32_t bulletId = 0;
};

struct RoundEndPacket {
    Header header = Header::ROUNDEND;
    uint32_t winner = 0;
    bool ended = false;
};

struct UpdateCollectiblePacket {
    Header header = Header::UPDATECOLLECTIBLE;
    Vector2 position = { 0 };
    CollectibleType type = CollectibleType::NONE;
};

struct AddWeaponPacket {
    Header header = Header::ADDWEAPON;
    WeaponType type = WeaponType::GUN;
};

struct AddGrenadeInventoryPacket {
    Header header = Header::ADDGRENADEINVENTORY;
    GrenadeType type = GrenadeType::GRENADE_NONE;
};

struct DamagePacket {
    Header header = Header::DAMAGE;
    uint32_t damageReceiver = 0;
    int damage = 0;
    bool isOwnerPlayer = true;
};

struct ScorePacket {
    Header header = Header::SETSCORE;
    uint32_t killerId = 0;
    uint32_t deadId = 0;
    int score = 0;
    bool isKillerPlayer = true;
};

struct RemoveGrenadePacket {
    Header header = Header::REMOVEGRENADE;
    uint32_t grenadeId = 0;
};

struct RemovePlayerPacket {
    Header header = Header::REMOVEPLAYER;
    uint32_t id = 0;
};

struct MessagePacket {
    Header header = Header::MESSAGE;
    char message[512];
};


struct ShootPacket {
    Header header = Header::SHOOT;
    float angle = 0.f;
};

struct ThrowGrenadePacket {
    Header header = Header::THROWGRENADE;
    float angle = 0.f;
};

struct AddZombiePacket {
    Header header = Header::ADDZOMBIE;
    uint32_t id = 0;    
    EnemyType type = EnemyType::ZOMBIE;
    Vector2 pos = { 0 };
    Hat hat = Hat::NONE_HAT;
    WeaponType weapon = WeaponType::GUN;
};

struct RemoveZombiePacket {
    Header header = Header::REMOVEZOMBIE;
    uint32_t id = 0;
};

#pragma pack(pop)
