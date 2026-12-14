#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/numeric.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)gcd(i32 {4}, i32 {6}); (void)lcm(i64 {4}, i64 {6}); (void)midpoint(i128 {boost::int128::int128 {1}}, i128 {boost::int128::int128 {5}});
    return 0;
}
