#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
struct h
{
    template <typename T>
    constexpr auto on_error(error_kind, T fallback, const char*) const noexcept -> T { return fallback; }
};
int main()
{
    using B = basic_i32<h{}>;
    const B a {7};
    const B b {2};
    const auto r {div_ceil(a, b)};
    return r == B{4} ? 0 : 1;
}
