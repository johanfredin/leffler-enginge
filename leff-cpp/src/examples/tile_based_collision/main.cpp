#include <unordered_map>

#include "Application.h"
#include "DebugTextRenderer.h"
#include "Shape.h"

static constexpr Uint8 TILE_SIZE = 32;
static constexpr Uint8 N_TILES_X = 20;
static constexpr Uint8 N_TILES_Y = 16;
static constexpr int WINDOW_WIDTH = N_TILES_X * TILE_SIZE;
static constexpr int WINDOW_HEIGHT = N_TILES_Y * TILE_SIZE;

namespace {
    class MyApp : public leffler::Application {
        static constexpr float VELOCITY = 6.0f;

        struct Player {
            leffler::Vec2 vel;
            leffler::Rect bounds;
        };

        Player m_player{
            .vel = {0.0f, 0.0f},
            .bounds{
                {32.0f, 64.0f},
                TILE_SIZE,
                TILE_SIZE * 2,
                {0xFF, 0xFF, 0xFF}
            }
        };

        leffler::DebugTextRenderer dbgText{m_renderer};

        enum BlockType: Uint8 {
            NONE = 0,
            SOFT = 1,
            SOLID = 2,
            LADDER = 3,
            LADDER_TOP = 4
        };

        const std::string m_str_map =
                "22222222222222222222"
                "20000100000000000002"
                "20000100000000000002"
                "20000100000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002";

        // Helper vector for drawing the actual # symbols as rects
        std::vector<leffler::Rect> m_map;
        void renderText() const {
            const int x = static_cast<int>(m_player.bounds.pos.x);
            const int tx = x >> 4;
            const int y = static_cast<int>(m_player.bounds.pos.y);
            const int ty = y >> 4;
            dbgText.draw(
                "Px=" + std::to_string(x) + " tx=" + std::to_string(tx) +
                "\tPy=" + std::to_string(y) + " ty=" + std::to_string(ty)
            );
        }

    public:
        using Application::Application;

        void init() override {
            const std::unordered_map<BlockType, leffler::Color> colorMap = {
                {NONE, {0, 0, 0x10}},
                {SOFT, {0, 0, 0xFF}},
                {LADDER, {0xFF, 0xFF, 0}},
                {LADDER_TOP, {0, 0xFF, 0}},
                {SOLID, {0xFF, 0, 0}},
            };

            for (size_t i = 0; i < m_str_map.size(); ++i) {
                const size_t cols = i % N_TILES_X;
                const size_t rows = i / N_TILES_X;

                // - '0' because just casting a char (which str[i] returns) results in the ascii number.
                // Subtracting '0' means subtracting 48. Which results in the correct number
                // Say char = '0' and I want it to be an int. Casting gives med 48, so subbing 48 gives me...0 -> correct
                const auto block_type = static_cast<BlockType>(m_str_map[i] - '0');
                const auto color = colorMap.at(block_type);
                leffler::Rect collision_tile{
                    {
                        static_cast<float>(cols * TILE_SIZE),
                        static_cast<float>(rows * TILE_SIZE),
                    },
                    TILE_SIZE, TILE_SIZE, color
                };
                m_map.push_back(collision_tile);
            }
        }

        void render() override {
            for (const auto &collision_tile: m_map) {
                collision_tile.draw(m_renderer);
            }
            m_player.bounds.draw(m_renderer);
            renderText();
        }

        void tick() override {
            m_player.vel = {0.0f, 0.0f};

            if (m_input.m_up) {
                m_player.vel.y = -VELOCITY;
            } else if (m_input.m_down) {
                m_player.vel.y = VELOCITY;
            }
            if (m_input.m_left) {
                m_player.vel.x = -VELOCITY;
            } else if (m_input.m_right) {
                m_player.vel.x = VELOCITY;
            }

            // Resolve collision
            leffler::Vec2 newPlayerPos = m_player.bounds.pos + m_player.vel;
            m_player.bounds.pos = newPlayerPos;
        }
    };
}

int main() {
    MyApp app("Tile Based Collision", WINDOW_WIDTH, WINDOW_HEIGHT, false, {0, 0, 0x55});
    app.start();
}
