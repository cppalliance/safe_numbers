#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/format.hpp>
#include <string>
#include <cstdint>
using namespace boost::safe_numbers;
int main()
{
    (void)std::format("{}", bounded_int<-5, 5> {std::int8_t {1}});
    return 0;
}
