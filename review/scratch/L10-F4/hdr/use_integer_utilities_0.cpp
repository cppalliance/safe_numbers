#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/safe_numbers/signed_integers.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)abs_diff(i32 {4}, i32 {6});
    return 0;
}
