// Where the other modules of a row go when a block is inserted. Pure C++, testable without Rack.
#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

struct RowBox { float x, w; };

// Returns the new x of every module in `others` so that [x0, x0+blockW) is free.
// A module whose center is left of x0 stays on the left, all others move right.
// The order within the row never changes; modules only move as far as needed.
inline std::vector<float> makeRoom(const std::vector<RowBox>& others, float x0, float blockW) {
    std::vector<std::size_t> order(others.size());
    for (std::size_t i = 0; i < order.size(); i++) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return others[a].x < others[b].x; });

    std::vector<float> x(others.size());
    auto isLeft = [&](std::size_t i) { return others[i].x + others[i].w * 0.5f < x0; };

    float limit = x0;                                   // left side, from the block outwards
    for (std::size_t k = order.size(); k-- > 0;) {
        std::size_t i = order[k];
        if (!isLeft(i)) continue;
        x[i] = std::min(others[i].x, limit - others[i].w);
        limit = x[i];
    }
    limit = x0 + blockW;                                // right side
    for (std::size_t i : order) {
        if (isLeft(i)) continue;
        x[i] = std::max(others[i].x, limit);
        limit = x[i] + others[i].w;
    }
    return x;
}
