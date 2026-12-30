#include <MenuScene.hpp>
#include <raylib.h>
#include <Game.hpp>
#include <ResourceManager.hpp>

void MenuScene::setHatBounds(Hat hat) {
    auto& rm = ResourceManager::get();
    const auto sprite = rm.getHatSprite(hat);
    const auto size = rm.getSpriteSize(sprite);
    const auto playerBounds = m_player.getBounds();
    const auto offset = rm.getHatPos(hat);
    auto bounds = m_hat.getBounds();
    bounds.width = size.x * 6;
    bounds.height = size.y * 6;
    bounds.y = playerBounds.y + offset.y * 6;
    bounds.x = playerBounds.x + offset.x * 6;

    m_hat.setSpriteId(sprite);
    m_hat.setBounds(bounds);
}

MenuScene::MenuScene() : m_play("Play online"), m_editor("Editor mode"), m_hat(SPRITES_COUNT), m_player(PLAYER_SPRITE), m_arrowLeft("<"), m_arrowRight(">") {
    setColor(RAYWHITE);

    auto& game = Game::get();

    const auto screenWidth = GetScreenWidth();
    const auto screenHeight = GetScreenHeight();
    Rectangle bounds = {(screenWidth - 200.f) / 2.f, (screenHeight - 22.f) / 2.f, 200.f, 22.f};
    m_username.setBounds(bounds);
    const auto& player = game.getPlayer();
    m_username.setString(player.getNickname());
    registerElement(&m_username);

    // TODO: Label for hats choose
    Rectangle image = {(screenWidth - 48.f) / 2.f, (screenHeight - 48.f) / 2.f - 40.f - 48.f, 48.f, 48.f};
    m_player.setBounds(image);
    
    Rectangle arrow = {image.x + image.width + 24.f, image.y + 12.f, 24.f, 24.f};
    m_arrowRight.setBounds(arrow);
    registerElement(&m_arrowRight);

    arrow.x -= image.width + 24.f * 3;
    m_arrowLeft.setBounds(arrow);
    registerElement(&m_arrowLeft);

    image.y -= 48.f;
    registerElement(&m_player);

    setHatBounds(player.getHat());
    registerElement(&m_hat);

    bounds.y += bounds.height + 10.f;
    m_ip.setBounds(bounds);
    m_ip.setString(game.getLastServer());
    registerElement(&m_ip);

    bounds.y += bounds.height + 10.f;
    m_play.setBounds(bounds);
    registerElement(&m_play);

    bounds.y += bounds.height + 10.f;
    m_editor.setBounds(bounds);
    registerElement(&m_editor);
}

void MenuScene::textEdited(Gui::Textbox* textbox, std::string str) {
    auto& game = Game::get();

    if (textbox == &m_username) {
        game.getPlayer().setNickname(str.substr(0, str.find('\0')));
        return;
    }
}

void MenuScene::cursorOnButton(Gui::Button*) {}

void MenuScene::buttonClicked(Gui::Button* button) {
    auto& game = Game::get();

    if (button == &m_play) {
        const auto address = m_ip.getString();
        if (!address.empty()) {
            const auto lastServer = address.substr(0, address.find('\0'));
            game.exitEditor();
            game.setGameplayCursor(true);
            game.connectToServer(lastServer);
            game.clearScene();   
        }
        return;
    }

    if (button == &m_editor) {
        game.getLevel().read();
        game.enterEditor();
        game.clearScene();
        return;
    }

    if (button == &m_arrowLeft || button == &m_arrowRight) {
        auto& player = game.getPlayer();
        const int step = button == &m_arrowLeft ? -1 : 1;
        const auto hat = static_cast<Hat>((player.getHat() + step + HATS_COUNT) % HATS_COUNT);
        player.setHat(hat);
        setHatBounds(hat);
        return;
    }  
}

void MenuScene::onScreenSizeChange() {
    auto& game = Game::get();

    const auto screenWidth = GetScreenWidth();
    const auto screenHeight = GetScreenHeight();
    Rectangle bounds = {(screenWidth - 200.f) / 2.f, (screenHeight - 22.f) / 2.f, 200.f, 22.f};
    m_username.setBounds(bounds);

    // TODO: Label for hats choose
    Rectangle image = {(screenWidth - 48.f) / 2.f, (screenHeight - 48.f) / 2.f - 40.f - 48.f, 48.f, 48.f};
    m_player.setBounds(image);
    
    Rectangle arrow = {image.x + image.width + 24.f, image.y + 12.f, 24.f, 24.f};
    m_arrowRight.setBounds(arrow);

    arrow.x -= image.width + 24.f * 3;
    m_arrowLeft.setBounds(arrow);

    image.y -= 48.f;

    setHatBounds(game.getPlayer().getHat());

    bounds.y += bounds.height + 10.f;
    m_ip.setBounds(bounds);

    bounds.y += bounds.height + 10.f;
    m_play.setBounds(bounds);

    bounds.y += bounds.height + 10.f;
    m_editor.setBounds(bounds);
}
