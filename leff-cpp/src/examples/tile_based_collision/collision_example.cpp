Tile based collision for any player size (C++ playground version)
==================================================================

- Moves and resolves one axis at a time: X first, then Y using the corrected X.
- Loops over every tile along the leading edge, so players larger than a tile
  can't pass through single-tile walls.
- Outside the map counts as wall.
- Assumes speed stays below one tile (TILE_SIZE px) per frame.


#include <cmath>   // std::floor

void tick() override {
    auto solid = [&](const int tx, const int ty) {
        if (tx < 0 || tx >= N_TILES_X || ty < 0 || ty >= N_TILES_Y) return true;  // outside = wall
        return m_str_map[ty * N_TILES_X + tx] == '#';
    };
    auto to_tile = [](const float px) {
        return static_cast<int>(std::floor(px / TILE_SIZE));
    };
    constexpr float EPS = 0.01f;   // keeps an edge exactly on a tile line out of the next tile

    // ... your input code setting m_player.vel ...

    auto &pos = m_player.bounds.pos;
    auto &vel = m_player.vel;
    const float w = m_player.bounds.w;
    const float h = m_player.bounds.h;

    // ---- X axis ----
    pos.x += vel.x;
    const int top    = to_tile(pos.y);
    const int bottom = to_tile(pos.y + h - EPS);

    if (vel.x < 0) {
        const int col = to_tile(pos.x);                        // column under the left edge
        for (int ty = top; ty <= bottom; ++ty) {
            if (solid(col, ty)) {
                pos.x = static_cast<float>((col + 1) * TILE_SIZE);
                vel.x = 0;
                break;
            }
        }
    } else if (vel.x > 0) {
        const int col = to_tile(pos.x + w - EPS);              // column under the right edge
        for (int ty = top; ty <= bottom; ++ty) {
            if (solid(col, ty)) {
                pos.x = static_cast<float>(col * TILE_SIZE) - w;
                vel.x = 0;
                break;
            }
        }
    }

    // ---- Y axis (uses the corrected x) ----
    pos.y += vel.y;
    const int left  = to_tile(pos.x);
    const int right = to_tile(pos.x + w - EPS);

    if (vel.y < 0) {
        const int row = to_tile(pos.y);                        // row under the top edge
        for (int tx = left; tx <= right; ++tx) {
            if (solid(tx, row)) {
                pos.y = static_cast<float>((row + 1) * TILE_SIZE);
                vel.y = 0;
                break;
            }
        }
    } else if (vel.y > 0) {
        const int row = to_tile(pos.y + h - EPS);              // row under the bottom edge
        for (int tx = left; tx <= right; ++tx) {
            if (solid(tx, row)) {
                pos.y = static_cast<float>(row * TILE_SIZE) - h;
                vel.y = 0;
                break;
            }
        }
    }
}
