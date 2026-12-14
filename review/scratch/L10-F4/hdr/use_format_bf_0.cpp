#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <string>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)std::format("{}", bounded_float<0.0F, 9.0F> {1.0F});
    return 0;
}
