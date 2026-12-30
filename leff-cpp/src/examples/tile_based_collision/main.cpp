#include <algorithm>
#include <unordered_map>

#include "Application.h"
#include "DebugTextRenderer.h"
#include "Shape.h"

#define HEADING_RIGHT(n) (n) > 0.0f
#define HEADING_LEFT(n) (n) < 0.0f
#define HEADING_UP(n) (n) < 0.0f
#define HEADING_DOWN(n) (n) > 0.0f

namespace {
    constexpr Uint8 TILE_SIZE = 32;
    constexpr Uint8 SHIFT = 5;
    constexpr Uint8 N_COLS = 20;
    constexpr Uint8 N_ROWS = 16;
    constexpr int WINDOW_WIDTH = N_COLS * TILE_SIZE;
    constexpr int WINDOW_HEIGHT = N_ROWS * TILE_SIZE;
    constexpr float GRAVITY = 1.5f;
    constexpr float MAX_GRAVITY = 20;
    constexpr float JUMP_FORCE = -GRAVITY * 4;
    constexpr float JUMP_MAX = JUMP_FORCE * 2;
    constexpr float VELOCITY = 4.33f;
    constexpr Uint8 COYOTE_FRAMES = 3;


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
        bool onSoftBlock = false;
        bool shimmyDown = false;
        Uint8 coyoteFrames = COYOTE_FRAMES;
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

    const std::string m_str_map =
            "00000000000000000000"
            "00000000000000000000"
            "22222222222222222222"
            "20000000000000000002"
            "20000000000000000002"
            "20000000000000000002"
            "20000000000000000002"
            "20000000000000000002"
            "21111411100111242222"
            "20000300000000030002"
            "20000300000000030002"
            "20000300000000030002"
            "20000300000000030002"
            "20000001111110030002"
            "20000000000000030002"
            "22222222222211222222";

    // Helper vector for drawing the actual # symbols as rects
    std::vector<leffler::shape::Rect> m_map;

    class MyApp : public leffler::Application {
    private:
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

        void renderText() {
            const int x = static_cast<int>(m_player.bounds.pos.x);
            const int y = static_cast<int>(m_player.bounds.pos.y);
            dbgText.println(
                "Px=" + std::to_string(x) + ", py=" + std::to_string(y) +
                ", state=" + std::to_string(m_player.state) + ", vx=" + std::to_string((int) m_player.vel.x) + ", vy=" +
                std::to_string((int) m_player.vel.y) + ", s=" +std::to_string( m_player.onSoftBlock));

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

        void tick() override {
            // Input functions set speed and state
            applyGravity();
            handleClimbing();
            handleWalking();
            handleShimmyDown();
            handleJumping();

            // Movement functions, move on one axis and resolve collision
            moveX();
            moveY();

            // For debug logging only
            updateCorners();
        }

    private:
        void applyGravity() {
            if (m_player.state == CLIMBING) {
                m_player.vel.y = 0;
            } else {
                m_player.vel.y = std::min(m_player.vel.y + GRAVITY, MAX_GRAVITY);
            }
        }

        void handleClimbing() {
            const auto &pb = m_player.bounds;
            const float centerX = pb.pos.x + pb.w / 2;

            const auto isLadder = [centerX](const float py) {
                const auto vec2Tiled = toTiledVec2(centerX, py);
                const auto block = tileAt(vec2Tiled);
                return block == LADDER || block == LADDER_TOP;
            };
            const bool onLadder = isLadder(pb.pos.y + pb.h / 2) || isLadder(pb.pos.y + pb.h - 1);

            const bool isClimbingUp = m_input.m_up && onLadder;
            const bool isClimbingDown = m_input.m_down && (onLadder || m_player.onLadderTop);

            if (isClimbingUp || isClimbingDown) {
                m_player.state = CLIMBING;
                m_player.vel.y = isClimbingUp ? -VELOCITY : VELOCITY;
                m_player.bounds.pos.x = static_cast<float>(toTileSize(centerX) * TILE_SIZE); // Snap X to ladder
            } else if (m_player.state == CLIMBING && !onLadder) {
                m_player.state = FALLING;
            }
        }

        void handleWalking() {
            m_player.vel.x = 0.0f;
            if (m_player.state == CLIMBING) {
                // No x vel applied if on ladder
                return;
            }
            if (m_input.m_left) {
                m_player.vel.x = -VELOCITY;
            } else if (m_input.m_right) {
                m_player.vel.x = VELOCITY;
            }
        }

        void handleShimmyDown() {
            if (m_player.state == GROUNDED && m_player.onSoftBlock) {
                if (m_input.m_down && m_input.m_jump) {
                    m_player.bounds.pos.y += TILE_SIZE;
                    m_player.state = FALLING;
                }
            }
        }

        void handleJumping() {
            if (m_input.m_jump) {
                if (m_player.state == GROUNDED && m_player.coyoteFrames > 0) {
                    // Jump if grounded
                    m_player.state = JUMPING;
                } else if (m_player.state == CLIMBING) {
                    // Let go off ladder
                    m_player.state = FALLING;
                }
            }

            if (m_player.state == JUMPING) {
                if (--m_player.coyoteFrames == 0) {
                    m_player.coyoteFrames = 0;
                }

                if (m_player.vel.y > JUMP_MAX) {
                    m_player.vel.y += JUMP_FORCE;
                } else {
                    // Start descending
                    m_player.state = FALLING;
                }
            }
        }

        void moveX() {
            const float vx = m_player.vel.x;
            if (vx == 0.0f) {
                return;
            }
            const float w = m_player.bounds.w;
            const float h = m_player.bounds.h;
            const float y = m_player.bounds.pos.y;

            float &xPos = m_player.bounds.pos.x;
            xPos = std::clamp(xPos + vx, 0.0f, WINDOW_WIDTH - w);

            const bool headingRight = vx > 0;
            const float edge = headingRight ? (xPos + w - 1) : xPos;

            const std::initializer_list<std::pair<float, float> > pointsOfIntersect = {
                {edge, y},
                {edge, y + h / 2},
                {edge, y + h - 1}
            };
            if (tileAt(pointsOfIntersect) == SOLID) {
                const int col = toTileSize(edge);
                // Set resolved x position
                xPos = headingRight ? tileToPx(col) - w : tileToPx(col + 1);
            }
        }

        void moveY() {
            // Initial state
            m_player.onLadderTop = false;

            const float vy = m_player.vel.y;
            if (vy == 0.0f) {
                return;
            }
            const float w = m_player.bounds.w;
            const float h = m_player.bounds.h;
            const float x = m_player.bounds.pos.x;
            float &yPos = m_player.bounds.pos.y;

            yPos = std::clamp(yPos + vy, 0.0f, WINDOW_HEIGHT - h);

            const bool headingDown = vy > 0.0f;
            const float edge = headingDown ? yPos + h - 1 : yPos;
            const int row = toTileSize(edge);

            const std::initializer_list<std::pair<float, float> > pointsOfIntersect = {
                {x, edge},
                {x + w - 1, edge}
            };
            const BlockType block = tileAt(pointsOfIntersect);

            if (headingDown && canLandOn(block)) {
                // Check the center, since a neighboring tile may be the first hit
                const auto convertedPos = toTiledVec2(x + w / 2, edge);
                m_player.onLadderTop = tileAt(convertedPos) == LADDER_TOP;
                m_player.state = GROUNDED;
                m_player.onSoftBlock = block == SOFT;
                m_player.coyoteFrames = COYOTE_FRAMES;
                m_player.vel.y = 0.0f;
                yPos = tileToPx(row) - h;
                return;
            }

            if (!headingDown && block == SOLID) {
                yPos = tileToPx(row + 1); // hit our head
            }

            if (m_player.state == GROUNDED) {
                if (-- m_player.coyoteFrames <= 0) {
                    m_player.state = FALLING; // walked off an edge
                }
            }
        }

        void updateCorners() {
            constexpr int cornerSize = leffler::shape::Point::SIZE;
            const auto &[x, y] = m_player.bounds.pos;
            const float right = x + m_player.bounds.w - cornerSize;
            const float bottom = y + m_player.bounds.h - cornerSize;
            m_points[TOP_LEFT].pos = {x, y};
            m_points[TOP_RIGHT].pos = {right, y};
            m_points[BOTTOM_LEFT].pos = {x, bottom};
            m_points[BOTTOM_RIGHT].pos = {right, bottom};
        }

        // Helpers
        static BlockType tileAt(const leffler::geom::Vec2i pos) {
            return static_cast<BlockType>(m_str_map[pos.y * N_COLS + pos.x] - '0');
        }

        static BlockType tileAt(
            const std::initializer_list<std::pair<float, float> > points) {
            for (const auto &[x, y]: points) {
                const auto tileVec = toTiledVec2(x, y);
                if (const BlockType block = tileAt(tileVec); block != NONE) {
                    return block;
                }
            }
            return NONE;
        }

        constexpr int toTileSize(const float i) {
            return static_cast<int>(i) >> SHIFT;
        }

        constexpr float tileToPx(const int i) {
            return static_cast<float>(i << SHIFT);
        }

        [[nodiscard]] bool canLandOn(const BlockType block) const {
            if (m_player.state == CLIMBING) {
                return block == SOLID;
            }
            return block == SOLID || block == SOFT || block == LADDER_TOP;
        }

        static bool isLadder(const float x, const float y) {
            const BlockType block = tileAt(toTiledVec2(x, y));
            return block == LADDER || block == LADDER_TOP;
        }

        static leffler::geom::Vec2i toTiledVec2(const float x, const float y) {
            return leffler::geom::Vec2i{x, y} >> SHIFT;
        }
    };
};

int main() {
    MyApp app("Tile Based Collision", WINDOW_WIDTH, WINDOW_HEIGHT, false, {0, 0, 0x55});
    app.start();
}
