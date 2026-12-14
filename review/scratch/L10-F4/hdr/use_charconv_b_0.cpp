#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    char buf[64] {}; (void)boost::charconv::to_chars(buf, buf + 64, bounded_float<0.0, 9.0> {5.0}); bounded_float<0.0, 9.0> v {1.0}; (void)boost::charconv::from_chars(buf, buf + 1, v);
    return 0;
}
