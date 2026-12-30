#include "raylib.h"
#include <raygui.h>
#include <ErrorScene.hpp>
#include <Multiplayer.hpp>
#include <Game.hpp>

void ErrorScene::render() {
    const auto screenWidth = GetScreenWidth();
    const auto screenHeight = GetScreenHeight();
    auto reason = Multiplayer::get().getStringReason();

    auto fontSize = 30;

    auto text = TextFormat("Sadly you was disconnected :( Reason: %s", reason.c_str());

    auto textWidth = MeasureText(text, fontSize);
    DrawText(text, (screenWidth - textWidth) / 2, (screenHeight - fontSize) / 2, fontSize, BLACK);

    Rectangle reconnect = { 0 };
    reconnect.width = 200.f;
    reconnect.height = 50.f;
    reconnect.x = (screenWidth - reconnect.width) / 2;
    reconnect.y = (screenHeight - reconnect.height) / 2 + fontSize + 10.f;

    if (GuiButton(reconnect, "Reconnect")) {
        auto& game = Game::get();

        game.connectToServer(game.getLastServer());
        game.clearScene();
    }
}
