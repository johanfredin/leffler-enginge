#include <algorithm>
#include <unordered_map>

#include "Application.h"
#include "DebugTextRenderer.h"
#include "Shape.h"

static constexpr Uint8 TILE_SIZE = 32;
static constexpr Uint8 SHIFT = 5;
static constexpr Uint8 N_COLS = 20;
static constexpr Uint8 N_ROWS = 16;
static constexpr int WINDOW_WIDTH = N_COLS * TILE_SIZE;
static constexpr int WINDOW_HEIGHT = N_ROWS * TILE_SIZE;

static constexpr int toTileSize(const int i) {
    return i >> SHIFT;
}

namespace {
    class MyApp : public leffler::Application {
        static constexpr float VELOCITY = 4.33f;

        struct Player {
            leffler::geom::Vec2f vel;
            leffler::shape::Rect bounds;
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

        std::vector<leffler::shape::Point> m_points = std::vector(
            4,
            leffler::shape::Point{{0, 0}, {255, 0, 0}}
        );

        enum BlockType: Uint8 {
            NONE = 0,
            SOFT = 1,
            SOLID = 2,
            LADDER = 3,
            LADDER_TOP = 4
        };

        enum Corner: Uint8 {
            TOP_LEFT = 0,
            TOP_RIGHT = 1,
            BOTTOM_LEFT = 2,
            BOTTOM_RIGHT = 3
        };

        const std::string m_str_map =
                "00000000000000000000"
                "00000000000000000000"
                "22222222222222222222"
                "20000100000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20004400000000000002"
                "20003300000000000002"
                "20003300000000000002"
                "20003300000000000002"
                "20003300000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002";

        // Helper vector for drawing the actual # symbols as rects
        std::vector<leffler::shape::Rect> m_map;

        void renderText() {
            const int x = static_cast<int>(m_player.bounds.pos.x);
            const int y = static_cast<int>(m_player.bounds.pos.y);
            dbgText.println("Px=" + std::to_string(x) + ", py=" + std::to_string(y));
            const auto tl = leffler::geom::Vec2i(m_points[TOP_LEFT].pos) >> SHIFT;
            const auto tr = leffler::geom::Vec2i(m_points[TOP_RIGHT].pos) >> SHIFT;
            const auto bl = leffler::geom::Vec2i(m_points[BOTTOM_LEFT].pos) >> SHIFT;
            const auto br = leffler::geom::Vec2i(m_points[BOTTOM_RIGHT].pos) >> SHIFT;
            const auto btTl = static_cast<BlockType>(m_str_map[tl.y * N_COLS + tl.x] - '0');
            const auto btTR = static_cast<BlockType>(m_str_map[tr.y * N_COLS + tr.x] - '0');
            const auto btBL = static_cast<BlockType>(m_str_map[bl.y * N_COLS + bl.x] - '0');
            const auto btBR = static_cast<BlockType>(m_str_map[br.y * N_COLS + br.x] - '0');


            dbgText.println("{" + tl.toString() + ", o:" + std::to_string(btTl) + "}, {" + tr.toString() + ", o:" + std::to_string(btTR) + "}");
            dbgText.println("{" + bl.toString() + ", o:" + std::to_string(btBL) + "}, {" + br.toString() + ", o:" + std::to_string(btBR) + "}");
            dbgText.reset();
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
                const size_t cols = i % N_COLS;
                const size_t rows = i / N_COLS;

                // - '0' because just casting a char (which str[i] returns) results in the ascii number.
                // Subtracting '0' means subtracting 48. Which results in the correct number
                // Say char = '0' and I want it to be an int. Casting gives med 48, so subbing 48 gives me...0 -> correct
                const auto block_type = static_cast<BlockType>(m_str_map[i] - '0');
                const auto color = colorMap.at(block_type);
                leffler::shape::Rect collision_tile{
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
            // Draw the tiles
            for (const auto &collision_tile: m_map) {
                collision_tile.draw(m_renderer);
            }

            // Draw grid
            for (size_t row = 0; row < WINDOW_HEIGHT; row += TILE_SIZE) {
                leffler::shape::Rect line{{0.0f, (float) row}, WINDOW_WIDTH, 2, {10, 100, 100}};
                line.draw(m_renderer);
            }
            for (size_t col = 0; col < WINDOW_WIDTH; col += TILE_SIZE) {
                leffler::shape::Rect line{{(float) col, 0.0f}, 2, WINDOW_HEIGHT, {10, 100, 100}};
                line.draw(m_renderer);
            }

            m_player.bounds.draw(m_renderer);
            for (const auto &p: m_points) {
                p.draw(m_renderer);
            }
            renderText();
        }

        [[nodiscard]] bool moved() const {
            return m_player.vel.x != 0.0f || m_player.vel.y != 0.0f;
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

            if (moved()) {
                leffler::geom::Vec2f newPlayerPos = m_player.bounds.pos + m_player.vel;

                // Clamp basic coords in screen pos so we don't drift off-screen :)
                if (newPlayerPos.x < 0) {
                    newPlayerPos.x = 0;
                } else if (newPlayerPos.x + m_player.bounds.w > WINDOW_WIDTH) {
                    newPlayerPos.x = WINDOW_WIDTH - m_player.bounds.w;
                }
                if (newPlayerPos.y < 0) {
                    newPlayerPos.y = 0;
                } else if (newPlayerPos.y + m_player.bounds.h > WINDOW_HEIGHT) {
                    newPlayerPos.y = WINDOW_HEIGHT - m_player.bounds.h;
                }
                m_player.bounds.pos = newPlayerPos;


                // Update corners
                m_points[TOP_LEFT].pos = {m_player.bounds.pos.x, m_player.bounds.pos.y};
                m_points[TOP_RIGHT].pos = {
                    m_player.bounds.pos.x + m_player.bounds.w - leffler::shape::Point::SIZE, m_player.bounds.pos.y
                };
                m_points[BOTTOM_LEFT].pos = {
                    m_player.bounds.pos.x, m_player.bounds.pos.y + m_player.bounds.h - leffler::shape::Point::SIZE
                };
                m_points[BOTTOM_RIGHT].pos = {
                    m_player.bounds.pos.x + m_player.bounds.w - leffler::shape::Point::SIZE,
                    m_player.bounds.pos.y + m_player.bounds.h - leffler::shape::Point::SIZE
                };



            }

        }
    };
}

int main() {
    MyApp app("Tile Based Collision", WINDOW_WIDTH, WINDOW_HEIGHT, false, {0, 0, 0x55});
    app.start();
}
