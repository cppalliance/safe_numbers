// L07-F2 H8: -Wfloat-equal leaks from the library into user code that only uses the safe float types
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <optional>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;

template <class T>
bool generic_eq(const T a, const T b) { return a == b && !(a != b); }

struct point
{
    f32 x {};
    f64 y {};
    friend bool operator==(const point&, const point&) = default;
    friend auto operator<=>(const point&, const point&) = default;
};

template <class T, class U>
int run()
{
    const T a {U {1}};
    const T b {U {2}};
    int n {};
    n += a == b;
    n += a != b;
    n += (a <=> b) == std::partial_ordering::less;
    n += a < b;
    n += generic_eq(a, b);
    const std::vector<T> v {a, b};
    n += static_cast<int>(std::count(v.begin(), v.end(), a));
    n += std::find(v.begin(), v.end(), b) != v.end();
    n += v == v;
    n += (v <=> v) == std::partial_ordering::equivalent;
    const std::pair<T, T> p {a, b};
    n += p == p;
    n += p < p;
    const std::tuple<T, T> t {a, b};
    n += t == t;
    const std::optional<T> o {a};
    n += o == a;
    n += o == o;
    const std::array<T, 2> arr {a, b};
    n += arr == arr;
    n += std::equal_to<T> {}(a, b);
    n += std::equal_to<> {}(a, b);
    n += std::ranges::find(v, a) != v.end();
    n += std::ranges::equal(v, v);
    const std::unordered_set<T> s {a, b};
    n += static_cast<int>(s.count(a));
    n += isnan(a) + isinf(a) + isfinite(a) + isnormal(a) + signbit(a) + fpclassify(a);
    n += isunordered(a, b) + isgreater(a, b) + islessgreater(a, b);
    n += overflowing_add(a, b).second;
    n += static_cast<int>(static_cast<U>(a + b)) + static_cast<int>(static_cast<U>(a / b)) + static_cast<int>(static_cast<U>(a * b));
    n += std::numeric_limits<T>::max() == std::numeric_limits<T>::max();
    n += static_cast<int>(static_cast<U>(sqrt(a) + fmax(a, b) + fabs(a) + copysign(a, b)));
    n += static_cast<int>(static_cast<std::int64_t>(lround(a))) + static_cast<int>(static_cast<std::int32_t>(ilogb(a)));
    return n;
}

int main()
{
    int n {run<f32, float>() + run<f64, double>() + run<sat_f32, float>() + run<sat_f64, double>()};
    const bounded_float<0.0f, 10.0f> x {1.0f};
    const bounded_float<0.0f, 10.0f> y {2.0f};
    n += x == y;
    n += x != y;
    n += (x <=> y) == std::partial_ordering::less;
    n += generic_eq(x, y);
    n += static_cast<int>(static_cast<float>(x + y));
    n += static_cast<int>(static_cast<float>(std::numeric_limits<bounded_float<0.0f, 10.0f>>::max()));
    const bounded_float<-1.0, 1.0> z {0.5};
    n += static_cast<int>(static_cast<float>(z));
    const point p1 {};
    const point p2 {};
    n += p1 == p2;
    n += (p1 <=> p2) == std::partial_ordering::equivalent;
    n += 1.5_f32 == 1.5_f32;
    n += 1.5_f64 == 1.5_f64;
    using vf = simd::vec<f32, 4>;
    const vf va {f32 {1.0f}};
    const vf vb {f32 {2.0f}};
    n += simd::all_of(va == vb) + simd::any_of(va != vb) + simd::all_of(va < vb);
    n += static_cast<int>(static_cast<float>(simd::reduce_min(simd::min(va, vb))));
    n += static_cast<int>(static_cast<float>((va + vb)[0]));
    std::printf("%d\n", n);
    return 0;
}
