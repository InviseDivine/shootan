#include "Button.hpp"
#include <raygui.h>
#include <Scene.hpp>

namespace Gui {

void Button::draw() {
    if (m_scene && CheckCollisionPointRec(GetMousePosition(), m_bounds)) {
        m_scene->cursorOnButton(this);
    }

    if (GuiButton(m_bounds, m_label.c_str()) && m_scene) {
        m_scene->buttonClicked(this);
    }
}

};