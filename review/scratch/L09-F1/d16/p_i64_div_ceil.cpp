#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const i64 a {7};
    const i64 b {2};
    const auto r {div_ceil(a, b)};
    return r == i64{4} ? 0 : 1;
}
