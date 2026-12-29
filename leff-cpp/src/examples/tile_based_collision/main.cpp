#include <algorithm>
#include <unordered_map>

#include "Application.h"
#include "DebugTextRenderer.h"
#include "Shape.h"

#define HEADING_RIGHT(n) (n) > 0.0f
#define HEADING_LEFT(n) (n) < 0.0f
#define HEADING_UP(n) (n) < 0.0f
#define HEADING_DOWN(n) (n) > 0.0f

static constexpr Uint8 TILE_SIZE = 32;
static constexpr Uint8 SHIFT = 5;
static constexpr Uint8 N_COLS = 20;
static constexpr Uint8 N_ROWS = 16;
static constexpr int WINDOW_WIDTH = N_COLS * TILE_SIZE;
static constexpr int WINDOW_HEIGHT = N_ROWS * TILE_SIZE;


static constexpr float GRAVITY = 1.5f;
static constexpr float MAX_GRAVITY = 20;
static constexpr float JUMP_FORCE = -GRAVITY * 4;
static constexpr float JUMP_MAX = JUMP_FORCE * 2;

static constexpr int toTileSize(const float i) {
    return static_cast<int>(i) >> SHIFT;
}

namespace {
    class MyApp : public leffler::Application {
        static constexpr float VELOCITY = 4.33f;

        enum State {
            JUMPING,
            FALLING,
            GROUNDED,
            CLIMBING
        };

        struct Player {
            leffler::geom::Vec2f vel;
            leffler::shape::Rect bounds;
            State state;
            bool onLadderTop = false;
        };

        Player m_player{
            .vel = {0.0f, 0.0f},
            .bounds{
                {32.0f, 128.0f},
                TILE_SIZE,
                TILE_SIZE * 2,
                {0xFF, 0xFF, 0xFF}
            },
            .state = FALLING

        };

        leffler::DebugTextRenderer dbgText{m_renderer};

        std::vector<leffler::shape::Point> m_points{
            4,
            leffler::shape::Point{
                {0, 0},
                {255, 0, 0}
            }
        };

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


        [[nodiscard]] BlockType tileAt(const leffler::geom::Vec2i pos) const {
            return static_cast<BlockType>(m_str_map[pos.y * N_COLS + pos.x] - '0');
        }

        [[nodiscard]] BlockType tileAt(
            const std::initializer_list<std::pair<float, float> > points) const {
            for (const auto &[x, y]: points) {
                const auto tileVec = leffler::geom::Vec2i{x, y} >> SHIFT;
                if (BlockType block = tileAt(tileVec); block != NONE) {
                    return block;
                }
            }
            return NONE;
        }

        const std::string m_str_map =
                "00000000000000000000"
                "00000000000000000000"
                "22222222222222222222"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "20000000000000000002"
                "21111411100111111112"
                "20000300000000000002"
                "20000300000000030002"
                "20000300000000030002"
                "20000300000000030002"
                "20000000000000030002"
                "20000000000000030002"
                "22222222222200222222";

        // Helper vector for drawing the actual # symbols as rects
        std::vector<leffler::shape::Rect> m_map;

        void renderText() {
            const int x = static_cast<int>(m_player.bounds.pos.x);
            const int y = static_cast<int>(m_player.bounds.pos.y);
            dbgText.println(
                "Px=" + std::to_string(x) + ", py=" + std::to_string(y) +
                ", state=" + std::to_string(m_player.state) + ", vx=" + std::to_string((int) m_player.vel.x) + ", vy=" +
                std::to_string((int) m_player.vel.y));

            const auto tl = leffler::geom::Vec2i(m_points[TOP_LEFT].pos) >> SHIFT;
            const auto tr = leffler::geom::Vec2i(m_points[TOP_RIGHT].pos) >> SHIFT;
            const auto bl = leffler::geom::Vec2i(m_points[BOTTOM_LEFT].pos) >> SHIFT;
            const auto br = leffler::geom::Vec2i(m_points[BOTTOM_RIGHT].pos) >> SHIFT;
            const auto btTl = tileAt(tl);
            const auto btTR = tileAt(tr);
            const auto btBL = tileAt(bl);
            const auto btBR = tileAt(br);

            dbgText.println(
                "{" + tl.toString() + ", o:" + std::to_string(btTl) + "}, {" + tr.toString() + ", o:" +
                std::to_string(btTR) + "}");
            dbgText.println(
                "{" + bl.toString() + ", o:" + std::to_string(btBL) + "}, {" + br.toString() + ", o:" +
                std::to_string(btBR) + "}");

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
                leffler::shape::Rect line{{0.0f, static_cast<float>(row)}, WINDOW_WIDTH, 2, {10, 100, 100}};
                line.draw(m_renderer);
            }
            for (size_t col = 0; col < WINDOW_WIDTH; col += TILE_SIZE) {
                leffler::shape::Rect line{{static_cast<float>(col), 0.0f}, 2, WINDOW_HEIGHT, {10, 100, 100}};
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
            m_player.vel.x = 0.0f;
            if (m_player.state == CLIMBING) {
                m_player.vel.y = 0;
            } else {
                m_player.vel.y += GRAVITY;
                if (m_player.vel.y > MAX_GRAVITY) {
                    m_player.vel.y = MAX_GRAVITY;
                }
            }

            const auto &b = m_player.bounds;
            const float cx = b.pos.x + b.w / 2;

            const auto isLadder = [this, cx](const float py) {
                const auto t = tileAt(leffler::geom::Vec2i{cx, py} >> SHIFT);
                return t == LADDER || t == LADDER_TOP;
            };
            const bool onLadder = isLadder(b.pos.y + b.h / 2) || isLadder(b.pos.y + b.h - 1);

            const bool climbUp = m_input.m_up && onLadder;
            const bool climbDown = m_input.m_down && (onLadder || m_player.onLadderTop);

            if (climbUp || climbDown) {
                m_player.state = CLIMBING;
                m_player.vel.y = climbUp ? -VELOCITY : VELOCITY;
                m_player.bounds.pos.x = static_cast<float>(toTileSize(cx) * TILE_SIZE);
            } else if (m_player.state == CLIMBING && !onLadder) {
                m_player.state = FALLING;
            }

            if (m_input.m_left && m_player.state != CLIMBING) {
                m_player.vel.x = -VELOCITY;
            }
            if (m_input.m_right && m_player.state != CLIMBING) {
                m_player.vel.x = VELOCITY;
            }
            if (m_input.m_jump) {
                if (m_player.state == GROUNDED) {
                    m_player.state = JUMPING;
                } else if (m_player.state == CLIMBING) {
                    m_player.state = FALLING;
                }
            }


            if (m_player.state == JUMPING && m_player.vel.y > JUMP_MAX) {
                m_player.vel.y += JUMP_FORCE;
            } else if (m_player.state != CLIMBING) {
                m_player.state = FALLING;
            }


            // Resolve collision maddafakka
            if (moved()) {
                const auto [vx, vy] = std::pair{m_player.vel.x, m_player.vel.y};
                float &x = m_player.bounds.pos.x;
                float &y = m_player.bounds.pos.y;
                const float w = m_player.bounds.w;
                const float h = m_player.bounds.h;

                const bool movedOnXAxis = vx != 0.0f;
                const bool movedOnYAxis = vy != 0.0f;

                // check horizontal collision
                x = std::clamp(x + vx, 0.0f, WINDOW_WIDTH - w);
                if (movedOnXAxis) {
                    // If we are heading right then the edge will be along the right corners (x + w), else along the left (x)
                    const float edge = HEADING_RIGHT(vx) ? (x + w - 1) : x;
                    // Points of intersect along the y-axis (left or right corners)
                    const std::initializer_list<std::pair<float, float> > pointsOfIntersect{
                        std::pair{edge, y},
                        std::pair{edge, y + h / 2},
                        std::pair{edge, y + (h - 1)}
                    };
                    const BlockType block = tileAt(pointsOfIntersect);
                    const int col = toTileSize(edge);
                    if (block == SOLID) {
                        // We have hit a collision block TODO: Add ladders, soft etc
                        if (HEADING_RIGHT(vx)) {
                            x = static_cast<float>(col) * TILE_SIZE - w;
                        } else {
                            x = static_cast<float>(col + 1) * TILE_SIZE;
                        }
                    }
                }

                // Check vertical collision
                y = std::clamp(y + vy, 0.0f, WINDOW_HEIGHT - h);
                m_player.onLadderTop = false;
                if (movedOnYAxis) {
                    const float edge = HEADING_DOWN(vy) ? (y + h - 1) : y;
                    // Points of intersect along the x-axis (bottom or top corners)
                    const std::initializer_list<std::pair<float, float> > pointsOfIntersect{
                        std::pair{x, edge},
                        std::pair{(x + w) - 1, edge},
                    };
                    const BlockType block = tileAt(pointsOfIntersect);
                    const int row = toTileSize(edge);
                    // While climbing, only solid blocks stop us
                    if (block != NONE && (m_player.state != CLIMBING || block == SOLID)) {
                        if (HEADING_DOWN(vy)) {
                            switch (block) {
                                case SOLID:
                                case SOFT:
                                case LADDER_TOP:
                                    // Check the center, since a neighbouring tile may be the first hit
                                    m_player.onLadderTop =
                                            tileAt(leffler::geom::Vec2i{x + w / 2, edge} >> SHIFT) == LADDER_TOP;
                                    y = static_cast<float>(row) * TILE_SIZE - h;
                                    m_player.state = GROUNDED;
                                    m_player.vel.y = 0;
                                    break;
                                default:
                                    break;
                            }
                        } else {
                            if (block == SOLID) {
                                y = static_cast<float>((row) + 1) * TILE_SIZE;
                            }
                        }
                    }
                }

                // Update corners
                constexpr int cornerSize = leffler::shape::Point::SIZE;
                m_points[TOP_LEFT].pos = {x, y};
                m_points[TOP_RIGHT].pos = {x + w - cornerSize, y};
                m_points[BOTTOM_LEFT].pos = {x, y + h - cornerSize};
                m_points[BOTTOM_RIGHT].pos = {x + w - cornerSize, y + h - cornerSize};
            }
        }
    };
};

int main() {
    MyApp app("Tile Based Collision", WINDOW_WIDTH, WINDOW_HEIGHT, false, {0, 0, 0x55});
    app.start();
}
