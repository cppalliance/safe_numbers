#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/floats.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)std::numeric_limits<f32>::max(); (void)std::numeric_limits<bounded_float<0.0, 1.0>>::max();
    return 0;
}
