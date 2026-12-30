#pragma once

#include <Types.hpp>
#include <algorithm>

inline float ClipX(Rectangle rec1, Rectangle rec2, float xa) {
    if (rec2.y + rec2.height <= rec1.y || rec2.y >= rec1.y + rec1.height) {
        return xa;
    }

    if (xa > 0.0f && rec2.x + rec2.width <= rec1.x)
        xa = std::min(rec1.x - (rec2.x + rec2.width), xa);

    if (xa < 0.0f && rec2.x >= rec1.x + rec1.width)
        xa = std::max(xa, (rec1.x + rec1.width) - rec2.x);

    return xa;
}

inline float ClipY(Rectangle rec1, Rectangle rec2, float ya) {
    if (rec2.x + rec2.width <= rec1.x || rec2.x >= rec1.x + rec1.width) {
        return ya;
    }

    if (ya > 0.0f && rec2.y + rec2.height <= rec1.y)
        ya = std::min(ya, rec1.y - (rec2.y + rec2.height));

    if (ya < 0.0f && rec2.y >= rec1.y + rec1.height)
        ya = std::max(ya, (rec1.y + rec1.height) - rec2.y);

    return ya;
}
