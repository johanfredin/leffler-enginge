//
// Created by johan on 2026-06-13.
//

#ifndef LEFF_CPP_SHAPE_H
#define LEFF_CPP_SHAPE_H

#include <vector>
#include <SDL3/SDL_rect.h>

#include "Application.h"
#include "Geom.h"

namespace leffler::shape {
    class Shape {
    public:
        virtual ~Shape() = default;

        explicit Shape(geom::Vec2f pos, Color color);

        geom::Vec2f pos{};
        Color color{0, 0, 0, 0};

        virtual void draw(SDL_Renderer *renderer) const = 0;
    };

    struct Rect : Shape {
        Rect();

        explicit Rect(geom::Vec2f pos, float w, float h, Color color);

        float w{}, h{};

        void draw(SDL_Renderer *renderer) const override;

    private:
        SDL_FRect rect{};
    };

    struct Circle : Shape {
        explicit Circle(geom::Vec2f pos, float radius, Color color);

        float radius;
        geom::Vec2f vel{};

        void draw(SDL_Renderer *renderer) const override;

        void tick();

    private:
        std::vector<SDL_FPoint> points{};
    };

    struct Point : Rect {
        explicit Point(geom::Vec2f pos, Color color);

        static constexpr uint8_t SIZE = 4;

        void draw(SDL_Renderer *renderer) const override;
    };

    // Extremely basic, can only draw vertical or horizontal lines, not diagonal
    struct Line {
        explicit Line(geom::Vec2f start, geom::Vec2f end, Color color);

        static constexpr uint8_t SIZE = 1;
        geom::Vec2f start;
        geom::Vec2f end;
        Color color{0, 0, 0};

        void drawHorizontal(SDL_Renderer *renderer) const;
        void drawVertical(SDL_Renderer *renderer) const;
    };
}


#endif //LEFF_CPP_SHAPE_H
