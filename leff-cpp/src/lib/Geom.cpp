//
// Created by johan on 2026-06-13.
//
#include "Geom.h"

namespace leffler::geom {
    Vec2f::Vec2f(): x(0.0f), y(0.0f) {
    }
    Vec2f::Vec2f(const float x, const float y): x(x), y(y) {
    }

    Vec2i::Vec2i(const int x, const int y): x(x), y(y) {}

    Vec2i::Vec2i(const float x, const float y): x(static_cast<int>(x)), y(static_cast<int>(y)) {}

    Vec2i::Vec2i(const Vec2f pos): Vec2i(pos.x, pos.y) {
    }

    std::string Vec2i::dbgPrint() const {
        return "x:" + std::to_string(x) + ", y:" + std::to_string(y);
    }
}
