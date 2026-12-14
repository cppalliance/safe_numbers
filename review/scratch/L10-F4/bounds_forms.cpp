#include <boost/safe_numbers.hpp>
using namespace boost::safe_numbers;
int main()
{
#if CASE == 1
    bounded_uint<1, 31> x {std::uint8_t {5}};
#elif CASE == 2
    bounded_uint<0u, 10ul> x {std::uint8_t {5}};
#elif CASE == 3
    bounded_int<0u, 10u> x {std::int8_t {5}};
#elif CASE == 4
    bounded_uint<-1, 5> x {std::uint8_t {5}};
#endif
    return 0;
}
