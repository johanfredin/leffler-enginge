//
// Created by johan on 2026-06-13.
//

#ifndef LEFF_CPP_VECTOR_H
#define LEFF_CPP_VECTOR_H

namespace leffler::geom {
    class Vec2 {
    public:
        Vec2();

        Vec2(float x, float y);

        Vec2 operator+(Vec2 const &other) const {
            return {x + other.x, y + other.y};
        }

        Vec2 operator/(const int &other) const {
            return {x / other, y / other};
        }

        Vec2 operator+=(Vec2 const &other) {
            x += other.x;
            y += other.y;
            return *this;
        }

        Vec2 operator-=(Vec2 const &other) {
            x -= other.x;
            y -= other.y;
            return *this;
        }

        float x;
        float y;
    };
}


#endif //LEFF_CPP_VECTOR_H
