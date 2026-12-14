#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/charconv.hpp>

#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    char buf[64] {}; (void)boost::charconv::to_chars(buf, buf + 64, f32 {5.0F}); f32 v {}; (void)boost::charconv::from_chars(buf, buf + 1, v);
    return 0;
}
