//
// Created by johan on 2026-12-22.
//

#include "DebugTextRenderer.h"

namespace leffler {
    DebugTextRenderer::DebugTextRenderer(
        SDL_Renderer *renderer,
        const Color color,
        const float scale,
        const float x,
        const float y
    ) : m_renderer(renderer), m_color(color), m_scale(scale), m_x(x), m_y(y) {
    }

    void DebugTextRenderer::draw(const std::string &text) const {
        SDL_SetRenderDrawColor(m_renderer, m_color.r, m_color.g, m_color.b, m_color.a);
        if (m_scale != 1.0f) {
            SDL_SetRenderScale(m_renderer, m_scale, m_scale);
            SDL_RenderDebugText(m_renderer, m_x / m_scale, m_y / m_scale, text.c_str());
            SDL_SetRenderScale(m_renderer, 1.0f, 1.0f);
            return;
        }

        SDL_RenderDebugText(m_renderer, m_x, m_y, text.c_str());
    }
}
