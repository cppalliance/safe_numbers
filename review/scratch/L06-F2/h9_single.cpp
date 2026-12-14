// H7: valid constant expressions on 128-bit-basis bounded types and bounded_float must compile
#include "/Users/mattborland/Documents/boost/libs/safe_numbers/extra/single_include/boost/safe_numbers.hpp"

#include <cstdio>

using namespace boost::safe_numbers;
using uint128_t = boost::int128::uint128;
using int128_t = boost::int128::int128;

constexpr uint128_t two64 {uint128_t{1} << 64};
constexpr uint128_t umax {(std::numeric_limits<uint128_t>::max)()};
constexpr int128_t imax {(std::numeric_limits<int128_t>::max)()};
constexpr int128_t imin {(std::numeric_limits<int128_t>::min)()};

using bu = bounded_uint<uint128_t{10}, uint128_t{1} << 100>;
using bfull = bounded_uint<uint128_t{0}, (std::numeric_limits<uint128_t>::max)()>;
using bi = bounded_int<-(int128_t{1} << 100), int128_t{1} << 100>;
using bifull = bounded_int<(std::numeric_limits<int128_t>::min)(), (std::numeric_limits<int128_t>::max)()>;

static_assert(std::is_same_v<bu::basis_type, u128>);
static_assert(std::is_same_v<bi::basis_type, i128>);

constexpr bu a {two64};
constexpr bu b {uint128_t{12345}};
static_assert(static_cast<uint128_t>(a + b) == two64 + 12345U);
static_assert(static_cast<uint128_t>(a - b) == two64 - 12345U);
static_assert(static_cast<uint128_t>(a * b) == two64 * 12345U);
static_assert(static_cast<uint128_t>(a / b) == two64 / 12345U);
static_assert(static_cast<uint128_t>(a % b) == two64 % 12345U);
static_assert(a > b && a != b && (a <=> b) == std::strong_ordering::greater);
constexpr auto inc_a = [] { auto t {a}; ++t; t++; --t; return t; }();
static_assert(static_cast<uint128_t>(inc_a) == two64 + 1U);
constexpr auto cmp_a = [] { auto t {a}; t += b; t -= b; t *= b; t /= b; return t; }();
static_assert(cmp_a == a);
static_assert(static_cast<u128>(a) == u128{two64});
static_assert(static_cast<std::uint64_t>(b) == 12345U);
static_assert(static_cast<u64>(b) == u64{12345U});
static_assert(static_cast<std::uint16_t>(b) == 12345U);
static_assert(static_cast<bounded_uint<10U, 20000U>>(b) == bounded_uint<10U, 20000U>{std::uint16_t{12345}});
static_assert(static_cast<bu>(bounded_uint<10U, 20000U>{std::uint16_t{12345}}) == b);
static_assert(static_cast<uint128_t>((std::numeric_limits<bu>::max)()) == uint128_t{1} << 100);
static_assert(static_cast<uint128_t>((std::numeric_limits<bu>::min)()) == 10U);

constexpr bfull f1 {umax};
constexpr bfull f0 {uint128_t{0}};
static_assert(static_cast<uint128_t>(f1 - f1) == 0U);
static_assert(static_cast<uint128_t>(f1 / f1) == 1U);
static_assert(static_cast<uint128_t>(f0 * f1) == 0U);
static_assert(static_cast<uint128_t>(f1 + f0) == umax);

constexpr bi s1 {-(int128_t{1} << 90)};
constexpr bi s2 {int128_t{1024}};
static_assert(static_cast<int128_t>(s1 + s2) == -(int128_t{1} << 90) + 1024);
static_assert(static_cast<int128_t>(s1 - s2) == -(int128_t{1} << 90) - 1024);
static_assert(static_cast<int128_t>(s1 * s2) == -(int128_t{1} << 100));
static_assert(static_cast<int128_t>(s1 / s2) == -(int128_t{1} << 80));
static_assert(static_cast<int128_t>(s1 % s2) == 0);
static_assert(static_cast<int128_t>(-s1) == (int128_t{1} << 90));
static_assert(static_cast<int128_t>(+s1) == -(int128_t{1} << 90));
static_assert(s1 < s2);
static_assert(static_cast<i128>(s2) == i128{int128_t{1024}});
static_assert(static_cast<std::int64_t>(s2) == 1024);
static_assert(static_cast<std::int16_t>(s2) == 1024);
static_assert(static_cast<bounded_int<-5000, 5000>>(s2) == bounded_int<-5000, 5000>{std::int16_t{1024}});
static_assert(static_cast<bi>(bounded_int<-5000, 5000>{std::int16_t{-1024}}) == bi{int128_t{-1024}});
constexpr auto inc_s = [] { auto t {s2}; ++t; t++; --t; t--; t += s2; t -= s2; t *= s2; t /= s2; return t; }();
static_assert(inc_s == s2);

constexpr bifull g1 {imax};
constexpr bifull g0 {imin};
static_assert(static_cast<int128_t>(g1 + g0) == -1);
static_assert(static_cast<int128_t>(g0 / g1) == -1);
static_assert(static_cast<int128_t>(g0 % g1) == -1);
static_assert(static_cast<int128_t>(-g1) == -imax);
static_assert(static_cast<int128_t>(g0 / bifull{int128_t{1}}) == imin);
static_assert(static_cast<int128_t>(g0 * bifull{int128_t{1}}) == imin);
static_assert(static_cast<int128_t>(bifull{int128_t{-1}} * g1) == -imax);
static_assert(static_cast<int128_t>(bifull{-(int128_t{1} << 63)} * bifull{int128_t{1} << 64}) == imin);
static_assert(static_cast<int128_t>(bifull{int128_t{1} << 64} * bifull{-(int128_t{1} << 63)}) == imin);

// bounded_float
using bf = bounded_float<0.0, 1.0>;
using bff = bounded_float<-1.0f, 1.0f>;
using binf = bounded_float<0.0, std::numeric_limits<double>::infinity()>;
constexpr bf x {0.25};
constexpr bf y {0.5};
static_assert(static_cast<double>(x + y) == 0.75);
static_assert(static_cast<double>(y - x) == 0.25);
static_assert(static_cast<double>(x * y) == 0.125);
static_assert(static_cast<double>(x / y) == 0.5);
static_assert(x < y && x != y && (x <=> y) == std::partial_ordering::less);
static_assert(static_cast<float>(x) == 0.25f);
static_assert(x.to_basis() == f64{0.25});
constexpr auto cx = [] { auto t {x}; t += y; t -= y; t *= y; t /= y; return t; }();
static_assert(cx == x);
static_assert(static_cast<bff>(x) == bff{0.25f});
static_assert(static_cast<bf>(bff{0.5f}) == y);
static_assert(static_cast<double>(bff{-0.5f}) == -0.5);
static_assert(static_cast<double>((std::numeric_limits<bf>::max)()) == 1.0);
static_assert(static_cast<double>((std::numeric_limits<bf>::min)()) == 0.0);
static_assert(static_cast<double>(std::numeric_limits<bf>::epsilon()) == 0.0);
constexpr binf big {std::numeric_limits<double>::infinity()};
static_assert(static_cast<double>(big) == std::numeric_limits<double>::infinity());
static_assert(static_cast<float>(big) == std::numeric_limits<float>::infinity());
static_assert(big == big);
constexpr binf fin {1e300};
static_assert(static_cast<double>(fin * binf{10.0}) == 1e301);

int main()
{
    std::puts("ok");
    return 0;
}
