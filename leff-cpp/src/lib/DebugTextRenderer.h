//
// Created by johan on 2026-12-22.
//

#ifndef LEFF_CPP_DEBUGTEXTRENDERER_H
#define LEFF_CPP_DEBUGTEXTRENDERER_H
#include "Application.h"

namespace leffler {
    static constexpr float DEFAULT_X = 10.0f;
    static constexpr float DEFAULT_Y = 10.0f;
    static constexpr float DEFAULT_SCALE = 2.0f;
    static constexpr Uint32 DEFAULT_COLOR = 0xFFFFFFFF;

    class DebugTextRenderer {
        SDL_Renderer *m_renderer;
        Color m_color;
        float m_scale;
        float m_x = 0.0f;
        float m_y = 0.0f;

    public:
        explicit DebugTextRenderer(
            SDL_Renderer *renderer,
            Color color = Color{DEFAULT_COLOR},
            float scale = DEFAULT_SCALE,
            float x = DEFAULT_X,
            float y = DEFAULT_Y
        );

        void draw(const std::string &text) const;
    };
}


#endif //LEFF_CPP_DEBUGTEXTRENDERER_H
