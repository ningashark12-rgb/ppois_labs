#define CATCH_CONFIG_MAIN
#include "../include/catch.hpp"
#include "../include/astar.hpp"
#include "../include/grid.hpp"

#include <cmath>


TEST_CASE("Point equality") {
    REQUIRE(Point{1, 2} == Point{1, 2});
    REQUIRE(Point{1, 2} != Point{2, 1});
}

TEST_CASE("Grid construction and bounds") {
    Grid g(4, 3);
    REQUIRE(g.width() == 4);
    REQUIRE(g.height() == 3);
    REQUIRE(g.in_bounds({3, 2}));
    REQUIRE_FALSE(g.in_bounds({4, 0}));
    REQUIRE_FALSE(g.in_bounds({0, -1}));
    REQUIRE_THROWS_AS(Grid(0, 5), std::invalid_argument);
    REQUIRE_THROWS_AS(Grid(5, -1), std::invalid_argument);
}

TEST_CASE("Walls and costs") {
    Grid g(3, 3);
    REQUIRE_FALSE(g.is_wall({1, 1}));
    g.set_wall({1, 1});
    REQUIRE(g.is_wall({1, 1}));
    REQUIRE_FALSE(g.is_passable({1, 1}));
    g.set_wall({1, 1}, false);
    REQUIRE(g.is_passable({1, 1}));
    REQUIRE_FALSE(g.is_passable({5, 5}));
    REQUIRE(g.cost({0, 0}) == 1);
    g.set_cost({0, 0}, 5);
    REQUIRE(g.cost({0, 0}) == 5);
    REQUIRE_THROWS_AS(g.set_cost({0, 0}, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(g.is_wall({9, 9}), std::out_of_range);
    REQUIRE_THROWS_AS(g.set_wall({-1, 0}), std::out_of_range);
    REQUIRE_THROWS_AS(g.cost({3, 0}), std::out_of_range);
    REQUIRE_THROWS_AS(g.set_cost({0, 3}, 2), std::out_of_range);
    REQUIRE_THROWS_AS(g.neighbors({7, 7}, false), std::out_of_range);
}

TEST_CASE("Neighbors: 4 directions, walls and edges") {
    Grid g(3, 3);
    REQUIRE(g.neighbors({1, 1}, false).size() == 4);
    REQUIRE(g.neighbors({0, 0}, false).size() == 2);
    g.set_wall({1, 0});
    REQUIRE(g.neighbors({1, 1}, false).size() == 3);
}

TEST_CASE("Neighbors: diagonals do not cut corners") {
    Grid g(3, 3);
    REQUIRE(g.neighbors({1, 1}, true).size() == 8);
    g.set_wall({1, 0});  // blocks the diagonals (0,0)<->(1,1) side and (2,0)<->(1,1)
    auto n = g.neighbors({0, 1}, true);
    bool has_up_right = false;
    for (Point p : n) {
        if (p == Point{1, 0}) has_up_right = true;
    }
    REQUIRE_FALSE(has_up_right);
    // diagonal (1,1) -> (2,0) needs (2,1) and (1,0) free; (1,0) is a wall
    for (Point p : g.neighbors({1, 1}, true)) REQUIRE(p != Point{2, 0});
    for (Point p : g.neighbors({1, 1}, true)) REQUIRE(p != Point{0, 0});
}

TEST_CASE("Heuristics") {
    REQUIRE(heuristic(Heuristic::Manhattan, {0, 0}, {3, 4}) == Approx(7.0));
    REQUIRE(heuristic(Heuristic::Euclidean, {0, 0}, {3, 4}) == Approx(5.0));
    REQUIRE(heuristic(Heuristic::Chebyshev, {0, 0}, {3, 4}) == Approx(4.0));
    REQUIRE(heuristic(Heuristic::Manhattan, {2, 2}, {2, 2}) == Approx(0.0));
    REQUIRE(std::string(heuristic_name(Heuristic::Manhattan)) == "Manhattan");
    REQUIRE(std::string(heuristic_name(Heuristic::Euclidean)) == "Euclidean");
    REQUIRE(std::string(heuristic_name(Heuristic::Chebyshev)) == "Chebyshev");
}

TEST_CASE("A*: straight line on an empty grid") {
    Grid g(5, 1);
    auto r = a_star(g, {0, 0}, {4, 0});
    REQUIRE(r.found);
    REQUIRE(r.cost == Approx(4.0));
    REQUIRE(r.path.size() == 5);
    REQUIRE(r.path.front() == Point{0, 0});
    REQUIRE(r.path.back() == Point{4, 0});
}

TEST_CASE("A*: start equals goal") {
    Grid g(3, 3);
    auto r = a_star(g, {1, 1}, {1, 1});
    REQUIRE(r.found);
    REQUIRE(r.cost == Approx(0.0));
    REQUIRE(r.path.size() == 1);
}

TEST_CASE("A*: goes around a wall") {
    auto p = Grid::parse(
        "S.#..\n"
        "..#..\n"
        "..#..\n"
        ".....\n"
        "....G\n");
    auto r = a_star(p.grid, *p.start, *p.goal);
    REQUIRE(r.found);
    REQUIRE(r.cost == Approx(8.0));  // 4 right + 4 down, forced below the wall
    for (Point q : r.path) REQUIRE_FALSE(p.grid.is_wall(q));
}

TEST_CASE("A*: no path when the goal is walled in") {
    auto p = Grid::parse(
        "S.#..\n"
        "..#..\n"
        "..#.G\n");
    auto r = a_star(p.grid, *p.start, *p.goal);
    REQUIRE_FALSE(r.found);
    REQUIRE(r.path.empty());
}

TEST_CASE("A*: invalid start or goal throws") {
    Grid g(3, 3);
    g.set_wall({1, 1});
    REQUIRE_THROWS_AS(a_star(g, {1, 1}, {0, 0}), std::invalid_argument);
    REQUIRE_THROWS_AS(a_star(g, {0, 0}, {1, 1}), std::invalid_argument);
    REQUIRE_THROWS_AS(a_star(g, {-1, 0}, {0, 0}), std::invalid_argument);
    REQUIRE_THROWS_AS(a_star(g, {0, 0}, {9, 9}), std::invalid_argument);
}

TEST_CASE("A*: avoids expensive cells when a cheaper detour exists") {
    auto p = Grid::parse(
        "S9G\n"
        "...\n");
    // direct: 9 + 1 = 10; detour down, across, up: 1 + 1 + 1 + 1 = 4
    auto r = a_star(p.grid, *p.start, *p.goal);
    REQUIRE(r.found);
    REQUIRE(r.cost == Approx(4.0));
    REQUIRE(r.path.size() == 5);
}

TEST_CASE("A*: diagonal moves are shorter") {
    Grid g(5, 5);
    auto straight = a_star(g, {0, 0}, {4, 4}, Heuristic::Manhattan, false);
    auto diag = a_star(g, {0, 0}, {4, 4}, Heuristic::Euclidean, true);
    REQUIRE(straight.cost == Approx(8.0));
    REQUIRE(diag.cost == Approx(4.0 * std::sqrt(2.0)));
    REQUIRE(diag.path.size() == 5);
}

TEST_CASE("A*: admissible heuristics give the same optimal cost") {
    auto p = Grid::parse(
        "S..#......\n"
        ".#.#.####.\n"
        ".#...#....\n"
        ".#####.##.\n"
        ".....#..#.\n"
        ".###.#.##.\n"
        "...#...#.G\n");
    auto a = a_star(p.grid, *p.start, *p.goal, Heuristic::Manhattan, false);
    auto b = a_star(p.grid, *p.start, *p.goal, Heuristic::Euclidean, false);
    auto c = a_star(p.grid, *p.start, *p.goal, Heuristic::Chebyshev, false);
    REQUIRE(a.found);
    REQUIRE(a.cost == Approx(b.cost));
    REQUIRE(a.cost == Approx(c.cost));
    // a better-informed heuristic never expands more nodes
    REQUIRE(a.expanded <= c.expanded);
}

TEST_CASE("A*: path is connected step by step") {
    auto p = Grid::parse(
        "S...\n"
        ".##.\n"
        "...G\n");
    auto r = a_star(p.grid, *p.start, *p.goal);
    REQUIRE(r.found);
    for (std::size_t i = 1; i < r.path.size(); ++i) {
        int d = std::abs(r.path[i].x - r.path[i - 1].x) + std::abs(r.path[i].y - r.path[i - 1].y);
        REQUIRE(d == 1);
    }
}

TEST_CASE("Grid::parse reads walls, costs, start and goal") {
    auto p = Grid::parse("S#3\r\n.#G\r\n");
    REQUIRE(p.grid.width() == 3);
    REQUIRE(p.grid.height() == 2);
    REQUIRE(p.grid.is_wall({1, 0}));
    REQUIRE(p.grid.cost({2, 0}) == 3);
    REQUIRE(*p.start == Point{0, 0});
    REQUIRE(*p.goal == Point{2, 1});
}

TEST_CASE("Grid::parse rejects bad input") {
    REQUIRE_THROWS_AS(Grid::parse(""), std::invalid_argument);
    REQUIRE_THROWS_AS(Grid::parse("..\n...\n"), std::invalid_argument);
    REQUIRE_THROWS_AS(Grid::parse("..?\n"), std::invalid_argument);
}

TEST_CASE("Grid::to_string draws the path, start and goal") {
    auto p = Grid::parse(
        "S..\n"
        "#.#\n"
        "..G\n");
    auto r = a_star(p.grid, *p.start, *p.goal);
    REQUIRE(r.found);
    std::string out = p.grid.to_string(r.path, p.start, p.goal);
    REQUIRE(out == "S*.\n#*#\n.*G\n");
    // without a path it reproduces the map (cost digits and walls included)
    auto q = Grid::parse("S5#\n..G\n");
    REQUIRE(q.grid.to_string({}, q.start, q.goal) == "S5#\n..G\n");
    // large cost is capped to one digit in the picture
    Grid g(1, 1);
    g.set_cost({0, 0}, 20);
    REQUIRE(g.to_string() == "9\n");
}
