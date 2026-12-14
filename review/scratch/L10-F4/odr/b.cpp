#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <random>
#include <sstream>
using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
int from_b()
{
    std::mt19937 rng {1};
    boost::random::uniform_int_distribution<i32> d {i32 {1}, i32 {6}};
    std::stringstream ss;
    ss << d(rng) << ' ' << (1_i8 + 2_i8) << ' ' << gcd(i32 {4}, i32 {6}) << ' ' << sqrt(f32 {4.0F}) << ' ' << abs_diff(i32 {5}, i32 {7});
    char buf[64] {};
    (void)boost::charconv::to_chars(buf, buf + sizeof(buf), i128 {boost::int128::int128 {5}});
    u32 v {};
    ss >> v;
    return static_cast<int>(ss.str().size());
}
