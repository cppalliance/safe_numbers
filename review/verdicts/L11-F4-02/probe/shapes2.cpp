// Probe: more shapes of two reachable constant violations.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SHAPE == 1
// the CAUTION's own form, with Boost.Core, N lines
#include <boost/core/lightweight_test.hpp>
int main()
{
    const u32 x {10U};
    BOOST_TEST_THROWS(x / u32{0U}, std::domain_error);
#if N >= 2
    BOOST_TEST_THROWS(x / u32{0U}, std::domain_error);
#endif
#if N >= 3
    BOOST_TEST_THROWS(x / u32{0U}, std::domain_error);
#endif
    return boost::report_errors();
}
#elif SHAPE == 2
// two reachable violations in main, no try block, branch on argc
int main(int argc, char**)
{
    u32 r {0U};
    if (argc > 1)
    {
        r = u32{10U} / u32{0U};
    }
    else
    {
        r = u32{20U} / u32{0U};
    }
    std::printf("%u\n", static_cast<unsigned>(r));
    return 0;
}
#elif SHAPE == 3
// application shape: main with a runtime dividend and constant zero divisors on two paths
int main(int argc, char**)
{
    const u32 n {static_cast<unsigned>(argc)};
    const u32 zero {0U};
    u32 r {0U};
    if (argc > 1)
    {
        r = n / zero;
    }
    else
    {
        r = (n + n) / zero;
    }
    std::printf("%u\n", static_cast<unsigned>(r));
    return 0;
}
#elif SHAPE == 4
// one violation in main next to one fine division in main
int main(int argc, char**)
{
    const u32 n {static_cast<unsigned>(argc)};
    const u32 q {u32{100U} / n};
    u32 r {0U};
    try { r = n / u32{0U}; } catch (const std::domain_error&) { std::printf("built; threw\n"); }
    std::printf("%u %u\n", static_cast<unsigned>(q), static_cast<unsigned>(r));
    return 0;
}
#endif
