#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const i128 a {7};
    const i128 b {2};
    const auto r {div_ceil(a, b)};
    return r == i128{4} ? 0 : 1;
}
