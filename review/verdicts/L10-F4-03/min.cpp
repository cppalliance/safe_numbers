// L10-F4-03 validator minimization. No harness headers.
// Default build: detects the nested types with requires-expressions, returns 1 when
// the safe-integer specialization lacks one that the Boost distribution of the builtin has.
// -DDIRECT=1: names result_type directly (must fail to build if the gap is real).
// -DDIRECT=2: boost::random::variate_generator with the safe specialization (same).
// -DSHIM=1: a user-side wrapper that only adds result_type; shows the typedef is the sole obstacle.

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

template <typename D>
constexpr bool has_result_type {requires { typename D::result_type; }};

template <typename D>
constexpr bool has_input_type {requires { typename D::input_type; }};

template <typename D>
constexpr bool has_distribution_type {requires { typename D::param_type::distribution_type; }};

using builtin_dist = boost::random::uniform_int_distribution<std::uint32_t>;
using std_dist = std::uniform_int_distribution<std::uint32_t>;
using u32_dist = boost::random::uniform_int_distribution<u32>;
using i64_dist = boost::random::uniform_int_distribution<i64>;
using die = bounded_uint<1U, 6U>;
using die_dist = boost::random::uniform_int_distribution<die>;

// Positive controls: the probes see the members where they exist
static_assert(has_result_type<builtin_dist>);
static_assert(has_input_type<builtin_dist>);
static_assert(has_distribution_type<builtin_dist>);
static_assert(has_result_type<std_dist>);
static_assert(has_distribution_type<std_dist>);
// Negative control: input_type is Boost-only, the standard distribution has none
static_assert(!has_input_type<std_dist>);

#if defined(SHIM)
// Adds only the missing typedef on the user side
template <typename SafeT>
struct with_result_type : boost::random::uniform_int_distribution<SafeT>
{
    using result_type = SafeT;
    using boost::random::uniform_int_distribution<SafeT>::uniform_int_distribution;
};
#endif

int main()
{
    std::mt19937 rng {42U};

#if defined(DIRECT) && DIRECT == 1
    static_assert(std::is_same_v<u32_dist::result_type, u32>);
    return 0;
#elif defined(DIRECT) && DIRECT == 2
    u32_dist d {u32 {1U}, u32 {6U}};
    boost::random::variate_generator<std::mt19937&, u32_dist> gen {rng, d};
    const auto v {gen()};
    return (v >= u32 {1U} && v <= u32 {6U}) ? 0 : 3;
#elif defined(SHIM)
    with_result_type<u32> d {u32 {1U}, u32 {6U}};
    boost::random::variate_generator<std::mt19937&, with_result_type<u32>> gen {rng, d};
    for (int i {0}; i < 1000; ++i)
    {
        const auto v {gen()};
        if (!(v >= u32 {1U} && v <= u32 {6U}))
        {
            std::printf("shim draw out of range\n");
            return 3;
        }
    }
    std::printf("shim: variate_generator works once result_type exists\n");
    return 0;
#else
    // The documented usage still works: direct call with an engine
    u32_dist d {u32 {1U}, u32 {6U}};
    const auto v {d(rng)};
    if (!(v >= u32 {1U} && v <= u32 {6U}))
    {
        std::printf("direct draw out of range\n");
        return 3;
    }

    std::printf("                         result_type input_type param_type::distribution_type\n");
    std::printf("boost dist<uint32_t>     %d           %d          %d\n",
                int {has_result_type<builtin_dist>}, int {has_input_type<builtin_dist>}, int {has_distribution_type<builtin_dist>});
    std::printf("std dist<uint32_t>       %d           %d          %d\n",
                int {has_result_type<std_dist>}, int {has_input_type<std_dist>}, int {has_distribution_type<std_dist>});
    std::printf("boost dist<u32>          %d           %d          %d\n",
                int {has_result_type<u32_dist>}, int {has_input_type<u32_dist>}, int {has_distribution_type<u32_dist>});
    std::printf("boost dist<i64>          %d           %d          %d\n",
                int {has_result_type<i64_dist>}, int {has_input_type<i64_dist>}, int {has_distribution_type<i64_dist>});
    std::printf("boost dist<bounded 1..6> %d           %d          %d\n",
                int {has_result_type<die_dist>}, int {has_input_type<die_dist>}, int {has_distribution_type<die_dist>});

    const bool gap {!has_result_type<u32_dist> || !has_result_type<i64_dist> || !has_result_type<die_dist>};
    if (gap)
    {
        std::printf("VIOLATION: the safe-integer specialization has no result_type\n");
        return 1;
    }
    return 0;
#endif
}
