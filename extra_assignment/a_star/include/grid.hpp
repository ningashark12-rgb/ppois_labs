#ifndef GRID_HPP
#define GRID_HPP

#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/** A cell coordinate: x is the column, y is the row. */
struct Point {
    int x = 0;
    int y = 0;
    bool operator==(const Point& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Point& o) const { return !(*this == o); }
};

/**
 * Rectangular map. Every cell is either a wall or free; a free cell has a
 * cost >= 1 (the price of entering it).
 *
 * Text format (parse / to_string):
 *   '#' wall, '.' free (cost 1), '2'..'9' free with that cost,
 *   'S' start, 'G' goal, '*' path (only produced by to_string)
 */
class Grid {
public:
    Grid(int width, int height) : width_(width), height_(height) {
        if (width <= 0 || height <= 0) throw std::invalid_argument("Grid: size must be positive");
        walls_.assign(static_cast<std::size_t>(width) * height, 0);
        costs_.assign(static_cast<std::size_t>(width) * height, 1);
    }

    int width() const { return width_; }
    int height() const { return height_; }

    bool in_bounds(Point p) const { return p.x >= 0 && p.y >= 0 && p.x < width_ && p.y < height_; }

    bool is_wall(Point p) const {
        check(p);
        return walls_[index(p)] != 0;
    }

    /** In bounds and not a wall. */
    bool is_passable(Point p) const { return in_bounds(p) && walls_[index(p)] == 0; }

    void set_wall(Point p, bool wall = true) {
        check(p);
        walls_[index(p)] = wall ? 1 : 0;
    }

    int cost(Point p) const {
        check(p);
        return costs_[index(p)];
    }

    void set_cost(Point p, int c) {
        check(p);
        if (c < 1) throw std::invalid_argument("Grid: cell cost must be >= 1");
        costs_[index(p)] = c;
    }

    /** Reachable neighbours of p; diagonal moves never cut a wall corner. */
    std::vector<Point> neighbors(Point p, bool diagonal) const {
        check(p);
        std::vector<Point> result;
        const int straight[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (const auto& d : straight) {
            Point n{p.x + d[0], p.y + d[1]};
            if (is_passable(n)) result.push_back(n);
        }
        if (diagonal) {
            const int diag[4][2] = {{1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
            for (const auto& d : diag) {
                Point n{p.x + d[0], p.y + d[1]};
                if (is_passable(n) && is_passable({p.x + d[0], p.y}) && is_passable({p.x, p.y + d[1]})) {
                    result.push_back(n);
                }
            }
        }
        return result;
    }

    /** Text picture of the map; marks the path with '*', start 'S', goal 'G'. */
    std::string to_string(const std::vector<Point>& path = {}, std::optional<Point> start = std::nullopt,
                          std::optional<Point> goal = std::nullopt) const {
        std::vector<std::string> rows(height_, std::string(width_, '.'));
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                Point p{x, y};
                if (is_wall(p)) {
                    rows[y][x] = '#';
                } else if (cost(p) > 1) {
                    rows[y][x] = static_cast<char>('0' + (cost(p) > 9 ? 9 : cost(p)));
                }
            }
        }
        for (const Point& p : path) {
            if (in_bounds(p)) rows[p.y][p.x] = '*';
        }
        if (start && in_bounds(*start)) rows[start->y][start->x] = 'S';
        if (goal && in_bounds(*goal)) rows[goal->y][goal->x] = 'G';
        std::string out;
        for (const std::string& r : rows) out += r + "\n";
        return out;
    }

    struct Parsed;
    static Parsed parse(const std::string& text);

private:
    int width_;
    int height_;
    std::vector<char> walls_;
    std::vector<int> costs_;

    std::size_t index(Point p) const { return static_cast<std::size_t>(p.y) * width_ + p.x; }
    void check(Point p) const {
        if (!in_bounds(p)) throw std::out_of_range("Grid: point is outside the grid");
    }
};

/** Result of reading a map from text. */
struct Grid::Parsed {
    Grid grid;
    std::optional<Point> start;
    std::optional<Point> goal;
};

inline Grid::Parsed Grid::parse(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    if (lines.empty()) throw std::invalid_argument("Grid::parse: empty map");
    const std::size_t width = lines[0].size();
    for (const std::string& l : lines) {
        if (l.size() != width) throw std::invalid_argument("Grid::parse: rows have different lengths");
    }
    Parsed result{Grid(static_cast<int>(width), static_cast<int>(lines.size())), std::nullopt, std::nullopt};
    for (std::size_t y = 0; y < lines.size(); ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            Point p{static_cast<int>(x), static_cast<int>(y)};
            char c = lines[y][x];
            if (c == '#') {
                result.grid.set_wall(p);
            } else if (c >= '2' && c <= '9') {
                result.grid.set_cost(p, c - '0');
            } else if (c == 'S') {
                result.start = p;
            } else if (c == 'G') {
                result.goal = p;
            } else if (c != '.' && c != '*') {
                throw std::invalid_argument(std::string("Grid::parse: unknown character '") + c + "'");
            }
        }
    }
    return result;
}

#endif  // GRID_HPP
