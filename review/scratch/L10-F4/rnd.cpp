// Probe: random.hpp as an API
#if CASE >= 20
#include <boost/safe_numbers/random.hpp>
#else
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#endif
#include <boost/random/variate_generator.hpp>
#include <boost/random/mersenne_twister.hpp>
#include <random>
#include <sstream>
#include <iostream>
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;

struct wh
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};

int main()
{
    std::mt19937 rng {42};
#if CASE == 0
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::printf("%u\n", static_cast<unsigned>(d(rng)));
#elif CASE == 1
    using dist = boost::random::uniform_int_distribution<u32>;
    dist::result_type r {};
    (void)r;
#elif CASE == 2
    using dist = boost::random::uniform_int_distribution<std::uint32_t>;
    dist::result_type r {};
    dist::input_type i {};
    dist::param_type::distribution_type d2 {};
    (void)r; (void)i;
#elif CASE == 3
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    boost::random::variate_generator<std::mt19937&, boost::random::uniform_int_distribution<u32>> gen {rng, d};
    std::printf("%u\n", static_cast<unsigned>(gen()));
#elif CASE == 4
    boost::random::uniform_int_distribution<std::uint32_t> d {1U, 6U};
    boost::random::variate_generator<std::mt19937&, boost::random::uniform_int_distribution<std::uint32_t>> gen {rng, d};
    std::printf("%u\n", static_cast<unsigned>(gen()));
#elif CASE == 5
    using dist = boost::random::uniform_int_distribution<u32>;
    dist::param_type::distribution_type d2 {};
#elif CASE == 6
    using dist = boost::random::uniform_int_distribution<u32>;
    dist::input_type i {};
#elif CASE == 7
    // stream round trip with the umbrella header
    boost::random::uniform_int_distribution<u8> d {u8 {std::uint8_t {65}}, u8 {std::uint8_t {66}}};
    std::stringstream ss;
    ss << d;
    std::printf("written: '%s'\n", ss.str().c_str());
    boost::random::uniform_int_distribution<u8> e;
    ss >> e;
    std::printf("read ok %d, a %u b %u equal %d\n", static_cast<int>(!ss.fail()), static_cast<unsigned>(static_cast<std::uint8_t>(e.a())), static_cast<unsigned>(static_cast<std::uint8_t>(e.b())), static_cast<int>(d == e));
#elif CASE == 8
    boost::random::uniform_int_distribution<i8> d {i8 {std::int8_t {-5}}, i8 {std::int8_t {66}}};
    std::stringstream ss;
    ss << d;
    std::printf("written: '%s'\n", ss.str().c_str());
    boost::random::uniform_int_distribution<i8> e;
    ss >> e;
    std::printf("read ok %d, a %d b %d equal %d\n", static_cast<int>(!ss.fail()), static_cast<int>(static_cast<std::int8_t>(e.a())), static_cast<int>(static_cast<std::int8_t>(e.b())), static_cast<int>(d == e));
#elif CASE == 9
    using b = bounded_uint<1U, 6U>;
    boost::random::uniform_int_distribution<b> d;
    std::stringstream ss;
    ss << d;
    std::printf("written: '%s'\n", ss.str().c_str());
    boost::random::uniform_int_distribution<b> e {b {std::uint8_t {2}}, b {std::uint8_t {3}}};
    ss >> e;
    std::printf("read ok %d, a %u b %u equal %d\n", static_cast<int>(!ss.fail()), static_cast<unsigned>(static_cast<std::uint8_t>(e.a())), static_cast<unsigned>(static_cast<std::uint8_t>(e.b())), static_cast<int>(d == e));
#elif CASE == 10
    using b = bounded_int<-5, 5>;
    boost::random::uniform_int_distribution<b> d;
    std::printf("%d\n", static_cast<int>(static_cast<std::int8_t>(d(rng))));
#elif CASE == 11
    boost::random::uniform_int_distribution<sat_u8> d;
    boost::random::uniform_int_distribution<strict_i32> d2;
    boost::random::uniform_int_distribution<basic_u16<wh>> d3;
    std::printf("%u %d %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(d(rng))), static_cast<int>(d2(rng)), static_cast<unsigned>(static_cast<std::uint16_t>(d3(rng))));
#elif CASE == 12
    using dist = boost::random::uniform_int_distribution<u128>;
    dist d {u128 {boost::int128::uint128 {5U}}, u128 {boost::int128::uint128 {1U, 0U}}};
    std::stringstream ss;
    ss << d;
    std::printf("written: '%s'\n", ss.str().c_str());
    dist e;
    ss >> e;
    std::printf("read ok %d equal %d\n", static_cast<int>(!ss.fail()), static_cast<int>(d == e));
#elif CASE == 13
    // param() setter then observers
    using dist = boost::random::uniform_int_distribution<u32>;
    dist d;
    d.param(dist::param_type {u32 {3U}, u32 {4U}});
    std::printf("a %u b %u min %u max %u; draw %u\n", static_cast<unsigned>(d.a()), static_cast<unsigned>(d.b()), static_cast<unsigned>((d.min)()), static_cast<unsigned>((d.max)()), static_cast<unsigned>(d(rng)));
    const dist c {u32 {3U}, u32 {4U}};
    std::printf("equal %d ; param equal %d\n", static_cast<int>(c == d), static_cast<int>(c.param() == d.param()));
    d.reset();
#elif CASE == 14
    // wide streams
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::wstringstream ss;
    ss << d;
    boost::random::uniform_int_distribution<u32> e;
    ss >> e;
    std::printf("wide read ok %d equal %d\n", static_cast<int>(!ss.fail()), static_cast<int>(d == e));
#elif CASE == 15
    // implicit conversions into the distribution
    boost::random::uniform_int_distribution<u32> d {1U, 6U};
#elif CASE == 16
    boost::random::uniform_int_distribution<u32> d = u32 {5U};
#elif CASE == 17
    boost::random::uniform_int_distribution<f32> d;
#elif CASE == 18
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    boost::mt19937 brng {42};
    std::printf("%u\n", static_cast<unsigned>(d(brng)));
    std::uint32_t x {d(brng)};
#elif CASE == 20
    // only random.hpp included: stream insertion
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::stringstream ss;
    ss << d;
    std::printf("written: '%s'\n", ss.str().c_str());
#elif CASE == 21
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::stringstream ss {"2 3"};
    ss >> d;
    std::printf("read ok %d\n", static_cast<int>(!ss.fail()));
#elif CASE == 22
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::printf("%u\n", static_cast<unsigned>(d(rng)));
    std::printf("eq %d\n", static_cast<int>(d == d));
#endif
    return 0;
}
