//
// Created by johan on 2026-06-13.
//

#include "Shape.h"

namespace leffler::shape {
    static void set_color(SDL_Renderer *renderer, const Color &color) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    }

    Shape::Shape(
        const geom::Vec2f pos,
        const Color color
    ) : pos(pos), color(color) {
    }

    Rect::Rect() : Shape({0.0f, 0.0f}, {0, 0, 0}) {
        this->rect = {.x = 0, .y = 0, .w = 0, .h = 0};
    }

    Rect::Rect(const geom::Vec2f pos, const float w, const float h, const Color color) : Shape(pos, color), w(w), h(h) {
        this->rect = {.x = pos.x, .y = pos.y, .w = w, .h = h};
    }

    Point::Point(const geom::Vec2f pos, const Color color): Rect(pos, SIZE, SIZE, color) {}

    Line::Line(const geom::Vec2f start, const geom::Vec2f end, const Color color): start(start), end(end), color(color) {}

    Circle::Circle(const geom::Vec2f pos, const float radius, const Color color) : Shape(pos, color), radius(radius) {
        const float radius_squared = radius * radius;
        for (float x = -radius; x <= radius; x += 1.0f) {
            for (float y = -radius; y <= radius; y++) {
                if (((x * x) + (y * y)) <= radius_squared) {
                    points.push_back({x + pos.x, y + pos.y});
                }
            }
        }
    }

    void Rect::draw(SDL_Renderer *renderer) const {
        set_color(renderer, color);
        const SDL_FRect r{.x = pos.x, .y = pos.y, .w = w, .h = h};
        SDL_RenderFillRect(renderer, &r);
    }

    void Point::draw(SDL_Renderer *renderer) const {
        Rect::draw(renderer);
    }

    void Circle::draw(SDL_Renderer *renderer) const {
        set_color(renderer, color);
        SDL_RenderPoints(renderer, points.data(), static_cast<int>(points.size()));
    }

    void Line::drawHorizontal(SDL_Renderer *renderer) const {
        set_color(renderer, color);
        const SDL_FRect r{.x = start.x, .y = start.y, .w = end.x, .h = end.y + SIZE};
        SDL_RenderFillRect(renderer, &r);
    }

    void Line::drawVertical(SDL_Renderer *renderer) const {
        set_color(renderer, color);
        const SDL_FRect r{.x = start.x, .y = start.y, .w = end.x + SIZE, .h = end.y};
        SDL_RenderFillRect(renderer, &r);
    }

    void Circle::tick() {
        for (auto &[x, y]: points) {
            x += vel.x;
            y += vel.y;
        }
    }
}
