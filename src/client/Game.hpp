#pragma once
#include "Timer.hpp"
#include "Types.hpp"
#include <cstdint>
#include <raylib.h>
#include <unordered_map>
#include <Level.hpp>
#include <ui/Scene.hpp>
#include <stack>
#include <variant>

class Game {
public:
    Game() : m_timer(TICKS), m_scene(nullptr) {}

    static inline Game& get() {
        static Game inst;
        return inst;
    }

    // TODO: Move the whole funcs to class Level
    void addPlayer(uint32_t id, Player player) { m_players.emplace(id, player); }
    void updatePlayerPos(uint32_t id, float x, float y) {
        if (m_players.contains(id)) {
            m_players.at(id).x = x;
            m_players.at(id).y = y;
        }
    }
    void removePlayer(uint32_t id) {
        if (m_players.contains(id)) {
            m_players.erase(id); 
        }
    }
    
    void setMyId(uint32_t id) { m_myId = id; }
    uint32_t getMyId() { return m_myId; }
    Player& getPlayer() { return m_player; }
    void setMyWeapon(WeaponType weaponID) { 
        m_player.currentWeapon = weaponID;
    }
    void addWeapon(WeaponType weaponID) { m_player.inventory.at(weaponID) = true; }
    
    std::unordered_map<uint32_t, Player>& getPlayers() { return m_players; }
    Level& getLevel() { return m_level; }
    
    void setLoaded(bool loaded) { m_loaded = loaded; }
    void init();

    void sendMovePacket();
    
    void setScore(uint32_t id, uint32_t score) {
        if (m_players.contains(id)) {
            m_players.at(id).score = score;
        }
    }
    void setHp(uint32_t id, int hp) { 
        if (m_players.contains(id)) {
            m_players.at(id).hp = hp;
        }
    }
    void setAngle(uint32_t id, float angle) { 
        if (m_players.contains(id)) {
            m_players.at(id).angle = angle; 
        } 
    }

    void renderEditor();
    void updateEditor();

    bool& getEditor() { return m_editor; }
    
    Camera2D& getCamera() { return m_camera; }

    void addMessage(std::string msg) { m_messages.push_back({msg, 5000.f, 255}); }

    void updatePlayer();

    void clearScene() { m_cleanScene = true; }
    void pushScene(std::shared_ptr<Scene> scene) {  m_scene = scene; };

    void startMpThread(std::string srv);

    void cleanup();

    void addNotification(int score);
    void addNotification(uint32_t id, int damage);

    void setMyHp(int hp);
    
    void setEnd(bool end, uint32_t id);

    void enterEditor() { m_editor = true; }
    void exitEditor() { m_editor = false; }

    void setGameplayCursor(bool cursor) { m_gameplayCursor = cursor; }
    std::string getLastServer() { return m_lastServer; }
    void setLastServer(std::string lastServer) { m_lastServer = lastServer; } 

    Vector2 getCursorPos() { return m_cursorPos; }

    void setDied(uint32_t id, bool died) { 
        if (m_players.contains(id)) {
            m_players.at(id).isDied = died;
        }
    }
    void setMyDied(bool died) {
        m_player.isDied = died; 

        if (died) {
            m_alpha = 255;
            m_died = true;
            m_diedTicks = 200.f;

            m_player.hp = 0;
        } else {
            m_player.hp = 100;
        }
    }

    std::string getSetting(std::string key);

    Vector2 getRightStickAxis() const;
    Vector2 getLeftStickAxis ()  const;

private:
    float m_coyotTime = 120.f;
    std::array<bool, MovementType::COUNT> m_type;

    // MovementType m_type = MovementType::NONE;

    // Funny things
    bool m_cleanScene;
    std::shared_ptr<Scene> m_scene;

    Timer m_timer;
    
    Camera2D m_camera;
    Vector2 m_cameraPos;

    Level m_level;

    // Controls
    Vector2 m_cursorPos;
    bool m_gameplayCursor;
    int m_currentInput;

    bool m_paused;

    Vector2 m_worldMousePos;
    // Editor
    Block m_currentBlock = Block::GRASS;
    bool m_loaded;
    bool m_editor;
    bool m_spawn;
    bool m_testmode;

    CollectibleType m_currentColl = CollectibleType::SHOTGUN_COLLECT;
    bool m_coll;

    bool m_blocks;

    struct StackElement {
        bool removed;
        std::variant<Block, CollectibleType> type;
        Vector2 position;
        bool background;

        bool operator==(const StackElement&) const = default;
    };

    std::deque<StackElement> m_stack;
    
    void addElement(StackElement el) { 
        if (m_stack.size() > 0) {
            if (el != m_stack.front()) {
                m_stack.emplace_front(el);
            }
        } else {
            m_stack.emplace_front(el);
        }
        
        if (m_stack.size() > 20) m_stack.pop_back();
    }

    // Multiplayer
    uint32_t m_myId;

    Player m_player;
    std::unordered_map<uint32_t, Player> m_players;

    bool m_end;
    
    std::string m_lastServer;
    int m_lastPort;

    uint32_t m_winner;

    // Visual
    std::vector<Message> m_killsNotifications;
    
    char m_message[512];
    std::vector<Message> m_messages;
    bool m_chatOpened;

    bool m_died;
    unsigned char m_alpha;
    float m_diedTicks;
    
    bool m_showDebug;

    // Functions
    void update();
    void render();

    void updateMovement();
    
    void drawScore();

    void detectInput();
};