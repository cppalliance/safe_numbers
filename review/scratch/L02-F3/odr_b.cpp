#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
u128 fa(u128 a, u128 b);
i128 ga(i128 a, i128 b);
u128 fb(u128 a, u128 b) { return a * b - a % b; }
int main()
{
    const auto r {fa(u128{boost::int128::uint128{7}}, u128{boost::int128::uint128{3}})};
    const auto s {ga(i128{boost::int128::int128{-7}}, i128{boost::int128::int128{3}})};
    const auto t {fb(u128{boost::int128::uint128{7}}, u128{boost::int128::uint128{3}})};
    std::printf("%d %d %d\n", (int)static_cast<std::uint64_t>(r), (int)static_cast<std::int64_t>(s), (int)static_cast<std::uint64_t>(t));
    return 0;
}
