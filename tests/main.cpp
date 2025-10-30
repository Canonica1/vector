#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include <my_vector.hpp>

#include <vector>
#include <string>
#include <numeric>
#include <type_traits>
#include <stdexcept>
#include <utility>

template <class T>
static void Check(const my::vector<T>& a, const std::vector<T>& expected) {
    REQUIRE(a.size() == expected.size());
    for (size_t i = 0; i < a.size(); ++i) {
        REQUIRE(a[i] == expected[i]);
    }
}

TEST_CASE("Constructors", "[vector]") {
    using V = my::vector<int>;

    SECTION("default") {
        V v;
        REQUIRE(v.size() == 0u);
        REQUIRE(v.capacity() == 0u);
        REQUIRE(v.empty());
    }

    SECTION("size ctor (value-initialized)") {
        V v(5);
        Check(v, std::vector<int>(5));
    }

    SECTION("size + value ctor") {
        V v(4, 7);
        Check(v, std::vector<int>(4, 7));
    }

    SECTION("initializer_list") {
        V v{1, 2, 3, 4};
        Check(v, std::vector<int>{1, 2, 3, 4});
    }

    SECTION("copy ctor / deep copy") {
        V a{1, 2, 3};
        V b(a);
        b[0] = 9;
        Check(a, std::vector<int>{1, 2, 3});
        Check(b, std::vector<int>{9, 2, 3});
    }

    SECTION("move ctor") {
        V a{5, 6};
        V b(std::move(a));
        Check(b, std::vector<int>{5, 6});
        REQUIRE(b.size() == 2u);
    }
}

TEST_CASE("Assignment", "[vector]") {
    using V = my::vector<std::string>;

    V a = {"x", "y"};
    V b;
    b = a;
    REQUIRE(b.size() == 2u);
    b[0] = "z";
    REQUIRE(a[0] == "x");
    REQUIRE(b[0] == "z");

    V c;
    c = std::move(b);
    REQUIRE(c.size() == 2u);
    REQUIRE(c[0] == "z");
    REQUIRE(c[1] == "y");

    V d;
    d = {"a", "b", "c"};
    Check(d, std::vector<std::string>{"a", "b", "c"});
}

TEST_CASE("Capacity / reserve / resize / shrink_to_fit", "[vector]") {
    using V = my::vector<int>;

    V v;
    REQUIRE(v.capacity() == 0);

    v.reserve(10);
    REQUIRE(v.capacity() >= 10);
    REQUIRE(v.size() == 0);

    v.resize(5);
    Check(v, std::vector<int>(5));
    auto old_cap = v.capacity();

    v.resize(8, 7);
    Check(v, std::vector<int>({0, 0, 0, 0, 0, 7, 7, 7}));
    REQUIRE(v.capacity() >= old_cap);

    v.shrink_to_fit();
    REQUIRE(v.capacity() >= v.size());
}

TEST_CASE("Element access", "[vector]") {
    using V = my::vector<int>;

    V v{1, 2, 3, 4, 5};

    REQUIRE(v.front() == 1);
    REQUIRE(v.back() == 5);
    REQUIRE(&v[0] == v.data());

    REQUIRE(v.at(0) == 1);
    REQUIRE(v.at(4) == 5);
    REQUIRE_THROWS_AS(v.at(5), std::out_of_range);
} 

TEST_CASE("Modifiers: push/emplace/pop/clear", "[vector]") {
    using V = my::vector<std::pair<int, int>>;

    V v;
 
    v.push_back({1, 2});
    v.push_back({3, 4});
    REQUIRE(v.size() == 2u);

    auto& ref = v.emplace_back(7, 8);
    REQUIRE(ref.first == 7);
    REQUIRE(ref.second == 8);
    REQUIRE(v.back().first == 7);

    v.pop_back();
    REQUIRE(v.size() == 2u);
    REQUIRE(v.back().first == 3);

    v.clear();
    REQUIRE(v.size() == 0u);
    REQUIRE(v.empty());
}

TEST_CASE("Insert / erase", "[vector]") {
    using V = my::vector<int>;

    V v{1, 2, 4};

    auto it = v.insert(v.begin() + 2, 3);
    REQUIRE(*it == 3);
    Check(v, std::vector<int>{1, 2, 3, 4});

    it = v.erase(v.begin() + 1);
    REQUIRE(*it == 3);
    Check(v, std::vector<int>{1, 3, 4});

    it = v.insert(v.end(), 5);
    REQUIRE(*it == 5);
    Check(v, std::vector<int>{1, 3, 4, 5});
}

TEST_CASE("Contiguous memory", "[vector][layout]") {
    my::vector<int> v;
    v.resize(256);
    for (int i = 0; i < 255; ++i) {
        REQUIRE(&v[i] + 1 == &v[i + 1]);
    }
}

TEST_CASE("Reallocation semantics (data() may change)", "[vector][growth]") {
    my::vector<int> v;
    v.reserve(8);
    for (int i = 0; i < 8; ++i) {
        v.push_back(i);
    }
    auto p0 = v.data();
    auto cap = v.capacity();

    v.push_back(8);
    REQUIRE(v.size() == 9u);
    REQUIRE(v.capacity() >= cap + 1);
    REQUIRE(v.data() != p0);
    for (int i = 0; i <= 8; ++i) {
        REQUIRE(v[i] == i);
    }
}

TEST_CASE("Iterators / algorithms", "[vector][iter]") {
    my::vector<int> v{1, 2, 3, 4, 5};
    int sum = std::accumulate(v.begin(), v.end(), 0);
    REQUIRE(sum == 15);

    const auto& cv = v;
    REQUIRE(*(cv.begin()) == 1);
    REQUIRE(*(cv.cbegin()) == 1);
    REQUIRE(cv.end() - cv.begin() == static_cast<std::ptrdiff_t>(cv.size()));
}

TEST_CASE("Move-only types support", "[vector][move]") {
    struct MoveOnly {
        int x;
        explicit MoveOnly(int x) : x(x) {}
        MoveOnly(const MoveOnly&) = delete;
        MoveOnly& operator=(const MoveOnly&) = delete;
        MoveOnly(MoveOnly&&) noexcept = default;
        MoveOnly& operator=(MoveOnly&&) noexcept = default;
        bool operator==(const MoveOnly& other) const { return x == other.x; }
    };

    my::vector<MoveOnly> v;
    v.emplace_back(1);
    v.push_back(MoveOnly{2});
    REQUIRE(v.size() == 2u);
    REQUIRE(v[0].x == 1);
    REQUIRE(v[1].x == 2);

    my::vector<MoveOnly> m = std::move(v);
    REQUIRE(m.size() == 2u);
    REQUIRE(m[0].x == 1);
    REQUIRE(m[1].x == 2);
}
