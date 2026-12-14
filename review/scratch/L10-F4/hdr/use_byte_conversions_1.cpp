#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)to_be_bytes(i32 {4}); (void)to_le(i64 {4});
    return 0;
}
