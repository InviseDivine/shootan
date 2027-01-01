#include "Types.hpp"
#include <ResourceManager.hpp>
#include <cmath>

// public
Vector2 ResourceManager::getHatPos(Hat hat) const {
    switch (hat) {
        case WIZARD_HAT: return {0, -8};
        case LUFFY_HAT: return {0, -6};
        case COOL_SUNGLASSES_HAT: return {0, 1};
        default: return {0, 0};
    }
}

Sprite ResourceManager::getHatSprite(Hat hat) const {
    switch (hat) {
        case WIZARD_HAT: return WIZARD_HAT_SPRITE;
        case LUFFY_HAT: return LUFFY_HAT_SPRITE;
        case COOL_SUNGLASSES_HAT: return COOL_SUNGLASSES_HAT_SPRITE;
        default: return SPRITES_COUNT;
    }
}

void ResourceManager::init() {
    m_spritesheet = LoadTexture("assets/spritesheet.png");
    m_blocks = LoadTexture("assets/blocks.png");
    m_grenadeEffect = LoadTexture("assets/grenadeEffect.png");
    // loadSound("assets/click.ogg");
    // loadSound("assets/select.ogg");
    SetTextureFilter(m_blocks, TEXTURE_FILTER_POINT);
    SetTextureWrap(m_blocks, TEXTURE_WRAP_CLAMP);   
}

void ResourceManager::loadSound(std::string path) {
    const char* cPath = path.c_str();
    if (FileExists(cPath)) {
        auto sound = LoadSound(cPath);
        SetSoundVolume(sound, 0.6f);
        m_sounds.emplace(GetFileName(cPath), sound);
    }
}

Sound& ResourceManager::getSound(std::string name) {
    return m_sounds.at(name);
}

void ResourceManager::playSound(std::string name) {
    PlaySound(getSound(name));
}

Vector2 ResourceManager::getSpriteSize(Sprite index) const {
    const auto src = getSrc(index);
    return {src.width, src.height};
}

void ResourceManager::drawBlock(Block block, Rectangle dest, Color color) {
    float epsilon = 0.05f;
    int xSrc  = (block % 16) * 8.f;
    int ySrc  = (block / 16) * 8.f;
    
    DrawTexturePro(m_blocks, {(float)xSrc + epsilon, (float)ySrc + epsilon, 8.f - 2.f * epsilon, 8.f - 2.f * epsilon}, dest, {0, 0}, 0, color);
}

void ResourceManager::drawBlockWorld(Block block, Vector2 pos, Color color) {
    drawBlock(block, {pos.x, pos.y, 1.f, 1.f}, color);
}

void ResourceManager::drawWeaponPlayer(WeaponType weapon, float rotation, Vector2 pos, Color color, bool flip) {
    const auto sprite = getWeaponSprite(weapon);
    if (sprite == SPRITES_COUNT) return;

    auto src = getSrc(sprite);
    const Vector2 size{src.width * zoom, src.height * zoom};
    if (flip) src.height *= -1;

    DrawTexturePro(m_spritesheet, src, {pos.x + 0.5f, pos.y + 0.5f, size.x, size.y},
                   {0, size.y / 2}, rotation, color);
}

void ResourceManager::drawCollectible(CollectibleType type, Vector2 pos, Color color, bool flip) {
    const auto sprite = getCollectibleSprite(type);
    if (sprite == SPRITES_COUNT) return;

    const auto src = getSrc(sprite, flip);
    const float w = std::abs(src.width) * zoom;
    const float h = src.height * zoom;
    DrawTexturePro(m_spritesheet, src, {pos.x + w / 4, pos.y + h / 2, w, h}, {0, 0}, 0, color);
}

Sprite ResourceManager::getCollectibleSprite(CollectibleType type) const {
    switch (type) {
        case SHOTGUN_COLLECT: return SHOTGUN_SPRITE;
        case SNIPER_COLLECT: return SNIPER_RIFLE_SPRITE;
        case MEDKIT: return MEDKIT_SPRITE;
        case GRENADE_COLLECT: return GRENADE_SPRITE;
        default: return SPRITES_COUNT;
    }
}

Sprite ResourceManager::getWeaponSprite(WeaponType weapon) const {
    switch (weapon) {
        case GUN: return PISTOL_SPRITE;
        case SHOTGUN: return SHOTGUN_SPRITE;
        case SNIPER_RIFLE: return SNIPER_RIFLE_SPRITE;
        case KNIFE: return KNIFE_SPRITE;
        default: return SPRITES_COUNT;
    }
}

void ResourceManager::drawSpriteFromSheet(Sprite index, Rectangle dest, Vector2 origin, float rotation, Color color, bool flip) {
    DrawTexturePro(m_spritesheet, getSrc(index, flip), dest, origin, rotation, color);    
}

// private
Rectangle ResourceManager::getSrc(Sprite index, bool flip) const {
    if (index < SPRITES_COUNT) {
        auto src = m_texturesSrc.at(index);

        if (flip) src.width *= -1;

        return src;
    }

    return { 0 };
}
