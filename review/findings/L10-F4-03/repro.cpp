// L10-F4-03: the uniform_int_distribution specialization for safe integers has no result_type,
// input_type or param_type::distribution_type, so code written against a random distribution
// (boost::random::variate_generator, any template that names Dist::result_type) does not compile.
// One build per form (-DSN_FORM=n). SN_FORM 0 is the positive control: the same code with the
// distribution of the underlying builtin type.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/random/variate_generator.hpp>
#include <cstdint>
#include <cstdio>
#include <random>
#include <type_traits>

using namespace boost::safe_numbers;

// Generic code written against the distribution requirements: it names Dist::result_type
template <typename Dist, typename Engine>
auto draw(Dist& dist, Engine& engine) -> typename Dist::result_type
{
    return dist(engine);
}

#ifndef SN_FORM
#define SN_FORM 0
#endif

int main()
{
    std::mt19937 rng {42U};

#if SN_FORM == 0
    // Control: the distribution of the builtin type has the three nested types and works with
    // variate_generator and with the generic function
    using dist = boost::random::uniform_int_distribution<std::uint32_t>;
    static_assert(std::is_same_v<dist::result_type, std::uint32_t>);
    static_assert(std::is_same_v<dist::input_type, std::uint32_t>);
    static_assert(std::is_same_v<dist::param_type::distribution_type, dist>);
    dist d {1U, 6U};
    boost::random::variate_generator<std::mt19937&, dist> gen {rng, d};
    const auto a {gen()};
    const auto b {draw(d, rng)};
    return (a >= 1U && a <= 6U && b >= 1U && b <= 6U) ? 0 : 2;
#elif SN_FORM == 1
    using dist = boost::random::uniform_int_distribution<u32>;
    static_assert(std::is_same_v<dist::result_type, u32>);
    return 0;
#elif SN_FORM == 2
    using dist = boost::random::uniform_int_distribution<u32>;
    static_assert(std::is_same_v<dist::input_type, u32>);
    return 0;
#elif SN_FORM == 3
    using dist = boost::random::uniform_int_distribution<u32>;
    static_assert(std::is_same_v<dist::param_type::distribution_type, dist>);
    return 0;
#elif SN_FORM == 4
    using dist = boost::random::uniform_int_distribution<u32>;
    dist d {u32 {1U}, u32 {6U}};
    boost::random::variate_generator<std::mt19937&, dist> gen {rng, d};
    const auto a {gen()};
    return (a >= u32 {1U} && a <= u32 {6U}) ? 0 : 3;
#elif SN_FORM == 5
    using dist = boost::random::uniform_int_distribution<i64>;
    dist d {i64 {-3}, i64 {3}};
    const auto a {draw(d, rng)};
    return (a >= i64 {-3} && a <= i64 {3}) ? 0 : 3;
#elif SN_FORM == 6
    using die = bounded_uint<1U, 6U>;
    using dist = boost::random::uniform_int_distribution<die>;
    dist d {};
    boost::random::variate_generator<std::mt19937&, dist> gen {rng, d};
    const auto a {gen()};
    return (a >= die {std::uint8_t {1}} && a <= die {std::uint8_t {6}}) ? 0 : 3;
#else
#error "unknown SN_FORM"
#endif
}
