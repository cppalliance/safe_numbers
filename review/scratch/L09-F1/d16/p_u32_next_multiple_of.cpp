#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    const u32 a {7};
    const u32 b {2};
    const auto r {next_multiple_of(a, b)};
    return r == u32{8} ? 0 : 1;
}
