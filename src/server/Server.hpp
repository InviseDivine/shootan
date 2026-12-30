#pragma once
#include <LevelEvents.hpp>
#include "Client.hpp"
#include <enet.h>
#include <unordered_map>
#include "Level.hpp"
#include "Timer.hpp"

#define MAX_CLIENTS 32

class Server : public LevelEvents {
public:
    Server() : m_timer(TICKS), m_level(*this) {}
    static inline Server& get() {
        static Server inst;
        return inst;
    }
    
    void broadcast(char* data, int size, bool reliable = true);
    void broadcastWithExclude(char* data, int size, uint32_t excludePeer);

    int init();  
    std::unordered_map<uint32_t, Client>& getClients() { return m_clients; }
    Level& getLevel() { return m_level; }
    
    void disconnectPeer(ENetPeer* peer);

    void sendServerMessage(std::string msg);
    void onPlayerMoved(uint32_t id, Vector2 position) override;
    void onBulletRemoved(uint32_t bulletId) override;
    void onWeaponAdded(uint32_t recipient, WeaponType type) override;
    void onCollectibleChanged(Vector2 position, CollectibleType type) override;
    void onScoreChanged(uint32_t killerId, uint32_t deadId, int score) override;
    void onHealthChanged(uint32_t id, int hp) override;
    void onDamageDealt(uint32_t recipient, uint32_t damageReceiver, int damage) override;
    void onRoundChanged(uint32_t winner) override;
    void onGrenadeAdded(uint32_t recipient, GrenadeType type) override;
    void onGrenadeRemoved(uint32_t grenadeId) override;
    void onMessage(std::string message) override;

private:
    ENetHost* m_server;
    Timer m_timer;
    
    Level m_level;
    std::unordered_map<uint32_t, Client> m_clients;

    int update();
    void handleEvent(const ENetEvent& event);
};
