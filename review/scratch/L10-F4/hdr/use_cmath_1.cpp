#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/cmath.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)sqrt(f64 {4.0}); (void)lround(f32 {1.5F});
    return 0;
}
