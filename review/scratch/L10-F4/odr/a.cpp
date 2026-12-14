#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <random>
#include <sstream>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
int from_b();
int main()
{
    std::mt19937 rng {1};
    boost::random::uniform_int_distribution<u32> d {u32 {1U}, u32 {6U}};
    std::stringstream ss;
    ss << d(rng) << ' ' << (1_u8 + 2_u8) << ' ' << gcd(u32 {4U}, u32 {6U}) << ' ' << sqrt(f64 {4.0}) << ' ' << bit_ceil(u32 {5U}) << ' ' << isqrt(u64 {81U});
    char buf[64] {};
    (void)boost::charconv::to_chars(buf, buf + sizeof(buf), u128 {boost::int128::uint128 {5U}});
    return from_b() + static_cast<int>(ss.str().size()) > 0 ? 0 : 1;
}
