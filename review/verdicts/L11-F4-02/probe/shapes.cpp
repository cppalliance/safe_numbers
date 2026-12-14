// Probe: the same two constant violations in different enclosing functions.
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if SHAPE == 1
// two violations in main, no try blocks, results used
int main()
{
    try
    {
        const auto a {u32{10U} / u32{0U}};
        const auto b {u32{20U} / u32{0U}};
        std::printf("%u %u\n", static_cast<unsigned>(a), static_cast<unsigned>(b));
    }
    catch (const std::domain_error&)
    {
        std::printf("built; threw\n");
    }
    return 0;
}
#elif SHAPE == 2
// two violations in one external-linkage function
u32 f(bool c)
{
    if (c)
    {
        return u32{10U} / u32{0U};
    }
    return u32{20U} / u32{0U};
}
int main(int argc, char**)
{
    try { static_cast<void>(f(argc > 1)); } catch (const std::domain_error&) { std::printf("built; threw\n"); }
    return 0;
}
#elif SHAPE == 3
// two violations in a static function called once from main
static void tests(int& caught)
{
    try { static_cast<void>(u32{10U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
    try { static_cast<void>(u32{20U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
}
int main()
{
    int caught {0};
    tests(caught);
    std::printf("built; caught=%d\n", caught);
    return 0;
}
#elif SHAPE == 4
// two violations in an external-linkage function with try blocks
void tests(int& caught)
{
    try { static_cast<void>(u32{10U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
    try { static_cast<void>(u32{20U} / u32{0U}); } catch (const std::domain_error&) { ++caught; }
}
int main()
{
    int caught {0};
    tests(caught);
    std::printf("built; caught=%d\n", caught);
    return 0;
}
#elif SHAPE == 5
// the page's listing :62-73 as one file, plus a main
#include <boost/safe_numbers.hpp>
#include <cstdint>
u32 bad_div()  { return u32{10} / u32{0}; }
u8  bad_add()  { return u8{200} + u8{100}; }
u32 bad_shift(){ return u32{1} << u32{40}; }
i32 bad_min()  { return i32{INT32_MIN} / i32{-1};}
u32 ok(u32 a, u32 b) { return a / b; }
u8  ok_sat() { return saturating_add(u8{200}, u8{100}); }
int main() { std::printf("built\n"); return 0; }
#elif SHAPE == 6
// two violations in main, no exception handling at all
int main()
{
    const auto a {u32{10U} / u32{0U}};
    const auto b {u32{20U} / u32{0U}};
    std::printf("%u %u\n", static_cast<unsigned>(a), static_cast<unsigned>(b));
    return 0;
}
#endif
