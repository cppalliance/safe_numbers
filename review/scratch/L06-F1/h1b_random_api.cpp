// H1b: the rest of the distribution API on bounded types
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/random.hpp>
#include <random>
#include <sstream>
#include <cstdio>

using namespace boost::safe_numbers;
static int failures {};
#define CHECK(c) do { if (!(c)) { std::printf("VIOLATION: %s line %d\n", #c, __LINE__); ++failures; } } while (false)

template <class B, class U>
static void api(const U lo, const U hi, const U a, const U b, const U a2, const U b2)
{
    using dist_t = boost::random::uniform_int_distribution<B>;
    using param_t = typename dist_t::param_type;
    std::mt19937_64 eng {42};
    dist_t d {B{a}, B{b}};
    CHECK(static_cast<U>(d.min()) == a && static_cast<U>(d.max()) == b);
    CHECK(static_cast<U>(d.param().a()) == a && static_cast<U>(d.param().b()) == b);
    const param_t p2 {B{a2}, B{b2}};
    for (int i {}; i < 20000; ++i)
    {
        const auto v {static_cast<U>(d(eng, p2))};
        CHECK(v >= a2 && v <= b2);
    }
    d.param(p2);
    CHECK(static_cast<U>(d.a()) == a2 && static_cast<U>(d.b()) == b2);
    for (int i {}; i < 20000; ++i)
    {
        const auto v {static_cast<U>(d(eng))};
        CHECK(v >= a2 && v <= b2);
    }
    CHECK(d == dist_t{p2});
    CHECK(d != dist_t{});
    // stream round trip
    std::stringstream ss;
    ss << d;
    dist_t e;
    ss >> e;
    CHECK(!ss.fail());
    CHECK(e == d);
    CHECK(static_cast<U>(e.a()) == a2 && static_cast<U>(e.b()) == b2);
    // default
    dist_t def;
    CHECK(static_cast<U>(def.a()) == lo && static_cast<U>(def.b()) == hi);
    // same engine state gives the same draws as the Boost distribution on the underlying type
    std::mt19937_64 e1 {7}, e2 {7};
    boost::random::uniform_int_distribution<U> raw {a, b};
    dist_t safe {B{a}, B{b}};
    for (int i {}; i < 20000; ++i)
    {
        const auto x {raw(e1)};
        const auto y {static_cast<U>(safe(e2))};
        if (x != y) { std::printf("VIOLATION: differs from Boost distribution at draw %d\n", i); ++failures; break; }
    }
}

int main()
{
    api<bounded_uint<10U, 200U>, std::uint8_t>(10, 200, 20, 30, 199, 200);
    api<bounded_uint<0U, 255U>, std::uint8_t>(0, 255, 0, 255, 3, 250);
    api<bounded_uint<1000U, 70000U>, std::uint32_t>(1000, 70000, 1000, 70000, 65535, 65537);
    api<bounded_uint<1ULL, UINT64_MAX>, std::uint64_t>(1, UINT64_MAX, 1, UINT64_MAX, UINT64_MAX - 1, UINT64_MAX);
    api<bounded_int<-100, 100>, std::int8_t>(-100, 100, -100, 100, -3, 4);
    api<bounded_int<-128, 127>, std::int8_t>(-128, 127, -128, 127, -128, -127);
    api<bounded_int<-40000, 40000>, std::int32_t>(-40000, 40000, -40000, 0, -32769, 32768);
    api<bounded_int<INT64_MIN, INT64_MAX>, std::int64_t>(INT64_MIN, INT64_MAX, INT64_MIN, INT64_MAX, -1, 1);
    api<u8, std::uint8_t>(0, 255, 5, 9, 0, 255);
    api<i8, std::int8_t>(-128, 127, -5, 9, -128, 127);
    api<i64, std::int64_t>(INT64_MIN, INT64_MAX, -5, 9, INT64_MIN, INT64_MAX);
    std::printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
