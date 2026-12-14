#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    std::ostringstream os; os << bounded_uint<1U, 9U> {std::uint8_t {5}}; bounded_int<-5, 5> v {std::int8_t {1}}; std::istringstream is {"2"}; is >> v;
    return 0;
}
