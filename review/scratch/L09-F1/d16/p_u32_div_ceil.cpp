#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const u32 a {7};
    const u32 b {2};
    const auto r {div_ceil(a, b)};
    return r == u32{4} ? 0 : 1;
}
