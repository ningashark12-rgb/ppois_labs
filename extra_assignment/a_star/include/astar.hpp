#ifndef ASTAR_HPP
#define ASTAR_HPP

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

#include "grid.hpp"

enum class Heuristic { Manhattan, Euclidean, Chebyshev };

/**
 * Estimated cost from a to b.
 * Manhattan is admissible for 4-direction moves; Euclidean and Chebyshev are
 * admissible for 8-direction moves (diagonal step costs sqrt(2)).
 */
inline double heuristic(Heuristic h, Point a, Point b) {
    const double dx = std::abs(a.x - b.x);
    const double dy = std::abs(a.y - b.y);
    switch (h) {
        case Heuristic::Manhattan: return dx + dy;
        case Heuristic::Euclidean: return std::sqrt(dx * dx + dy * dy);
        case Heuristic::Chebyshev: return std::max(dx, dy);
    }
    return 0.0;  // unreachable
}

inline const char* heuristic_name(Heuristic h) {
    switch (h) {
        case Heuristic::Manhattan: return "Manhattan";
        case Heuristic::Euclidean: return "Euclidean";
        case Heuristic::Chebyshev: return "Chebyshev";
    }
    return "?";
}

struct SearchResult {
    bool found = false;
    std::vector<Point> path;   // start ... goal (empty if not found)
    double cost = 0.0;         // total cost g(goal)
    std::size_t expanded = 0;  // nodes taken from the open list and expanded
};

/**
 * A* search from start to goal.
 * f(n) = g(n) + h(n); the open list is a priority queue ordered by smallest f.
 * Moving into a cell costs cost(cell), multiplied by sqrt(2) for a diagonal step.
 * Throws std::invalid_argument if start or goal is outside the grid or a wall.
 */
inline SearchResult a_star(const Grid& grid, Point start, Point goal, Heuristic h = Heuristic::Manhattan,
                           bool diagonal = false) {
    if (!grid.is_passable(start)) throw std::invalid_argument("a_star: start is outside the grid or a wall");
    if (!grid.is_passable(goal)) throw std::invalid_argument("a_star: goal is outside the grid or a wall");

    const int width = grid.width();
    const std::size_t total = static_cast<std::size_t>(width) * grid.height();
    auto index = [width](Point p) { return static_cast<std::size_t>(p.y) * width + p.x; };

    std::vector<double> g(total, std::numeric_limits<double>::infinity());
    std::vector<long> parent(total, -1);

    struct Node {
        double f;
        double g;
        Point p;
    };
    // smallest f first; on equal f prefer the larger g (closer to the goal)
    auto worse = [](const Node& a, const Node& b) { return a.f != b.f ? a.f > b.f : a.g < b.g; };
    std::priority_queue<Node, std::vector<Node>, decltype(worse)> open(worse);

    SearchResult result;
    g[index(start)] = 0.0;
    open.push({heuristic(h, start, goal), 0.0, start});

    while (!open.empty()) {
        Node cur = open.top();
        open.pop();
        if (cur.g > g[index(cur.p)]) continue;  // stale queue entry, a better route was found
        ++result.expanded;

        if (cur.p == goal) {
            result.found = true;
            result.cost = cur.g;
            for (long i = static_cast<long>(index(goal)); i != -1; i = parent[i]) {
                result.path.push_back({static_cast<int>(i % width), static_cast<int>(i / width)});
            }
            std::reverse(result.path.begin(), result.path.end());
            return result;
        }

        for (Point n : grid.neighbors(cur.p, diagonal)) {
            const bool diag_step = n.x != cur.p.x && n.y != cur.p.y;
            const double step = grid.cost(n) * (diag_step ? std::sqrt(2.0) : 1.0);
            const double ng = cur.g + step;
            if (ng < g[index(n)]) {
                g[index(n)] = ng;
                parent[index(n)] = static_cast<long>(index(cur.p));
                open.push({ng + heuristic(h, n, goal), ng, n});
            }
        }
    }
    return result;  // open list empty: goal unreachable
}

#endif  // ASTAR_HPP
