#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const i8 a {7};
    const i8 b {2};
    const auto r {div_ceil(a, b)};
    return r == i8{4} ? 0 : 1;
}
