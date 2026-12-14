#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
int main()
{
    using B = bounded_int<-100, 100>;
    const B a {7};
    const B b {2};
    const auto r {div_ceil(a, b)};
    return r == B{4} ? 0 : 1;
}
