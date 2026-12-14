#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/format.hpp>
#include <string>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)std::format("{}", f64 {5.0});
    return 0;
}
