//
// Created by johan on 2026-06-13.
//

#ifndef LEFF_CPP_VECTOR_H
#define LEFF_CPP_VECTOR_H
#include <string>

namespace leffler::geom {
    class Vec2f {
    public:
        Vec2f();
        Vec2f(float x, float y);

        Vec2f operator+(Vec2f const &other) const {
            return {x + other.x, y + other.y};
        }
        Vec2f operator/(const int &other) const {
            return {x / other, y / other};
        }
        Vec2f operator+=(Vec2f const &other) {
            x += other.x;
            y += other.y;
            return *this;
        }
        Vec2f operator-=(Vec2f const &other) {
            x -= other.x;
            y -= other.y;
            return *this;
        }

        float x;
        float y;
    };

    class Vec2i {
    public:
        Vec2i(int x, int y);
        Vec2i(float x, float y);
        explicit Vec2i(Vec2f pos);

        Vec2i operator>>(const int &shift) {
            x >>= shift;
            y >>= shift;
            return *this;
        }

        int x;
        int y;

        [[nodiscard]] std::string dbgPrint() const;
    };
}


#endif //LEFF_CPP_VECTOR_H
