#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    using B = bounded_uint<0U, 100U>;
    const B a {7U};
    const B b {2U};
    const auto r {div_ceil(a, b)};
    return r == B{4U} ? 0 : 1;
}
