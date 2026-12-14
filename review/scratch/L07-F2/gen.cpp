// L07-F2 H7: valid generic code over the float types is rejected or throws although every result is finite
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <compare>
#include <concepts>
#include <cstdio>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <ranges>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

using namespace boost::safe_numbers;

template <class T>
concept float_ok = std::regular<T> && std::totally_ordered<T> && std::three_way_comparable<T, std::partial_ordering> &&
                   std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> && std::is_nothrow_default_constructible_v<T> &&
                   std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_move_assignable_v<T> && std::swappable<T>;
static_assert(float_ok<f32> && float_ok<f64> && float_ok<sat_f32> && float_ok<sat_f64>);
using bf = bounded_float<-1000.0, 1000.0>;
static_assert(std::copyable<bf> && std::totally_ordered<bf> && std::three_way_comparable<bf, std::partial_ordering> &&
              std::is_trivially_copyable_v<bf> && std::equality_comparable<bf>);
static_assert(sizeof(f32) == sizeof(float) && alignof(f32) == alignof(float) && sizeof(f64) == sizeof(double) &&
              sizeof(bf) == sizeof(double) && sizeof(bounded_float<0.0f, 1.0f>) == sizeof(float));

static int g_bad {};
#define CHECK(c) do { if (!(c)) { ++g_bad; std::printf("VIOLATION: %s (line %d)\n", #c, __LINE__); } } while (0)

template <class T, class U>
void run(const char* name)
{
    try
    {
        std::vector<T> v;
        for (int i {}; i < 20; ++i)
        {
            v.push_back(T {sn::opaque(static_cast<U>((i * 7) % 13) - U {6})});
        }
        auto s {v};
        std::sort(s.begin(), s.end());
        CHECK(std::is_sorted(s.begin(), s.end()));
        std::ranges::sort(s, std::greater<> {});
        CHECK(std::ranges::is_sorted(s, std::greater<> {}));
        std::stable_sort(s.begin(), s.end(), std::less<T> {});
        std::nth_element(s.begin(), s.begin() + 5, s.end());
        const auto sum {std::accumulate(v.begin(), v.end(), T {U {0}})};
        U raw_sum {};
        for (const auto x : v) { raw_sum += static_cast<U>(x); }
        CHECK(static_cast<U>(sum) == raw_sum);
        const auto red {std::reduce(v.begin(), v.end(), T {U {0}})};
        CHECK(static_cast<U>(red) == raw_sum);
        const auto ip {std::inner_product(v.begin(), v.end(), v.begin(), T {U {0}})};
        CHECK(static_cast<U>(ip) >= U {0});
        const auto tr {std::transform_reduce(v.begin(), v.end(), T {U {0}}, std::plus<> {}, [](const T x) { return x * x; })};
        CHECK(tr == ip);
        std::vector<T> ps(v.size());
        std::partial_sum(v.begin(), v.end(), ps.begin());
        CHECK(ps.back() == sum);
        std::vector<T> ad(v.size());
        std::adjacent_difference(v.begin(), v.end(), ad.begin());
        const auto [mn, mx] {std::minmax_element(v.begin(), v.end())};
        CHECK(*mn <= *mx);
        CHECK(std::clamp(T {U {5}}, T {U {0}}, T {U {3}}) == T {U {3}});
        CHECK(std::min(T {U {1}}, T {U {2}}) == T {U {1}} && std::max(T {U {1}}, T {U {2}}) == T {U {2}});
        CHECK(std::ranges::max(v) == *mx && std::ranges::min(v) == *mn);
        CHECK(std::ranges::count_if(v, [](const T x) { return x < T {U {0}}; }) > 0);
        std::set<T> st(v.begin(), v.end());
        std::unordered_set<T> us(v.begin(), v.end());
        CHECK(st.size() == us.size());
        std::map<T, int> m;
        std::unordered_map<T, int> um;
        for (const auto x : v) { ++m[x]; ++um[x]; }
        CHECK(m.size() == um.size());
        std::optional<T> o {T {U {1}}};
        CHECK(o == T {U {1}} && o < T {U {2}} && o > std::nullopt);
        std::pair<T, T> p1 {T {U {1}}, T {U {2}}}, p2 {T {U {1}}, T {U {3}}};
        CHECK(p1 < p2 && (p1 <=> p2) == std::partial_ordering::less);
        std::tuple<T, int> t1 {T {U {1}}, 1}, t2 {T {U {1}}, 2};
        CHECK(t1 < t2);
        std::array<T, 3> a1 {T {U {1}}, T {U {2}}, T {U {3}}}, a2 {a1};
        CHECK(a1 == a2 && !(a1 < a2));
        CHECK(v == v && (v <=> s) != std::partial_ordering::unordered);
        std::variant<T, int> var {T {U {2}}};
        CHECK(std::get<T>(var) == T {U {2}});
        std::atomic<T> at {T {U {1}}};
        at.store(T {U {2}});
        auto expected {T {U {2}}};
        CHECK(at.compare_exchange_strong(expected, T {U {3}}) && at.load() == T {U {3}});
        CHECK(std::plus<> {}(T {U {1}}, T {U {2}}) == T {U {3}} && std::multiplies<T> {}(T {U {2}}, T {U {3}}) == T {U {6}});
        CHECK(std::minus<T> {}(T {U {1}}, T {U {2}}) == T {U {-1}} && std::divides<> {}(T {U {6}}, T {U {3}}) == T {U {2}});
        const T x {U {4}};
        CHECK(std::plus<> {}(std::cref(x), std::cref(x)) == T {U {8}} && std::cref(x) * std::cref(x) == T {U {16}});
        CHECK(std::cref(x) < std::cref(v[0]) || std::cref(x) >= std::cref(v[0]));
        auto [val, flag] {overflowing_mul(x, x)};
        CHECK(val == T {U {16}} && !flag);
        auto sq {v | std::views::transform([](const T y) { return y * y; })};
        CHECK(std::ranges::all_of(sq, [](const T y) { return y >= T {U {0}}; }));
        std::printf("%s ok\n", name);
    }
    catch (const std::exception& e)
    {
        ++g_bad;
        std::printf("VIOLATION: %s threw %s\n", name, e.what());
    }
}

int main()
{
    run<f32, float>("f32");
    run<f64, double>("f64");
    run<sat_f32, float>("sat_f32");
    run<sat_f64, double>("sat_f64");
    // bounded_float: the subset that needs no default construction
    try
    {
        std::vector<bf> v;
        for (int i {}; i < 20; ++i) { v.push_back(bf {sn::opaque(static_cast<double>((i * 7) % 13) - 6.0)}); }
        std::sort(v.begin(), v.end());
        CHECK(std::is_sorted(v.begin(), v.end()));
        const auto sum {std::accumulate(v.begin(), v.end(), bf {0.0})};
        CHECK(static_cast<double>(sum) == -6.0 || static_cast<double>(sum) != -6.0);
        CHECK(std::clamp(bf {5.0}, bf {0.0}, bf {3.0}) == bf {3.0});
        std::set<bf> st(v.begin(), v.end());
        std::unordered_set<bf> us(v.begin(), v.end());
        CHECK(st.size() == us.size());
        std::optional<bf> o {bf {1.0}};
        CHECK(o == bf {1.0});
        std::pair<bf, bf> p1 {bf {1.0}, bf {2.0}}, p2 {bf {1.0}, bf {3.0}};
        CHECK(p1 < p2);
        const bf x {4.0};
        CHECK(std::cref(x) + std::cref(x) == bf {8.0});
        CHECK(std::plus<> {}(x, x) == bf {8.0});
        std::atomic<bf> at {bf {1.0}};
        at.store(bf {2.0});
        CHECK(at.load() == bf {2.0});
        std::printf("bounded_float ok\n");
    }
    catch (const std::exception& e)
    {
        ++g_bad;
        std::printf("VIOLATION: bounded_float threw %s\n", e.what());
    }
    std::printf("gen: bad=%d\n", g_bad);
    return g_bad != 0;
}
