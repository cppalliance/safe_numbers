#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bit.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)popcount(bounded_uint<0U, 9U> {std::uint8_t {4}});
    return 0;
}
