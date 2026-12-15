#define CATCH_CONFIG_MAIN
#include "../include/catch.hpp"
#include "../include/dynamic_array.hpp"

#include <sstream>
#include <string>

TEST_CASE("Default array is empty") {
    DynamicArray<int> a;
    REQUIRE(a.empty());
    REQUIRE(a.size() == 0);
    REQUIRE(a.capacity() == 0);
}

TEST_CASE("push_back grows capacity geometrically") {
    DynamicArray<int> a;
    std::size_t caps[5];
    for (int i = 0; i < 5; ++i) {
        a.push_back(i + 1);
        caps[i] = a.capacity();
    }
    REQUIRE(caps[0] == 1);
    REQUIRE(caps[1] == 2);
    REQUIRE(caps[2] == 4);
    REQUIRE(caps[3] == 4);
    REQUIRE(caps[4] == 8);
    REQUIRE(a.size() == 5);
    REQUIRE(a[4] == 5);
}

TEST_CASE("push_back of own element is safe across reallocation") {
    DynamicArray<int> a{1};
    a.push_back(a[0]);
    a.push_back(a[0]);
    REQUIRE(a == DynamicArray<int>{1, 1, 1});
}

TEST_CASE("at and operator[] with bounds checking") {
    DynamicArray<int> a{10, 20, 30};
    REQUIRE(a.at(1) == 20);
    a.at(1) = 25;
    REQUIRE(a[1] == 25);
    REQUIRE_THROWS_AS(a.at(3), std::out_of_range);
    const DynamicArray<int>& c = a;
    REQUIRE(c.at(0) == 10);
    REQUIRE_THROWS_AS(c.at(99), std::out_of_range);
}

TEST_CASE("front and back") {
    DynamicArray<int> a{1, 2, 3};
    REQUIRE(a.front() == 1);
    REQUIRE(a.back() == 3);
    const DynamicArray<int>& c = a;
    REQUIRE(c.front() == 1);
    REQUIRE(c.back() == 3);
    DynamicArray<int> e;
    REQUIRE_THROWS_AS(e.front(), std::out_of_range);
    REQUIRE_THROWS_AS(e.back(), std::out_of_range);
    const DynamicArray<int>& ce = e;
    REQUIRE_THROWS_AS(ce.front(), std::out_of_range);
    REQUIRE_THROWS_AS(ce.back(), std::out_of_range);
}

TEST_CASE("pop_back removes last and throws when empty") {
    DynamicArray<int> a{1, 2};
    a.pop_back();
    REQUIRE(a == DynamicArray<int>{1});
    a.pop_back();
    REQUIRE(a.empty());
    REQUIRE_THROWS_AS(a.pop_back(), std::out_of_range);
}

TEST_CASE("insert at front, middle, end") {
    DynamicArray<int> a{2, 4};
    a.insert(0, 1);
    a.insert(2, 3);
    a.insert(4, 5);
    REQUIRE(a == DynamicArray<int>{1, 2, 3, 4, 5});
    REQUIRE_THROWS_AS(a.insert(6, 0), std::out_of_range);
}

TEST_CASE("insert into empty array") {
    DynamicArray<int> a;
    a.insert(0, 7);
    REQUIRE(a == DynamicArray<int>{7});
}

TEST_CASE("erase at front, middle, end") {
    DynamicArray<int> a{1, 2, 3, 4, 5};
    a.erase(0);
    a.erase(1);
    a.erase(2);
    REQUIRE(a == DynamicArray<int>{2, 4});
    REQUIRE_THROWS_AS(a.erase(2), std::out_of_range);
}

TEST_CASE("shrinks when a quarter full") {
    DynamicArray<int> a;
    for (int i = 0; i < 16; ++i) a.push_back(i);
    REQUIRE(a.capacity() == 16);
    for (int i = 0; i < 12; ++i) a.pop_back();  // size 4 <= 16/4
    REQUIRE(a.capacity() == 8);
    a.erase(0);
    a.erase(0);  // size 2 <= 8/4
    REQUIRE(a.capacity() == 4);
    REQUIRE(a.size() == 2);
}

TEST_CASE("clear keeps capacity, shrink_to_fit trims it") {
    DynamicArray<int> a{1, 2, 3};
    std::size_t cap = a.capacity();
    a.clear();
    REQUIRE(a.empty());
    REQUIRE(a.capacity() == cap);
    a.shrink_to_fit();
    REQUIRE(a.capacity() == 0);

    DynamicArray<int> b;
    b.reserve(10);
    b.push_back(1);
    b.shrink_to_fit();
    REQUIRE(b.capacity() == 1);
    b.shrink_to_fit();  // already tight
    REQUIRE(b.capacity() == 1);
}

TEST_CASE("reserve never shrinks") {
    DynamicArray<int> a;
    a.reserve(8);
    REQUIRE(a.capacity() == 8);
    a.reserve(2);
    REQUIRE(a.capacity() == 8);
}

TEST_CASE("copy constructor and copy assignment are deep") {
    DynamicArray<std::string> a{"a", "b", "c"};
    DynamicArray<std::string> b(a);
    b[0] = "z";
    REQUIRE(a[0] == "a");
    DynamicArray<std::string> c;
    c = a;
    c[1] = "y";
    REQUIRE(a[1] == "b");
    c = c;  // self-assignment
    REQUIRE(c.size() == 3);
}

TEST_CASE("move constructor and move assignment") {
    DynamicArray<int> a{1, 2, 3};
    DynamicArray<int> b(std::move(a));
    REQUIRE(a.empty());
    REQUIRE(b == DynamicArray<int>{1, 2, 3});
    DynamicArray<int> c{9};
    c = std::move(b);
    REQUIRE(b.empty());
    REQUIRE(c == DynamicArray<int>{1, 2, 3});
    c = std::move(c);  // self-move must not destroy data
    REQUIRE(c.size() == 3);
}

TEST_CASE("equality and inequality") {
    DynamicArray<int> a{1, 2, 3};
    DynamicArray<int> b{1, 2, 3};
    DynamicArray<int> c{1, 2, 4};
    DynamicArray<int> d{1, 2};
    REQUIRE(a == b);
    REQUIRE(a != c);
    REQUIRE(a != d);
}

TEST_CASE("iterators and range-for") {
    DynamicArray<int> a{1, 2, 3};
    int sum = 0;
    for (int x : a) sum += x;
    REQUIRE(sum == 6);
    for (int& x : a) x *= 2;
    const DynamicArray<int>& c = a;
    sum = 0;
    for (auto it = c.begin(); it != c.end(); ++it) sum += *it;
    REQUIRE(sum == 12);
}

TEST_CASE("stream output") {
    DynamicArray<int> a{1, 2, 3};
    std::ostringstream os;
    os << a;
    REQUIRE(os.str() == "[1, 2, 3]");
    std::ostringstream os2;
    os2 << DynamicArray<int>();
    REQUIRE(os2.str() == "[]");
}

TEST_CASE("swap") {
    DynamicArray<int> a{1};
    DynamicArray<int> b{2, 3};
    a.swap(b);
    REQUIRE(a == DynamicArray<int>{2, 3});
    REQUIRE(b == DynamicArray<int>{1});
}

TEST_CASE("works with non-trivial types and many elements") {
    DynamicArray<std::string> a;
    for (int i = 0; i < 1000; ++i) a.push_back(std::to_string(i));
    REQUIRE(a.size() == 1000);
    REQUIRE(a[999] == "999");
    a.insert(500, "mid");
    REQUIRE(a[500] == "mid");
    REQUIRE(a[501] == "500");
}
