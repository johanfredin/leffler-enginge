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
            int width() {
                return static_cast<int>(bounds.w);
            }
            int height() {
                return static_cast<int>(bounds.h);
            }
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

        // Retrieve the block type in the map for the current index
        [[nodiscard]] BlockType tileAt(const int i) const  {
            return static_cast<BlockType>(m_str_map[i] - '0');
        }
        [[nodiscard]] BlockType tileAt(const leffler::geom::Vec2i pos) const  {
            return static_cast<BlockType>(m_str_map[pos.y * N_COLS + pos.x] - '0');
        }

        const std::string m_str_map =
                "00000000000000000000"
                "00000000000000000000"
                "22222222222222222222"
                "20000100000000000002"
                "20000000000000000002"
                "20000000002000000002"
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
            const auto btTl = tileAt(tl);
            const auto btTR = tileAt(tr);
            const auto btBL = tileAt(bl);
            const auto btBR = tileAt(br);


            dbgText.println("{" + tl.toString() + ", o:" + std::to_string(btTl) + "}, {" + tr.toString() + ", o:" + std::to_string(btTR) + "}");
            dbgText.println("{" + bl.toString() + ", o:" + std::to_string(btBL) + "}, {" + br.toString() + ", o:" +std::to_string(btBR) + "}");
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

            // Draw player
            m_player.bounds.draw(m_renderer);

            renderText();
        }

        [[nodiscard]] bool moved() const {
            return m_player.vel.x != 0.0f || m_player.vel.y != 0.0f;
        }

        void tick() override {
            m_player.vel = {0.0f, 0.0f};

            // Update vel based on input
            if (m_input.m_up) {
                m_player.vel.y = -VELOCITY;
            } if (m_input.m_down) {
                m_player.vel.y = VELOCITY;
            }
            if (m_input.m_left) {
                m_player.vel.x = -VELOCITY;
            } if (m_input.m_right) {
                m_player.vel.x = VELOCITY;
            }


            // Resolve collision maddafakka
            if (moved()) {
                leffler::geom::Vec2f newPlayerPos = m_player.bounds.pos + m_player.vel;
                float &x = newPlayerPos.x;
                float &y = newPlayerPos.y;
                const float w = m_player.bounds.w;
                const float h = m_player.bounds.h;

                // Clamp basic cords in screen pos so we don't drift off-screen :)
                if (x < 0) {
                    x = 0;
                } else if (x + w > WINDOW_WIDTH) {
                    x = WINDOW_WIDTH - w;
                }
                if (y < 0) {
                    y = 0;
                } else if (y + h > WINDOW_HEIGHT) {
                    y = WINDOW_HEIGHT - h;
                }

                // Update corners
                constexpr int cornerSize = leffler::shape::Point::SIZE;
                m_points[TOP_LEFT].pos = newPlayerPos;
                m_points[TOP_RIGHT].pos = {x + w - cornerSize, y};
                m_points[BOTTOM_LEFT].pos = {x, y + h - cornerSize};
                m_points[BOTTOM_RIGHT].pos = {x + w - cornerSize, y + h - cornerSize};


                const auto &vel = m_player.vel;
                if (vel.y < 0.0f) {
                    // Heading up
                    const auto &tl = leffler::geom::Vec2i{m_points[TOP_LEFT].pos} >> SHIFT;
                    const auto &tr = leffler::geom::Vec2i{m_points[TOP_RIGHT].pos} >> SHIFT;
                    const auto btTl = tileAt(tl.y * N_COLS + tl.x);
                    const auto btTR = tileAt(tr.y * N_COLS + tr.x);
                    if (btTl || btTR) {
                        y = tl.y + 1 << SHIFT;
                    }
                } if (vel.y > 0.0f) {
                    // Heading down
                    const auto &bl = leffler::geom::Vec2i{m_points[BOTTOM_LEFT].pos} >> SHIFT;
                    const auto &br = leffler::geom::Vec2i{m_points[BOTTOM_RIGHT].pos} >> SHIFT;
                    const auto btBl = tileAt(bl);
                    const auto btBR = tileAt(br);
                    if (btBl || btBR) {
                        y = (bl.y - 2) << SHIFT;
                    }
                }

                if (vel.x < 0.0f) {
                    // Heading left
                    const auto &tl = leffler::geom::Vec2i{m_points[TOP_LEFT].pos} >> SHIFT;
                    const auto &bl = leffler::geom::Vec2i{m_points[BOTTOM_LEFT].pos} >> SHIFT;
                    const auto btTl = tileAt(tl);
                    const auto btBL = tileAt(bl);
                    if (btTl || btBL) {
                        x = (tl.x + 1 << SHIFT) + 1.0f;
                    }
                }  if (vel.x > 0.0f) {
                    // Heading right
                    const auto &tR = leffler::geom::Vec2i{m_points[TOP_RIGHT].pos} >> SHIFT;
                    const auto &bR = leffler::geom::Vec2i{m_points[BOTTOM_RIGHT].pos} >> SHIFT;
                    const auto btTR = tileAt(tR);
                    const auto btBR = tileAt(bR);
                    if (btTR || btBR) {
                        x = tR.x - 1 << SHIFT;
                    }
                }

                // Update player pos with the resolved positions
                m_player.bounds.pos = newPlayerPos;
            }
        }
    };
}

int main() {
    MyApp app("Tile Based Collision", WINDOW_WIDTH, WINDOW_HEIGHT, false, {0, 0, 0x55});
    app.start();
}
