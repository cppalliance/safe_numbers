#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/literals.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    using namespace boost::safe_numbers::literals; (void)(1.5_f32 + 2.5_f32); (void)(1_u128 + 2_u128);
    return 0;
}
