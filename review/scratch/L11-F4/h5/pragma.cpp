// A translation unit that switches optimization off for itself (a common way to debug one file
// of a release build), then uses the library on runtime values only.
#if defined(SN_PRAGMA_CLANG)
#pragma clang optimize off
#elif defined(SN_PRAGMA_GCC)
#pragma GCC optimize ("O0")
#endif
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

#if defined(SN_ATTR_CLANG)
[[clang::optnone]] [[gnu::noinline]]
#elif defined(SN_ATTR_GCC)
[[gnu::optimize("O0")]] [[gnu::noinline]]
#else
[[gnu::noinline]]
#endif
u32 ratio(const u32 a, const u32 b)
{
    return a / b + (a << u32 {1U}) - u32 {1U};
}

int main()
{
    const u32 a {sn::opaque(10U)};
    const u32 b {sn::opaque(2U)};
    const auto r {ratio(a, b)};
    if (r != u32 {24U})
    {
        std::printf("wrong\n");
        return 3;
    }
    return 0;
}
