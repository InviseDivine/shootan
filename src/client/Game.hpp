#pragma once
#include "Timer.hpp"
#include "Types.hpp"
#include <cstdint>
#include <raylib.h>
#include <raymath.h>
#include <unordered_map>
#include <ClientLevel.hpp>
#include <ui/Scene.hpp>
#include <stack>
#include <variant>

class Game {
public:
    Game() : m_timer(TICKS), m_scene(nullptr) { m_level.addPlayer(m_myId); }

    static inline Game& get() {
        static Game inst;
        return inst;
    }

    void updatePlayerPos(uint32_t id, float x, float y) {
        if (auto* player = m_level.findPlayer(id)) {
            player->setPos({x, y});
        }
    }

    void updateZombiePos(uint32_t id, float x, float y) {
        if (auto* zombie = m_level.findZombie(id)) {
            zombie->setPos({x, y});
        }
    }

    void setMyId(uint32_t id);
    uint32_t getMyId() { return m_myId; }
    Player& getPlayer() { return m_level.getPlayer(m_myId); }
    void addWeapon(WeaponType weaponID) { getPlayer().setWeaponOwned(weaponID, true); }
    
    ClientLevel& getLevel() { return m_level; }
    
    void setLoaded(bool loaded) { m_loaded = loaded; }
    void init();

    
    void setScore(uint32_t id, uint32_t score) {
        if (auto* player = m_level.findPlayer(id)) {
            player->setScore(score);
        }
    }
    void setHp(uint32_t id, int hp) { 
        if (auto* player = m_level.findPlayer(id)) {
            player->setHp(hp);
        }
    }
    void setAngle(uint32_t id, float angle) { 
        if (auto* player = m_level.findPlayer(id)) {
            player->setAngle(angle);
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

    void connectToServer(std::string srv);

    void cleanup();

    void addNotification(int score);
    void addNotification(uint32_t id, int damage);

    
    void setEnd(bool end, uint32_t id);

    void enterEditor() { m_editor = true; }
    void exitEditor() { m_editor = false; }

    void setGameplayCursor(bool cursor) { m_gameplayCursor = cursor; }
    std::string getLastServer() { return m_lastServer; }
    void setLastServer(std::string lastServer) { m_lastServer = lastServer; } 

    Vector2 getCursorPos() { return m_cursorPos; }

    void setDied(uint32_t id, bool died) { 
        if (auto* player = m_level.findPlayer(id)) {
            player->setHp(died ? 0 : 100);
        }
    }
    void setMyDied(bool died) {
        auto& player = getPlayer();

        if (died) {
            m_alpha = 255;
            m_died = true;
            m_diedTicks = 200.f;

            player.setHp(0);
        } else {
            m_died = false;
            player.setHp(100);
        }
    }

    std::string getSetting(std::string key);

    Vector2 getRightStickAxis() const;
    Vector2 getLeftStickAxis ()  const;

private:
    std::array<bool, MovementType::COUNT> m_type;

    // MovementType m_type = MovementType::NONE;

    // Funny things
    bool m_cleanScene;
    std::shared_ptr<Scene> m_scene;

    Timer m_timer;
    int m_ticksSinceMove{};
    
    Camera2D m_camera;
    Vector2 m_cameraPos;

    ClientLevel m_level;

    // Controls
    Vector2 m_cursorPos;
    bool m_gameplayCursor;
    int m_currentInput;

    bool m_paused;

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
    uint32_t m_myId = 0;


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

    
    void drawScore();

    void detectInput();
    void updateKeyboardInput();
    void updateGamepadInput();
};
