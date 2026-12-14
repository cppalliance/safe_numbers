#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)abs_diff(bounded_uint<0U, 9U> {std::uint8_t {4}}, bounded_uint<0U, 9U> {std::uint8_t {6}});
    return 0;
}
