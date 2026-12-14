#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const sat_i32 a {7};
    const sat_i32 b {2};
    const auto r {next_multiple_of(a, b)};
    return r == sat_i32{8} ? 0 : 1;
}
