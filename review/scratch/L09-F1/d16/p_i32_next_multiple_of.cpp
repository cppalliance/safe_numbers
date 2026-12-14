#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const i32 a {7};
    const i32 b {2};
    const auto r {next_multiple_of(a, b)};
    return r == i32{8} ? 0 : 1;
}
