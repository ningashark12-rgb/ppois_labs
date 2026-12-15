# Extra Assignment: A* Algorithm

A* shortest-path search on a rectangular grid, implemented in C++17.

## Structure

```
extra_assignment/a_star/
├── include/
│   ├── grid.hpp      # Point, Grid (walls, cell costs, neighbours, text I/O)
│   ├── astar.hpp     # heuristics and the a_star() function
│   └── catch.hpp     # Catch2 (single header) used by the tests
├── src/
│   └── main.cpp      # console menu
└── tests/
    └── test_astar.cpp
```

## How it works

A* keeps, for every cell, `g(n)`: the cheapest known cost from the start to `n`.
It repeatedly takes from the **open list** (a priority queue) the cell with the
smallest

    f(n) = g(n) + h(n)

where `h(n)` is a heuristic estimate of the remaining cost to the goal. For each
reachable neighbour it computes a new cost `g' = g(current) + step`; if that is
better than the known `g`, it records the new cost and the parent cell and pushes
the neighbour into the open list. When the goal is taken from the open list, the
path is rebuilt by following the parent links back to the start.

- The cost of a move is the cost of the cell being entered (1 by default, up to
  9 on the map), multiplied by sqrt(2) for a diagonal step.
- Diagonal moves are optional (4 or 8 directions) and never cut a wall corner.
- Stale queue entries (a cell pushed earlier with a worse `g`) are skipped.
- If the open list becomes empty, no path exists.

### Heuristics

| Heuristic | Formula | Admissible for |
|---|---|---|
| Manhattan | `\|dx\| + \|dy\|` | 4-direction moves |
| Euclidean | `sqrt(dx² + dy²)` | 4- and 8-direction moves |
| Chebyshev | `max(\|dx\|, \|dy\|)` | 4- and 8-direction moves |

A heuristic is *admissible* if it never overestimates the real cost; then A*
returns an optimal path. With `h = 0` A* becomes Dijkstra's algorithm.

## Complexity

With V cells and a binary-heap priority queue:

- Time: O(V log V) in the worst case (each cell is expanded a bounded number of
  times, each push/pop costs O(log V)). A good heuristic expands far fewer cells.
- Space: O(V) for the `g` values, parent links and the open list.

## Map format

`#` wall, `.` free cell (cost 1), `2`-`9` free cell with that cost, `S` start,
`G` goal, `*` path (output only).

## Interface

| Item | Description |
|---|---|
| `Grid(w, h)` | empty grid; `set_wall`, `is_wall`, `is_passable`, `set_cost`, `cost`, `neighbors` |
| `Grid::parse(text)` | reads a map from text, returns grid with optional start and goal |
| `Grid::to_string(path, start, goal)` | draws the map with the path |
| `heuristic(h, a, b)` | Manhattan / Euclidean / Chebyshev estimate |
| `a_star(grid, start, goal, h, diagonal)` | returns `SearchResult{found, path, cost, expanded}` |

Errors: `std::out_of_range` for points outside the grid, `std::invalid_argument`
for bad sizes, costs, map text, or a start/goal that is outside the grid or on a wall.

## Build and run

```
cd extra_assignment/a_star

# console menu
g++ -std=c++17 -o app.exe src/main.cpp
./app.exe

# unit tests (Catch2)
g++ -std=c++17 -o tests.exe tests/test_astar.cpp
./tests.exe
```

On Windows PowerShell use `.\app.exe` and `.\tests.exe`.

## Tests

18 test cases (98 assertions): grid bounds, walls and costs, neighbours with and
without diagonals (no corner cutting), heuristics, straight and detour paths,
unreachable goal, start equal to goal, invalid input, weighted cells, diagonal
moves, agreement of admissible heuristics on the optimal cost, map parsing and
drawing. Line coverage is about 97% for both headers.
