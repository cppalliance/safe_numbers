#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/numeric.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)gcd(u32 {4U}, u32 {6U}); (void)midpoint(u128 {boost::int128::uint128 {1U}}, u128 {boost::int128::uint128 {5U}});
    return 0;
}
