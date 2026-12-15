#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>

#include "../include/astar.hpp"
#include "../include/grid.hpp"

namespace {

const char* kDemoMap =
    "S..#......\n"
    ".#.#.####.\n"
    ".#...#....\n"
    ".#####.##.\n"
    ".....#..#.\n"
    ".###.#.##.\n"
    "...#...#.G\n";

struct State {
    Grid grid;
    Point start;
    Point goal;
    Heuristic heuristic = Heuristic::Manhattan;
    bool diagonal = false;
    SearchResult last;
};

int read_int(const char* prompt) {
    int value;
    std::cout << prompt;
    while (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter an integer: ";
    }
    return value;
}

Point read_point() {
    int x = read_int("  x (column): ");
    int y = read_int("  y (row):    ");
    return {x, y};
}

void load(State& s, const std::string& text) {
    Grid::Parsed p = Grid::parse(text);
    s.grid = p.grid;
    s.start = p.start.value_or(Point{0, 0});
    s.goal = p.goal.value_or(Point{p.grid.width() - 1, p.grid.height() - 1});
    s.last = SearchResult{};
}

void show(const State& s) {
    std::cout << "\nMap (S start, G goal, # wall, digits = cell cost, * path):\n"
              << s.grid.to_string(s.last.path, s.start, s.goal) << "Heuristic: " << heuristic_name(s.heuristic)
              << ", moves: " << (s.diagonal ? "8 directions" : "4 directions") << "\n";
}

void print_menu() {
    std::cout << "\n=== A* pathfinding ===\n"
                 "1. Show map\n"
                 "2. Toggle wall\n"
                 "3. Set start\n"
                 "4. Set goal\n"
                 "5. Set cell cost (1-9)\n"
                 "6. Choose heuristic\n"
                 "7. Toggle diagonal moves\n"
                 "8. Run A*\n"
                 "9. Load map from file\n"
                 "10. Reset to demo map\n"
                 "0. Exit\n"
                 "Choice: ";
}

}  // namespace

int main() {
    State s{Grid(1, 1), {0, 0}, {0, 0}, Heuristic::Manhattan, false, SearchResult{}};
    load(s, kDemoMap);
    for (;;) {
        show(s);
        print_menu();
        int choice;
        if (!(std::cin >> choice)) break;
        try {
            switch (choice) {
                case 1: break;
                case 2: {
                    Point p = read_point();
                    s.grid.set_wall(p, !s.grid.is_wall(p));
                    s.last = SearchResult{};
                    break;
                }
                case 3: s.start = read_point(); s.last = SearchResult{}; break;
                case 4: s.goal = read_point(); s.last = SearchResult{}; break;
                case 5: {
                    Point p = read_point();
                    s.grid.set_cost(p, read_int("  cost: "));
                    s.last = SearchResult{};
                    break;
                }
                case 6: {
                    int h = read_int("1 = Manhattan, 2 = Euclidean, 3 = Chebyshev: ");
                    if (h < 1 || h > 3) throw std::invalid_argument("choose 1, 2 or 3");
                    s.heuristic = static_cast<Heuristic>(h - 1);
                    break;
                }
                case 7: s.diagonal = !s.diagonal; break;
                case 8: {
                    s.last = a_star(s.grid, s.start, s.goal, s.heuristic, s.diagonal);
                    if (s.last.found) {
                        std::cout << "Path found: cost " << s.last.cost << ", " << s.last.path.size()
                                  << " cells, " << s.last.expanded << " nodes expanded\n";
                    } else {
                        std::cout << "No path exists (" << s.last.expanded << " nodes expanded)\n";
                    }
                    break;
                }
                case 9: {
                    std::string name;
                    std::cout << "File name: ";
                    std::cin >> name;
                    std::ifstream in(name);
                    if (!in) throw std::runtime_error("cannot open file " + name);
                    std::stringstream buf;
                    buf << in.rdbuf();
                    load(s, buf.str());
                    break;
                }
                case 10: load(s, kDemoMap); break;
                case 0: return 0;
                default: std::cout << "Unknown option.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
    return 0;
}
