#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const i16 a {7};
    const i16 b {2};
    const auto r {next_multiple_of(a, b)};
    return r == i16{8} ? 0 : 1;
}
