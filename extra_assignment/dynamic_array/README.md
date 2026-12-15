# Extra Assignment: Dynamic Array

A generic dynamic array `DynamicArray<T>` implemented in C++17 on top of a raw
memory buffer (`operator new` / placement new), without using `std::vector`.

## Structure

```
extra_assignment/dynamic_array/
├── include/
│   ├── dynamic_array.hpp   # the container (header-only template)
│   └── catch.hpp           # Catch2 (single header), used by the tests
├── src/
│   └── main.cpp            # console menu demonstrating the container
└── tests/
    └── test_dynamic_array.cpp
```

## How it works

The array keeps three fields: a pointer to the buffer (`data_`), the number of
stored elements (`size_`) and the size of the buffer (`capacity_`).

- When the buffer is full, `push_back` / `insert` allocate a new buffer of
  **double** the capacity (0 → 1 → 2 → 4 → 8 → ...), move the elements over and
  free the old buffer.
- When only a quarter of the buffer is used, `pop_back` / `erase` **halve** the
  capacity (never below 4), so repeated add/remove at a boundary does not
  resize every time.

### Invariants

1. `0 <= size_ <= capacity_`
2. Elements are stored contiguously in `data_[0 .. size_)`; the rest of the
   buffer is uninitialized memory.
3. `capacity_ == 0` if and only if `data_ == nullptr`.
4. Capacity changes only geometrically (x2 on growth, /2 on shrink).

## Interface

| Group | Operations |
|---|---|
| Construction | default, from `initializer_list`, copy, move, destructor |
| Assignment | copy-assignment (copy-and-swap), move-assignment |
| Access | `operator[]`, `at(i)` (bounds-checked), `front()`, `back()` |
| Capacity | `size()`, `capacity()`, `empty()`, `reserve(n)`, `shrink_to_fit()` |
| Modifiers | `push_back`, `pop_back`, `insert(i, x)`, `erase(i)`, `clear()`, `swap` |
| Iteration | `begin()` / `end()` (const and non-const), range-based `for` |
| Comparison | `==`, `!=` |
| Output | `operator<<` prints `[1, 2, 3]` |

Invalid indices or operations on an empty array throw `std::out_of_range`.

## Complexity

| Operation | Time | Notes |
|---|---|---|
| `operator[]`, `at`, `front`, `back` | O(1) | |
| `push_back` | amortized O(1) | O(n) only when the buffer is reallocated |
| `pop_back` | amortized O(1) | |
| `insert(i, x)`, `erase(i)` | O(n) | elements after `i` are shifted |
| `clear` | O(n) | destroys the elements, keeps the buffer |
| copy construction / assignment | O(n) | |
| `==` | O(n) | |

Space: O(n) (at most about 4 times the number of elements because of the
shrink rule).

## Build and run

```
cd extra_assignment/dynamic_array

# console menu
g++ -std=c++17 -o app.exe src/main.cpp
./app.exe

# unit tests (Catch2)
g++ -std=c++17 -o tests.exe tests/test_dynamic_array.cpp
./tests.exe
```

On Windows PowerShell use `.\app.exe` and `.\tests.exe`.

## Tests

19 test cases (64 assertions) cover growth and shrink policy, insertion and
removal at the front, middle and end, bounds checking, copy/move semantics
(including self-assignment), comparison, iterators, stream output and
non-trivial element types (`std::string`). Line coverage of
`dynamic_array.hpp` is about 99%.
